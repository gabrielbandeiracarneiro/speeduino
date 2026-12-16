#ifndef HALTECH_CAN_IDS_H
#define HALTECH_CAN_IDS_H

// ==================== HALTECH Broadcast IDs (Speeduino -> ESP32) ====================
#define CAN_HALTECH_DATA1       0x360  // RPM, MAP, TPS, Coolant Press (50Hz)
#define CAN_HALTECH_DATA2       0x361  // Fuel Press, Oil Press, Load, WG (50Hz)
#define CAN_HALTECH_DATA3       0x362  // Advance, INJ Duty (50Hz)
#define CAN_HALTECH_PW          0x364  // Pulsewidth 1-4 (50Hz)
#define CAN_HALTECH_LAMBDA      0x368  // Lambda 1-4 (20Hz)
#define CAN_HALTECH_TRIGGER     0x369  // Trigger Counter, sync (20Hz)
#define CAN_HALTECH_VSS         0x370  // VSS, Gear, VVT (20Hz)
#define CAN_HALTECH_DATA4       0x372  // Baro, Battery, Target Boost (10Hz)
#define CAN_HALTECH_DATA5       0x3E0  // IAT, CLT, Fuel Temp, Oil Temp (10Hz)
#define CAN_HALTECH_TRIP        0x3E8  // Trip, Fuel, Consumption (1Hz) - NOVO

// ==================== HALTECH Tuning Commands (ESP32 -> Speeduino) ====================
#define CAN_HALTECH_CMD_BASE    0x400
#define CAN_HALTECH_CMD_VE      0x401  // VE Table: interpolação bilinear
#define CAN_HALTECH_CMD_IGN     0x402  // Ignition Table: interpolação
#define CAN_HALTECH_CMD_INC     0x403  // Incremento/Decremento célula
#define CAN_HALTECH_CMD_FLEX    0x404  // Flex Fuel Manual: set ethanol %
#define CAN_HALTECH_CMD_IAC     0x405  // IAC Stepper: posição por bin CLT (RAM)
#define CAN_HALTECH_CMD_IAC_SAVE 0x406 // IAC Stepper: salva RAM -> EEPROM
#define CAN_HALTECH_CMD_READ    0x407  // Leitura interpolada tabela
#define CAN_HALTECH_CMD_VE_SAVE   0x408  // VE Tables: salva RAM -> EEPROM
#define CAN_HALTECH_CMD_IGN_SAVE  0x409  // Ign Tables: salva RAM -> EEPROM
#define CAN_HALTECH_CMD_VE_DISCARD 0x40A // VE Tables: descarta alterações (reload EEPROM)
#define CAN_HALTECH_CMD_IGN_DISCARD 0x40B // Ign Tables: descarta alterações (reload EEPROM)

// ==================== HALTECH Responses (Speeduino -> ESP32) ====================
#define CAN_HALTECH_RSP_BASE    0x480
#define CAN_HALTECH_RSP_VE      0x481
#define CAN_HALTECH_RSP_IGN     0x482
#define CAN_HALTECH_RSP_INC     0x483
#define CAN_HALTECH_RSP_FLEX    0x484
#define CAN_HALTECH_RSP_IAC     0x485
#define CAN_HALTECH_RSP_TABLE   0x487
#define CAN_HALTECH_RSP_VE_SAVE   0x488
#define CAN_HALTECH_RSP_IGN_SAVE  0x489
#define CAN_HALTECH_RSP_VE_DISCARD 0x48A
#define CAN_HALTECH_RSP_IGN_DISCARD 0x48B

// ==================== DWIN VP IDs (from dwin_ids.md) ====================
// Painel Esquerdo (Motor) - 0x10xx
#define VP_RPM_ICONE        0x1000
#define VP_COMBUSTIVEL_ICONE 0x1001
#define VP_MARCHA_ICONE     0x1002
#define VP_PRESSAO_OLEO     0x1003
#define VP_PRESSAO_COMB     0x1004
#define VP_LAMBDA           0x1005
#define VP_BATERIA_V        0x1006
#define VP_IND_PISCA_ESQ    0x1010
#define VP_IND_OLEO         0x1011
#define VP_IND_FLUIDO_FREIO 0x1012
#define VP_IND_ALTERNADOR   0x1013
#define VP_IND_INJECAO      0x1014

// Painel Direito (Viagem) - 0x11xx
#define VP_VEL_ICONE        0x1100
#define VP_VEL_VALOR        0x1101
#define VP_TEMP_ICONE       0x1102
#define VP_CONSUMO_INST     0x1103
#define VP_CONSUMO_MEDIO    0x1104
#define VP_PNEU_DE          0x1105
#define VP_PNEU_DD          0x1106
#define VP_PNEU_TE          0x1107
#define VP_PNEU_TD          0x1108
#define VP_ODOMETRO_LO      0x1109
#define VP_ODOMETRO_HI      0x110A
#define VP_TRIP_LO          0x110B
#define VP_TRIP_HI          0x110C
#define VP_TRIP_SELECAO     0x110D
#define VP_IND_LANTERNA     0x1110
#define VP_IND_FAROL_ALTO   0x1111
#define VP_IND_FREIO        0x1112
#define VP_IND_PISCA_DIR    0x1113
#define VP_TECLA_TRIP       0x1120

// Diagnóstico Speeduino (0x3000 + offset)
#define VP_DIAG_BASE        0x3000

// ==================== DGUS Protocol ====================
#define DGUS_HEADER_1       0x5A
#define DGUS_HEADER_2       0xA5
#define DGUS_CMD_WRITE      0x82
#define DGUS_CMD_READ       0x83
#define DGUS_CMD_WRITE_VAR  0x82  // Write variable (VP + data)
#define DGUS_CMD_READ_VAR   0x83  // Read variable

// DWIN Frame: 5A A5 LEN CMD VP_H VP_L DATA_H DATA_L ...
// LEN = 3 + 2 * num_words

#endif // HALTECH_CAN_IDS_H