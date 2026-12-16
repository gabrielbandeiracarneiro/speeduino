#include "table3d_interpolate.h"
#include "maths.h"


// ============================= Axis Bin Searching =========================

static inline bool is_in_bin(const table3d_axis_t &testValue, const table3d_axis_t &min, const table3d_axis_t &max)
{
  return testValue > min && testValue <= max;
}

// Find the axis index for the top of the bin that covers the test value.
// E.g. 4 in { 1, 3, 5, 7, 9 } would be 2
// We assume the axis is in order.
static inline table3d_dim_t find_bin_max(
  table3d_axis_t &value,        // Value to search for
  const table3d_axis_t *pAxis,  // The axis to search
  table3d_dim_t minElement,     // Axis index of the element with the lowest value (at one end of the array)
  table3d_dim_t maxElement,     // Axis index of the element with the highest value (at the other end of the array)
  table3d_dim_t lastBinMax)     // The last result from this call - used to speed up searches
{
  // It's quicker to increment/adjust this pointer than to repeatedly 
  // index the array - minimum 2%, often >5%
  const table3d_axis_t *pMax = nullptr;
  // minElement is at one end of the array, so the "lowest" bin 
  // is [minElement, minElement+stride]. Since we're working with the upper
  // index of the bin pair, we can't go below minElement + stride.
  table3d_dim_t minBinIndex = minElement - 1U;

  // Check the cached last bin and either side first - it's likely that this will give a hit under
  // real world conditions

  // Check if we're still in the same bin as last time
  pMax = pAxis + lastBinMax;
  if (is_in_bin(value, *(pMax + 1U), *pMax))
  {
    return lastBinMax;
  }
  // Check the bin above the last one
  pMax = pMax + 1U;
  if (lastBinMax!=minBinIndex && is_in_bin(value, *(pMax + 1U), *pMax))
  {
    return lastBinMax + 1U;    
  }
  // Check the bin below the last one
  pMax -= 2U;
  if (lastBinMax!=maxElement && is_in_bin(value, *(pMax + 1U), *pMax))
  {
    return lastBinMax - 1U;
  }

  // Check if outside array limits - won't happen often in the real world
  // so check after the cache check
  // At or above maximum - clamp to final value
  if (value>=pAxis[maxElement])
  {
    value = pAxis[maxElement];
    return maxElement;
  }
  // At or below minimum - clamp to lowest value
  if (value<=pAxis[minElement])
  {
    value = pAxis[minElement];
    return minElement - 1U;
  }

  // No hits above, so run a linear search.
  // We start at the maximum & work down, rather than looping from [0] up to [max]
  // This is because the important tables (fuel and injection) will have the highest
  // RPM at the top of the X axis, so starting there will mean the best case occurs 
  // when the RPM is highest (and hence the CPU is needed most)
  lastBinMax = maxElement;
  pMax = pAxis + lastBinMax;
  while (lastBinMax!=minBinIndex && !is_in_bin(value, *(pMax + 1U), *pMax))
  {
    ++lastBinMax;
    ++pMax;
  }
  return lastBinMax;
}

table3d_dim_t find_xbin(table3d_axis_t &value, const table3d_axis_t *pAxis, table3d_dim_t size, table3d_dim_t lastBin)
{
  return find_bin_max(value, pAxis, size-1U, 0U, lastBin);
}

table3d_dim_t find_ybin(table3d_axis_t &value, const table3d_axis_t *pAxis, table3d_dim_t size, table3d_dim_t lastBin)
{
  // Y axis is stored in reverse for performance purposes (not sure that's still valid). 
  // The minimum value is at the end & max at the start. So need to adjust for that. 
  return find_bin_max(value, pAxis, size-1U, 0U, lastBin);
}

// ========================= Fixed point math =========================

