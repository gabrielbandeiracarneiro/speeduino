# ESP32 DWIN CAN Bridge for Speeduino

Firmware para ESP32 que faz ponte entre a rede CAN HALTECH do Speeduino e um display DWIN (protocolo DGUS), além de fornecer comandos de tuning remoto via CAN.

## 🎯 Funcionalidades

### 1. Bridge CAN → DWIN
- Recebe broadcast HALTECH do Speeduino (500kbps)
- Converte para protocolo DGUS e envia ao display DWIN
- Atualiza: RPM, velocidade, temperatura, pressão óleo/combustível, lambda, bateria, marcha, consumo, hodômetro, trip

### 2. Tuning Remoto via CAN
Comandos HALTECH para tuning em tempo real:
| Comando | ID | Função |
|---------|-----|--------|
| `VE` | 0x401 | Tabela VE com interpolação bilinear |
| `IGN` | 0x402 | Tabela Ignição com interpolação |
| `INC` | 0x403 | Incremento/decremento (±10,±5,±2,±1) |
| `FLEX` | 0x404 | Flex Fuel Manual (override sensor) |
| `IAC` | 0x405 | Stepper Idle por bin CLT (RAM only) |
| `IAC SAVE` | 0x406 | Salva IAC RAM → EEPROM |
| `READ` | 0x407 | Leitura interpolada de tabelas |

### 3. Monitor Serial
Menu interativo para tuning e diagnóstico.

## 🔌 Hardware

| Componente | Conexão ESP32 |
|------------|---------------|
| TJA1050 CAN RX | GPIO 4 |
| TJA1050 CAN TX | GPIO 5 |
| DWIN RX (display TX) | GPIO 16 |
| DWIN TX (display RX) | GPIO 17 |
| TJA1050 VCC | 5V |
| TJA1050 GND | GND |
| DWIN VCC | 5V/3.3V |
| DWIN GND | GND |

## 📦 Build & Flash

```bash
cd esp32_dwin_can
pio run -e esp32dev -t upload
pio device monitor -b 115200
```

## 🖥️ Uso - Menu Serial

Conecte via serial (115200 baud) e digite:

```
VE 0 3000 50 85 1      # VE1: 3000rpm 50%load = 85 (interp)
IGN 1 4000 60 25 1     # Ign2: 4000rpm 60%load = 25°
INC 0 3000 50 2        # VE1 +2 com interpolação
FLEX 85                # Flex manual 85% etanol
FLEX AUTO              # Volta para sensor
IAC 3 150              # Bin CLT 3 = 150 passos
IAC SAVE               # Salva IAC na EEPROM
READ 0 3000 50 1       # Lê VE1 interpolado
STATUS                 # Mostra status
```

## 📡 Protocolo CAN HALTECH

### Broadcast Recebido (Speeduino → ESP32)
| ID | Frequência | Dados |
|----|------------|-------|
| 0x360 | 50Hz | RPM, MAP, TPS |
| 0x361 | 50Hz | Pressões, Load |
| 0x362 | 50Hz | Advance, Duty |
| 0x364 | 50Hz | PW 1-4 |
| 0x368 | 20Hz | Lambda |
| 0x370 | 20Hz | VSS, Gear, VVT |
| 0x372 | 10Hz | Baro, Battery, Boost |
| 0x3E0 | 10Hz | Temps |
| 0x3E8 | 1Hz | **Trip, Fuel, Consumo** |

### Comandos Enviados (ESP32 → Speeduino)
| ID | Comando | Payload (8 bytes) |
|----|---------|-------------------|
| 0x401 | VE Table | table, rpm_h, rpm_l, load_h, load_l, val_h, val_l, flags |
| 0x402 | Ign Table | table, rpm_h, rpm_l, load_h, load_l, val_h, val_l, flags |
| 0x403 | Increment | type, rpm_h, rpm_l, load_h, load_l, amt_h, amt_l, flags |
| 0x404 | Flex Manual | mode(1), ethanol%, 0,0,0,0,0,0 |
| 0x405 | IAC Position | bin, pos_h, pos_l, mode, 0,0,0,0 |
| 0x406 | IAC Save | 0xAA, 0,0,0,0,0,0,0 |
| 0x407 | Table Read | type, rpm_h, rpm_l, load_h, load_l, interp, 0,0 |

### Respostas (Speeduino → ESP32)
| ID | Resposta |
|----|----------|
| 0x481 | VE confirm |
| 0x482 | Ign confirm |
| 0x483 | Inc confirm |
| 0x484 | Flex confirm |
| 0x485 | IAC confirm |
| 0x487 | Table read value |

## 🖼️ DWIN VP IDs (do dwin_ids.md)

### Painel Esquerdo (0x10xx)
| VP | Função | Tipo |
|----|--------|------|
| 0x1000 | RPM ícone (barra) | Icon (0-240) |
| 0x1001 | Combustível ícone | Icon (0-100) |
| 0x1002 | Marcha ícone | Icon (0-7) |
| 0x1003 | Pressão óleo | U16 (bar x10) |
| 0x1004 | Pressão combustível | U16 (bar x10) |
| 0x1005 | Lambda | U16 (x100) |
| 0x1006 | Bateria V | U16 (x10) |
| 0x1010-14 | Indicadores | Icon (0/1) |

