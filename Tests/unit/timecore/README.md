# TimeCore Host Tests

These tests compile the production `Drivers/timecore/timecore.c` with a small
host-only HAL stub. No STM32 CMSIS headers or target hardware are required.

## Run

From the repository root:

```sh
cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined \
   -DTIMECORE_HOST_TEST \
   -IDrivers/timecore -ITests/unit/timecore \
   Drivers/timecore/timecore.c \
   Tests/unit/timecore/test_timecore.c \
   -o /tmp/test_timecore

/tmp/test_timecore
```

Expected output:

```
TimeCore host tests: 5/5 passed
```

## Coverage

1. Elapsed tick accounting after a delayed main-loop call.
2. Unsigned tick-delta handling across 32-bit rollover.
3. Secure duration update and restart after logical expiration.
4. Continuous timer phase preservation when event polling is delayed.
5. Side-effect-free `TimeCore_IsExpired()`.

The host build uses the production timer manager source. Only the hardware
abstraction is replaced by the deterministic fake tick provider.