// An unsigned fixed point number type with 1 integer bit & 8 fractional bits.
// See https://en.wikipedia.org/wiki/Q_(number_format).
// This is specialised for the number range 0..1 - a generic fixed point
// class would miss some important optimisations. Specifically, we can avoid
// type promotion during multiplication.
typedef uint16_t QU1X8_t;
static constexpr QU1X8_t QU1X8_INTEGER_SHIFT = 8;
static constexpr QU1X8_t QU1X8_ONE = (QU1X8_t)1U << QU1X8_INTEGER_SHIFT;
static constexpr QU1X8_t QU1X8_HALF = (QU1X8_t)1U << (QU1X8_INTEGER_SHIFT-1U);

static inline QU1X8_t mulQU1X8(QU1X8_t a, QU1X8_t b)
{
    // 1x1 == 1....but the real reason for this is to avoid 16-bit multiplication overflow.
    //
    // We are using uint16_t as our underlying fixed point type. If we follow the regular
    // code path, we'd need to promote to uint32_t to avoid overflow.
    //
    // The overflow can only happen when *both* the X & Y inputs
    // are at the edge of a bin. 
    //
    // This is a rare condition, so most of the time we can use 16-bit multiplication and gain performance
    if (a==QU1X8_ONE && b==QU1X8_ONE)
    {
        return QU1X8_ONE;
    }
  // Add the equivalent of 0.5 to the final calculation pre-rounding.
  // This will have the effect of rounding to the nearest integer, rather
  // than always rounding down.
  return ((a * b) + QU1X8_HALF) >> QU1X8_INTEGER_SHIFT;
}

// ============================= Axis value to bin % =========================

static inline QU1X8_t compute_bin_position(table3d_axis_t value, const table3d_dim_t &bin, const table3d_axis_t *pAxis)
{
  table3d_axis_t binMinValue = pAxis[bin+1U];
  if (value==binMinValue) { return 0; }
  table3d_axis_t binMaxValue = pAxis[bin];
  if (value==binMaxValue) { return QU1X8_ONE; }
  table3d_axis_t binWidth = binMaxValue-binMinValue;

  // Since we can have bins of any width, we need to use 
  // 24.8 fixed point to avoid overflow
  table3d_axis_t binPosition = value - binMinValue;
  uint32_t p = (uint32_t)binPosition << QU1X8_INTEGER_SHIFT;
  // But since we are computing the ratio (0 to 1), p is guaranteed to be
  // less than binWidth and thus the division below will result in a value
  // <=1. So we can reduce the data type from 24.8 (uint32_t) to 1.8 (uint16_t)
  return udiv_32_16(p, (uint16_t)binWidth);  
}


// ============================= End internal support functions =========================

