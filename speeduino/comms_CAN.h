#ifndef COMMS_CAN_H
#define COMMS_CAN_H

//For BMW e46/e39/e38, rover and mini other CAN instrument clusters
#define CAN_BMW_ASC1 0x153 //Rx message from ACS unit that includes speed
#define CAN_BMW_DME1 0x316 //Tx message that includes RPM
#define CAN_BMW_DME2 0x329 //Tx message that includes CLT and TPS
#define CAN_BMW_DME4 0x545 //Tx message that includes CLT and TPS
#define CAN_BMW_ICL2 0x613
#define CAN_BMW_ICL3 0x615

//For VAG CAN instrument clusters
#define CAN_VAG_RPM 0x280
#define CAN_VAG_VSS 0x5A0

//For Haltech IC-7 and IC-10 digital dashes
#define CAN_HALTECH_DATA1       0x360 //RPM, MAP, TPS, Coolant Pressure. 50Hz
#define CAN_HALTECH_DATA2       0x361 //Fuel Pressure, Oil Pressure, Load, Wastegate Pressure. 50Hz
#define CAN_HALTECH_DATA3       0x362 //Advance, INJ Stage 1/2 duty cycles. 50Hz
#define CAN_HALTECH_PW          0x364 //Pulsewidth 1-4. 50Hz
#define CAN_HALTECH_LAMBDA      0x368 //Lambda 1-4. 20Hz
#define CAN_HALTECH_TRIGGER     0x369 //Trigger Counter, sync level, sync error count. 20Hz
#define CAN_HALTECH_VSS         0x370 //VSS, current gear and inlet cam angles. 20Hz
#define CAN_HALTECH_DATA4       0x372 //Baro, BatteryV, Target boost. 10Hz
#define CAN_HALTECH_DATA5       0x3E0 //IAT, CLT, Fuel Temp, Oil Temp. 10Hz
#define CAN_HALTECH_TRIP        0x3E8 //Trip odometer, fuel consumption, instant/avg consumption. 1Hz

// Haltech Tuning Commands (RX - from ESP32/Tool to Speeduino)
#define CAN_HALTECH_CMD_BASE    0x400 //Base for tuning commands
#define CAN_HALTECH_CMD_VE      0x401 //VE Table: interpolate & set value at RPM/Load
#define CAN_HALTECH_CMD_IGN     0x402 //Ignition Table: interpolate & set value at RPM/Load
#define CAN_HALTECH_CMD_INC     0x403 //Increment/Decrement: table, cell, amount (-10,-5,-2,-1,1,2,5,10)
#define CAN_HALTECH_CMD_FLEX    0x404 //Flex Fuel Manual: set ethanol % (0-100)
#define CAN_HALTECH_CMD_IAC     0x405 //IAC Stepper: set position for current CLT (RAM only)
#define CAN_HALTECH_CMD_IAC_SAVE 0x406 //IAC Stepper: save current RAM positions to EEPROM
#define CAN_HALTECH_CMD_TABLE_READ 0x407 //Read table value at RPM/Load (returns interpolated)
#define CAN_HALTECH_CMD_VE_SAVE   0x408 //VE Tables: save fuelTable/fuelTable2 to EEPROM
#define CAN_HALTECH_CMD_IGN_SAVE  0x409 //Ign Tables: save ignitionTable/ignitionTable2 to EEPROM
#define CAN_HALTECH_CMD_VE_DISCARD 0x40A //VE Tables: discard changes, reload from EEPROM
#define CAN_HALTECH_CMD_IGN_DISCARD 0x40B //Ign Tables: discard changes, reload from EEPROM

// Haltech Tuning Responses (TX - from Speeduino to ESP32/Tool)
#define CAN_HALTECH_RSP_BASE    0x480
#define CAN_HALTECH_RSP_VE      0x481 //VE Table response
#define CAN_HALTECH_RSP_IGN     0x482 //Ignition Table response
#define CAN_HALTECH_RSP_INC     0x483 //Increment response
#define CAN_HALTECH_RSP_FLEX    0x484 //Flex Fuel response
#define CAN_HALTECH_RSP_IAC     0x485 //IAC Stepper response
#define CAN_HALTECH_RSP_TABLE   0x487 //Table read response
#define CAN_HALTECH_RSP_VE_SAVE   0x488 //VE Save response
#define CAN_HALTECH_RSP_IGN_SAVE  0x489 //Ign Save response
#define CAN_HALTECH_RSP_VE_DISCARD 0x48A //VE Discard response
#define CAN_HALTECH_RSP_IGN_DISCARD 0x48B //Ign Discard response

#define CAN_BROADCAST_PROTOCOL_OFF      0
#define CAN_BROADCAST_PROTOCOL_BMW      1
#define CAN_BROADCAST_PROTOCOL_VAG      2
#define CAN_BROADCAST_PROTOCOL_HALTECH  3


#define CAN_WBO_RUSEFI 1
#define CAN_WBO_AEM 2

#define TS_CAN_OFFSET 0x100

#if defined(NATIVE_CAN_AVAILABLE)

void initCAN();
int CAN_read();
void CAN_write();
void sendCANBroadcast(uint8_t);
void receiveCANwbo();
void DashMessages(uint16_t DashMessageID);
void can_Command(void);
void obd_response(uint8_t therequestedPID , uint8_t therequestedPIDlow, uint8_t therequestedPIDhigh);
void readAuxCanBus();

extern CAN_message_t outMsg;
extern CAN_message_t inMsg;

// Haltech Tuning Command Handlers
void handleHaltechCmdVE(void);
void handleHaltechCmdIgn(void);
void handleHaltechCmdInc(void);
void handleHaltechCmdFlex(void);
void handleHaltechCmdIAC(void);
void handleHaltechCmdIACSave(void);
void handleHaltechCmdTableRead(void);
void handleHaltechCmdVESave(void);
void handleHaltechCmdIgnSave(void);
void handleHaltechCmdVEDiscard(void);
void handleHaltechCmdIgnDiscard(void);

// Helper functions for IAC
uint8_t getCurrentCLTBin(void);
void setIACStepperPosition(int16_t position);

#endif
#endif // COMMS_CAN_H
