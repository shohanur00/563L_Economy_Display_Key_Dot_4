#include "timecore.h"

#ifdef TIMECORE_HOST_TEST
#include "timecore_hal_host.h"
#else
#include "timecore_hal.h"
#endif

#include <stdint.h>

#define TIMECORE_MAX_TIMERS    25U

typedef enum
{
    TIMECORE_TIMER_INVALID = 0U,
    TIMECORE_TIMER_CREATED,
    TIMECORE_TIMER_RUNNING,
    TIMECORE_TIMER_PAUSED,
    TIMECORE_TIMER_EXPIRED,
    TIMECORE_TIMER_STOPPED
} TimeCore_TimerState_t;

typedef struct
{
    uint8_t               id;
    uint32_t              period_ms;
    volatile uint32_t     remaining_ms;
    uint32_t              overrun_ms;
    TimeCore_TimerState_t state;
} TimeCore_Timer_t;

static TimeCore_Timer_t timers[TIMECORE_MAX_TIMERS];
static uint32_t last_processed_tick;
static uint8_t tick_baseline_valid;

static uint8_t TimeCore_IsValidTimer(uint8_t timer_id)
{
    return (uint8_t)(
        (timer_id > 0U) &&
        (timer_id <= TIMECORE_MAX_TIMERS) &&
        (timers[timer_id - 1U].state != TIMECORE_TIMER_INVALID));
}

void TimeCore_Struct_Init(void)
{
    for (uint8_t i = 0U; i < TIMECORE_MAX_TIMERS; i++)
    {
        timers[i].id = (uint8_t)(i + 1U);
        timers[i].period_ms = 0U;
        timers[i].remaining_ms = 0U;
        timers[i].overrun_ms = 0U;
        timers[i].state = TIMECORE_TIMER_INVALID;
    }
}

void TimeCore_Init(void)
{
    TimeCore_Struct_Init();
    TimeCore_HAL_Init();
    last_processed_tick = TimeCore_HAL_GetTick();
    tick_baseline_valid = 1U;
}

void TimeCore_Deinit(void)
{
    TimeCore_Struct_Init();
    tick_baseline_valid = 0U;
    TimeCore_HAL_Deinit();
}

uint32_t TimeCore_GetTick(void)
{
    return TimeCore_HAL_GetTick();
}

uint8_t TimeCore_CreateTimer(uint32_t duration_ms)
{
    for (uint8_t i = 0U; i < TIMECORE_MAX_TIMERS; i++)
    {
        if (timers[i].state == TIMECORE_TIMER_INVALID)
        {
            timers[i].period_ms = duration_ms;
            timers[i].remaining_ms = duration_ms;
            timers[i].overrun_ms = 0U;
            timers[i].state = TIMECORE_TIMER_CREATED;
            return (uint8_t)(i + 1U);
        }
    }

    return 0U;
}

void TimeCore_ResetTimer(uint8_t timer_id)
{
    if (TimeCore_IsValidTimer(timer_id) != 0U)
    {
        TimeCore_Timer_t *timer = &timers[timer_id - 1U];
        timer->state = TIMECORE_TIMER_CREATED;
        timer->remaining_ms = timer->period_ms;
        timer->overrun_ms = 0U;
    }
}

void TimeCore_PauseTimer(uint8_t timer_id)
{
    if (TimeCore_IsValidTimer(timer_id) != 0U &&
        timers[timer_id - 1U].state == TIMECORE_TIMER_RUNNING)
    {
        timers[timer_id - 1U].state = TIMECORE_TIMER_PAUSED;
    }
}

void TimeCore_ResumeTimer(uint8_t timer_id)
{
    if (TimeCore_IsValidTimer(timer_id) != 0U &&
        timers[timer_id - 1U].state == TIMECORE_TIMER_PAUSED)
    {
        timers[timer_id - 1U].state = TIMECORE_TIMER_RUNNING;
    }
}

