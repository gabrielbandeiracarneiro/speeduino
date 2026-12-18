#ifndef SAFE_TIME_H
#define SAFE_TIME_H

#include <Arduino.h>

/**
 * @brief Safe time difference calculation that handles micros() rollover
 * 
 * micros() rolls over every ~71 minutes (2^32 us). This function correctly
 * calculates the elapsed time between two timestamps even across rollover.
 * 
 * @param current Current timestamp (micros())
 * @param previous Previous timestamp (micros())
 * @return Elapsed time in microseconds (handles rollover correctly)
 */
static inline uint32_t microsDiff(uint32_t current, uint32_t previous)
{
    return current - previous; // Unsigned subtraction handles rollover automatically
}

/**
 * @brief Safe time difference calculation for millis()
 * 
 * millis() rolls over every ~49 days. This function correctly
 * calculates the elapsed time between two timestamps even across rollover.
 * 
 * @param current Current timestamp (millis())
 * @param previous Previous timestamp (millis())
 * @return Elapsed time in milliseconds (handles rollover correctly)
 */
static inline uint32_t millisDiff(uint32_t current, uint32_t previous)
{
    return current - previous; // Unsigned subtraction handles rollover automatically
}

/**
 * @brief Check if a timeout has elapsed (handles rollover)
 * 
 * @param startTime Start timestamp
 * @param timeoutMs Timeout in milliseconds
 * @return true if timeout has elapsed
 */
static inline bool hasIntervalElapsed(uint32_t startTime, uint32_t timeoutMs)
{
    return millisDiff(millis(), startTime) >= timeoutMs;
}

/**
 * @brief Check if a micros timeout has elapsed (handles rollover)
 * 
 * @param startTime Start timestamp (micros)
 * @param timeoutUs Timeout in microseconds
 * @return true if timeout has elapsed
 */
static inline bool hasIntervalElapsedMicros(uint32_t startTime, uint32_t timeoutUs)
{
    return microsDiff(micros(), startTime) >= timeoutUs;
}

/**
 * @brief Safe time addition (handles rollover)
 * 
 * @param base Base timestamp
 * @param offset Offset to add
 * @return base + offset (handles rollover)
 */
static inline uint32_t timeAdd(uint32_t base, uint32_t offset)
{
    return base + offset;
}

/**
 * @brief Check if time A is after time B (handles rollover)
 * 
 * @param a Time A
 * @param b Time B
 * @return true if A is after B (within 2^31 range)
 */
static inline bool isTimeAfter(uint32_t a, uint32_t b)
{
    // For unsigned, a > b works correctly if difference < 2^31
    // For typical intervals (< 24 days for millis, < 35 min for micros)
    return (a - b) < (1UL << 31);
}

/**
 * @brief Get minimum of two time differences (handles rollover)
 * 
 * @param diff1 First time difference
 * @param diff2 Second time difference
 * @return Minimum difference
 */
static inline uint32_t minTimeDiff(uint32_t diff1, uint32_t diff2)
{
    return (diff1 < diff2) ? diff1 : diff2;
}

/**
 * @brief Check if interval has elapsed since last event (handles rollover)
 * 
 * @param lastEventTime Time of last event
 * @param intervalMs Required interval in milliseconds
 * @return true if interval has elapsed
 */
static inline bool isIntervalElapsed(uint32_t lastEventTime, uint32_t intervalMs)
{
    return millisDiff(millis(), lastEventTime) >= intervalMs;
}

#endif // SAFE_TIME_H