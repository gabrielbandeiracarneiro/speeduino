#include "engine_watchdog.h"
#include "globals.h"
#include "init.h"
#include "storage.h"
#include "scheduledIO.h"
#include "scheduler.h"
#include "auxiliaries.h"
#include "safe_time.h"
#include "comms_CAN.h"

#if defined(ARDUINO_ARCH_AVR)
    #include <avr/wdt.h>
    #include <avr/eeprom.h>
#elif defined(STM32_CORE_VERSION) || defined(ARDUINO_ARCH_STM32)
    // Use STM32 built-in EEPROM (already declared in board_stm32_official.h)
    extern InternalSTM32F4_EEPROM_Class EEPROM;
#elif defined(ARDUINO_ARCH_ESP32)
    #include <EEPROM.h>
#endif

EngineWatchdog engineWatchdog;

EngineWatchdog::EngineWatchdog() : _state(0), _lastKick(0), _faultCount(0), _injectorStuck(false), _coilStuck(false), _injectorStuckNum(0), _coilStuckNum(0), _resetCount(0), _lastResetReason(0) {
    for (uint8_t i = 0; i < INJ_CHANNELS; i++) _injOpenStart[i] = 0;
    for (uint8_t i = 0; i < IGN_CHANNELS; i++) _coilChargeStart[i] = 0;
}

void EngineWatchdog::begin(uint32_t loopTimeoutMs) {
    (void)loopTimeoutMs; // stored in _timeoutMs if needed
    _lastKick = millis();
    _state = 0; // EWD_STATE_NORMAL
    _faultCount = 0;
    _injectorStuck = false;
    _coilStuck = false;
    _injectorStuckNum = 0;
    _coilStuckNum = 0;
    for (uint8_t i = 0; i < INJ_CHANNELS; i++) _injOpenStart[i] = 0;
    for (uint8_t i = 0; i < IGN_CHANNELS; i++) _coilChargeStart[i] = 0;
}

void EngineWatchdog::kick() {
    _lastKick = millis();
    
    // Se estava em fault, volta ao normal
    if (_state == 2) { // EWD_STATE_FAULT
        _state = 0; // EWD_STATE_NORMAL
        _faultCount = 0;
    }
}

void EngineWatchdog::update() {
    uint32_t now = millis();
    (void)now; // unused in some build configs
    
    // MONITORAMENTO ESPECÍFICO DE HARDWARE CRÍTICO
    _checkInjectorStuck();
    _checkCoilStuck();
    
    switch (_state) {
        case 0: // EWD_STATE_NORMAL
            if (millisDiff(now, _lastKick) > MAIN_LOOP_TIMEOUT_MS) {
                // Main loop travou - mesmo com motor rodando!
                _state = 2; // EWD_STATE_FAULT
                _faultCount = 0;
                _logEvent(3); // EWD_RESET_MAIN_LOOP_HANG
            }
            break;
            
        case 2: // EWD_STATE_FAULT
            _faultCount++;
            if (_faultCount >= 3) {
                // 3 falhas consecutivas = reset seguro
                _state = 3; // EWD_STATE_RESET_PENDING
            }
            break;
            
        case 3: // EWD_STATE_RESET_PENDING
            _safeSystemReset();
            break;
    }
}

void EngineWatchdog::forceSafeReset(uint8_t reason) {
    _state = 3; // EWD_STATE_RESET_PENDING
    _logEvent(reason);
}

void EngineWatchdog::reportInjectorStuck(uint8_t injectorNum) { _injectorStuck = true; _injectorStuckNum = injectorNum; }
void EngineWatchdog::reportCoilStuck(uint8_t coilNum) { _coilStuck = true; _coilStuckNum = coilNum; }

bool EngineWatchdog::isSafeToReset() const {
    return (currentStatus.RPM == 0) || (_state == 2); // EWD_STATE_FAULT
}

