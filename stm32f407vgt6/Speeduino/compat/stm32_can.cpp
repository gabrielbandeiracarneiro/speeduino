/**
 * stm32_can.cpp - Implementação do driver CAN TX-only para Haltech broadcast.
 * 
 * Usa HAL CAN (hcan1 do CubeMX) já inicializado por MX_CAN1_Init().
 * Configura filtro "aceita tudo" em FIFO 0 e habilita o controlador.
 * Transmissão via HAL_CAN_AddTxMessage() não-bloqueante.
 * 
 * Apenas IDs Haltech (0x360, 0x361, 0x362, 0x364, 0x368, 0x369, 0x370, 0x372, 0x3E0)
 * são suportados via DashMessage(). Demais funções são stubs.
 */
#include "stm32_can.h"
#include "comms_CAN.h"     // CAN_HALTECH_* IDs, CAN_BROADCAST_PROTOCOL_*
#include "globals.h"       // currentStatus, configPage*, BIT_*, etc.
#include "utilities.h"     // highByte, lowByte, word, div100, etc.
#include "maths.h"         // getSpeed, getGear, etc.

/* --------------------------------------------------------------- */
/* Variáveis globais                                               */
/* --------------------------------------------------------------- */
CAN_message_t outMsg;
CAN_message_t inMsg;

/* Handle CAN1 do CubeMX (definido em Core/Src/can.c) */
extern CAN_HandleTypeDef hcan1;

/* --------------------------------------------------------------- */
/* Helpers internos                                                */
/* --------------------------------------------------------------- */
static inline void can_prepare_std_frame(uint32_t id) {
    outMsg.id = id;
    outMsg.flags.extended = false;
    outMsg.flags.remote = false;
    outMsg.flags.overrun = false;
    outMsg.len = 8;               // Haltech sempre usa 8 bytes
    outMsg.bus = 1;               // CAN1
    outMsg.mb = 0;
    outMsg.seq = false;
}

/* TX não-bloqueante: tenta colocar na mailbox livre; se cheio, descarta silenciosamente
   (o broadcast Haltech é periódico, perda eventual é tolerável). */
static void can_tx_nonblocking(void) {
    CAN_TxHeaderTypeDef txHeader;
    txHeader.StdId = outMsg.id;
    txHeader.ExtId = 0;
    txHeader.IDE = CAN_ID_STD;
    txHeader.RTR = CAN_RTR_DATA;
    txHeader.DLC = outMsg.len;
    txHeader.TransmitGlobalTime = DISABLE;

    uint32_t txMailbox;
    HAL_StatusTypeDef status = HAL_CAN_AddTxMessage(&hcan1, &txHeader, outMsg.buf, &txMailbox);
    (void)status;  // silencioso: se TX mailbox cheio, frame perdido
}

/* --------------------------------------------------------------- */
/* API pública                                                     */
/* --------------------------------------------------------------- */
void initCAN(void) {
    // Filtro "aceita tudo" no FIFO 0 (não usamos RX, mas HAL exige filtro ativo)
    CAN_FilterTypeDef filter;
    filter.FilterBank = 0;
    filter.FilterMode = CAN_FILTERMODE_IDMASK;
    filter.FilterScale = CAN_FILTERSCALE_32BIT;
    filter.FilterIdHigh = 0x0000;
    filter.FilterIdLow = 0x0000;
    filter.FilterMaskIdHigh = 0x0000;
    filter.FilterMaskIdLow = 0x0000;
    filter.FilterFIFOAssignment = CAN_RX_FIFO0;
    filter.FilterActivation = ENABLE;
    filter.SlaveStartFilterBank = 14;  // não usado (single CAN)
    HAL_CAN_ConfigFilter(&hcan1, &filter);

    // Inicia o controlador CAN (sai do modo init, entra em normal)
    HAL_CAN_Start(&hcan1);

    // Ativa notificação de RX FIFO0 (para CAN_read() não bloquear HAL)
    HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING);

    // Marca disponível no Speeduino
    configPage9.intcan_available = 1;
}

int CAN_read(void) {
    // RX não implementado no TX-only Haltech
    // Se HAL colocou algo no FIFO0, poderíamos ler, mas sendCANBroadcast não usa.
    // Retorna 0 = sem mensagem.
    return 0;
}

void CAN_write(void) {
    can_tx_nonblocking();
}

void sendCANBroadcast(uint8_t frequency) {
    if (configPage4.CANBroadcastProtocol != CAN_BROADCAST_PROTOCOL_HALTECH) {
        return;  // apenas Haltech implementado
    }

    switch (frequency) {
        case 50:
            DashMessage(CAN_HALTECH_DATA1);
            can_tx_nonblocking();
            DashMessage(CAN_HALTECH_DATA2);
            can_tx_nonblocking();
            DashMessage(CAN_HALTECH_DATA3);
            can_tx_nonblocking();
            DashMessage(CAN_HALTECH_PW);
            can_tx_nonblocking();
            break;

        case 15:  // Haltech lista 20 Hz; Speeduino usa flag 15 Hz
            DashMessage(CAN_HALTECH_LAMBDA);
            can_tx_nonblocking();
            // CAN_HALTECH_TRIGGER (0x369): Trigger counter, sync level, sync errors.
            // No original DashMessage nao ha case para TRIGGER (bug do Speeduino).
            // Mantemos apenas LAMBDA e VSS que tem dados disponiveis.
            DashMessage(CAN_HALTECH_VSS);
            can_tx_nonblocking();
            break;

        case 10:
            DashMessage(CAN_HALTECH_DATA4);
            can_tx_nonblocking();
            DashMessage(CAN_HALTECH_DATA5);
            can_tx_nonblocking();
            break;

        default:
            break;
    }
}

