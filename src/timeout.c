/**
 * @file timeout.c
 * @brief Monotonic time acquisition and deadline expiration checks.
 *
 * Relies on monotonic clocks rather than wall-clock time so that NTP jumps,
 * daylight-saving changes, or operator clock edits cannot break deadline math.
 */

#include "timeout.h"
#include <time.h>

#if defined(_WIN32) && !defined(__MINGW32__)
#include <windows.h>
/* Native Win32 monotonic millisecond counter since system boot. */
uint64_t timeout_get_current_ms(void)
{
    return (uint64_t)GetTickCount64();
}
#else
/* POSIX / MinGW monotonic clock guaranteed never to step backward. */
uint64_t timeout_get_current_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + (uint64_t)ts.tv_nsec / 1000000;
}
#endif

/* Evaluates whether elapsed time exceeds timeout_ms with underflow protection. */
bool timeout_is_expired(uint64_t start_time, uint32_t timeout_ms)
{
    uint64_t current_time = timeout_get_current_ms();

    /* Guard against unsigned integer underflow if a future timestamp is supplied
     * (e.g., clock skew in external replay logs). */
    if (current_time < start_time)
    {
        return false;
    }

    return (current_time - start_time) > timeout_ms;
}
