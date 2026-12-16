# Speeduino CAN Bus - Haltech Protocol Documentation

## Overview

This document describes the CAN bus implementation in Speeduino when **Haltech protocol** is selected. The protocol is compatible with Haltech ECUs and dashboards (IC-7, CAN dash displays, etc.).

**Default CAN Speed:** 1 Mbps (configurable)
**Addressing:** 11-bit Standard ID
**Endianness:** Big Endian (Motorola) - High byte first

---

## Broadcast Messages (ECU → Dash/Logger)

All broadcast messages are transmitted automatically at fixed intervals.

### 0x360 - CAN_HALTECH_DATA1 (50 Hz)
**Engine Core Data 1**

| Byte | Bits | Parameter | Unit | Scale | Formula | Range |
|------|------|-----------|------|-------|---------|-------|
| 0-1 | 15:0 | RPM | rpm | 1 | `RPM = (buf[0]<<8 \| buf[1])` | 0-65535 |
| 2-3 | 15:0 | MAP | kPa | 0.1 | `MAP = (buf[2]<<8 \| buf[3]) * 0.1` | 0-6553.5 |
| 4-5 | 15:0 | TPS | % | 0.1 | `TPS = (buf[4]<<8 \| buf[5]) * 0.1` | 0-100 |
| 6-7 | 15:0 | Coolant Pressure | kPa | 0.1 | Not implemented (always 0) | - |

**Notes:** 
- TPS internally uses 0.5% increments, multiplied by 5 for 0.1% resolution
- Coolant pressure reserved for future use

---

### 0x361 - CAN_HALTECH_DATA2 (50 Hz)
**Engine Core Data 2**

| Byte | Bits | Parameter | Unit | Scale | Formula | Range |
|------|------|-----------|------|-------|---------|-------|
| 0-1 | 15:0 | Fuel Pressure | kPa | 0.1 | `kPa = (buf[0]<<8 \| buf[1]) * 0.1` | 0-6553.5 |
| 2-3 | 15:0 | Oil Pressure | kPa | 0.1 | `kPa = (buf[2]<<8 \| buf[3]) * 0.1` | 0-6553.5 |
| 4-5 | 15:0 | Fuel Load | % | 0.1 | `Load = (buf[4]<<8 \| buf[5]) * 0.1` | 0-6553.5 |
| 6-7 | 15:0 | Wastegate Pressure | kPa | 0.1 | Not implemented (always 0) | - |

**Notes:**
- Fuel/Oil pressure: converted from PSI → kPa + 101.3 kPa atmospheric offset
- Formula: `kPa = (PSI * 6894) / 100 + 1013` (0.1 kPa units)

---

### 0x362 - CAN_HALTECH_DATA3 (50 Hz)
**Ignition & Injection Data**

| Byte | Bits | Parameter | Unit | Scale | Formula | Range |
|------|------|-----------|------|-------|---------|-------|
| 0-1 | 15:0 | Inj Duty Cycle (Stage 1) | % | 1 | `Duty = (buf[0]<<8 \| buf[1])` | 0-65535 |
| 2-3 | 15:0 | Inj Duty Cycle (Stage 2) | % | 1 | Not implemented (always 0) | - |
| 4-5 | 15:0 | Ignition Advance | deg | 0.1 | `Adv = (int16_t)(buf[4]<<8 \| buf[5]) * 0.1` | -3276.8 to +3276.7 |
| 6-7 | 15:0 | Reserved | - | - | Always 0 | - |

**Notes:**
- Advance is **signed** (int16_t)
- Stage 2 duty cycle reserved for future staged injection
- Duty cycle calculated: `(PW * 100 * nSquirts) / revolutionTime` (adjusted for 4-stroke)

---

### 0x364 - CAN_HALTECH_PW (50 Hz)
**Injector Pulse Widths**

| Byte | Bits | Parameter | Unit | Scale | Formula | Range |
|------|------|-----------|------|-------|---------|-------|
| 0-1 | 15:0 | Injector 1 PW | µs | 1 | `PW1 = (buf[0]<<8 \| buf[1])` | 0-65535 |
| 2-3 | 15:0 | Injector 2 PW | µs | 1 | `PW2 = (buf[2]<<8 \| buf[3])` | 0-65535 |
| 4-5 | 15:0 | Injector 3 PW | µs | 1 | `PW3 = (buf[4]<<8 \| buf[5])` | 0-65535 |
| 6-7 | 15:0 | Injector 4 PW | µs | 1 | `PW4 = (buf[6]<<8 \| buf[7])` | 0-65535 |