void EngineWatchdog::_checkInjectorStuck() {
    for (uint8_t i = 0; i < INJ_CHANNELS; i++) {
        uint16_t pw = _getInjectorPW(i);
        if (pw > 0) {
            uint32_t now = micros();
            if (!_injOpenStart[i]) {
                _injOpenStart[i] = now;
            } else if (microsDiff(now, _injOpenStart[i]) > INJECTOR_STUCK_TIMEOUT_US) { // 100ms
                if (!_injectorStuck) {
                    _injectorStuck = true;
                    _injectorStuckNum = i;
                    _emergencyDisableInjector(i);
                    _logEvent(1); // EWD_RESET_INJECTOR_STUCK
                }
            }
        } else {
            _injOpenStart[i] = 0;
        }
    }
}

void EngineWatchdog::_checkCoilStuck() {
    for (uint8_t i = 0; i < IGN_CHANNELS; i++) {
        if (_isCoilCharging(i)) {
            uint32_t now = micros();
            if (!_coilChargeStart[i]) {
                _coilChargeStart[i] = now;
            } else if (microsDiff(now, _coilChargeStart[i]) > COIL_STUCK_TIMEOUT_US) { // 10ms
                if (!_coilStuck) {
                    _coilStuck = true;
                    _coilStuckNum = i;
                    _emergencyDisableCoil(i);
                    _logEvent(2); // EWD_RESET_COIL_STUCK
                }
            }
        } else {
            _coilChargeStart[i] = 0;
        }
    }
}

void EngineWatchdog::_emergencyDisableInjector(uint8_t injectorNum) {
    switch(injectorNum) {
        case 0: closeInjector1(); break;
        case 1: closeInjector2(); break;
        case 2: closeInjector3(); break;
        case 3: closeInjector4(); break;
        #if INJ_CHANNELS >= 5
        case 4: closeInjector5(); break;
        #endif
        #if INJ_CHANNELS >= 6
        case 5: closeInjector6(); break;
        #endif
        #if INJ_CHANNELS >= 7
        case 6: closeInjector7(); break;
        #endif
        #if INJ_CHANNELS >= 8
        case 7: closeInjector8(); break;
        #endif
    }
    BIT_CLEAR(fuelChannelsOn, injectorNum);
}

void EngineWatchdog::_emergencyDisableCoil(uint8_t coilNum) {
    switch(coilNum) {
        case 0: disablePendingIgnSchedule(0); break;
        case 1: disablePendingIgnSchedule(1); break;
        case 2: disablePendingIgnSchedule(2); break;
        case 3: disablePendingIgnSchedule(3); break;
        #if IGN_CHANNELS >= 5
        case 4: disablePendingIgnSchedule(4); break;
        #endif
        #if IGN_CHANNELS >= 6
        case 5: disablePendingIgnSchedule(5); break;
        #endif
        #if IGN_CHANNELS >= 7
        case 6: disablePendingIgnSchedule(6); break;
        #endif
        #if IGN_CHANNELS >= 8
        case 7: disablePendingIgnSchedule(7); break;
        #endif
    }
    BIT_CLEAR(ignitionChannelsOn, coilNum);
}

void EngineWatchdog::_emergencyDisableAllInjectors() {
    for (uint8_t i = 0; i < INJ_CHANNELS; i++) {
        _emergencyDisableInjector(i);
    }
    fuelChannelsOn = 0;
}

void EngineWatchdog::_emergencyDisableAllCoils() {
    for (uint8_t i = 0; i < IGN_CHANNELS; i++) {
        _emergencyDisableCoil(i);
    }
    ignitionChannelsOn = 0;
}

void EngineWatchdog::_disableFuelPump() {
    FUEL_PUMP_OFF();
    currentStatus.fuelPumpOn = false;
}

void EngineWatchdog::_disableFan() {
    FAN_OFF();
}

