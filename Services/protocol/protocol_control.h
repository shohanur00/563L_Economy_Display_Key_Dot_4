#ifndef PROTOCOL_CONTROL_H
#define PROTOCOL_CONTROL_H

#include <stdbool.h>
#include <stdint.h>

#include "protocol_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Initialize the cached SetIO state.
 * The supplied state should represent the outputs/configuration that must
 * remain unchanged when an individual control function sends a new packet.
 * This function does not transmit a packet.
 */
bool ProtocolControl_Init(const Protocol_SetIO_t *initial_state);

bool ProtocolControl_GetState(Protocol_SetIO_t *state);

bool ProtocolControl_SetInverterPwmRps(uint8_t rps);
bool ProtocolControl_SetEvf2Duty(uint8_t duty);
bool ProtocolControl_SetEvf1Duty(uint8_t duty);
bool ProtocolControl_SetCofDuty(uint8_t duty);

bool ProtocolControl_SetValve(Protocol_ValveMode_t mode);
bool ProtocolControl_SetDamper(Protocol_DamperMode_t mode);
bool ProtocolControl_SetBuzzer(Protocol_BuzzerID_t id);
bool ProtocolControl_SetStatusFlags(uint8_t flags);

/* Raw Load byte access. Load2 is currently reserved in the supplied table. */
bool ProtocolControl_SetLoad1(uint8_t value);
bool ProtocolControl_SetLoad2(uint8_t value);
bool ProtocolControl_SetLoad3(uint8_t value);

/* Load1 named outputs. */
bool ProtocolControl_SetLoad1LedCal2(bool enabled);
bool ProtocolControl_SetLoad1LedCal1(bool enabled);

/* Load2 currently has no named outputs in the supplied protocol table. */

/* Load3 named outputs. */
bool ProtocolControl_SetLoad3DoorH(bool enabled);
bool ProtocolControl_SetLoad3DaH(bool enabled);
bool ProtocolControl_SetLoad3EvH1(bool enabled);
bool ProtocolControl_SetLoad3ValveHeater(bool enabled);
bool ProtocolControl_SetLoad3UvL(bool enabled);

#ifdef __cplusplus
}
#endif

#endif /* PROTOCOL_CONTROL_H */