/* --------------------------------------------------------------- */
/* DashMessage: preenche outMsg.buf com dados Haltech (big-endian) */
/* --------------------------------------------------------------- */
void DashMessage(uint16_t DashMessageID) {
    uint16_t temp_MAP = 0;
    uint16_t temp_TPS = 0;
    uint32_t temp_fuelLoad = 0;
    uint32_t temp_fuelPressure = 0;
    uint32_t temp_oilPressure = 0;
    int16_t temp_Advance = 0;
    uint32_t temp_DutyCycle = 0;
    uint32_t temp_Lambda = 0;
    uint32_t temp_VSS = 0;
    uint32_t temp_VVT1 = 0;
    uint32_t temp_VVT2 = 0;
    uint32_t temp_BoostTarget = 0;
    uint32_t temp_Baro = 0;
    uint32_t temp_CLT = 0;
    uint32_t temp_IAT = 0;
    uint32_t temp_fuelTemp = 0;
    uint16_t revolutionTime = 0;

    // revolutionTime usado em DATA3 (duty cycle)
    if (currentStatus.RPM > 0) {
        revolutionTime = 60000000UL / (uint32_t)currentStatus.RPM;  // µs por revolução
    }

    switch (DashMessageID) {
        case CAN_HALTECH_DATA1:  // 0x360 - RPM, MAP, TPS, Coolant Pressure (50 Hz)
            temp_MAP = (uint16_t)(currentStatus.MAP * 10U);          // kPa * 10
            temp_TPS = (uint16_t)(currentStatus.TPS * 5U);           // TPS 0.5% -> *5 = 0.1%
            can_prepare_std_frame(CAN_HALTECH_DATA1);
            outMsg.buf[0] = highByte(currentStatus.RPM);
            outMsg.buf[1] = lowByte(currentStatus.RPM);
            outMsg.buf[2] = highByte(temp_MAP);
            outMsg.buf[3] = lowByte(temp_MAP);
            outMsg.buf[4] = highByte(temp_TPS);
            outMsg.buf[5] = lowByte(temp_TPS);
            outMsg.buf[6] = 0x00;  // Coolant Pressure (não suportado)
            outMsg.buf[7] = 0x00;
            break;

        case CAN_HALTECH_DATA2:  // 0x361 - Fuel Pressure, Oil Pressure, Load, Wastegate (50 Hz)
            temp_fuelPressure = div100(currentStatus.fuelPressure * 6894UL) + 1013;  // PSI->kPa*10 + 1atm
            temp_oilPressure  = div100(currentStatus.oilPressure * 6894UL) + 1013;
            temp_fuelLoad     = currentStatus.fuelLoad * 10U;
            can_prepare_std_frame(CAN_HALTECH_DATA2);
            outMsg.buf[0] = highByte(temp_fuelPressure);
            outMsg.buf[1] = lowByte(temp_fuelPressure);
            outMsg.buf[2] = highByte(temp_oilPressure);
            outMsg.buf[3] = lowByte(temp_oilPressure);
            outMsg.buf[4] = highByte(temp_fuelLoad);
            outMsg.buf[5] = lowByte(temp_fuelLoad);
            outMsg.buf[6] = 0x00;  // Wastegate Pressure
            outMsg.buf[7] = 0x00;
            break;

        case CAN_HALTECH_DATA3:  // 0x362 - Advance, INJ Stage 1/2 duty (50 Hz)
            temp_Advance = (int16_t)(currentStatus.advance * 10U);  // signed, 0.1°
            temp_DutyCycle = (currentStatus.PW1 * 100UL * currentStatus.nSquirts);
            if (revolutionTime > 0) temp_DutyCycle /= (uint32_t)revolutionTime;
            if (configPage2.strokes == FOUR_STROKE) temp_DutyCycle /= 2U;
            can_prepare_std_frame(CAN_HALTECH_DATA3);
            outMsg.buf[0] = highByte(temp_DutyCycle);
            outMsg.buf[1] = lowByte(temp_DutyCycle);
            outMsg.buf[2] = 0x00;  // Staging Duty Cycle (não implementado)
            outMsg.buf[3] = 0x00;
            outMsg.buf[4] = highByte((uint16_t)temp_Advance);
            outMsg.buf[5] = lowByte((uint16_t)temp_Advance);
            outMsg.buf[6] = 0x00;
            outMsg.buf[7] = 0x00;
            break;

        case CAN_HALTECH_PW:     // 0x364 - Pulsewidth 1-4 (50 Hz)
            can_prepare_std_frame(CAN_HALTECH_PW);
            outMsg.buf[0] = highByte(currentStatus.PW1);
            outMsg.buf[1] = lowByte(currentStatus.PW1);
            outMsg.buf[2] = highByte(currentStatus.PW2);
            outMsg.buf[3] = lowByte(currentStatus.PW2);
            outMsg.buf[4] = highByte(currentStatus.PW3);
            outMsg.buf[5] = lowByte(currentStatus.PW3);
            outMsg.buf[6] = highByte(currentStatus.PW4);
            outMsg.buf[7] = lowByte(currentStatus.PW4);
            break;

        case CAN_HALTECH_LAMBDA: // 0x368 - Lambda 1-4 (15/20 Hz)
            temp_Lambda = (currentStatus.O2 * 1000U) / configPage2.stoich;
            can_prepare_std_frame(CAN_HALTECH_LAMBDA);
            outMsg.buf[0] = highByte(temp_Lambda);
            outMsg.buf[1] = lowByte(temp_Lambda);
            temp_Lambda = (currentStatus.O2_2 * 1000U) / configPage2.stoich;
            outMsg.buf[2] = highByte(temp_Lambda);
            outMsg.buf[3] = lowByte(temp_Lambda);
            outMsg.buf[4] = 0x00;  // Lambda 3
            outMsg.buf[5] = 0x00;
            outMsg.buf[6] = 0x00;  // Lambda 4
            outMsg.buf[7] = 0x00;
            break;

        // CAN_HALTECH_TRIGGER (0x369): nao implementado no DashMessage original.
        // Variaveis triggerCount/syncLevel/syncErrors nao existem em currentStatus.
        // Caso precise, adicionar contadores do decoders.cpp (ex.: toothCurrentCount).

        case CAN_HALTECH_VSS:    // 0x370 - VSS, gear, inlet cam angles (15/20 Hz)
            temp_VSS = currentStatus.vss * 10U;
            temp_VVT1 = currentStatus.vvt1Angle * 10U;
            temp_VVT2 = currentStatus.vvt2Angle * 10U;
            can_prepare_std_frame(CAN_HALTECH_VSS);
            outMsg.buf[0] = highByte(temp_VSS);
            outMsg.buf[1] = lowByte(temp_VSS);
            outMsg.buf[2] = 0x00;  // Reservado
            outMsg.buf[3] = currentStatus.gear;
            outMsg.buf[4] = highByte(temp_VVT1);
            outMsg.buf[5] = lowByte(temp_VVT1);
            outMsg.buf[6] = highByte(temp_VVT2);
            outMsg.buf[7] = lowByte(temp_VVT2);
            break;

        case CAN_HALTECH_DATA4:  // 0x372 - Baro, BatteryV, Target boost (10 Hz)
            temp_BoostTarget = currentStatus.boostTarget * 10U;
            temp_Baro = currentStatus.baro * 10U;
            can_prepare_std_frame(CAN_HALTECH_DATA4);
            outMsg.buf[0] = 0x00;                 // High byte battery (não usado)
            outMsg.buf[1] = currentStatus.battery10; // Battery voltage *10 (0.1V)
            outMsg.buf[2] = 0x00;
            outMsg.buf[3] = 0x00;
            outMsg.buf[4] = highByte(temp_BoostTarget);
            outMsg.buf[5] = lowByte(temp_BoostTarget);
            outMsg.buf[6] = highByte(temp_Baro);
            outMsg.buf[7] = lowByte(temp_Baro);
            break;

        case CAN_HALTECH_DATA5:  // 0x3E0 - IAT, CLT, Fuel Temp, Oil Temp (10 Hz)
            temp_CLT = (currentStatus.coolant + 273U) * 10U;   // Kelvin * 10
            temp_IAT = (currentStatus.IAT + 273U) * 10U;
            temp_fuelTemp = (currentStatus.fuelTemp + 273U) * 10U;
            can_prepare_std_frame(CAN_HALTECH_DATA5);
            outMsg.buf[0] = highByte(temp_CLT);
            outMsg.buf[1] = lowByte(temp_CLT);
            outMsg.buf[2] = highByte(temp_IAT);
            outMsg.buf[3] = lowByte(temp_IAT);
            outMsg.buf[4] = highByte(temp_fuelTemp);
            outMsg.buf[5] = lowByte(temp_fuelTemp);
            outMsg.buf[6] = 0x00;  // Oil Temp
            outMsg.buf[7] = 0x00;
            break;

        default:
            // IDs não-Haltec (BMW, VAG, etc.) não implementados neste port
            break;
    }
}

/* Stubs para compatibilidade com NATIVE_CAN_AVAILABLE (não usados no TX-only) */
void can_Command(void) {
    // Processaria comandos OBD/TS-CAN recebidos - não implementado
}

void receiveCANwbo(void) {
    // WBO via CAN (rusEFI, AEM) - não implementado
}

void readAuxCanBus(void) {
    // Entradas auxiliares via CAN - não implementado
}