void TimeCore_StartTimer(uint8_t timer_id)
{
    if (TimeCore_IsValidTimer(timer_id) != 0U)
    {
        TimeCore_Timer_t *timer = &timers[timer_id - 1U];
        if (timer->state == TIMECORE_TIMER_CREATED)
        {
            timer->overrun_ms = 0U;
            timer->state = TIMECORE_TIMER_RUNNING;
        }
    }
}

void TimeCore_StopTimer(uint8_t timer_id)
{
    if (TimeCore_IsValidTimer(timer_id) != 0U)
    {
        timers[timer_id - 1U].state = TIMECORE_TIMER_STOPPED;
    }
}

void TimeCore_ResetAllTimers(void)
{
    for (uint8_t i = 0U; i < TIMECORE_MAX_TIMERS; i++)
    {
        if (timers[i].state != TIMECORE_TIMER_INVALID)
        {
            timers[i].state = TIMECORE_TIMER_CREATED;
            timers[i].remaining_ms = timers[i].period_ms;
            timers[i].overrun_ms = 0U;
        }
    }
}

uint8_t TimeCore_IsExpired(uint8_t timer_id)
{
    if (TimeCore_IsValidTimer(timer_id) == 0U)
    {
        return 0U;
    }

    return (uint8_t)(
        timers[timer_id - 1U].state == TIMECORE_TIMER_EXPIRED ||
        timers[timer_id - 1U].remaining_ms == 0U);
}

uint8_t TimeCore_ContinousExpiredEvent(uint8_t timer_id)
{
    if (TimeCore_IsValidTimer(timer_id) == 0U)
    {
        return 0U;
    }

    TimeCore_Timer_t *timer = &timers[timer_id - 1U];

    if (timer->state == TIMECORE_TIMER_CREATED)
    {
        timer->overrun_ms = 0U;
        timer->state = TIMECORE_TIMER_RUNNING;
    }

    if (timer->state != TIMECORE_TIMER_RUNNING ||
        timer->remaining_ms != 0U ||
        timer->period_ms == 0U)
    {
        return 0U;
    }

    /* Keep the next event aligned to the original period, not poll time. */
    uint32_t phase_ms = timer->overrun_ms % timer->period_ms;
    timer->remaining_ms = (phase_ms == 0U) ?
                          timer->period_ms :
                          timer->period_ms - phase_ms;
    timer->overrun_ms = 0U;

    return 1U;
}

uint8_t TimeCore_OneShotExpiredEvent(uint8_t timer_id)
{
    if (TimeCore_IsValidTimer(timer_id) == 0U)
    {
        return 0U;
    }

    TimeCore_Timer_t *timer = &timers[timer_id - 1U];

    if (timer->state == TIMECORE_TIMER_CREATED)
    {
        timer->state = TIMECORE_TIMER_RUNNING;
    }

    if (timer->state == TIMECORE_TIMER_RUNNING &&
        timer->remaining_ms == 0U)
    {
        timer->state = TIMECORE_TIMER_EXPIRED;
        return 1U;
    }

    return 0U;
}

uint32_t TimeCore_GetRemainingTime(uint8_t timer_id)
{
    return TimeCore_IsValidTimer(timer_id) != 0U ?
           timers[timer_id - 1U].remaining_ms : 0U;
}

uint32_t TimeCore_GetElapsedTime(uint8_t timer_id)
{
    if (TimeCore_IsValidTimer(timer_id) == 0U)
    {
        return 0U;
    }

    const TimeCore_Timer_t *timer = &timers[timer_id - 1U];
    return timer->remaining_ms == 0U ?
           timer->period_ms :
           timer->period_ms - timer->remaining_ms;
}

uint8_t TimeCore_IsRunning(uint8_t timer_id)
{
    return (uint8_t)(TimeCore_IsValidTimer(timer_id) != 0U &&
                     timers[timer_id - 1U].state == TIMECORE_TIMER_RUNNING);
}

uint8_t TimeCore_IsPaused(uint8_t timer_id)
{
    return (uint8_t)(TimeCore_IsValidTimer(timer_id) != 0U &&
                     timers[timer_id - 1U].state == TIMECORE_TIMER_PAUSED);
}

