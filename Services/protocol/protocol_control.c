#include "protocol_control.h"

#include "protocol.h"

static Protocol_SetIO_t protocol_control_state;
static bool protocol_control_initialized;

static bool ProtocolControl_Apply(const Protocol_SetIO_t *next_state)
{
    if ((next_state == 0) || !protocol_control_initialized)
    {
        return false;
    }

    if (!Protocol_SendSetIO(next_state))
    {
        return false;
    }

    protocol_control_state = *next_state;

    /* The buzzer command is one-shot: later frames must not repeat it */
    protocol_control_state.beep_id = PROTOCOL_BUZZER_ID_NONE;
    return true;
}

static bool ProtocolControl_SetLoadBit(
    uint8_t load_number,
    uint8_t mask,
    bool enabled
)
{
    Protocol_SetIO_t next_state;

    if (!protocol_control_initialized)
    {
        return false;
    }

    next_state = protocol_control_state;

    uint8_t *load = 0U;

    switch (load_number)
    {
        case 1U:
            load = &next_state.load1;
            break;

        case 2U:
            load = &next_state.load2;
            break;

        case 3U:
            load = &next_state.load3;
            break;

        default:
            return false;
    }

    if (enabled)
    {
        *load |= mask;
    }
    else
    {
        *load &= (uint8_t)~mask;
    }

    return ProtocolControl_Apply(&next_state);
}

bool ProtocolControl_Init(const Protocol_SetIO_t *initial_state)
{
    if (initial_state == 0)
    {
        protocol_control_initialized = false;
        return false;
    }

    protocol_control_state = *initial_state;
    protocol_control_state.beep_id = PROTOCOL_BUZZER_ID_NONE;
    protocol_control_initialized = true;
    return true;
}

bool ProtocolControl_GetState(Protocol_SetIO_t *state)
{
    if ((state == 0) || !protocol_control_initialized)
    {
        return false;
    }

    *state = protocol_control_state;
    return true;
}

bool ProtocolControl_SetInverterPwmRps(uint8_t rps)
{
    Protocol_SetIO_t next_state = protocol_control_state;

    if (!protocol_control_initialized)
    {
        return false;
    }

    next_state.inverter_pwm_rps = rps;
    return ProtocolControl_Apply(&next_state);
}

bool ProtocolControl_SetEvf2Duty(uint8_t duty)
{
    Protocol_SetIO_t next_state = protocol_control_state;

    if (!protocol_control_initialized)
    {
        return false;
    }

    next_state.evf2_duty = duty;
    return ProtocolControl_Apply(&next_state);
}

bool ProtocolControl_SetEvf1Duty(uint8_t duty)
{
    Protocol_SetIO_t next_state = protocol_control_state;

    if (!protocol_control_initialized)
    {
        return false;
    }

    next_state.evf1_duty = duty;
    return ProtocolControl_Apply(&next_state);
}

bool ProtocolControl_SetCofDuty(uint8_t duty)
{
    Protocol_SetIO_t next_state = protocol_control_state;

    if (!protocol_control_initialized)
    {
        return false;
    }

    next_state.cof_duty = duty;
    return ProtocolControl_Apply(&next_state);
}

bool ProtocolControl_SetValve(Protocol_ValveMode_t mode)
{
    Protocol_SetIO_t next_state = protocol_control_state;

    if (!protocol_control_initialized)
    {
        return false;
    }

    next_state.valve = mode;
    return ProtocolControl_Apply(&next_state);
}

bool ProtocolControl_SetDamper(Protocol_DamperMode_t mode)
{
    Protocol_SetIO_t next_state = protocol_control_state;

    if (!protocol_control_initialized)
    {
        return false;
    }

    next_state.damper = mode;
    return ProtocolControl_Apply(&next_state);
}

bool ProtocolControl_SetBuzzer(Protocol_BuzzerID_t id)
{
    Protocol_SetIO_t next_state = protocol_control_state;

    if (!protocol_control_initialized)
    {
        return false;
    }

    next_state.beep_id = id;
    return ProtocolControl_Apply(&next_state);
}

bool ProtocolControl_SetStatusFlags(uint8_t flags)
{
    Protocol_SetIO_t next_state = protocol_control_state;

    if (!protocol_control_initialized)
    {
        return false;
    }

    next_state.status_flags = flags;
    return ProtocolControl_Apply(&next_state);
}

bool ProtocolControl_SetLoad1(uint8_t value)
{
    Protocol_SetIO_t next_state = protocol_control_state;

    if (!protocol_control_initialized)
    {
        return false;
    }

    next_state.load1 = value;
    return ProtocolControl_Apply(&next_state);
}

bool ProtocolControl_SetLoad2(uint8_t value)
{
    Protocol_SetIO_t next_state = protocol_control_state;

    if (!protocol_control_initialized)
    {
        return false;
    }

    next_state.load2 = value;
    return ProtocolControl_Apply(&next_state);
}

bool ProtocolControl_SetLoad3(uint8_t value)
{
    Protocol_SetIO_t next_state = protocol_control_state;

    if (!protocol_control_initialized)
    {
        return false;
    }

    next_state.load3 = value;
    return ProtocolControl_Apply(&next_state);
}

bool ProtocolControl_SetLoad1LedCal2(bool enabled)
{
    return ProtocolControl_SetLoadBit(1U, PROTOCOL_LOAD1_LED_CAL2, enabled);
}

bool ProtocolControl_SetLoad1LedCal1(bool enabled)
{
    return ProtocolControl_SetLoadBit(1U, PROTOCOL_LOAD1_LED_CAL1, enabled);
}

bool ProtocolControl_SetLoad3DoorH(bool enabled)
{
    return ProtocolControl_SetLoadBit(3U, PROTOCOL_LOAD3_DOORH, enabled);
}

bool ProtocolControl_SetLoad3DaH(bool enabled)
{
    return ProtocolControl_SetLoadBit(3U, PROTOCOL_LOAD3_DAH, enabled);
}

bool ProtocolControl_SetLoad3EvH1(bool enabled)
{
    return ProtocolControl_SetLoadBit(3U, PROTOCOL_LOAD3_EVH1, enabled);
}

bool ProtocolControl_SetLoad3ValveHeater(bool enabled)
{
    return ProtocolControl_SetLoadBit(3U, PROTOCOL_LOAD3_VALVE_HEATER, enabled);
}

bool ProtocolControl_SetLoad3UvL(bool enabled)
{
    return ProtocolControl_SetLoadBit(3U, PROTOCOL_LOAD3_UVL, enabled);
}
