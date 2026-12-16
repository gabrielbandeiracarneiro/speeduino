#ifndef DWIN_IDS_H
#define DWIN_IDS_H

// ==================== DWIN VP IDs (from dwin_ids.md) ====================
// Generated from dwin/dwin_ids.md for compile-time reference

// ==================== Painel Esquerdo (Motor) - 0x10xx ====================
#define VP_RPM_ICONE         0x1000  // Barra RPM (0-240, idx = rpm/25)
#define VP_COMBUSTIVEL_ICONE 0x1001  // Barra combustível (0-100)
#define VP_MARCHA_ICONE      0x1002  // Marcha (0-7: N,1-6,R)
#define VP_PRESSAO_OLEO      0x1003  // Pressão óleo (bar x10)
#define VP_PRESSAO_COMB      0x1004  // Pressão combustível (bar x10)
#define VP_LAMBDA            0x1005  // Lambda (x100)
#define VP_BATERIA_V         0x1006  // Tensão bateria (x10)
#define VP_IND_PISCA_ESQ     0x1010  // Pisca esquerdo (0/1)
#define VP_IND_OLEO          0x1011  // Luz óleo (0/1)
#define VP_IND_FLUIDO_FREIO  0x1012  // Fluido freio (0/1)
#define VP_IND_ALTERNADOR    0x1013  // Alternador (0/1)
#define VP_IND_INJECAO       0x1014  // Check engine (0/1)

// ==================== Painel Direito (Viagem) - 0x11xx ====================
#define VP_VEL_ICONE         0x1100  // Barra velocidade (0-160)
#define VP_VEL_VALOR         0x1101  // Velocímetro digital (km/h)
#define VP_TEMP_ICONE        0x1102  // Temp ícone (0-60 = 60-120°C)
#define VP_CONSUMO_INST      0x1103  // Consumo instantâneo (km/L x10)
#define VP_CONSUMO_MEDIO     0x1104  // Consumo médio (km/L x10)
#define VP_PNEU_DE           0x1105  // Pneu DE (psi x10)
#define VP_PNEU_DD           0x1106  // Pneu DD (psi x10)
#define VP_PNEU_TE           0x1107  // Pneu TE (psi x10)
#define VP_PNEU_TD           0x1108  // Pneu TD (psi x10)
#define VP_ODOMETRO_LO       0x1109  // Odômetro low word (km)
#define VP_ODOMETRO_HI       0x110A  // Odômetro high word
#define VP_TRIP_LO           0x110B  // Trip low word (km x10)
#define VP_TRIP_HI           0x110C  // Trip high word
#define VP_TRIP_SELECAO      0x110D  // Trip ativo (0/1)
#define VP_IND_LANTERNA      0x1110  // Lanterna (0/1)
#define VP_IND_FAROL_ALTO    0x1111  // Farol alto (0/1)
#define VP_IND_FREIO         0x1112  // Freio (0/1)
#define VP_IND_PISCA_DIR     0x1113  // Pisca direito (0/1)
#define VP_TECLA_TRIP        0x1120  // Tecla trip (entrada)

// ==================== Diagnóstico Speeduino (0x3000 + offset) ====================
#define VP_DIAG_BASE         0x3000