void EngineWatchdog::_safeSystemReset() {
    // 1. DESLIGA SAÍDAS CRÍTICAS ANTES DE TUDO
    _emergencyDisableAllInjectors();
    _emergencyDisableAllCoils();
    _disableFuelPump();
    _disableFan();
    
    // 2. Salva estado crítico
    _saveCrashInfo();
    
    // 3. Reset via software (não watchdog hardware)
    #if defined(ARDUINO_ARCH_AVR)
        #include <avr/wdt.h>
        wdt_enable(WDTO_15MS);
        while(1);
    #elif defined(ARDUINO_ARCH_SAMD) || defined(ARDUINO_ARCH_SAM)
        NVIC_SystemReset();
    #elif defined(STM32_CORE_VERSION) || defined(ARDUINO_ARCH_STM32)
        NVIC_SystemReset();
    #elif defined(ARDUINO_ARCH_TEENSY) || defined(TEENSYDUINO)
        SCB_AIRCR = 0x05FA0004;
    #elif defined(ARDUINO_ARCH_ESP32)
        esp_restart();
    #else
        NVIC_SystemReset();
    #endif
}

void EngineWatchdog::_saveCrashInfo() {
    struct CrashInfo {
        uint32_t magic;
        uint32_t resetReason;
        uint32_t rpm;
        uint32_t microsAtCrash;
        uint32_t freeRam;
        uint16_t loopTimeUs;
        uint8_t engineState;
        uint8_t protectStatus;
        uint32_t lastKickTime;
        uint8_t faultCount;
        uint8_t injectorStuckNum;
        uint8_t coilStuckNum;
    };
    
    struct CrashInfo info;
    info.magic = 0xDEADBEEF;
    info.resetReason = _injectorStuck ? 1 : (_coilStuck ? 2 : 0);
    info.rpm = currentStatus.RPM;
    info.microsAtCrash = micros();
    info.freeRam = freeRam();
    info.engineState = currentStatus.engine;
    info.protectStatus = currentStatus.engineProtectStatus;
    info.lastKickTime = _lastKick;
    info.faultCount = _faultCount;
    info.injectorStuckNum = _injectorStuckNum;
    info.coilStuckNum = _coilStuckNum;
    
    // TODO: Salva na EEPROM/Flash específica da plataforma
    (void)info; // avoid unused warning until EEPROM save implemented
}

void EngineWatchdog::_logEvent(uint8_t reason) {
    // Envia via Serial
    Serial.print("EWD_EVENT: ");
    Serial.print("reason=");
    Serial.print(reason);
    Serial.print(", rpm=");
    Serial.print(currentStatus.RPM);
    Serial.print(", injectorStuck=");
    Serial.print(_injectorStuck);
    Serial.print(", coilStuck=");
    Serial.println(_coilStuck);
    
    // Envia via CAN (usa outMsg global como o resto do código)
    #if defined(NATIVE_CAN_AVAILABLE)
        outMsg.id = 0x7E0;
        outMsg.len = 8;
        outMsg.flags.extended = 0;
        outMsg.buf[0] = 0x01;
        outMsg.buf[1] = _injectorStuck ? 1 : 0;
        outMsg.buf[1] |= (_coilStuck ? 2 : 0);
        outMsg.buf[2] = _injectorStuckNum;
        outMsg.buf[3] = _coilStuckNum;
        outMsg.buf[4] = currentStatus.RPM >> 8;
        outMsg.buf[5] = currentStatus.RPM & 0xFF;
        outMsg.buf[6] = _injectorStuck ? 1 : 0;
        outMsg.buf[6] |= (_coilStuck ? 2 : 0);
        outMsg.buf[7] = _resetCount;
        CAN_write();
    #endif
}

uint16_t EngineWatchdog::_getInjectorPW(uint8_t num) {
    switch(num) {
        case 0: return currentStatus.PW1;
        case 1: return currentStatus.PW2;
        case 2: return currentStatus.PW3;
        case 3: return currentStatus.PW4;
        #if INJ_CHANNELS >= 5
        case 4: return currentStatus.PW5;
        #endif
        #if INJ_CHANNELS >= 6
        case 5: return currentStatus.PW6;
        #endif
        #if INJ_CHANNELS >= 7
        case 6: return currentStatus.PW7;
        #endif
        #if INJ_CHANNELS >= 8
        case 7: return currentStatus.PW8;
        #endif
        default: return 0;
    }
}

bool EngineWatchdog::_isCoilCharging(uint8_t num) {
    return BIT_CHECK(ignitionChannelsOn, num);
}