**Notes:**
- Raw microseconds (not multiplied)
- For engines with <4 cylinders, unused channels = 0

---

### 0x368 - CAN_HALTECH_LAMBDA (20 Hz)
**Lambda / Wideband Data**

| Byte | Bits | Parameter | Unit | Scale | Formula | Range |
|------|------|-----------|------|-------|---------|-------|
| 0-1 | 15:0 | Lambda 1 | λ | 0.001 | `λ = (buf[0]<<8 \| buf[1]) / 1000.0` | 0-65.535 |
| 2-3 | 15:0 | Lambda 2 | λ | 0.001 | `λ = (buf[2]<<8 \| buf[3]) / 1000.0` | 0-65.535 |
| 4-5 | 15:0 | Lambda 3 | λ | 0.001 | Not implemented (always 0) | - |
| 6-7 | 15:0 | Lambda 4 | λ | 0.001 | Not implemented (always 0) | - |

**Notes:**
- Calculated as: `Lambda = (O2 * 1000) / Stoich`
- O2 is raw ADC value from wideband controller
- Lambda 3/4 reserved for future dual-bank wideband

---

### 0x369 - CAN_HALTECH_TRIGGER (20 Hz)
**Trigger / Sync Status**

| Byte | Bits | Parameter | Unit | Scale | Formula | Range |
|------|------|-----------|------|-------|---------|-------|
| 0-1 | 15:0 | Trigger Counter | counts | 1 | `Count = (buf[0]<<8 \| buf[1])` | 0-65535 |
| 2-3 | 15:0 | Sync Level | - | 1 | `Level = (buf[2]<<8 \| buf[3])` | 0-65535 |
| 4-5 | 15:0 | Sync Error Count | counts | 1 | `Errors = (buf[4]<<8 \| buf[5])` | 0-65535 |
| 6-7 | 15:0 | Reserved | - | - | Always 0 | - |

**Notes:**
- Trigger counter: increments on each trigger event
- Sync level: signal quality metric
- Sync errors: counts sync loss events

---

### 0x370 - CAN_HALTECH_VSS (20 Hz)
**Vehicle Speed & Cam Angles**

| Byte | Bits | Parameter | Unit | Scale | Formula | Range |
|------|------|-----------|------|-------|---------|-------|
| 0-1 | 15:0 | Vehicle Speed | km/h | 0.1 | `VSS = (buf[0]<<8 \| buf[1]) * 0.1` | 0-6553.5 |
| 2 | 7:0 | Reserved | - | - | Always 0 | - |
| 3 | 7:0 | Current Gear | - | 1 | `Gear = buf[3]` | 0-6, 0=neutral |
| 4-5 | 15:0 | Inlet Cam 1 Angle | deg | 0.1 | `Angle = (int16_t)(buf[4]<<8 \| buf[5]) * 0.1` | -3276.8 to +3276.7 |
| 6-7 | 15:0 | Inlet Cam 2 Angle | deg | 0.1 | `Angle = (int16_t)(buf[6]<<8 \| buf[7]) * 0.1` | -3276.8 to +3276.7 |

**Notes:**
- Gear calculated from RPM/VSS ratio (requires VSS configuration)
- Cam angles are **signed** (int16_t)
- VSS: multiplied by 10 for 0.1 km/h resolution

---

### 0x372 - CAN_HALTECH_DATA4 (10 Hz)
**Boost & Electrical Data**

| Byte | Bits | Parameter | Unit | Scale | Formula | Range |
|------|------|-----------|------|-------|---------|-------|
| 0 | 7:0 | Battery Voltage High | - | - | Always 0 (max 25.5V fits in 1 byte) | - |
| 1 | 7:0 | Battery Voltage | V | 0.1 | `Bat = buf[1] * 0.1` | 0-25.5 |
| 2 | 7:0 | Reserved | - | - | Always 0 | - |
| 3 | 7:0 | Reserved | - | - | Always 0 | - |
| 4-5 | 15:0 | Boost Target | kPa | 0.1 | `Boost = (buf[4]<<8 \| buf[5]) * 0.1` | 0-6553.5 |
| 6-7 | 15:0 | Barometric Pressure | kPa | 0.1 | `Baro = (buf[6]<<8 \| buf[7]) * 0.1` | 0-6553.5 |

