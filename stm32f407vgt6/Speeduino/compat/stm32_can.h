/**
 * stm32_can.h - CAN driver minimalista para STM32F4 (bxCAN via HAL).
 * 
 * Fornece a API esperada pelo Speeduino (CAN_message_t, initCAN, CAN_write,
 * sendCANBroadcast, DashMessage) apenas para o protocolo HALTECH (broadcast TX).
 * 
 * NÃO implementa recepção, OBD, CAN WBO, nem TS-CAN. Estas funções ficam como
 * stubs vazios (compatíveis com NATIVE_CAN_AVAILABLE mas inoperantes).
 * 
 * Requisitos de hardware:
 * - CubeMX: CAN1 em PD0 (RX) / PD1 (TX), AF9, 500 kbps (Prescaler=6, BS1=11, BS2=2, SJW=1)
 * - hcan1 inicializado por MX_CAN1_Init() ANTES de speeduino_setup()
 * - HAL_CAN_Start() + filtro "aceita tudo" em initCAN()
 * - Transmissão não-bloqueante via HAL_CAN_AddTxMessage()
 */
#ifndef STM32_CAN_H
#define STM32_CAN_H

#include <stdint.h>
#include <stdbool.h>
#include "stm32f4xx_hal.h"   // HAL_CAN_*, CAN_HandleTypeDef

/* --------------------------------------------------------------- */
/* Estrutura de mensagem CAN (compatível com FlexCAN_T4 / Teensy)  */
/* --------------------------------------------------------------- */
typedef struct CAN_message_t {
    uint32_t id;          // CAN identifier (11-bit standard)
    uint16_t timestamp;   // tempo de chegada (não usado no TX-only)
    uint8_t idhit;        // filtro que aceitou (não usado)
    struct {
        bool extended : 1;    // 0 = standard 11-bit, 1 = extended 29-bit
        bool remote : 1;      // remote transmission request
        bool overrun : 1;     // overrun flag
        bool reserved : 1;
    } flags;
    uint8_t len;          // comprimento dos dados (0..8)
    uint8_t buf[8];       // payload
    int8_t mb;            // mailbox index (não usado)
    uint8_t bus;          // barramento (1 = CAN1)
    bool seq;             // sequential frames (não usado)
} CAN_message_t;

/* --------------------------------------------------------------- */
/* Variáveis globais esperadas pelo comms_CAN.h / .cpp             */
/* --------------------------------------------------------------- */
extern CAN_message_t outMsg;
extern CAN_message_t inMsg;

/* --------------------------------------------------------------- */
/* API pública                                                     */
/* --------------------------------------------------------------- */
#ifdef __cplusplus
extern "C" {
#endif

// Inicializa CAN1 para TX broadcast (HAL_CAN_Start + filtro "aceita tudo")
void initCAN(void);

// Lê mensagem RX (stub: sempre retorna 0 / sem dados)
int CAN_read(void);

// Escreve mensagem já preparada em outMsg (não-bloqueante)
void CAN_write(void);

// Envia broadcast Haltech conforme frequência (50, 15, 10 Hz)
void sendCANBroadcast(uint8_t frequency);

// Preenche outMsg com o ID Haltech solicitado (chamado por sendCANBroadcast)
void DashMessage(uint16_t DashMessageID);

// Processa comandos CAN recebidos (stub vazio)
void can_Command(void);

// Recebe WBO via CAN (stub vazio)
void receiveCANwbo(void);

// Lê barramento CAN auxiliar (stub vazio)
void readAuxCanBus(void);

#ifdef __cplusplus
}
#endif

#endif // STM32_CAN_H