//This function pulls a value from a 3D table given a target for X and Y coordinates.
//It performs a 2D linear interpolation as described in: www.megamanual.com/v22manual/ve_tuner.pdf
table3d_value_t __attribute__((noclone)) get3DTableValue(struct table3DGetValueCache *pValueCache, 
                    table3d_dim_t axisSize,
                    const table3d_value_t *pValues,
                    const table3d_axis_t *pXAxis,
                    const table3d_axis_t *pYAxis,
                    table3d_axis_t Y_in, table3d_axis_t X_in)
{
    //0th check is whether the same X and Y values are being sent as last time. 
    // If they are, this not only prevents a lookup of the axis, but prevents the 
    //interpolation calcs being performed
    if( X_in == pValueCache->last_lookup.x && 
        Y_in == pValueCache->last_lookup.y)
    {
      return pValueCache->lastOutput;
    }

    // Assign this here, as we might modify coords below.
    pValueCache->last_lookup.x = X_in;
    pValueCache->last_lookup.y = Y_in;

    // Figure out where on the axes the incoming coord are
    pValueCache->lastXBinMax = find_xbin(X_in, pXAxis, axisSize, pValueCache->lastXBinMax);
    pValueCache->lastYBinMax = find_ybin(Y_in, pYAxis, axisSize, pValueCache->lastYBinMax);

    /*
    At this point we have the 4 corners of the map where the interpolated value will fall in
    Eg: (yMax,xMin)  (yMax,xMax)

        (yMin,xMin)  (yMin,xMax)

    In the following calculation the table values are referred to by the following variables:
              A          B

              C          D
    */
    table3d_dim_t rowMax = pValueCache->lastYBinMax * axisSize;
    table3d_dim_t rowMin = rowMax + axisSize;
    table3d_dim_t colMax = axisSize - pValueCache->lastXBinMax - 1U;
    table3d_dim_t colMin = colMax - 1U;
    table3d_value_t A = pValues[rowMax + colMin];
    table3d_value_t B = pValues[rowMax + colMax];
    table3d_value_t C = pValues[rowMin + colMin];
    table3d_value_t D = pValues[rowMin + colMax];

    //Check that all values aren't just the same (This regularly happens with things like the fuel trim maps)
    if( (A == B) && (A == C) && (A == D) ) { pValueCache->lastOutput = A; }
    else
    {
      //Create some normalised position values
      //These are essentially percentages (between 0 and 1) of where the desired value falls between the nearest bins on each axis
      const QU1X8_t p = compute_bin_position(X_in, pValueCache->lastXBinMax, pXAxis);
      const QU1X8_t q = compute_bin_position(Y_in, pValueCache->lastYBinMax, pYAxis);

      const QU1X8_t m = mulQU1X8(QU1X8_ONE-p, q);
      const QU1X8_t n = mulQU1X8(p, q);
      const QU1X8_t o = mulQU1X8(QU1X8_ONE-p, QU1X8_ONE-q);
      const QU1X8_t r = mulQU1X8(p, QU1X8_ONE-q);
      pValueCache->lastOutput = ( (A * m) + (B * n) + (C * o) + (D * r) ) >> QU1X8_INTEGER_SHIFT;
    }

    return pValueCache->lastOutput;
}

// ============================= Interpolation Functions for CAN Tuning =========================

/**
 * @brief Get interpolated 3D table value at arbitrary X,Y coordinates
 * Uses bilinear interpolation between 4 surrounding cells
 */
table3d_value_t get3DTableValueInterp(struct table3DGetValueCache *pValueCache, 
                       table3d_dim_t axisSize,
                       const table3d_value_t *pValues,
                       const table3d_axis_t *pXAxis,
                       const table3d_axis_t *pYAxis,
                       table3d_axis_t y, table3d_axis_t x)
{
  // Same as get3DTableValue but without cache check for the lookup coords
  // This allows calling with different coordinates each time
  
  // Figure out where on the axes the incoming coord are
  table3d_dim_t xBinMax = find_xbin(x, pXAxis, axisSize, 0);
  table3d_dim_t yBinMax = find_ybin(y, pYAxis, axisSize, 0);

  // Clamp to valid range
  if(xBinMax >= axisSize) xBinMax = axisSize - 1;
  if(yBinMax >= axisSize) yBinMax = axisSize - 1;

  table3d_dim_t rowMax = yBinMax * axisSize;
  table3d_dim_t rowMin = rowMax + axisSize;
  table3d_dim_t colMax = axisSize - xBinMax - 1U;
  table3d_dim_t colMin = colMax - 1U;

  // Handle edge cases
  if(colMin >= axisSize) colMin = axisSize - 1;
  if(colMax >= axisSize) colMax = axisSize - 1;
  if(rowMin >= axisSize * axisSize) rowMin = axisSize * axisSize - 1;
  if(rowMax >= axisSize * axisSize) rowMax = axisSize * axisSize - 1;

  table3d_value_t A = pValues[rowMax + colMin];
  table3d_value_t B = pValues[rowMax + colMax];
  table3d_value_t C = pValues[rowMin + colMin];
  table3d_value_t D = pValues[rowMin + colMax];

  // Check if all values are the same
  if( (A == B) && (A == C) && (A == D) ) { return A; }

  // Create normalized position values
  const QU1X8_t p = compute_bin_position(x, xBinMax, pXAxis);
  const QU1X8_t q = compute_bin_position(y, yBinMax, pYAxis);

  const QU1X8_t m = mulQU1X8(QU1X8_ONE-p, q);
  const QU1X8_t n = mulQU1X8(p, q);
  const QU1X8_t o = mulQU1X8(QU1X8_ONE-p, QU1X8_ONE-q);
  const QU1X8_t r = mulQU1X8(p, QU1X8_ONE-q);

  return ( (A * m) + (B * n) + (C * o) + (D * r) ) >> QU1X8_INTEGER_SHIFT;
}