**Notes:**
- Battery voltage only uses low byte (0-255 = 0-25.5V)
- Boost target and Baro in 0.1 kPa units

---

### 0x3E0 - CAN_HALTECH_DATA5 (10 Hz)
**Temperatures (Kelvin × 10)**

| Byte | Bits | Parameter | Unit | Scale | Formula | Range |
|------|------|-----------|------|-------|---------|-------|
| 0-1 | 15:0 | Coolant Temp | K | 0.1 | `CLT = ((buf[0]<<8 \| buf[1]) * 0.1) - 273.15` | -273 to +6280 °C |
| 2-3 | 15:0 | Intake Air Temp | K | 0.1 | `IAT = ((buf[2]<<8 \| buf[3]) * 0.1) - 273.15` | -273 to +6280 °C |
| 4-5 | 15:0 | Fuel Temp | K | 0.1 | `Fuel = ((buf[4]<<8 \| buf[5]) * 0.1) - 273.15` | -273 to +6280 °C |
| 6-7 | 15:0 | Oil Temp | K | 0.1 | Not implemented (always 0) | - |

**Notes:**
- All temperatures in **Kelvin × 10** (Haltech standard)
- Convert to °C: `°C = (raw * 0.1) - 273.15`
- Oil temp reserved for future sensor support

---

### 0x3E8 - CAN_HALTECH_TRIP (1 Hz) ⭐ **Updated Units**
**Trip Odometer & Fuel Consumption**

| Byte | Bits | Parameter | Unit | Scale | Formula | Range |
|------|------|-----------|------|-------|---------|-------|
| 0-1 | 15:0 | Trip Odometer | **dam** (decameters) | 1 | `Trip = (buf[0]<<8 \| buf[1])` | 0-65535 dam (0-655 km) |
| 2-3 | 15:0 | Total Fuel Consumed | **ml** | 1 | `Fuel = (buf[2]<<8 \| buf[3])` | 0-65535 ml (0-65.5 L) |
| 4-5 | 15:0 | Avg Consumption | km/L | 0.01 | `Avg = (buf[4]<<8 \| buf[5]) / 100.0` | 0-655.35 km/L |
| 6-7 | 15:0 | Instant Consumption | km/L | 0.01 | `Inst = (buf[6]<<8 \| buf[7]) / 100.0` | 0-655.35 km/L |

**Notes:**
- **Trip**: decameters (1 dam = 10 meters = 1000 cm)
  - Convert to km: `km = dam / 100`
  - Convert to m: `m = dam * 10`
- **Fuel**: milliliters (raw)
  - Convert to L: `L = ml / 1000`
- **Consumption**: km/L × 100
  - Convert to km/L: `km/L = raw / 100`
- Resets on power-up (RAM only)
- Matches serial protocol bytes 140-147

---

## Command Messages (Tool → ECU)

All commands use base ID **0x400** + offset. ECU responds on **0x480** + same offset.

### 0x401 - CAN_HALTECH_CMD_VE
**Set VE Table Value (with interpolation)**

| Byte | Parameter | Description |
|------|-----------|-------------|
| 0 | Table Select | 0 = VE1 (Primary), 1 = VE2 (Secondary) |
| 1-2 | RPM | Target RPM (uint16, big endian) |
| 3-4 | Load | Target Load % × 10 (uint16, big endian) |
| 5-6 | Value | VE Value % (uint16, big endian) |
| 7 | Flags | Bit 0: 1 = Interpolate, 0 = Exact cell |

**Response:** 0x481 (CAN_HALTECH_RSP_VE) - Echoes command with written value

---

### 0x402 - CAN_HALTECH_CMD_IGN
**Set Ignition Table Value (with interpolation)**

| Byte | Parameter | Description |
|------|-----------|-------------|
| 0 | Table Select | 0 = Ign1 (Primary), 1 = Ign2 (Secondary) |
| 1-2 | RPM | Target RPM (uint16) |
| 3-4 | Load | Target Load % × 10 (uint16) |
| 5-6 | Value | Advance Degrees × 10 (**signed** int16) |
| 7 | Flags | Bit 0: 1 = Interpolate, 0 = Exact cell |

