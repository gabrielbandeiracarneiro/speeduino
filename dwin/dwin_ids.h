/* IDs (VP) do DWIN - gerado a partir do gerador_dwin_completo.html */
/* Pacote Speeduino: speeduino.ini 202501, ochBlockSize = 130 */
#ifndef DWIN_IDS_H
#define DWIN_IDS_H
#include <stdint.h>

#define SPEEDUINO_PACOTE_BYTES 140

/* --- Painel esquerdo (0x10xx) e direito (0x11xx) --- */
#define VP_RPM_ICONE              0x1000  /* Barra de RPM (imagens rpm/000 a 240) */
#define VP_COMBUSTIVEL_ICONE      0x1001  /* Barra de combustível (combustivel/000 a 100) */
#define VP_MARCHA_ICONE           0x1002  /* Marcha (marchas/000 a 007) */
#define VP_PRESSAO_OLEO           0x1003  /* Pressão do óleo */
#define VP_PRESSAO_COMBUSTIVEL    0x1004  /* Pressão do combustível */
#define VP_LAMBDA                 0x1005  /* Sonda lambda */
#define VP_BATERIA_V              0x1006  /* Tensão da bateria */
#define VP_IND_PISCA_ESQ          0x1010  /* Pisca esquerdo */
#define VP_IND_OLEO               0x1011  /* Luz de óleo */
#define VP_IND_FLUIDO_FREIO       0x1012  /* Fluido de freio */
#define VP_IND_ALTERNADOR         0x1013  /* Alternador / carga */
#define VP_IND_INJECAO            0x1014  /* Injeção (check engine) */
#define VP_VELOCIDADE_ICONE       0x1100  /* Barra de velocidade (velocidade/000 a 160) */
#define VP_VELOCIDADE_VALOR       0x1101  /* Velocímetro digital (centro) */
#define VP_TEMPERATURA_ICONE      0x1102  /* Barra de temperatura (temperatura/060 a 120) */
#define VP_CONSUMO_INST           0x1103  /* Consumo instantâneo */
#define VP_CONSUMO_MEDIO          0x1104  /* Consumo médio */
#define VP_PNEU_DE                0x1105  /* Pressão pneu dianteiro esquerdo */
#define VP_PNEU_DD                0x1106  /* Pressão pneu dianteiro direito */
#define VP_PNEU_TE                0x1107  /* Pressão pneu traseiro esquerdo */
#define VP_PNEU_TD                0x1108  /* Pressão pneu traseiro direito */
#define VP_ODOMETRO               0x1109  /* Hodômetro (usa 0x1109 e 0x110A) */
#define VP_TRIP                   0x110B  /* Trip exibido (usa 0x110B e 0x110C) */
#define VP_TRIP_SELECAO           0x110D  /* Trip ativo */
#define VP_IND_LANTERNA           0x1110  /* Lanterna */
#define VP_IND_FAROL_ALTO         0x1111  /* Luz alta */
#define VP_IND_FREIO              0x1112  /* Freio (sistema / freio de mão) */
#define VP_IND_PISCA_DIR          0x1113  /* Pisca direito */
#define VP_TECLA_TRIP             0x1120  /* Botão que alterna o trip (entrada) */

/* --- Diagnóstico Speeduino: VP = VP_DIAG_BASE + offset no pacote --- */
#define VP_DIAG_BASE 0x3000

typedef struct { uint8_t offset; uint8_t bytes; uint8_t com_sinal; uint16_t vp; const char *nome; } dwin_diag_t;