// Offsets principais (bytes no pacote 130 bytes)
#define DIAG_SECL            0x00
#define DIAG_STATUS1         0x01
#define DIAG_ENGINE          0x02
#define DIAG_SYNC_LOSS       0x03
#define DIAG_MAP_LO          0x04
#define DIAG_MAP_HI          0x05
#define DIAG_IAT_RAW         0x06
#define DIAG_COOLANT_RAW     0x07
#define DIAG_BAT_CORR        0x08
#define DIAG_BATT_V          0x09
#define DIAG_O2              0x0A
#define DIAG_EGO_CORR        0x0B
#define DIAG_AIR_CORR        0x0C
#define DIAG_WUE_CORR        0x0D
#define DIAG_RPM_LO          0x0E
#define DIAG_RPM_HI          0x0F
#define DIAG_TPS_DOT_LO      0x10
#define DIAG_TPS_DOT_HI      0x11
#define DIAG_ADVANCE         0x18
#define DIAG_TPS             0x19
#define DIAG_LOOPS_LO        0x1A
#define DIAG_LOOPS_HI        0x1B
#define DIAG_FREE_RAM_LO     0x1C
#define DIAG_FREE_RAM_HI     0x1D
#define DIAG_BOOST_TGT_LO    0x1E
#define DIAG_BOOST_TGT_HI    0x1F
#define DIAG_BOOST_DUTY      0x1F
#define DIAG_STATUS2         0x20
#define DIAG_RPM_DOT_LO      0x21
#define DIAG_RPM_DOT_HI      0x22
#define DIAG_ETHANOL_PCT     0x23
#define DIAG_FLEX_CORR       0x24
#define DIAG_FLEX_IGN_CORR   0x25
#define DIAG_IDLE_LOAD       0x26
#define DIAG_TEST_OUT        0x27
#define DIAG_O2_2            0x28
#define DIAG_BARO            0x29
#define DIAG_AUX0            0x2A
#define DIAG_AUX1            0x2C
#define DIAG_AUX2            0x2E
#define DIAG_AUX3            0x30
#define DIAG_AUX4            0x32
#define DIAG_AUX5            0x34
#define DIAG_AUX6            0x36
#define DIAG_AUX7            0x38
#define DIAG_AUX8            0x3A
#define DIAG_AUX9            0x3C
#define DIAG_AUX10           0x3E
#define DIAG_AUX11           0x40
#define DIAG_AUX12           0x42
#define DIAG_AUX13           0x44
#define DIAG_AUX14           0x46
#define DIAG_AUX15           0x48
#define DIAG_TPS_ADC         0x4A
#define DIAG_ERROR           0x4B
#define DIAG_PW1_LO          0x4C
#define DIAG_PW1_HI          0x4D
#define DIAG_PW2_LO          0x4E
#define DIAG_PW2_HI          0x4F
#define DIAG_PW3_LO          0x50
#define DIAG_PW3_HI          0x51
#define DIAG_PW4_LO          0x52
#define DIAG_PW4_HI          0x53
#define DIAG_STATUS3         0x54
#define DIAG_ENG_PROT        0x55
#define DIAG_FUEL_LOAD_LO    0x56
#define DIAG_FUEL_LOAD_HI    0x57
#define DIAG_IGN_LOAD_LO     0x58
#define DIAG_IGN_LOAD_HI     0x59
#define DIAG_DWELL_LO        0x5A
#define DIAG_DWELL_HI        0x5B
#define DIAG_CL_IDLE_TGT     0x5C
#define DIAG_MAP_DOT_LO      0x5D
#define DIAG_MAP_DOT_HI      0x5E
#define DIAG_VVT1_ANG_LO     0x5F
#define DIAG_VVT1_ANG_HI     0x60
#define DIAG_VVT1_TGT        0x61
#define DIAG_VVT1_DUTY       0x62
#define DIAG_FLEX_BOOST_LO   0x63
#define DIAG_FLEX_BOOST_HI   0x64
#define DIAG_BARO_CORR       0x65
#define DIAG_VE              0x66
#define DIAG_ASE_VAL         0x67
#define DIAG_VSS_LO          0x68
#define DIAG_VSS_HI          0x69
#define DIAG_GEAR            0x6A
#define DIAG_FUEL_PRESS      0x6B
#define DIAG_OIL_PRESS       0x6C
#define DIAG_WMI_PW          0x6D
#define DIAG_WMI_EMPTY       0x6E
#define DIAG_VVT2_ANG_LO     0x6F
#define DIAG_VVT2_ANG_HI     0x70
#define DIAG_VVT2_TGT        0x71
#define DIAG_VVT2_DUTY       0x72
#define DIAG_OUT_STATUS      0x73
#define DIAG_FUEL_TEMP_LO    0x74
#define DIAG_FUEL_TEMP_HI    0x75
#define DIAG_ADV1            0x76
#define DIAG_ADV2            0x77
#define DIAG_SD_STATUS       0x78
#define DIAG_EMAP_LO         0x79
#define DIAG_EMAP_HI         0x7A
#define DIAG_FAN_DUTY        0x7B
#define DIAG_AC_STATUS       0x7C
 
