#ifndef HALTECH_CAN_HANDLER_H
#define HALTECH_CAN_HANDLER_H

#include <Arduino.h>
#include <driver/can.h>
#include "haltech_can_ids.h"
#include "dwin_protocol.h"

// Pin definitions for CAN
#define CAN_TX_PIN      5
#define CAN_RX_PIN      4

class HaltechCANHandler {
public:
    HaltechCANHandler(DWINProtocol& dwin) : _dwin(dwin) {}
    
    void begin() {
        twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)CAN_TX_PIN, (gpio_num_t)CAN_RX_PIN, TWAI_MODE_NORMAL);
        g_config.tx_queue_len = 10;
        g_config.rx_queue_len = 10;
        g_config.alerts_enabled = TWAI_ALERT_NONE;
        
        twai_timing_config_t t_config = TWAI_TIMING_CONFIG_500KBITS();
        twai_filter_config_t f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();
        
        ESP_ERROR_CHECK(twai_driver_install(&g_config, &t_config, &f_config));
        ESP_ERROR_CHECK(twai_start());
        _lastBroadcast = 0;
        _lastTripUpdate = 0;
    }
    
    void process() {
        twai_message_t msg;
        if (twai_receive(&msg, pdMS_TO_TICKS(1)) == ESP_OK) {
            handleCANMessage(msg.identifier, msg.data, msg.data_length_code);
        }
    }
    
    uint32_t getLastBroadcast() const { return _lastBroadcast; }
    
    // ==================== Tuning Command Functions ====================
    
    // VE Table: Set value at RPM/Load with bilinear interpolation
    void setVE(uint8_t table, uint16_t rpm, uint16_t load, uint16_t value, bool interp = true) {
        sendCANCommand(CAN_HALTECH_CMD_VE, table, rpm, load, value, interp);
    }
    
    // Ignition Table: Set value at RPM/Load with bilinear interpolation
    void setIgn(uint8_t table, uint16_t rpm, uint16_t load, int16_t value, bool interp = true) {
        sendCANCommand(CAN_HALTECH_CMD_IGN, table, rpm, load, value, interp);
    }
    
    // Increment/Decrement cell value
    void incCell(uint8_t tableType, uint16_t rpm, uint16_t load, int16_t amount, bool interp = true) {
        sendCANCommand(CAN_HALTECH_CMD_INC, tableType, rpm, load, amount, interp);
    }
    
    // Flex Fuel Manual: Set ethanol percentage (overrides sensor)
    void setFlexManual(uint8_t ethanolPct) {
        twai_message_t msg = {0};
        msg.identifier = CAN_HALTECH_CMD_FLEX;
        msg.data_length_code = 8;
        msg.data[0] = 0x01;  // Manual mode
        msg.data[1] = ethanolPct;
        for (int i = 2; i < 8; i++) msg.data[i] = 0x00;
        twai_transmit(&msg, pdMS_TO_TICKS(10));
    }
    
    void setFlexAuto() {
        twai_message_t msg = {0};
        msg.identifier = CAN_HALTECH_CMD_FLEX;
        msg.data_length_code = 8;
        msg.data[0] = 0x00;  // Auto mode
        for (int i = 1; i < 8; i++) msg.data[i] = 0x00;
        twai_transmit(&msg, pdMS_TO_TICKS(10));
    }
    
    // IAC Stepper: Set position for CLT bin (RAM only)
    void setIACPosition(uint8_t bin, int16_t position, bool relative = false) {
        twai_message_t msg = {0};
        msg.identifier = CAN_HALTECH_CMD_IAC;
        msg.data_length_code = 8;
        msg.data[0] = bin;
        msg.data[1] = position >> 8;
        msg.data[2] = position & 0xFF;
        msg.data[3] = relative ? 0x01 : 0x00;
        for (int i = 4; i < 8; i++) msg.data[i] = 0x00;
        twai_transmit(&msg, pdMS_TO_TICKS(10));
    }
    
    // IAC Stepper: Save RAM positions to EEPROM
    void saveIAC() {
        twai_message_t msg = {0};
        msg.identifier = CAN_HALTECH_CMD_IAC_SAVE;
        msg.data_length_code = 8;
        msg.data[0] = 0xAA;  // Confirmation
        for (int i = 1; i < 8; i++) msg.data[i] = 0x00;
        twai_transmit(&msg, pdMS_TO_TICKS(10));
    }
    
    // Read table value at RPM/Load (interpolated or exact)
    void readTable(uint8_t tableType, uint16_t rpm, uint16_t load, bool interp = true) {
        twai_message_t msg = {0};
        msg.identifier = CAN_HALTECH_CMD_READ;
        msg.data_length_code = 8;
        msg.data[0] = tableType;
        msg.data[1] = rpm >> 8;
        msg.data[2] = rpm & 0xFF;
        msg.data[3] = load >> 8;
        msg.data[4] = load & 0xFF;
        msg.data[5] = interp ? 0x01 : 0x00;
        msg.data[6] = 0x00;
        msg.data[7] = 0x00;
        twai_transmit(&msg, pdMS_TO_TICKS(10));
    }

    // VE Tables: Save RAM changes to EEPROM (requires 0xAA confirm)
    void saveVETables() {
        twai_message_t msg = {0};
        msg.identifier = CAN_HALTECH_CMD_VE_SAVE;
        msg.data_length_code = 8;
        msg.data[0] = 0xAA;  // Confirmation
        for (int i = 1; i < 8; i++) msg.data[i] = 0x00;
        twai_transmit(&msg, pdMS_TO_TICKS(10));
    }

    // Ign Tables: Save RAM changes to EEPROM (requires 0xAA confirm)
    void saveIgnTables() {
        twai_message_t msg = {0};
        msg.identifier = CAN_HALTECH_CMD_IGN_SAVE;
        msg.data_length_code = 8;
        msg.data[0] = 0xAA;  // Confirmation
        for (int i = 1; i < 8; i++) msg.data[i] = 0x00;
        twai_transmit(&msg, pdMS_TO_TICKS(10));
    }

    // VE Tables: Discard RAM changes, reload from EEPROM (requires 0xAA confirm)
    void discardVETables() {
        twai_message_t msg = {0};
        msg.identifier = CAN_HALTECH_CMD_VE_DISCARD;
        msg.data_length_code = 8;
        msg.data[0] = 0xAA;  // Confirmation
        for (int i = 1; i < 8; i++) msg.data[i] = 0x00;
        twai_transmit(&msg, pdMS_TO_TICKS(10));
    }

    // Ign Tables: Discard RAM changes, reload from EEPROM (requires 0xAA confirm)
    void discardIgnTables() {
        twai_message_t msg = {0};
        msg.identifier = CAN_HALTECH_CMD_IGN_DISCARD;
        msg.data_length_code = 8;
        msg.data[0] = 0xAA;  // Confirmation
        for (int i = 1; i < 8; i++) msg.data[i] = 0x00;
        twai_transmit(&msg, pdMS_TO_TICKS(10));
    }
    
    // Convenience: Increment by common amounts
    void incVE(uint16_t rpm, uint16_t load, int8_t steps, bool interp = true) {
        incCell(0, rpm, load, steps, interp);
    }
    
    void decVE(uint16_t rpm, uint16_t load, int8_t steps, bool interp = true) {
        incCell(0, rpm, load, -steps, interp);
    }
    
    void incIgn(uint16_t rpm, uint16_t load, int8_t steps, bool interp = true) {
        incCell(2, rpm, load, steps, interp);
    }
    
    void decIgn(uint16_t rpm, uint16_t load, int8_t steps, bool interp = true) {
        incCell(2, rpm, load, -steps, interp);
    }

