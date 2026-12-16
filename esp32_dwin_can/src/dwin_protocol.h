#ifndef DWIN_PROTOCOL_H
#define DWIN_PROTOCOL_H

#include <Arduino.h>
#include "haltech_can_ids.h"

class DWINProtocol {
public:
    DWINProtocol(HardwareSerial& serial) : _serial(serial) {}
    
    void begin(uint32_t baud = 115200) {
        _serial.begin(baud);
    }
    
    // Write single 16-bit value to VP
    void writeVP(uint16_t vp, uint16_t value) {
        uint8_t frame[8] = {
            DGUS_HEADER_1, DGUS_HEADER_2,
            0x05,           // LEN = 3 + 2*1 = 5
            DGUS_CMD_WRITE_VAR,
            (uint8_t)(vp >> 8), (uint8_t)(vp & 0xFF),
            (uint8_t)(value >> 8), (uint8_t)(value & 0xFF)
        };
        _serial.write(frame, 8);
    }
    
    // Write 32-bit value (2 VPs consecutive)
    void writeVP32(uint16_t vp_lo, uint32_t value) {
        uint8_t frame[10] = {
            DGUS_HEADER_1, DGUS_HEADER_2,
            0x07,           // LEN = 3 + 2*2 = 7
            DGUS_CMD_WRITE_VAR,
            (uint8_t)(vp_lo >> 8), (uint8_t)(vp_lo & 0xFF),
            (uint8_t)(value >> 24), (uint8_t)(value >> 16),
            (uint8_t)(value >> 8),  (uint8_t)(value & 0xFF)
        };
        // Note: DWIN uses big-endian for multi-word writes
        // First VP gets high word, VP+1 gets low word
        _serial.write(frame, 10);
    }
    
    // Write icon index (0-255)
    void writeIcon(uint16_t vp, uint8_t iconIndex) {
        writeVP(vp, iconIndex);
    }
    
    // Write string to VP (for text displays)
    void writeString(uint16_t vp, const char* str, uint8_t maxLen = 20) {
        uint8_t len = strlen(str);
        if (len > maxLen) len = maxLen;
        
        uint8_t frame[3 + 2 + 2*len]; // header + VP + len bytes
        frame[0] = DGUS_HEADER_1;
        frame[1] = DGUS_HEADER_2;
        frame[2] = 3 + len;  // LEN
        frame[3] = DGUS_CMD_WRITE_VAR;
        frame[4] = (uint8_t)(vp >> 8);
        frame[5] = (uint8_t)(vp & 0xFF);
        
        for (uint8_t i = 0; i < len; i++) {
            frame[6 + 2*i] = 0x00;           // High byte (ASCII)
            frame[6 + 2*i + 1] = str[i];     // Low byte
        }
        _serial.write(frame, 6 + 2*len);
    }
    
    // Read VP value (request)
    void readVP(uint16_t vp) {
        uint8_t frame[7] = {
            DGUS_HEADER_1, DGUS_HEADER_2,
            0x04,           // LEN = 3 + 1 = 4
            DGUS_CMD_READ_VAR,
            (uint8_t)(vp >> 8), (uint8_t)(vp & 0xFF),
            0x01            // Number of words to read
        };
        _serial.write(frame, 7);
    }
    
    // Process incoming DWIN data (call in loop)
    void process() {
        while (_serial.available() >= 3) {
            if (_serial.peek() == DGUS_HEADER_1) {
                uint8_t b1 = _serial.read();
                uint8_t b2 = _serial.read();
                if (b2 == DGUS_HEADER_2) {
                    uint8_t len = _serial.read();
                    if (_serial.available() >= len) {
                        uint8_t cmd = _serial.read();
                        if (cmd == DGUS_CMD_READ_VAR) {
                            // Response to read request
                            uint16_t vp = (_serial.read() << 8) | _serial.read();
                            uint8_t nWords = _serial.read();
                            // Process response...
                        } else if (cmd == 0x82) {
                            // Touch/key press event
                            uint16_t vp = (_serial.read() << 8) | _serial.read();
                            // Handle touch event
                        }
                        // Consume remaining bytes
                        for (uint8_t i = 0; i < len - 2; i++) _serial.read();
                    }
                }
            } else {
                _serial.read(); // Sync
            }
        }
    }
    