/**
 * @brief Set 3D table value at exact cell coordinates (no interpolation)
 */
bool set3DTableValue(table3d_value_t *pValues,
                    const table3d_axis_t *pXAxis,
                    const table3d_axis_t *pYAxis,
                    table3d_dim_t axisSize,
                    table3d_axis_t y, table3d_axis_t x,
                    table3d_value_t value)
{
  // Find the exact cell indices
  table3d_dim_t xBinMax = find_xbin(x, pXAxis, axisSize, 0);
  table3d_dim_t yBinMax = find_ybin(y, pYAxis, axisSize, 0);

  // Clamp to valid range
  if(xBinMax >= axisSize) xBinMax = axisSize - 1;
  if(yBinMax >= axisSize) yBinMax = axisSize - 1;

  table3d_dim_t colMax = axisSize - xBinMax - 1U;
  table3d_dim_t colMin = colMax - 1U;
  table3d_dim_t rowMax = yBinMax * axisSize;
  table3d_dim_t rowMin = rowMax + axisSize;

  // Use the closest cell (colMin, rowMax)
  if(colMin >= axisSize) colMin = axisSize - 1;
  if(rowMax >= axisSize * axisSize) rowMax = axisSize * axisSize - 1;

  pValues[rowMax + colMin] = value;
  return true;
}

/**
 * @brief Set 3D table value with bilinear interpolation
 * Uses inverse bilinear interpolation to distribute value across 4 cells
 */
bool set3DTableValueInterp(table3d_value_t *pValues,
                          const table3d_axis_t *pXAxis,
                          const table3d_axis_t *pYAxis,
                          table3d_dim_t axisSize,
                          table3d_axis_t y, table3d_axis_t x,
                          table3d_value_t value)
{
  // Find the 4 surrounding cells
  table3d_dim_t xBinMax = find_xbin(x, pXAxis, axisSize, 0);
  table3d_dim_t yBinMax = find_ybin(y, pYAxis, axisSize, 0);

  // Clamp
  if(xBinMax >= axisSize) xBinMax = axisSize - 1;
  if(yBinMax >= axisSize) yBinMax = axisSize - 1;

  table3d_dim_t rowMax = yBinMax * axisSize;
  table3d_dim_t rowMin = rowMax + axisSize;
  table3d_dim_t colMax = axisSize - xBinMax - 1U;
  table3d_dim_t colMin = colMax - 1U;

  // Handle edge cases - if at edge, fall back to direct set
  if(colMin >= axisSize || rowMin >= axisSize * axisSize) {
    return set3DTableValue(pValues, pXAxis, pYAxis, axisSize, y, x, value);
  }

  // Get current values at 4 corners
  table3d_value_t A = pValues[rowMax + colMin];
  table3d_value_t B = pValues[rowMax + colMax];
  table3d_value_t C = pValues[rowMin + colMin];
  table3d_value_t D = pValues[rowMin + colMax];

  // Compute interpolation weights
  const QU1X8_t p = compute_bin_position(x, xBinMax, pXAxis);
  const QU1X8_t q = compute_bin_position(y, yBinMax, pYAxis);

  const QU1X8_t m = mulQU1X8(QU1X8_ONE-p, q);
  const QU1X8_t n = mulQU1X8(p, q);
  const QU1X8_t o = mulQU1X8(QU1X8_ONE-p, QU1X8_ONE-q);
  const QU1X8_t r = mulQU1X8(p, QU1X8_ONE-q);

  // Inverse bilinear interpolation:
  // We want to find new values A',B',C',D' such that:
  // value = A'*m + B'*n + C'*o + D'*r
  // We distribute the difference proportionally
  
  table3d_value_t current = ( (A * m) + (B * n) + (C * o) + (D * r) ) >> QU1X8_INTEGER_SHIFT;
  int32_t diff = (int32_t)value - (int32_t)current;

  if(diff == 0) return true;

  // Distribute diff proportionally to weights
  // Weight sum = m + n + o + r = 1.0 (256)
  int32_t sumWeights = (int32_t)m + n + o + r; // Should be 256
  
  if(sumWeights > 0) {
    int32_t aDiff = (diff * m) / sumWeights;
    int32_t bDiff = (diff * n) / sumWeights;
    int32_t cDiff = (diff * o) / sumWeights;
    int32_t dDiff = diff - aDiff - bDiff - cDiff; // Remainder
    
    // Apply changes with saturation
    int32_t newA = (int32_t)A + aDiff;
    int32_t newB = (int32_t)B + bDiff;
    int32_t newC = (int32_t)C + cDiff;
    int32_t newD = (int32_t)D + dDiff;
    
    // Clamp to valid range (assuming table values are unsigned)
    if(newA < 0) newA = 0;
    if(newA > 65535) newA = 65535;
    if(newB < 0) newB = 0;
    if(newB > 65535) newB = 65535;
    if(newC < 0) newC = 0;
    if(newC > 65535) newC = 65535;
    if(newD < 0) newD = 0;
    if(newD > 65535) newD = 65535;
    
    pValues[rowMax + colMin] = (table3d_value_t)newA;
    pValues[rowMax + colMax] = (table3d_value_t)newB;
    pValues[rowMin + colMin] = (table3d_value_t)newC;
    pValues[rowMin + colMax] = (table3d_value_t)newD;
  }

  return true;
}