**Response:** 0x482 (CAN_HALTECH_RSP_IGN) - Echoes command

---

### 0x403 - CAN_HALTECH_CMD_INC
**Increment/Decrement Table Cell**

| Byte | Parameter | Description |
|------|-----------|-------------|
| 0 | Table Type | 0=VE1, 1=VE2, 2=Ign1, 3=Ign2 |
| 1-2 | RPM | Target RPM (uint16) |
| 3-4 | Load | Target Load % × 10 (uint16) |
| 5-6 | Amount | Change amount (**signed** int16, e.g. -10, -5, -2, -1, 1, 2, 5, 10) |
| 7 | Flags | Bit 0: 1 = Interpolate, 0 = Exact cell |

**Response:** 0x483 (CAN_HALTECH_RSP_INC) - Returns new value low byte in byte 7

---

### 0x404 - CAN_HALTECH_CMD_FLEX
**Flex Fuel Manual Override**

| Byte | Parameter | Description |
|------|-----------|-------------|
| 0 | Mode | 0 = Auto (use sensor), 1 = Manual override |
| 1 | Ethanol % | 0-100 (used when mode=1) |
| 2-7 | Reserved | Always 0 |

**Response:** 0x484 (CAN_HALTECH_RSP_FLEX)
| Byte | Description |
|------|-------------|
| 0 | Current mode (0/1) |
| 1 | Actual ethanol % (sensor or manual) |
| 2 | Default ethanol % from config |
| 3-7 | Reserved |

**Notes:**
- Manual mode stores value in RAM only (lost on power cycle)
- Overrides `currentStatus.ethanolPct` when active

---

### 0x405 - CAN_HALTECH_CMD_IAC
**IAC Stepper Position (RAM Only)**

| Byte | Parameter | Description |
|------|-----------|-------------|
| 0 | CLT Bin | 0-9 (coolant temperature bins) |
| 1-2 | Position | Stepper position (**signed** int16) |
| 3 | Mode | 0 = Absolute, 1 = Relative (add to current) |
| 4-7 | Reserved | Always 0 |

**Response:** 0x485 (CAN_HALTECH_RSP_IAC)
| Byte | Description |
|------|-------------|
| 0 | Bin index |
| 1-2 | New position (high/low) |
| 3 | Current active CLT bin |
| 4-5 | Target RPM for this bin (from config) |
| 6-7 | Reserved |

**Notes:**
- Changes stored in RAM only (`iacStepperPosRam[10]`)
- Not persisted until SAVE command
- Immediately applied if current CLT matches bin

---

### 0x406 - CAN_HALTECH_CMD_IAC_SAVE
**Save IAC Positions to EEPROM**

| Byte | Parameter | Description |
|------|-----------|-------------|
| 0 | Confirm | Must be **0xAA** (safety) |
| 1-7 | Reserved | Always 0 |

**Response:** 0x485 (CAN_HALTECH_RSP_IAC)
| Byte | Description |
|------|-------------|
| 0-1 | 0xFF 0xFF = Success |
| 2-7 | Reserved |

**Notes:**
- Copies all 10 RAM positions to `configPage6.iacOLStepVal[]`
- Calls `writeAllConfig()` to burn EEPROM
- Sets `iacStepperRamDirty = false`

---

### 0x408 - CAN_HALTECH_CMD_VE_SAVE
**Save VE Tables to EEPROM**

| Byte | Parameter | Description |
|------|-----------|-------------|
| 0 | Confirm | Must be **0xAA** (safety) |
| 1-7 | Reserved | Always 0 |

**Response:** 0x488 (CAN_HALTECH_RSP_VE_SAVE)
| Byte | Description |
|------|-------------|
| 0-1 | 0xFF 0xFF = Success |
| 2-7 | Reserved |

**Notes:**
- Writes `fuelTable` and `fuelTable2` to EEPROM via `writeAllConfig()`
- Clears `fuelTableDirty` flag
- Use after tuning session to persist changes

---

### 0x409 - CAN_HALTECH_CMD_IGN_SAVE
**Save Ignition Tables to EEPROM**

