#ifndef DOOR_PARAMETERS_H
#define DOOR_PARAMETERS_H

/* ============================================================
 * Door-Switch Parameters (PL3-P1.2 manual)
 * ============================================================ */

/* dS1: value of ProtocolStatus_IsDoSx() that means "door open" */
#define DOOR_SWITCH_OPEN_LEVEL        1U

/* dS2: delay before the Door-Open alarm starts (s) */
#define DOOR_ALARM_START_DELAY_S      90U

/* dS3: Cycle-ON duration of the alarm (s) */
#define DOOR_ALARM_ON_S               3U

/* dS4: Cycle-OFF duration of the alarm (s) */
#define DOOR_ALARM_OFF_S              57U

/* Buzzer pattern played once per alarm cycle */
#define DOOR_ALARM_BUZZER_ID          PROTOCOL_BUZZER_ID_THRICE

#endif /* DOOR_PARAMETERS_H */