#define DIAG_ESQ_QTD 47
static const dwin_diag_t DIAG_ESQ[DIAG_ESQ_QTD] = {
  {  16, 1, 0, VP_DIAG_BASE +  16, "accelEnrich" },
  {  24, 1, 1, VP_DIAG_BASE +  24, "advance" },
  { 118, 1, 1, VP_DIAG_BASE + 118, "advance1" },
  { 119, 1, 1, VP_DIAG_BASE + 119, "advance2" },
  {  10, 1, 0, VP_DIAG_BASE +  10, "afr" },
  {  40, 1, 0, VP_DIAG_BASE +  40, "afr2" },
  {  21, 1, 0, VP_DIAG_BASE +  21, "afrTarget" },
  { 124, 1, 0, VP_DIAG_BASE + 124, "airConStatus" },
  {  12, 1, 0, VP_DIAG_BASE +  12, "airCorrection" },
  { 103, 1, 0, VP_DIAG_BASE + 103, "ASECurr" },
  {  42, 2, 0, VP_DIAG_BASE +  42, "auxin_gauge0" },
  {  44, 2, 0, VP_DIAG_BASE +  44, "auxin_gauge1" },
  {  46, 2, 0, VP_DIAG_BASE +  46, "auxin_gauge2" },
  {  48, 2, 0, VP_DIAG_BASE +  48, "auxin_gauge3" },
  {  50, 2, 0, VP_DIAG_BASE +  50, "auxin_gauge4" },
  {  52, 2, 0, VP_DIAG_BASE +  52, "auxin_gauge5" },
  {  54, 2, 0, VP_DIAG_BASE +  54, "auxin_gauge6" },
  {  56, 2, 0, VP_DIAG_BASE +  56, "auxin_gauge7" },
  {  58, 2, 0, VP_DIAG_BASE +  58, "auxin_gauge8" },
  {  60, 2, 0, VP_DIAG_BASE +  60, "auxin_gauge9" },
  {  62, 2, 0, VP_DIAG_BASE +  62, "auxin_gauge10" },
  {  64, 2, 0, VP_DIAG_BASE +  64, "auxin_gauge11" },
  {  66, 2, 0, VP_DIAG_BASE +  66, "auxin_gauge12" },
  {  68, 2, 0, VP_DIAG_BASE +  68, "auxin_gauge13" },
  {  70, 2, 0, VP_DIAG_BASE +  70, "auxin_gauge14" },
  {  72, 2, 0, VP_DIAG_BASE +  72, "auxin_gauge15" },
  {  41, 1, 0, VP_DIAG_BASE +  41, "baro" },
  { 101, 1, 0, VP_DIAG_BASE + 101, "baroCorrection" },
  {   8, 1, 0, VP_DIAG_BASE +   8, "batCorrection" },
  {   9, 1, 0, VP_DIAG_BASE +   9, "batteryVoltage" },
  {  31, 1, 0, VP_DIAG_BASE +  31, "boostDuty" },
  {  30, 1, 0, VP_DIAG_BASE +  30, "boostTarget" },
  {  92, 1, 0, VP_DIAG_BASE +  92, "CLIdleTarget" },
  {   7, 1, 0, VP_DIAG_BASE +   7, "coolantRaw" },
  {  90, 2, 0, VP_DIAG_BASE +  90, "dwell" },
  { 125, 2, 0, VP_DIAG_BASE + 125, "dwellActual" },
  {  11, 1, 0, VP_DIAG_BASE +  11, "egoCorrection" },
  { 121, 2, 0, VP_DIAG_BASE + 121, "emap" },
  {   2, 1, 0, VP_DIAG_BASE +   2, "engine" },
  {  85, 1, 0, VP_DIAG_BASE +  85, "engineProtectStatus" },
  {  75, 1, 0, VP_DIAG_BASE +  75, "errors" },
  { 123, 1, 0, VP_DIAG_BASE + 123, "fanDuty" },
  {  35, 1, 0, VP_DIAG_BASE +  35, "flex" },
  {  99, 2, 1, VP_DIAG_BASE +  99, "flexBoostCor" },
  {  36, 1, 0, VP_DIAG_BASE +  36, "flexFuelCor" },
  {  37, 1, 1, VP_DIAG_BASE +  37, "flexIgnCor" },
  {  28, 2, 0, VP_DIAG_BASE +  28, "freeRAM" },
};

