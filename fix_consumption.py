with open('D:\\speeduino\\speeduino\\speeduino.ino', 'r', encoding='utf-8') as f:
    content = f.read()

# Find and fix the isqrt_fixed function to add iteration limit
old_isqrt = """// Integer square root for fixed-point math (returns sqrt(x) * 256 for x in Q16.16 format)
// Used for fuel pressure correction: sqrt(actual_delta_P / rated_delta_P) * 256
static inline uint16_t isqrt_fixed(uint32_t x)
{
  uint32_t res = 0;
  uint32_t bit = 1UL << 30;  // Start at highest power of 4 <= 2^32
  
  // Find highest power of 4
  while(bit > x) bit >>= 2;
  
  while(bit != 0)
  {
    if(x >= res + bit)
    {
      x -= res + bit;
      res = (res >> 1) + bit;
    }
    else
    {
      res >>= 1;
    }
    bit >>= 2;
  }
  return (uint16_t)res;  // Result is sqrt(x) in Q8.8 (multiplied by 256)
}"""

new_isqrt = """// Integer square root for fixed-point math (returns sqrt(x) * 256 for x in Q16.16 format)
// Used for fuel pressure correction: sqrt(actual_delta_P / rated_delta_P) * 256
static inline uint16_t isqrt_fixed(uint32_t x)
{
  uint32_t res = 0;
  uint32_t bit = 1UL << 30;  // Start at highest power of 4 <= 2^32
  uint8_t iterations = 0;
  
  // Find highest power of 4
  while(bit > x) bit >>= 2;
  
  while(bit != 0 && iterations < 32)  // Safety limit: max 32 iterations
  {
    if(x >= res + bit)
    {
      x -= res + bit;
      res = (res >> 1) + bit;
    }
    else
    {
      res >>= 1;
    }
    bit >>= 2;
    iterations++;
  }
  return (uint16_t)res;  // Result is sqrt(x) in Q8.8 (multiplied by 256)
}"""

if old_isqrt in content:
    content = content.replace(old_isqrt, new_isqrt)
    print("Fixed isqrt_fixed with iteration limit")
else:
    print("isqrt_fixed not found")

# Add early exit for consumption calculation if disabled via config
# Find the consumption calculation block
old_consumption_start = """      // Calculate fuel consumption from injector open time (1Hz update)
      // Enabled by default when injectorFlowRate is configured; can be disabled via configPage13.fuelConsumptionDebug bit 0
      if(configPage2.injectorFlowRate > 0U && (configPage13.fuelConsumptionDebug & 0x01))
      {"""

new_consumption_start = """      // Calculate fuel consumption from injector open time (1Hz update)
      // Enabled by default when injectorFlowRate is configured; can be disabled via configPage13.fuelConsumptionDebug bit 0
      // Also respect configPage13.fuelConsumptionDebug bit 2 (0x04) to completely disable
      if(configPage2.injectorFlowRate > 0U && (configPage13.fuelConsumptionDebug & 0x01) && !(configPage13.fuelConsumptionDebug & 0x04))
      {"""

if old_consumption_start in content:
    content = content.replace(old_consumption_start, new_consumption_start)
    print("Added config disable bit for consumption")
else:
    print("Consumption start block not found")

# Add safety clamps and early exits in the calculation
old_pressure_ratio = """        // Flow correction factor = sqrt(actual_delta_P / rated_delta_P)
        // Simplified: use integer approximation to avoid sqrt overhead
        // correction ≈ 256 * sqrt(actual/rated) 
        uint32_t pressureRatio = ((uint32_t)actualDeltaP_psi * 65536UL) / ratedDeltaP_psi;
        uint16_t flowCorrectionFactor = isqrt_fixed(pressureRatio);  // sqrt * 256"""

new_pressure_ratio = """        // Flow correction factor = sqrt(actual_delta_P / rated_delta_P)
        // Simplified: use integer approximation to avoid sqrt overhead
        // correction ≈ 256 * sqrt(actual/rated) 
        // Safety: limit pressureRatio to prevent excessive iterations
        uint32_t pressureRatio = ((uint32_t)actualDeltaP_psi * 65536UL) / ratedDeltaP_psi;
        if (pressureRatio > 0x1000000UL) pressureRatio = 0x1000000UL;  // Limit to ~16M (sqrt=4096*256)
        uint16_t flowCorrectionFactor = isqrt_fixed(pressureRatio);  // sqrt * 256"""

if old_pressure_ratio in content:
    content = content.replace(old_pressure_ratio, new_pressure_ratio)
    print("Added pressureRatio limit")
else:
    print("pressureRatio block not found")

with open('D:\\speeduino\\speeduino\\speeduino.ino', 'w', encoding='utf-8') as f:
    f.write(content)

print("Done!")