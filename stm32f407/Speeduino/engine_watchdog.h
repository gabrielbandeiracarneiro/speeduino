#ifndef ENGINE_WATCHDOG_H
#define ENGINE_WATCHDOG_H

#include <Arduino.h>
#include "globals.h"
#include "safe_time.h"

/**
 * @brief Engine-Safe Software Watchdog com Proteção de Hardware Agressiva
 * 
 * Proteção específica contra:
 * 1. Injetor travado ABERTO (calço hidráulico) - desliga injeção em < 100ms
 * 2. Bobina de ignição travada LIGADA (queima da bobina) - desliga ignição em < 10ms
 * 3. Firmware travado - reset seguro com desligamento prévio de saídas
 * 4. Log persistente em EEPROM + relatório CAN/Serial
 * 
 * Diferente de watchdog tradicional: NÃO reseta durante operação normal do motor.
 * Monitora hardware crítico EM TEMPO REAL (a cada loop/ISR).
 * Reset apenas se firmware travar COMPLETAMENTE.
 */

// Tipos de reset do watchdog
typedef enum {
    EWD_RESET_NONE = 0,
    EWD_RESET_INJECTOR_STUCK = 1,    // Injetor travado aberto (calço hidráulico)
    EWD_RESET_COIL_STUCK = 2,        // Bobina travada ligada (queima)
    EWD_RESET_MAIN_LOOP_HANG = 3,    // Main loop travado
    EWD_RESET_MANUAL = 4             // Reset manual via comando
} EngineWatchdogResetReason_t;

// Estados do watchdog
typedef enum {
    EWD_STATE_NORMAL = 0,      // Operação normal
    EWD_STATE_FAULT = 1,       // Falha detectada (hardware travado)
    EWD_STATE_RESET_PENDING = 3 // Reset agendado
} EngineWatchdogState_t;

class EngineWatchdog {
public:
    EngineWatchdog();
    
    void begin(uint32_t loopTimeoutMs = 100);  // 100ms default - muito agressivo
    
    // Deve ser chamado a CADA main loop iteration (início do loop)
    void kick();
    
    // Deve ser chamado frequentemente (pode ser chamado de ISR ou loop rápido)
    void update();
    
    // Força reset seguro (chamado em falhas críticas)
    void forceSafeReset(uint8_t reason = 4);  // 4 = manual
    
    // Tipos de reset
    typedef enum {
        EWD_RESET_NONE = 0,
        EWD_RESET_INJECTOR_STUCK = 1,    // Injetor travado aberto (calço hidráulico)
        EWD_RESET_COIL_STUCK = 2,        // Bobina travada ligada (queima)
        EWD_RESET_MAIN_LOOP_HANG = 3,    // Main loop travado
        EWD_RESET_MANUAL = 4             // Reset manual via comando
    } EngineWatchdogResetReason_t;
    
    // Estados do watchdog
    typedef enum {
        EWD_STATE_NORMAL = 0,      // Operação normal
        EWD_STATE_FAULT = 1,       // Falha detectada (hardware travado)
        EWD_STATE_RESET_PENDING = 3 // Reset agendado
    } EngineWatchdogState_t;
    
    uint8_t getState() const { return _state; }
    uint32_t getTimeSinceKick() const { return millisDiff(millis(), _lastKick); }
    bool isInjectorStuck() const { return _injectorStuck; }
    bool isCoilStuck() const { return _coilStuck; }
    
    // Verificação manual de hardware crítico (pode ser chamado de ISRs)
    void reportInjectorStuck(uint8_t injectorNum);
    void reportCoilStuck(uint8_t coilNum);
    
    // Verifica se é seguro resetar
    bool isSafeToReset() const;

private:
    // Métodos privados
    void _checkInjectorStuck();
    void _checkCoilStuck();
    void _emergencyDisableInjector(uint8_t injectorNum);
    void _emergencyDisableCoil(uint8_t coilNum);
    void _emergencyDisableAllInjectors();
    void _emergencyDisableAllCoils();
    void _disableFuelPump();
    void _disableFan();
    void _safeSystemReset();
    void _saveCrashInfo();
    void _logEvent(uint8_t reason);
    uint16_t _getInjectorPW(uint8_t num);
    bool _isCoilCharging(uint8_t num);
    
    // Estado
    uint8_t _state;
    uint32_t _lastKick;
    uint8_t _faultCount;
    bool _injectorStuck;
    bool _coilStuck;
    uint8_t _injectorStuckNum;
    uint8_t _coilStuckNum;
    uint32_t _injOpenStart[INJ_CHANNELS];
    uint32_t _coilChargeStart[IGN_CHANNELS];
    uint16_t _resetCount;
    uint8_t _lastResetReason;
    
    // Configurações de tempo (MUITO AGRESSIVAS)
    static constexpr uint32_t INJECTOR_STUCK_TIMEOUT_US = 100000UL;  // 100ms - injetor aberto
    static constexpr uint32_t COIL_STUCK_TIMEOUT_US = 10000UL;       // 10ms - bobina ligada
    static constexpr uint32_t MAIN_LOOP_TIMEOUT_MS = 500;            // 500ms - main loop hang (increased for serial comms)
};

// Instância global
extern EngineWatchdog engineWatchdog;

#endif // ENGINE_WATCHDOG_H