/**
 * @file timeout.c
 * @brief Monotonic clock and timeout management.
 */

#include "timeout.h"
#include <time.h>

#if defined(_WIN32) && !defined(__MINGW32__)

// Gets monotonic time in milliseconds (Windows).
uint64_t timeout_get_current_ms(void)
{
    return (uint64_t)GetTickCount64();
}

#else

// Gets monotonic time in milliseconds (POSIX).
uint64_t timeout_get_current_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (uint64_t)ts.tv_sec * 1000 +
           (uint64_t)ts.tv_nsec / 1000000;
}

#endif

// Checks whether the timeout has expired.
bool timeout_is_expired(uint64_t start_time, uint32_t timeout_ms)
{
    uint64_t current_time = timeout_get_current_ms();

    // Prevents unsigned underflow.
    if (current_time < start_time)
    {
        return false;
    }

    // Compares elapsed time with the timeout limit.
    return (current_time - start_time) > timeout_ms;
}