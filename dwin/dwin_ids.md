# IDs (VP) do painel DWIN e parâmetros da Speeduino

Documento de apoio para o firmware. Os campos da Speeduino vêm do `[OutputChannels]` do seu `speeduino.ini` 202501 (`ochBlockSize = 130`, offsets 0 a 129, nenhum byte sem campo). Cada valor exibido no DWIN tem um endereço de variável (VP) de 16 bits, único entre os dois displays.

## 1. Convenções

- **Painel esquerdo:** IDs `0x10xx`. **Painel direito:** IDs `0x11xx`.
- **Diagnóstico:** ID = `0x3000 + offset do campo no pacote`. Não depende da ordem alfabética nem da tela.
- **Casas decimais:** o firmware envia o inteiro já multiplicado (x10, x100) e o DGUS mostra a vírgula pela configuração da variável.
- **Tipos:** U08/U16 sem sinal, S08/S16 com sinal (coluna Tipo). Campos de 16 bits chegam com o byte menos significativo primeiro: `valor = byte[o] | (byte[o+1] << 8)`.
- **Escala do .ini:** o valor real é `raw x escala` (coluna Observação). Exemplos: `batteryVoltage` x0.1 V, `tps` x0.5 %, `pulseWidth` x0.001 ms (o raw está em microssegundos).
- **Ícone variável:** o valor gravado é o índice da imagem na biblioteca de ícones (000, 001, ...).

## 2. Comunicação

- **Speeduino:** o `.ini` define `ochGetCommand = "r\$tsCanId\x30%2o%2c"`, ou seja, `r`, canId, `0x30`, offset (2 bytes) e tamanho (2 bytes), todos LSB primeiro. Para ler o pacote inteiro: offset 0 e tamanho 130 (`0x82 0x00`). Confira se a resposta traz algum byte de eco antes dos dados.
- **DWIN, gravar:** `5A A5 LEN 82 VP_H VP_L DADO_H DADO_L ...` (LEN = 3 + 2 x nº de palavras). Exemplo: rpm 2500 (índice 100) em `0x1000`: `5A A5 05 82 10 00 00 64`.
- **DWIN, resposta de leitura ou tecla:** `5A A5 LEN 83 VP_H VP_L N_PALAVRAS DADO_H DADO_L ...`. Confirme os detalhes no guia DGUS do seu modelo.

## 3. Display esquerdo (motor)

| ID | Nome | Descrição | Controle DGUS | Faixa | Escala | Origem |
|---|---|---|---|---|---|---|
| 0x1000 | RPM_ICONE | Barra de RPM (imagens rpm/000 a 240) | Ícone variável | 0-240 | índice = rpm ÷ 25 | Speeduino: rpm (14) |
| 0x1001 | COMBUSTIVEL_ICONE | Barra de combustível (combustivel/000 a 100) | Ícone variável | 0-100 | índice = % do tanque | Firmware: sensor de nível |
| 0x1002 | MARCHA_ICONE | Marcha (marchas/000 a 007) | Ícone variável | 0-7 | 0=N, 1 a 6=marchas, 7=R | Speeduino: gear (106) ou cálculo do firmware |
| 0x1003 | PRESSAO_OLEO | Pressão do óleo | Variável de dados 16 bits | 0-999 | bar x10 = oilPressure (PSI) x 0,6895 | Speeduino: oilPressure (108, PSI) |
| 0x1004 | PRESSAO_COMBUSTIVEL | Pressão do combustível | Variável de dados 16 bits | 0-999 | bar x10 = fuelPressure (PSI) x 0,6895 | Speeduino: fuelPressure (107, PSI) |
| 0x1005 | LAMBDA | Sonda lambda | Variável de dados 16 bits | 0-200 | lambda x100 = afr(10) x 10 ÷ stoich | Speeduino: afr (10, escala 0,1); stoich vem da configuração (ex.: 14,7) |
| 0x1006 | BATERIA_V | Tensão da bateria | Variável de dados 16 bits | 0-200 | valor x10 (1 casa decimal) | Speeduino: batteryVoltage (9), já vem x10 |
| 0x1010 | IND_PISCA_ESQ | Pisca esquerdo | Ícone variável (0/1) | 0-1 | 0=apagado (_0), 1=aceso (_1) | Firmware: comando do pisca |
| 0x1011 | IND_OLEO | Luz de óleo | Ícone variável (0/1) | 0-1 | 0=apagado, 1=aceso | Speeduino: engineProtectStatus (85) bit 2 (engineProtectOil) ou pressão baixa |
| 0x1012 | IND_FLUIDO_FREIO | Fluido de freio | Ícone variável (0/1) | 0-1 | 0=apagado, 1=aceso | Firmware: sensor de nível |
| 0x1013 | IND_ALTERNADOR | Alternador / carga | Ícone variável (0/1) | 0-1 | 0=apagado, 1=aceso | Firmware: batteryVoltage (9) abaixo do limite |
| 0x1014 | IND_INJECAO | Injeção (check engine) | Ícone variável (0/1) | 0-1 | 0=apagado, 1=aceso | Speeduino: errors (75), currentError (bits 2 a 7) diferente de 0 |