| Byte | Parameter | Description |
|------|-----------|-------------|
| 0 | Confirm | Must be **0xAA** (safety) |
| 1-7 | Reserved | Always 0 |

**Response:** 0x489 (CAN_HALTECH_RSP_IGN_SAVE)
| Byte | Description |
|------|-------------|
| 0-1 | 0xFF 0xFF = Success |
| 2-7 | Reserved |

**Notes:**
- Writes `ignitionTable` and `ignitionTable2` to EEPROM via `writeAllConfig()`
- Clears `ignitionTableDirty` flag
- Use after tuning session to persist changes

---

### 0x40A - CAN_HALTECH_CMD_VE_DISCARD
**Discard VE Table Changes (Reload from EEPROM)**

| Byte | Parameter | Description |
|------|-----------|-------------|
| 0 | Confirm | Must be **0xAA** (safety) |
| 1-7 | Reserved | Always 0 |

**Response:** 0x48A (CAN_HALTECH_RSP_VE_DISCARD)
| Byte | Description |
|------|-------------|
| 0-1 | 0xFF 0xFF = Success |
| 2-7 | Reserved |

**Notes:**
- Reloads `fuelTable` and `fuelTable2` from EEPROM via `loadConfig()`
- Clears `fuelTableDirty` flag
- Use to abandon changes made during tuning session

---

### 0x40B - CAN_HALTECH_CMD_IGN_DISCARD
**Discard Ignition Table Changes (Reload from EEPROM)**

| Byte | Parameter | Description |
|------|-----------|-------------|
| 0 | Confirm | Must be **0xAA** (safety) |
| 1-7 | Reserved | Always 0 |

**Response:** 0x48B (CAN_HALTECH_RSP_IGN_DISCARD)
| Byte | Description |
|------|-------------|
| 0-1 | 0xFF 0xFF = Success |
| 2-7 | Reserved |

**Notes:**
- Reloads `ignitionTable` and `ignitionTable2` from EEPROM via `loadConfig()`
- Clears `ignitionTableDirty` flag
- Use to abandon changes made during tuning session

---

### 0x407 - CAN_HALTECH_CMD_TABLE_READ
**Read Table Value at RPM/Load**

| Byte | Parameter | Description |
|------|-----------|-------------|
| 0 | Table Type | 0=VE1, 1=VE2, 2=Ign1, 3=Ign2 |
| 1-2 | RPM | Target RPM (uint16) |
| 3-4 | Load | Target Load % × 10 (uint16) |
| 5 | Interpolate | 1 = Interpolated, 0 = Exact cell |
| 6-7 | Reserved | Always 0 |

**Response:** 0x487 (CAN_HALTECH_RSP_TABLE)
| Byte | Description |
|------|-------------|
| 0 | Table type |
| 1-2 | RPM |
| 3-4 | Load |
| 5-6 | Value (uint16, signed for ignition) |
| 7 | Interpolate flag used |

---

## Summary Table