// Engine Watchdog Status (new in LOG_ENTRY_SIZE=140)
#define DIAG_WATCHDOG_STATE      0x82  // offset 130
#define DIAG_WATCHDOG_REASON     0x83  // offset 131
#define DIAG_WATCHDOG_RSTCNT_LO  0x84  // offset 132
#define DIAG_WATCHDOG_RSTCNT_HI  0x85  // offset 133
#define DIAG_WATCHDOG_KICK_LO    0x86  // offset 134
#define DIAG_WATCHDOG_KICK_HI    0x87  // offset 135
// Trigger Filter Live Status (new in LOG_ENTRY_SIZE=140)
#define DIAG_TRIGGER_FILTER_MODE 0x88  // offset 136
#define DIAG_TRIGGER_FILTER_TIME_LO 0x89 // offset 137
#define DIAG_TRIGGER_FILTER_TIME_HI 0x8A // offset 138
#define DIAG_RESERVED_139        0x8B  // offset 139

// Status bytes bits
#define BIT_STATUS1_INJ1     0
#define BIT_STATUS1_INJ2     1
#define BIT_STATUS1_INJ3     2
#define BIT_STATUS1_INJ4     3
#define BIT_STATUS1_INJ5     4
#define BIT_STATUS1_INJ6     5
#define BIT_STATUS1_INJ7     6
#define BIT_STATUS1_INJ8     7

#define BIT_STATUS2_SYNC     0
#define BIT_STATUS2_CRANK    1
#define BIT_STATUS2_RUN      2
#define BIT_STATUS2_ASE      3
#define BIT_STATUS2_WUE      4
#define BIT_STATUS2_ACCEL    5
#define BIT_STATUS2_DECEL    6
#define BIT_STATUS2_DFCO     7

#define BIT_ENGINE_RUN       0
#define BIT_ENGINE_CRANK     1
#define BIT_ENGINE_SYNC      2
#define BIT_ENGINE_WUE       3
#define BIT_ENGINE_ASE       4
#define BIT_ENGINE_ACCEL     5
#define BIT_ENGINE_DECEL     6
#define BIT_ENGINE_DFCO      7

// Conversões úteis
#define RPM_TO_ICON(rpm)     ((rpm) / 25)           // 0-240
#define SPEED_TO_ICON(spd)   (min((spd), 160))      // 0-160
#define TEMP_TO_ICON(c)      (max(0, min(60, (c) - 60)))  // 60-120°C -> 0-60
#define PSI_TO_BAR10(psi)    ((uint16_t)((psi) * 6.895f))  // PSI -> bar x10
#define LAMBDA_TO_VP(lambda) ((uint16_t)((lambda) * 100.0f))  // lambda x100
#define BATT_TO_VP(v)        (v)                    // Já vem x10
#define RPM_TO_VP(rpm)       ((rpm) / 25)          // 0-240
#define SPEED_TO_VP(spd)     (min((spd), 160))     // 0-160
#define TEMP_TO_ICON(c)      (max(0, min(60, (c) - 60)))
#define LAMBDA_TO_VP(l)      ((uint16_t)((l) * 100.0f))
#define CONSUMPTION_TO_VP(c) ((c) / 10)            // km/L x100 -> x10

#endif // DWIN_IDS_H