## 4. Display direito (viagem)

| ID | Nome | Descrição | Controle DGUS | Faixa | Escala | Origem |
|---|---|---|---|---|---|---|
| 0x1100 | VELOCIDADE_ICONE | Barra de velocidade (velocidade/000 a 160) | Ícone variável | 0-160 | índice = km/h | Speeduino: vss (104) ou sensor do firmware |
| 0x1101 | VELOCIDADE_VALOR | Velocímetro digital (centro) | Variável de dados 16 bits | 0-160 | km/h inteiro | mesma origem da barra |
| 0x1102 | TEMPERATURA_ICONE | Barra de temperatura (temperatura/060 a 120) | Ícone variável | 0-60 | índice = °C - 60 | Speeduino: coolantRaw (7), °C = valor - 40 |
| 0x1103 | CONSUMO_INST | Consumo instantâneo | Variável de dados 16 bits | 0-999 | valor x10 (km/l) | Firmware: calculado (pulseWidth, rpm e velocidade) |
| 0x1104 | CONSUMO_MEDIO | Consumo médio | Variável de dados 16 bits | 0-999 | valor x10 (km/l) | Firmware: média acumulada |
| 0x1105 | PNEU_DE | Pressão pneu dianteiro esquerdo | Variável de dados 16 bits | 0-999 | valor x10 (psi) | Firmware: sensor TPMS |
| 0x1106 | PNEU_DD | Pressão pneu dianteiro direito | Variável de dados 16 bits | 0-999 | valor x10 (psi) | Firmware: sensor TPMS |
| 0x1107 | PNEU_TE | Pressão pneu traseiro esquerdo | Variável de dados 16 bits | 0-999 | valor x10 (psi) | Firmware: sensor TPMS |
| 0x1108 | PNEU_TD | Pressão pneu traseiro direito | Variável de dados 16 bits | 0-999 | valor x10 (psi) | Firmware: sensor TPMS |
| 0x1109 | ODOMETRO | Hodômetro (usa 0x1109 e 0x110A) | Variável de dados 32 bits (2 palavras) | 0-999999 | km inteiro | Firmware: memória não volátil |
| 0x110B | TRIP | Trip exibido (usa 0x110B e 0x110C) | Variável de dados 32 bits (2 palavras) | 0-99999 | km x10 (1 casa decimal) | Firmware: trip A ou B conforme a seleção |
| 0x110D | TRIP_SELECAO | Trip ativo | Variável de dados 16 bits | 0-1 | 0=trip A, 1=trip B | Firmware |
| 0x1110 | IND_LANTERNA | Lanterna | Ícone variável (0/1) | 0-1 | 0=apagado, 1=aceso | Firmware: entrada da lanterna |
| 0x1111 | IND_FAROL_ALTO | Luz alta | Ícone variável (0/1) | 0-1 | 0=apagado, 1=aceso | Firmware: entrada do farol alto |
| 0x1112 | IND_FREIO | Freio (sistema / freio de mão) | Ícone variável (0/1) | 0-1 | 0=apagado, 1=aceso | Firmware: entrada do freio |
| 0x1113 | IND_PISCA_DIR | Pisca direito | Ícone variável (0/1) | 0-1 | 0=apagado, 1=aceso | Firmware: comando do pisca |
| 0x1120 | TECLA_TRIP | Botão que alterna o trip (entrada) | Tecla (retorno de valor) | - | valor configurado no DGUS | DWIN para firmware (ou botão físico lido pelo firmware); alterna TRIP_SELECAO |

O relógio não tem VP próprio: use o RTC interno do DWIN. Confira no guia DGUS da sua versão o endereço de leitura e o de ajuste.

## 5. Conversões Speeduino para painel

- **RPM_ICONE** = rpm ÷ 25 (0 a 240).
- **TEMPERATURA_ICONE** = (coolantRaw - 40) - 60, limitado a 0 e 60. Em `iatRaw`, `coolantRaw` e `fuelTempRaw` o valor tem 40 de deslocamento.
- **Pressões (óleo e combustível):** o `.ini` informa PSI; o painel usa bar x10 = PSI x 0,6895.
- **LAMBDA:** o `.ini` calcula lambda = afr ÷ stoich, com `afr` em escala 0,1. Para o painel: lambda x100 = raw x 10 ÷ stoich.
- **VELOCIDADE:** `vss` em km/h (U16), limitado a 160.