#define DIAG_DIR_QTD 52
static const dwin_diag_t DIAG_DIR[DIAG_DIR_QTD] = {
  {  86, 2, 1, VP_DIAG_BASE +  86, "fuelLoad" },
  { 107, 1, 0, VP_DIAG_BASE + 107, "fuelPressure" },
  { 117, 1, 0, VP_DIAG_BASE + 117, "fuelTempCor" },
  { 116, 1, 0, VP_DIAG_BASE + 116, "fuelTempRaw" },
  {  17, 2, 0, VP_DIAG_BASE +  17, "gammaEnrich" },
  { 106, 1, 0, VP_DIAG_BASE + 106, "gear" },
  {   6, 1, 0, VP_DIAG_BASE +   6, "iatRaw" },
  {  38, 1, 0, VP_DIAG_BASE +  38, "idleLoad" },
  {  88, 2, 1, VP_DIAG_BASE +  88, "ignLoad" },
  { 129, 1, 0, VP_DIAG_BASE + 129, "knockCor" },
  { 128, 1, 0, VP_DIAG_BASE + 128, "knockEventCount" },
  {  26, 2, 0, VP_DIAG_BASE +  26, "loopsPerSecond" },
  {   4, 2, 0, VP_DIAG_BASE +   4, "map" },
  {  93, 2, 1, VP_DIAG_BASE +  93, "MAPdot" },
  { 108, 1, 0, VP_DIAG_BASE + 108, "oilPressure" },
  { 115, 1, 0, VP_DIAG_BASE + 115, "outputsStatus" },
  {  76, 2, 0, VP_DIAG_BASE +  76, "pulseWidth" },
  {  78, 2, 0, VP_DIAG_BASE +  78, "pulseWidth2" },
  {  80, 2, 0, VP_DIAG_BASE +  80, "pulseWidth3" },
  {  82, 2, 0, VP_DIAG_BASE +  82, "pulseWidth4" },
  {  14, 2, 0, VP_DIAG_BASE +  14, "rpm" },
  {  33, 2, 1, VP_DIAG_BASE +  33, "rpmDOT" },
  { 120, 1, 0, VP_DIAG_BASE + 120, "sd_status" },
  {   0, 1, 0, VP_DIAG_BASE +   0, "secl" },
  {   1, 1, 0, VP_DIAG_BASE +   1, "status1" },
  {  32, 1, 0, VP_DIAG_BASE +  32, "status2" },
  {  84, 1, 0, VP_DIAG_BASE +  84, "status3" },
  { 110, 1, 0, VP_DIAG_BASE + 110, "status4" },
  { 127, 1, 0, VP_DIAG_BASE + 127, "status5" },
  {   3, 1, 0, VP_DIAG_BASE +   3, "syncLossCounter" },
  {  39, 1, 0, VP_DIAG_BASE +  39, "testoutputs" },
  {  25, 1, 0, VP_DIAG_BASE +  25, "tps" },
  {  74, 1, 0, VP_DIAG_BASE +  74, "tpsADC" },
  {  22, 2, 1, VP_DIAG_BASE +  22, "TPSdot" },
  {  19, 1, 0, VP_DIAG_BASE +  19, "VE1" },
  {  20, 1, 0, VP_DIAG_BASE +  20, "VE2" },
  { 102, 1, 0, VP_DIAG_BASE + 102, "veCurr" },
  { 104, 2, 0, VP_DIAG_BASE + 104, "vss" },
  {  95, 2, 1, VP_DIAG_BASE +  95, "vvt1Angle" },
  {  98, 1, 0, VP_DIAG_BASE +  98, "vvt1Duty" },
  {  97, 1, 0, VP_DIAG_BASE +  97, "vvt1Target" },
  { 111, 2, 1, VP_DIAG_BASE + 111, "vvt2Angle" },
  { 114, 1, 0, VP_DIAG_BASE + 114, "vvt2Duty" },
  { 113, 1, 0, VP_DIAG_BASE + 113, "vvt2Target" },
  {  13, 1, 0, VP_DIAG_BASE +  13, "warmupEnrich" },
  { 109, 1, 0, VP_DIAG_BASE + 109, "wmiPW" },
  // Engine Watchdog Status (new in LOG_ENTRY_SIZE=140)
  { 130, 1, 0, VP_DIAG_BASE + 130, "watchdogState" },       // 0=Normal, 1=Fault, 3=ResetPending
  { 131, 1, 0, VP_DIAG_BASE + 131, "watchdogReason" },      // 1=Injector, 2=Coil, 3=LoopHang, 4=Manual
  { 132, 2, 0, VP_DIAG_BASE + 132, "watchdogResetCount" },  // Total resets
  { 134, 2, 0, VP_DIAG_BASE + 134, "watchdogTimeSinceKick" }, // ms since last kick
  // Trigger Filter Live Status (new in LOG_ENTRY_SIZE=140)
  { 136, 1, 0, VP_DIAG_BASE + 136, "triggerFilterMode" },   // 0=Off, 1=Legacy%, 2=FixedUs, 3=AdaptiveMedian
  { 137, 2, 0, VP_DIAG_BASE + 137, "triggerFilterTime" },   // Current filter time (µs)
};

#endif