private:
    DWINProtocol& _dwin;
    
    void handleCANMessage(uint32_t id, uint8_t* data, uint8_t len) {
        switch (id) {
            // Broadcast messages
            case CAN_HALTECH_DATA1: handleData1(data, len); break;
            case CAN_HALTECH_DATA2: handleData2(data, len); break;
            case CAN_HALTECH_DATA3: handleData3(data, len); break;
            case CAN_HALTECH_PW:    handlePW(data, len); break;
            case CAN_HALTECH_LAMBDA: handleLambda(data, len); break;
            case CAN_HALTECH_VSS:   handleVSS(data, len); break;
            case CAN_HALTECH_DATA4: handleData4(data, len); break;
            case CAN_HALTECH_DATA5: handleData5(data, len); break;
            case CAN_HALTECH_TRIP:  handleTrip(data, len); break;
            
            // Tuning responses
            case CAN_HALTECH_RSP_VE:   handleRspVE(data, len); break;
            case CAN_HALTECH_RSP_IGN:  handleRspIgn(data, len); break;
            case CAN_HALTECH_RSP_INC:  handleRspInc(data, len); break;
            case CAN_HALTECH_RSP_FLEX: handleRspFlex(data, len); break;
            case CAN_HALTECH_RSP_IAC:  handleRspIAC(data, len); break;
            case CAN_HALTECH_RSP_TABLE: handleRspTable(data, len); break;
        }
    }
    
    // ==================== Broadcast Handlers ====================
    
    void handleData1(uint8_t* data, uint8_t len) {
        // 0x360: RPM, MAP, TPS, Coolant Press (50Hz)
        if (len >= 8) {
            uint16_t rpm = (data[0] | (data[1] << 8)) / 4;      // RPM = raw / 4
            uint16_t map = (data[2] | (data[3] << 8)) / 10;     // MAP = raw / 10 kPa
            uint16_t tps = (data[4] | (data[5] << 8)) / 5;      // TPS = raw / 5 (0.1%)
            
            _dwin.updateRPM(rpm);
            _currentMAP = map;
            _currentTPS = tps;
        }
    }
    
    void handleData2(uint8_t* data, uint8_t len) {
        // 0x361: Fuel Press, Oil Press, Load, Wastegate (50Hz)
        if (len >= 8) {
            uint16_t fuelPress_kPa_x10 = data[0] | (data[1] << 8);
            uint16_t oilPress_kPa_x10 = data[2] | (data[3] << 8);
            uint16_t fuelLoad = data[4] | (data[5] << 8);
            
            // Convert kPa*10 to PSI for DWIN
            uint16_t fuelPSI = fuelPress_kPa_x10 / 6.895f;
            uint16_t oilPSI = oilPress_kPa_x10 / 6.895f;
            
            _dwin.updateFuelPressure(fuelPSI);
            _dwin.updateOilPressure(oilPSI);
        }
    }
    
    void handleData3(uint8_t* data, uint8_t len) {
        // 0x362: Advance, INJ Duty (50Hz)
        if (len >= 8) {
            uint16_t duty = data[0] | (data[1] << 8);
            int16_t advance = (int16_t)(data[2] | (data[3] << 8)) / 10; // deg x10
            _currentAdvance = advance;
        }
    }
    
    void handlePW(uint8_t* data, uint8_t len) {
        // 0x364: Pulsewidth 1-4 (50Hz)
        if (len >= 8) {
            _pw1 = data[0] | (data[1] << 8);
            _pw2 = data[2] | (data[3] << 8);
            _pw3 = data[4] | (data[5] << 8);
            _pw4 = data[6] | (data[7] << 8);
        }
    }
    
    void handleLambda(uint8_t* data, uint8_t len) {
        // 0x368: Lambda 1-4 (20Hz)
        if (len >= 8) {
            uint16_t lambda1 = data[0] | (data[1] << 8);
            uint16_t lambda2 = data[2] | (data[3] << 8);
            _dwin.updateLambda(lambda1);
        }
    }
    
    void handleVSS(uint8_t* data, uint8_t len) {
        // 0x370: VSS, Gear, VVT (20Hz)
        if (len >= 8) {
            uint16_t vss = (data[0] | (data[1] << 8)) / 10;  // km/h x10
            uint8_t gear = data[3];
            _dwin.updateSpeed(vss);
            _dwin.updateGear(gear);
        }
    }
    
    void handleData4(uint8_t* data, uint8_t len) {
        // 0x372: Baro, Battery, Target Boost (10Hz)
        if (len >= 8) {
            uint16_t battery = data[1];  // Battery x10
            uint16_t boostTarget = (data[4] | (data[5] << 8)) / 10; // kPa x10
            uint16_t baro = (data[6] | (data[7] << 8)) / 10;        // kPa x10
            
            _dwin.updateBatteryVoltage(battery);
            _currentBaro = baro;
            _currentBoostTarget = boostTarget;
        }
    }
    
    void handleData5(uint8_t* data, uint8_t len) {
        // 0x3E0: IAT, CLT, Fuel Temp, Oil Temp (10Hz)
        if (len >= 8) {
            int16_t clt = (int16_t)(data[0] | (data[1] << 8)) / 10 - 273; // Kelvin to C
            int16_t iat = (int16_t)(data[2] | (data[3] << 8)) / 10 - 273;
            
            // DWIN expects icon index = temp - 60 (for 60-120°C range)
            _dwin.updateCoolantTemp(clt);
        }
    }
    
    void handleTrip(uint8_t* data, uint8_t len) {
        // 0x3E8: Trip, Fuel, Consumption (1Hz) - Updated units
        // Speeduino now sends: trip(dam), fuel(ml), avg(km/L*100), inst(km/L*100)
        if (len >= 8) {
            uint16_t tripDam = data[0] | (data[1] << 8);          // dam (10m units)
            uint16_t fuelMl = data[2] | (data[3] << 8);           // ml
            uint16_t avgCons = data[4] | (data[5] << 8);          // km/L x100
            uint16_t instCons = data[6] | (data[7] << 8);         // km/L x100
            
            _dwin.updateOdometer(tripDam * 10);   // Trip odometer in meters (1 dam = 10m)
            _dwin.updateTrip(fuelMl / 100);       // Trip fuel in 0.1L (100 ml = 0.1L)
            _dwin.updateAvgConsumption(avgCons / 10);   // Convert x100 to x10
            _dwin.updateInstantConsumption(instCons / 10);
        }
    }
    
    // ==================== Response Handlers ====================
    
    void handleRspVE(uint8_t* data, uint8_t len) {
        // 0x481: VE Table response
        // Can be used to confirm write or show current value
    }
    
    void handleRspIgn(uint8_t* data, uint8_t len) {
        // 0x482: Ignition Table response
    }
    
    void handleRspInc(uint8_t* data, uint8_t len) {
        // 0x483: Increment response
    }
    
    void handleRspFlex(uint8_t* data, uint8_t len) {
        // 0x484: Flex Fuel response
        if (len >= 2) {
            _currentEthanolPct = data[1];
        }
    }
    
    void handleRspIAC(uint8_t* data, uint8_t len) {
        // 0x485: IAC Stepper response
    }
    
    void handleRspTable(uint8_t* data, uint8_t len) {
        // 0x487: Table read response
        if (len >= 8) {
            uint16_t value = data[5] | (data[6] << 8);
            // Could display on DWIN or log
        }
    }

    // ==================== Helper Functions ====================
    
    void sendCANCommand(uint32_t id, uint8_t byte0, uint16_t rpm, uint16_t load, uint16_t value, bool interp) {
        twai_message_t msg = {0};
        msg.identifier = id;
        msg.data_length_code = 8;
        msg.data[0] = byte0;
        msg.data[1] = rpm >> 8;
        msg.data[2] = rpm & 0xFF;
        msg.data[3] = load >> 8;
        msg.data[4] = load & 0xFF;
        msg.data[5] = value >> 8;
        msg.data[6] = value & 0xFF;
        msg.data[7] = interp ? 0x01 : 0x00;
        twai_transmit(&msg, pdMS_TO_TICKS(10));
    }

    // ==================== State ====================
    uint16_t _currentMAP = 0;
    uint16_t _currentTPS = 0;
    int16_t _currentAdvance = 0;
    uint16_t _currentBaro = 0;
    uint16_t _currentBoostTarget = 0;
    uint8_t _currentEthanolPct = 0;
    uint16_t _pw1 = 0, _pw2 = 0, _pw3 = 0, _pw4 = 0;
    uint32_t _lastBroadcast = 0;
    uint32_t _lastTripUpdate = 0;
};

#endif // HALTECH_CAN_HANDLER_H