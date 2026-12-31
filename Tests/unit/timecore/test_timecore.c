#include "timecore.h"
#include "timecore_hal_host.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static uint32_t fake_tick;

void TimeCore_HAL_Init(void) { fake_tick = 0U; }
void TimeCore_HAL_Deinit(void) { }
uint32_t TimeCore_HAL_GetTick(void) { return fake_tick; }

static void advance(uint32_t elapsed_ms)
{
    fake_tick += elapsed_ms;
    TimeCore_MainLoop();
}

int main(void)
{
    uint8_t timer_id;

    /* Main-loop stalls must not discard elapsed hardware ticks. */
    TimeCore_Init();
    timer_id = TimeCore_CreateTimer(100U);
    TimeCore_StartTimer(timer_id);
    advance(18U);
    assert(TimeCore_GetRemainingTime(timer_id) == 82U);

    /* Unsigned tick subtraction must work across UINT32_MAX rollover. */
    TimeCore_Init();
    fake_tick = UINT32_MAX - 5U;
    TimeCore_MainLoop();
    timer_id = TimeCore_CreateTimer(20U);
    TimeCore_StartTimer(timer_id);
    advance(10U);
    assert(TimeCore_GetRemainingTime(timer_id) == 10U);

    /* Updating a logically expired running timer must make it restartable. */
    TimeCore_Init();
    timer_id = TimeCore_CreateTimer(5U);
    TimeCore_StartTimer(timer_id);
    advance(5U);
    assert(TimeCore_IsExpired(timer_id) != 0U);
    TimeCore_SetDurationSecurely(timer_id, 7U);
    assert(TimeCore_IsExpired(timer_id) == 0U);
    assert(TimeCore_IsRunning(timer_id) == 0U);
    TimeCore_StartTimer(timer_id);
    advance(7U);
    assert(TimeCore_OneShotExpiredEvent(timer_id) != 0U);

    /* Delayed continuous-event polling must preserve the periodic phase. */
    TimeCore_Init();
    timer_id = TimeCore_CreateTimer(10U);
    TimeCore_StartTimer(timer_id);
    advance(35U);
    assert(TimeCore_ContinousExpiredEvent(timer_id) != 0U);
    assert(TimeCore_GetRemainingTime(timer_id) == 5U);
    advance(5U);
    assert(TimeCore_ContinousExpiredEvent(timer_id) != 0U);
    assert(TimeCore_GetRemainingTime(timer_id) == 10U);

    /* IsExpired is a query; OneShotExpiredEvent performs the state change. */
    TimeCore_Init();
    timer_id = TimeCore_CreateTimer(3U);
    TimeCore_StartTimer(timer_id);
    advance(3U);
    assert(TimeCore_IsExpired(timer_id) != 0U);
    assert(TimeCore_IsRunning(timer_id) != 0U);
    assert(TimeCore_OneShotExpiredEvent(timer_id) != 0U);
    assert(TimeCore_IsRunning(timer_id) == 0U);

    puts("TimeCore host tests: 5/5 passed");
    return 0;
}