## 6. Diagnóstico Speeduino (ordem alfabética)

ID = `0x3000 + offset`. São 93 campos: 47 na tela esquerda e 46 na direita. Os campos de bits (status1, engine, status2 e outros) aparecem como o byte inteiro.

### 6.1 Tela esquerda (1/2)

| ID | Campo | Offset | Bytes | Tipo | Observação |
|---|---|---|---|---|---|
| 0x3010 | accelEnrich | 16 | 1 | U08 | %; escala 2.000 |
| 0x3018 | advance | 24 | 1 | S08 | deg; com sinal |
| 0x3076 | advance1 | 118 | 1 | S08 | deg; com sinal |
| 0x3077 | advance2 | 119 | 1 | S08 | deg; com sinal |
| 0x300A | afr | 10 | 1 | U08 | O2; escala 0.100 |
| 0x3028 | afr2 | 40 | 1 | U08 | O2; escala 0.100 |
| 0x3015 | afrTarget | 21 | 1 | U08 | O2; escala 0.100 |
| 0x307C | airConStatus | 124 | 1 | U08 | bits |
| 0x300C | airCorrection | 12 | 1 | U08 | % |
| 0x3067 | ASECurr | 103 | 1 | U08 | % |
| 0x302A | auxin_gauge0 | 42 | 2 | U16 |  |
| 0x302C | auxin_gauge1 | 44 | 2 | U16 |  |
| 0x302E | auxin_gauge2 | 46 | 2 | U16 |  |
| 0x3030 | auxin_gauge3 | 48 | 2 | U16 |  |
| 0x3032 | auxin_gauge4 | 50 | 2 | U16 |  |
| 0x3034 | auxin_gauge5 | 52 | 2 | U16 |  |
| 0x3036 | auxin_gauge6 | 54 | 2 | U16 |  |
| 0x3038 | auxin_gauge7 | 56 | 2 | U16 |  |
| 0x303A | auxin_gauge8 | 58 | 2 | U16 |  |
| 0x303C | auxin_gauge9 | 60 | 2 | U16 |  |
| 0x303E | auxin_gauge10 | 62 | 2 | U16 |  |
| 0x3040 | auxin_gauge11 | 64 | 2 | U16 |  |
| 0x3042 | auxin_gauge12 | 66 | 2 | U16 |  |
| 0x3044 | auxin_gauge13 | 68 | 2 | U16 |  |
| 0x3046 | auxin_gauge14 | 70 | 2 | U16 |  |
| 0x3048 | auxin_gauge15 | 72 | 2 | U16 |  |
| 0x3029 | baro | 41 | 1 | U08 | kpa |
| 0x3065 | baroCorrection | 101 | 1 | U08 | % |
| 0x3008 | batCorrection | 8 | 1 | U08 | % |
| 0x3009 | batteryVoltage | 9 | 1 | U08 | V; escala 0.100 |
| 0x301F | boostDuty | 31 | 1 | U08 | % |
| 0x301E | boostTarget | 30 | 1 | U08 | kPa; escala 2.000 |
| 0x305C | CLIdleTarget | 92 | 1 | U08 | RPM; escala 10.00 |
| 0x3007 | coolantRaw | 7 | 1 | U08 | °C; valor-40 |
| 0x305A | dwell | 90 | 2 | U16 | ms; escala 0.001 |
| 0x307D | dwellActual | 125 | 2 | U16 | ms; escala 0.001 |
| 0x300B | egoCorrection | 11 | 1 | U08 | % |
| 0x3079 | emap | 121 | 2 | U16 | kpa |
| 0x3002 | engine | 2 | 1 | U08 | bits |
| 0x3055 | engineProtectStatus | 85 | 1 | U08 | bits |
| 0x304B | errors | 75 | 1 | U08 | bits |
| 0x307B | fanDuty | 123 | 1 | U08 | %; escala 0.5 |
| 0x3023 | flex | 35 | 1 | U08 | % |
| 0x3063 | flexBoostCor | 99 | 2 | S16 | kPa; com sinal |
| 0x3024 | flexFuelCor | 36 | 1 | U08 | % |
| 0x3025 | flexIgnCor | 37 | 1 | S08 | deg; com sinal |
| 0x301C | freeRAM | 28 | 2 | U16 | bytes |

### 6.2 Tela direita (2/2)