    // Convenience functions for common display updates
    void updateRPM(uint16_t rpm) {
        uint16_t icon = rpm / 25;
        if (icon > 240) icon = 240;
        writeIcon(VP_RPM_ICONE, icon);
    }
    
    void updateSpeed(uint16_t speed) {
        if (speed > 160) speed = 160;
        writeIcon(VP_VEL_ICONE, speed);
        writeVP(VP_VEL_VALOR, speed);
    }
    
    void updateCoolantTemp(int16_t tempC) {
        int16_t icon = tempC - 60; // 0-60 range for 60-120°C
        if (icon < 0) icon = 0;
        if (icon > 60) icon = 60;
        writeIcon(VP_TEMP_ICONE, icon);
    }
    
    void updateBatteryVoltage(uint16_t voltage_x10) {
        writeVP(VP_BATERIA_V, voltage_x10);
    }
    
    void updateLambda(uint16_t lambda_x100) {
        writeVP(VP_LAMBDA, lambda_x100);
    }
    
    void updateOilPressure(uint16_t psi) {
        uint16_t bar_x10 = (uint16_t)(psi * 6.895f); // PSI to bar x10
        writeVP(VP_PRESSAO_OLEO, bar_x10);
    }
    
    void updateFuelPressure(uint16_t psi) {
        uint16_t bar_x10 = (uint16_t)(psi * 6.895f);
        writeVP(VP_PRESSAO_COMB, bar_x10);
    }
    
    void updateFuelLevel(uint8_t percent) {
        if (percent > 100) percent = 100;
        writeIcon(VP_COMBUSTIVEL_ICONE, percent);
    }
    
    void updateGear(uint8_t gear) {
        // 0=N, 1-6=marchas, 7=R
        if (gear > 7) gear = 0;
        writeIcon(VP_MARCHA_ICONE, gear);
    }
    
    void updateInstantConsumption(uint16_t kmL_x10) {
        writeVP(VP_CONSUMO_INST, kmL_x10);
    }
    
    void updateAvgConsumption(uint16_t kmL_x10) {
        writeVP(VP_CONSUMO_MEDIO, kmL_x10);
    }
    
    void updateOdometer(uint32_t km) {
        writeVP32(VP_ODOMETRO_LO, km);
    }
    
    void updateTrip(uint32_t km_x10) {
        writeVP32(VP_TRIP_LO, km_x10);
    }
    

    
    void updateIndicators(uint8_t indicators) {
        // Bit 0: pisca esq, 1: óleo, 2: fluido freio, 3: alternador, 4: injeção
        writeIcon(VP_IND_PISCA_ESQ, (indicators >> 0) & 1);
        writeIcon(VP_IND_OLEO, (indicators >> 1) & 1);
        writeIcon(VP_IND_FLUIDO_FREIO, (indicators >> 2) & 1);
        writeIcon(VP_IND_ALTERNADOR, (indicators >> 3) & 1);
        writeIcon(VP_IND_INJECAO, (indicators >> 4) & 1);
    }
    
    void updateRightIndicators(uint8_t indicators) {
        // Bit 0: lanterna, 1: farol alto, 2: freio, 3: pisca dir
        writeIcon(VP_IND_LANTERNA, (indicators >> 0) & 1);
        writeIcon(VP_IND_FAROL_ALTO, (indicators >> 1) & 1);
        writeIcon(VP_IND_FREIO, (indicators >> 2) & 1);
        writeIcon(VP_IND_PISCA_DIR, (indicators >> 3) & 1);
    }

private:
    HardwareSerial& _serial;
};

#endif // DWIN_PROTOCOL_H