uint8_t TimeCore_IsAllocated(uint8_t timer_id)
{
    return TimeCore_IsValidTimer(timer_id);
}

void TimeCore_SafeDeleteTimer(uint8_t timer_id)
{
    if (TimeCore_IsValidTimer(timer_id) != 0U &&
        TimeCore_IsExpired(timer_id) != 0U)
    {
        TimeCore_Timer_t *timer = &timers[timer_id - 1U];
        timer->state = TIMECORE_TIMER_INVALID;
        timer->remaining_ms = 0U;
        timer->period_ms = 0U;
        timer->overrun_ms = 0U;
    }
}

void TimeCore_ForceDeleteTimer(uint8_t timer_id)
{
    if (TimeCore_IsValidTimer(timer_id) != 0U)
    {
        TimeCore_Timer_t *timer = &timers[timer_id - 1U];
        timer->state = TIMECORE_TIMER_INVALID;
        timer->remaining_ms = 0U;
        timer->period_ms = 0U;
        timer->overrun_ms = 0U;
    }
}

void TimeCore_DeleteAllTimers(void)
{
    for (uint8_t i = 0U; i < TIMECORE_MAX_TIMERS; i++)
    {
        timers[i].state = TIMECORE_TIMER_INVALID;
        timers[i].remaining_ms = 0U;
        timers[i].period_ms = 0U;
        timers[i].overrun_ms = 0U;
    }
}

void TimeCore_SetDurationSecurely(uint8_t timer_id, uint32_t duration_ms)
{
    if (TimeCore_IsValidTimer(timer_id) == 0U)
    {
        return;
    }

    TimeCore_Timer_t *timer = &timers[timer_id - 1U];
    uint8_t can_update = (uint8_t)(
        timer->state == TIMECORE_TIMER_CREATED ||
        timer->state == TIMECORE_TIMER_EXPIRED ||
        (timer->state == TIMECORE_TIMER_RUNNING &&
         timer->remaining_ms == 0U));

    if (can_update != 0U)
    {
        timer->period_ms = duration_ms;
        timer->remaining_ms = duration_ms;
        timer->overrun_ms = 0U;
        timer->state = TIMECORE_TIMER_CREATED;
    }
}

void TimeCore_SetDurationForcefully(uint8_t timer_id, uint32_t duration_ms)
{
    if (TimeCore_IsValidTimer(timer_id) != 0U)
    {
        TimeCore_Timer_t *timer = &timers[timer_id - 1U];
        timer->period_ms = duration_ms;
        timer->remaining_ms = duration_ms;
        timer->overrun_ms = 0U;
    }
}

void TimeCore_MainLoop(void)
{
    uint32_t now = TimeCore_HAL_GetTick();

    if (tick_baseline_valid == 0U)
    {
        last_processed_tick = now;
        tick_baseline_valid = 1U;
        return;
    }

    /* Unsigned subtraction handles the 32-bit system tick rollover. */
    uint32_t delta_ms = now - last_processed_tick;
    last_processed_tick = now;

    if (delta_ms == 0U)
    {
        return;
    }

    for (uint8_t i = 0U; i < TIMECORE_MAX_TIMERS; i++)
    {
        TimeCore_Timer_t *timer = &timers[i];

        if (timer->state == TIMECORE_TIMER_RUNNING)
        {
            if (timer->remaining_ms > delta_ms)
            {
                timer->remaining_ms -= delta_ms;
            }
            else
            {
                uint32_t late_ms = delta_ms - timer->remaining_ms;
                timer->remaining_ms = 0U;

                if (UINT32_MAX - timer->overrun_ms < late_ms)
                {
                    timer->overrun_ms = UINT32_MAX;
                }
                else
                {
                    timer->overrun_ms += late_ms;
                }
            }
        }
    }
}

void TimeCore_Test(void)
{
    /* Reserved for application-specific diagnostics. */
}