| ID | Campo | Offset | Bytes | Tipo | Observação |
|---|---|---|---|---|---|
| 0x3056 | fuelLoad | 86 | 2 | S16 | conforme a configuração; com sinal |
| 0x306B | fuelPressure | 107 | 1 | U08 | PSI |
| 0x3075 | fuelTempCor | 117 | 1 | U08 | % |
| 0x3074 | fuelTempRaw | 116 | 1 | U08 | °C; valor-40 |
| 0x3011 | gammaEnrich | 17 | 2 | U16 | % |
| 0x306A | gear | 106 | 1 | U08 |  |
| 0x3006 | iatRaw | 6 | 1 | U08 | °C; valor-40 |
| 0x3026 | idleLoad | 38 | 1 | U08 | conforme a configuração |
| 0x3058 | ignLoad | 88 | 2 | S16 | conforme a configuração; com sinal |
| 0x3081 | knockCor | 129 | 1 | U08 | deg |
| 0x3080 | knockEventCount | 128 | 1 | U08 |  |
| 0x301A | loopsPerSecond | 26 | 2 | U16 | loops |
| 0x3004 | map | 4 | 2 | U16 | kpa |
| 0x305D | MAPdot | 93 | 2 | S16 | kPa/s; com sinal |
| 0x306C | oilPressure | 108 | 1 | U08 | PSI |
| 0x3073 | outputsStatus | 115 | 1 | U08 | bits |
| 0x304C | pulseWidth | 76 | 2 | U16 | ms; escala 0.001 |
| 0x304E | pulseWidth2 | 78 | 2 | U16 | ms; escala 0.001 |
| 0x3050 | pulseWidth3 | 80 | 2 | U16 | ms; escala 0.001 |
| 0x3052 | pulseWidth4 | 82 | 2 | U16 | ms; escala 0.001 |
| 0x300E | rpm | 14 | 2 | U16 | rpm |
| 0x3021 | rpmDOT | 33 | 2 | S16 | rpm/s; com sinal |
| 0x3078 | sd_status | 120 | 1 | U08 |  |
| 0x3000 | secl | 0 | 1 | U08 | sec |
| 0x3001 | status1 | 1 | 1 | U08 | bits |
| 0x3020 | status2 | 32 | 1 | U08 | bits |
| 0x3054 | status3 | 84 | 1 | U08 | bits |
| 0x306E | status4 | 110 | 1 | U08 | bits |
| 0x307F | status5 | 127 | 1 | U08 | bits |
| 0x3003 | syncLossCounter | 3 | 1 | U08 |  |
| 0x3027 | testoutputs | 39 | 1 | U08 | bits |
| 0x3019 | tps | 25 | 1 | U08 | %; escala 0.500 |
| 0x304A | tpsADC | 74 | 1 | U08 | ADC |
| 0x3016 | TPSdot | 22 | 2 | S16 | %/s; com sinal |
| 0x3013 | VE1 | 19 | 1 | U08 | % |
| 0x3014 | VE2 | 20 | 1 | U08 | % |
| 0x3066 | veCurr | 102 | 1 | U08 | % |
| 0x3068 | vss | 104 | 2 | U16 | km/h |
| 0x305F | vvt1Angle | 95 | 2 | S16 | deg; escala 0.50; com sinal |
| 0x3062 | vvt1Duty | 98 | 1 | U08 | %; escala 0.50 |
| 0x3061 | vvt1Target | 97 | 1 | U08 | deg; escala 0.50 |
| 0x306F | vvt2Angle | 111 | 2 | S16 | deg; escala 0.50; com sinal |
| 0x3072 | vvt2Duty | 114 | 1 | U08 | %; escala 0.50 |
| 0x3071 | vvt2Target | 113 | 1 | U08 | deg; escala 0.50 |
| 0x300D | warmupEnrich | 13 | 1 | U08 | % |
| 0x306D | wmiPW | 109 | 1 | U08 | % |
| 0x3082 | watchdogState | 130 | 1 | U08 | 0=Normal, 1=Fault, 3=ResetPending |
| 0x3083 | watchdogReason | 131 | 1 | U08 | 1=Injector, 2=Coil, 3=LoopHang, 4=Manual |
| 0x3084 | watchdogResetCount | 132 | 2 | U16 | count |
| 0x3086 | watchdogTimeSinceKick | 134 | 2 | U16 | ms |
| 0x3088 | triggerFilterMode | 136 | 1 | U08 | 0=Off, 1=Legacy%, 2=FixedUs, 3=AdaptiveMedian |
| 0x3089 | triggerFilterTime | 137 | 2 | U16 | µs |

## 7. Observações

- Offsets e tamanhos mudam entre versões do firmware (o `ochBlockSize` já variou entre versões). Esta lista vale para o `.ini` 202501 enviado; se atualizar o firmware, atualize o `.ini` junto e regenere.
- `fuelLoad`, `ignLoad` e `idleLoad` têm unidade que depende da configuração do tune.
- Os canais calculados do `.ini` (`lambda`, `dutyCycle`, `map_bar` etc.) não vêm no pacote; o firmware precisa calcular se quiser exibi-los.