// ==================== Wrappers for table3d16RpmLoad (used by CAN tuning) ====================

extern struct table3d16RpmLoad fuelTable;
extern struct table3d16RpmLoad fuelTable2;
extern struct table3d16RpmLoad ignitionTable;
extern struct table3d16RpmLoad ignitionTable2;

/**
 * @brief Get interpolated value from table3d16RpmLoad
 */
table3d_value_t get3DTableValueInterp_16RpmLoad(const struct table3d16RpmLoad *pTable, table3d_axis_t y, table3d_axis_t x) {
  return get3DTableValueInterp(const_cast<struct table3DGetValueCache*>(&pTable->get_value_cache), 
                               table3d16RpmLoad::value_t::row_size,
                               pTable->values.values,
                               pTable->axisX.axis,
                               pTable->axisY.axis,
                               y, x);
}

/**
 * @brief Get exact value from table3d16RpmLoad
 */
table3d_value_t get3DTableValue_16RpmLoad(const struct table3d16RpmLoad *pTable, table3d_axis_t y, table3d_axis_t x) {
  return get3DTableValue(const_cast<struct table3DGetValueCache*>(&pTable->get_value_cache),
                         table3d16RpmLoad::value_t::row_size,
                         pTable->values.values,
                         pTable->axisX.axis,
                         pTable->axisY.axis,
                         y, x);
}

/**
 * @brief Set exact value in table3d16RpmLoad
 */
bool set3DTableValue_16RpmLoad(struct table3d16RpmLoad *pTable, table3d_axis_t y, table3d_axis_t x, table3d_value_t value) {
  return set3DTableValue(pTable->values.values,
                         pTable->axisX.axis,
                         pTable->axisY.axis,
                         table3d16RpmLoad::value_t::row_size,
                         y, x, value);
}

/**
 * @brief Set interpolated value in table3d16RpmLoad
 */
bool set3DTableValueInterp_16RpmLoad(struct table3d16RpmLoad *pTable, table3d_axis_t y, table3d_axis_t x, table3d_value_t value) {
  return set3DTableValueInterp(pTable->values.values,
                               pTable->axisX.axis,
                               pTable->axisY.axis,
                               table3d16RpmLoad::value_t::row_size,
                               y, x, value);
}
