with open('D:\\speeduino\\speeduino\\init.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# Find the case 60 section and replace it entirely
old_section_start = "    case 60:"
old_section_end = "     #elif (defined(STM32F411xE) || defined(STM32F401xC))"

# Find start and end indices
start_idx = content.find(old_section_start)
if start_idx == -1:
    print("ERROR: case 60 not found")
    exit()

end_idx = content.find(old_section_end, start_idx)
if end_idx == -1:
    print("ERROR: end marker not found")
    exit()

# Extract the old section to verify
old_section = content[start_idx:end_idx]
print(f"Found case 60 section: {len(old_section)} chars")

# New case 60 section with user's exact pinout
new_section = '''    case 60:
        // Pin definitions for Black STM32F407VET6 V0.1 - USER CUSTOM PINOUT
        // vss=pa8, fase do motor=pe1, map=pc2, baro=pb1, o2=pc4, ain_2=pa4, vbat=pc5, 
        // ain_1=pa0, tps=pc1, flex_fuel=pd4, request a/c=pa2, clt=pc3, ain_3=pa1, 
        // iat=pc0, tx can=pd1, rx can=pd0, enable stepmotor=pe2, step stepmotor=pe5, 
        // dir stepmotor=pe7, inj1=pd12, inj2=pd13, inj3=pd14, inj4=pd15, ign1=pd7, 
        // ing2=pb9, tx serial=pa9, rx serial=pa10, roda fônica=pe0, bomba de combustível=pe3, 
        // ventoinha=pe6, compressor a/c=pc6, rpm=pc13, rele1=pc7, rele2=pd3, rele3=pe9
        
        #if defined(STM32F407xx)
        
        //******************************************
        //******** PORTA CONNECTIONS *************** 
        //******************************************
        pinIAT = PA0;       // AIN_1 / IAT (analog input)
        pinTPS_an = PA1;    // AIN_3 (spare analog - e.g. fuel pressure)
        pinAirConRequest = PA2;  // Ar condicionado request
        // = PA3; 
        pinBat = PA4;       // AIN_2 / Vbat (battery voltage)
        // = PA5; 
        // = PA6; 
        // = PA7; 
        pinVSS = PA8;       // Velocidade (VSS)
        // = PA9;  //TXD1 (Serial1 TX)
        // = PA10; //RXD1 (Serial1 RX)
        // = PA11; //USB DM
        // = PA12; //USB DP
        // = PA13; //SWDIO
        // = PA14; //SWCLK
        // = PA15; //JTAG
        
        //******************************************
        //******** PORTB CONNECTIONS *************** 
        //******************************************
        // = PB0;  //ADC123_IN8
        pinBaro = PB1;      // Baro (ADC123_IN9)
        // = PB2;  //BOOT1
        pinBoost = PB3;     // Boost control
        // = PB4;  //SPI1_MISO
        // = PB5;  //SPI1_MOSI
        // = PB6;  //I2C1_SCL
        // = PB7;  //I2C1_SDA
        // = PB8;  //I2C1_SCL
        pinCoil2 = PB9;     // Ignição 2
        // = PB10; //I2C2_SCL
        // = PB11; //I2C2_SDA
        // = PB12; //SPI2_NSS
        // = PB13; //SPI2_SCK
        // = PB14; //SPI2_MISO
        // = PB15; //SPI2_MOSI
        
        //******************************************
        //******** PORTC CONNECTIONS *************** 
        //******************************************
        pinIAT = PC0;       // IAT (ADC123_IN10) - iat=pc0
        pinTPS = PC1;       // TPS (ADC123_IN11) - tps=pc1
        pinMAP = PC2;       // MAP (ADC123_IN12) - map=pc2
        pinCLT = PC3;       // CLT (ADC123_IN13) - clt=pc3
        pinO2 = PC4;        // O2 (ADC123_IN14) - o2=pc4
        pinBat = PC5;       // Vbat (ADC123_IN15) - vbat=pc5
        pinAirConComp = PC6; // Compressor AC (rele) - compressor a/c=pc6
        pinRele1 = PC7;      // Rele 1 - rele1=pc7
        // = PC8;  //SDIO_D0
        // = PC9;  //SDIO_D1
        // = PC10; //SDIO_D2
        // = PC11; //SDIO_D3
        // = PC12; //SDIO_CK
        pinTachOut = PC13;  // RPM / Tach output - rpm=pc13
        // = PC14; //OSC32_IN
        // = PC15; //OSC32_OUT
        
        //******************************************
        //******** PORTD CONNECTIONS *************** 
        //******************************************
        // = PD0;  //CAN_RX (rx can=pd0)
        // = PD1;  //CAN_TX (tx can=pd1)
        // = PD2;  //SDIO_CMD
        pinRele2 = PD3;      // Rele 2 - rele2=pd3
        pinFlex = PD4;       // Flex fuel (external interrupt) - flex_fuel=pd4
        // = PD5;  //USART2_TX
        // = PD6;  //USART2_RX
        pinCoil1 = PD7;      // Ignição 1 - ign1=pd7
        // = PD8;  //USART3_TX
        // = PD9;  //USART3_RX
        // = PD10; //USART3_CK
        // = PD11; //USART3_CTS
        pinInjector1 = PD12; // Injetor 1 - inj1=pd12
        pinInjector2 = PD13; // Injetor 2 - inj2=pd13
        pinInjector3 = PD14; // Injetor 3 - inj3=pd14
        pinInjector4 = PD15; // Injetor 4 - inj4=pd15
        
        //******************************************
        //******** PORTE CONNECTIONS *************** 
        //******************************************
        pinTrigger = PE0;      // Sensor de rotação virabrequim (crank) - roda fônica=pe0
        pinTrigger2 = PE1;     // Sensor de fase (cam) - fase do motor=pe1
        pinStepperEnable = PE2; // Enable DRV8825 - enable stepmotor=pe2
        pinFuelPump = PE3;     // Bomba de combustível - bomba de combustível=pe3
        // = PE4;  //TRACED1
        pinStepperStep = PE5;  // Stepper step (stp) - step stepmotor=pe5
        pinFan = PE6;          // Ventoinha / Fan - ventoinha=pe6
        pinStepperDir = PE7;   // Stepper direction (dir) - dir stepmotor=pe7
        // = PE8;  //TRACED5
        pinRele3 = PE9;        // Rele 3 - rele3=pe9
        // = PE10; //TRACED7
        // = PE11; //TRACED8
        // = PE12; //TRACED9
        // = PE13; //TRACED10
        // = PE14; //TRACED11
        // = PE15; //TRACED12
        
        // Additional PORTA (Serial1 and CAN)
        // PA9 = Serial1 TX (tx serial=pa9)
        // PA10 = Serial1 RX (rx serial=pa10)
        // PA11 = USB DM
        // PA12 = USB DP
        // PA13 = SWDIO
        // PA14 = SWCLK
        // PA15 = JTAG
        
        // Additional PORTB
        pinStepperEnable = PB3;  // Stepper enable (alternative)
        pinStepperStep = PB5;    // Stepper step (alternative)
        pinStepperDir = PB6;     // Stepper direction (alternative)
        pinLaunch = PB7;         // Launch control
        pinResetControl = PB8;   // Reset control
        // PB9 = pinCoil2 (already set above)
        pinVVT_1 = PB10;         // VVT 1
        pinVVT_2 = PB11;         // VVT 2
        pinDisplayReset = PB12;  // Display reset
        pinWMIEmpty = PB13;      // WMI empty
        pinWMIIndicator = PB14;  // WMI indicator
        pinWMIEnabled = PB15;    // WMI enabled
        
        // Additional PORTC (Coils 3-8, Injectors 5-8)
        pinCoil3 = PC8;          // Coil 3
        pinCoil4 = PC9;          // Coil 4
        pinCoil5 = PC10;         // Coil 5
        pinCoil6 = PC11;         // Coil 6
        pinCoil7 = PC12;         // Coil 7
        // PC13 = pinTachOut (already set)
        // PC14 = OSC32_IN
        // PC15 = OSC32_OUT
        
        // Additional PORTD
        // PD0 = CAN_RX (rx can=pd0)
        // PD1 = CAN_TX (tx can=pd1)
        // PD2 = SDIO_CMD
        // PD3 = pinRele2 (already set)
        pinFlex = PD4;           // Flex fuel (already set)
        // PD5 = USART2_TX
        // PD6 = USART2_RX
        // PD7 = pinCoil1 (already set)
        // PD8 = USART3_TX
        // PD9 = USART3_RX
        // PD10 = USART3_CK
        // PD11 = USART3_CTS
        // PD12 = pinInjector1 (already set)
        // PD13 = pinInjector2 (already set)
        // PD14 = pinInjector3 (already set)
        // PD15 = pinInjector4 (already set)
        
        // Additional PORTE
        // PE0 = pinTrigger (already set)
        // PE1 = pinTrigger2 (already set)
        // PE2 = pinStepperEnable (already set)
        // PE3 = pinFuelPump (already set)
        // PE4 = TRACED1
        // PE5 = pinStepperStep (already set)
        // PE6 = pinFan (already set)
        // PE7 = pinStepperDir (already set)
        // PE8 = TRACED5
        // PE9 = pinRele3 (already set)
        // PE10 = TRACED7
        // PE11 = TRACED8
        // PE12 = TRACED9
        // PE13 = TRACED10
        // PE14 = TRACED11
        // PE15 = TRACED12
        
        // Spare
        pinSpareTemp2 = PD8;     // Spare temp 2
        
     #elif (defined(STM32F411xE) || defined(STM32F401xC))'''

# Replace
if old_section_start in content and old_section_end in content:
    content = content[:start_idx] + new_section + content[end_idx:]
    print("Replaced case 60 section successfully")
else:
    print("ERROR: Could not find section boundaries")
    exit()

with open('D:\\speeduino\\speeduino\\init.cpp', 'w', encoding='utf-8') as f:
    f.write(content)

print("Done! Case 60 updated with user's pinout.")