### Painel Direito (0x11xx)
| VP | Função | Tipo |
|----|--------|------|
| 0x1100 | Velocidade ícone | Icon (0-160) |
| 0x1101 | Velocidade valor | U16 (km/h) |
| 0x1102 | Temp ícone | Icon (0-60 = 60-120°C) |
| 0x1103 | Consumo inst | U16 (km/L x10) |
| 0x1104 | Consumo médio | U16 (km/L x10) |
| 0x1109/0A | Odômetro | U32 (km) |
| 0x110B/0C | Trip | U32 (km x10) |

### Diagnóstico (0x3000 + offset)
| Offset | Campo | VP |
|--------|-------|-----|
| 0x0E | RPM | 0x300E |
| 0x04 | MAP | 0x3004 |
| 0x19 | TPS | 0x1019 |
| 0x68 | VSS | 0x3068 |
| ... | ... | ... |

## ⚙️ Configuração Speeduino (TunerStudio)

1. **CAN Broadcast Protocol** = `Haltech` (3)
2. **CAN Baudrate** = `500kbps`
3. **injectorFlowRate** = vazão bico (cc/min) - *obrigatório para consumo*
3. **injOpen** = dead time (ms x10) - *obrigatório*
4. **vssPulsesPerKm** = pulsos VSS por km
5. **pinLayout** = 60 (Black STM32F407VET6 V0.1)

### Novos Parâmetros (página 10)
| Parâmetro | Função |
|-----------|--------|
| `flexFuelManualEnabled` | Habilita modo manual flex |
| `flexFuelManualDefault` | % etanol default (0-100) |
| `flexFuelManualCurrent` | % etanol atual (RAM, via CAN) |

### Novos Parâmetros (página 6)
| Parâmetro | Função |
|-----------|--------|
| `iacCanTuneEnabled` | Habilita tuning IAC via CAN |
| `iacCanTuneSave` | Trigger save IAC (auto-clear) |

## 🔧 Exemplos Práticos

### Ajuste Fino VE (célula interpolada)
```bash
# Ajusta VE1 em 3000rpm 50%load para 85 com interpolação nas 4 células vizinhas
VE 0 3000 50 85 1
```

### Ajuste Rápido Ign (incremento)
```bash
# Aumenta ignição 1 em 2° nas 4 células ao redor de 4000rpm 60%load
INC 2 4000 60 2
```

### Flex Fuel Manual (pista/etanol)
```bash
# Força 85% etanol (override sensor)
FLEX 85

# Volta para sensor automático
FLEX AUTO
```

### IAC Stepper Tuning (marcha lenta)
```bash
# Ajusta bin CLT 3 (aprox 80°C) para 150 passos
IAC 3 150

# Incrementa 10 passos no bin atual
IAC 5 10 1   # rel=1 = relativo

# Salva na EEPROM
IAC SAVE
```

### Leitura de Tabelas
```bash
# Lê VE1 interpolado em 3000rpm 50%load
READ 0 3000 50 1

# Lê Ign2 célula exata em 4000rpm 60%load
READ 3 4000 60 0
```

## 📊 Conversões DWIN

| Variável Speeduino | Conversão DWIN | VP |
|-------------------|----------------|-----|
| RPM (0-6000) | `rpm / 25` | 0x1000 |
| Speed (0-160) | direto | 0x1100/01 |
| Coolant (°C) | `temp - 60` (0-60) | 0x1102 |
| Oil Press (PSI) | `psi * 6.895` | 0x1003 |
| Fuel Press (PSI) | `psi * 6.895` | 0x1004 |
| Lambda | `lambda * 100` | 0x1005 |
| Battery (V x10) | direto | 0x1006 |
| Consumo (km/L x100) | `/ 10` | 0x1103/04 |

## 📝 Configuração platformio.ini

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
build_flags = 
    -DCAN_BAUDRATE=500000
lib_deps = 
    collin80/CAN@^1.3.1
    bblanchon/ArduinoJson@^7.2.0
```

## ⚠️ Notas Importantes

1. **Tabelas 16x16**: Fuel/Ign usam `table3d16RpmLoad` (16×16). RPM no eixo Y, Load no eixo X.

2. **Interpolação Bilinear**: 
   - Seta 4 células adjacentes proporcionalmente aos pesos
   - Desative (flag=0) para edição célula-a-célula

3. **RAM vs EEPROM**:
   - IAC Positions: RAM até `IAC SAVE` (0x406 com 0xAA)
   - Flex Manual: RAM apenas (não persiste)
   - Tabelas VE/Ign: **Gravam EEPROM imediatamente**

4. **Segurança**:
   - `IAC SAVE` requer `0xAA` no byte 0
   - Valores fora de range são clampados
   - Verifica `isStepperHomed()` antes de mover IAC

5. **Broadcast HALTECH**: Configure `configPage4.CANBroadcastProtocol = 3` no TunerStudio

## 📁 Estrutura do Projeto

```
esp32_dwin_can/
├── platformio.ini
├── src/
│   ├── main.cpp              # Firmware principal
│   ├── haltech_can_ids.h     # IDs CAN HALTECH
│   ├── dwin_protocol.h       # Protocolo DGUS DWIN
│   └── haltech_can_handler.h # Handler CAN + tuning
├── dwin/
│   └── dwin_ids.md           # Referência IDs DWIN
└── README.md
```

## 📝 Changelog

| Versão | Data | Alterações |
|--------|------|------------|
| 1.0 | 2025-12 | Bridge CAN→DWIN + Tuning remoto completo |

---

**Baseado em:** Speeduino firmware 202501.7+ com protocolo HALTECH CAN
**Display:** DWIN DGUS (qualquer modelo compatível)
**CAN:** 500kbps standard ID