| ID | Name | Direction | Rate | Description |
|----|------|-----------|------|-------------|
| 0x360 | DATA1 | ECU→Dash | 50 Hz | RPM, MAP, TPS |
| 0x361 | DATA2 | ECU→Dash | 50 Hz | Fuel/Oil Pressure, Load |
| 0x362 | DATA3 | ECU→Dash | 50 Hz | Advance, Inj Duty |
| 0x364 | PW | ECU→Dash | 50 Hz | Injector Pulse Widths |
| 0x368 | LAMBDA | ECU→Dash | 20 Hz | Lambda 1-4 |
| 0x369 | TRIGGER | ECU→Dash | 20 Hz | Sync/Counter data |
| 0x370 | VSS | ECU→Dash | 20 Hz | Speed, Gear, Cam Angles |
| 0x372 | DATA4 | ECU→Dash | 10 Hz | Battery, Boost, Baro |
| 0x3E0 | DATA5 | ECU→Dash | 10 Hz | Temperatures (Kelvin×10) |
| 0x3E8 | TRIP | ECU→Dash | 1 Hz | Odometer, Fuel, Consumption |
| 0x401 | CMD_VE | Tool→ECU | Async | Set VE table (sets dirty flag) |
| 0x402 | CMD_IGN | Tool→ECU | Async | Set Ignition table (sets dirty flag) |
| 0x403 | CMD_INC | Tool→ECU | Async | Increment cell (sets dirty flag) |
| 0x404 | CMD_FLEX | Tool→ECU | Async | Flex fuel manual |
| 0x405 | CMD_IAC | Tool→ECU | Async | IAC stepper position (RAM only) |
| 0x406 | CMD_IAC_SAVE | Tool→ECU | Async | Save IAC to EEPROM |
| 0x407 | CMD_TABLE_READ | Tool→ECU | Async | Read table value |
| 0x408 | CMD_VE_SAVE | Tool→ECU | Async | **Save VE tables to EEPROM** |
| 0x409 | CMD_IGN_SAVE | Tool→ECU | Async | **Save Ign tables to EEPROM** |
| 0x40A | CMD_VE_DISCARD | Tool→ECU | Async | **Discard VE changes (reload)** |
| 0x40B | CMD_IGN_DISCARD | Tool→ECU | Async | **Discard Ign changes (reload)** |
| 0x481 | RSP_VE | ECU→Tool | Async | VE command response |
| 0x482 | RSP_IGN | ECU→Tool | Async | Ignition command response |
| 0x483 | RSP_INC | ECU→Tool | Async | Increment response |
| 0x484 | RSP_FLEX | ECU→Tool | Async | Flex fuel response |
| 0x485 | RSP_IAC | ECU→Tool | Async | IAC command response |
| 0x487 | RSP_TABLE | ECU→Tool | Async | Table read response |
| 0x488 | RSP_VE_SAVE | ECU→Tool | Async | VE save response |
| 0x489 | RSP_IGN_SAVE | ECU→Tool | Async | Ign save response |
| 0x48A | RSP_VE_DISCARD | ECU→Tool | Async | VE discard response |
| 0x48B | RSP_IGN_DISCARD | ECU→Tool | Async | Ign discard response |

---

## TunerStudio Integration

### Serial Protocol (via USB/Bluetooth)
The same trip/fuel data is available via serial at **bytes 140-147** in the live data stream:
- Matches CAN 0x3E8 format exactly
- Available in `fullStatus_def_5` in speeduino.ini

### Gauge Configuration
Add these calculated fields to your dash:
```ini
tripOdometerKm       = { tripOdometerDam / 100.0 }, "km"
tripOdometerM        = { tripOdometerDam * 10 }, "m"  
totalFuelL           = { totalFuelMl / 1000.0 }, "L"
avgConsumptionKmL    = { avgConsumption / 100.0 }, "km/L"
instantConsumptionKmL = { instantConsumption / 100.0 }, "km/L"
```

### Gauge Menu Entries (appear when vssMode > 0)
- "Trip Odometer" (km, int)
- "Total Fuel Used" (L, %.1f)
- "Avg Consumption" (km/L, %.2f)
- "Inst Consumption" (km/L, %.2f)

---

## Compatibility Notes

| Device | Support Level | Notes |
|--------|--------------|-------|
| Haltech IC-7 Dash | Full | Native protocol match |
| Haltech CAN Gauges | Full | All broadcast IDs supported |
| RaceCapture/Pro | Partial | Can log broadcast IDs |
| Custom Arduino/ESP32 | Full | Reference implementation in `esp32_dwin_can` |
| TunerStudio (Serial) | Full | Same data via live stream |

---

## Version History

| Version | Date | Changes |
|---------|------|---------|
| 1.0 | 2025-01 | Initial Haltech protocol implementation |
| 1.1 | 2025-06 | Added tuning commands (0x401-0x407) |
| 1.2 | 2025-12 | **Updated 0x3E8 TRIP units**: Trip=dam, Fuel=ml (was km/L×100) |
| 1.2 | 2025-12 | Matched serial protocol bytes 140-147 |

---

## References

- **Source:** `speeduino/comms_CAN.h`, `speeduino/comms_CAN.cpp`
- **ESP32 Bridge:** `esp32_dwin_can/src/haltech_can_handler.h`
- **TunerStudio INI:** `reference/speeduino.ini` (fullStatus_def_4, def_5)
- **DWIN Display IDs:** `dwin/dwin_ids.h` (VP_ODOMETRO, VP_CONSUMO_INST, etc.)