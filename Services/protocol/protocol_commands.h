#ifndef PROTOCOL_COMMANDS_H
#define PROTOCOL_COMMANDS_H

/*
 * L3-P1.2 (563L) Display Board <-> Control Board protocol constants.
 * Source: "563L Communication Protocol" workbook. This board is the Master
 * (header 0xA5); the Control Board is the Slave (header 0x5A) and only
 * replies after the Master sent a packet.
 */

/* Packet types (Table 1.1) */
#define PROTOCOL_PKT_SYNC       0x00U
#define PROTOCOL_PKT_QUERY      0x01U
#define PROTOCOL_PKT_COMMAND    0x02U

#endif /* PROTOCOL_COMMANDS_H */
