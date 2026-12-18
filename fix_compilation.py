with open('D:\\speeduino\\speeduino\\init.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# Fix the pinTPS_an -> remove or use proper variable
# The user said: ain_1 = pa0 = fuel pressure, ain_2 = pa4 = oil pressure
# PA1 is spare analog (ain_3)

old_porta = '''        //******************************************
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
        // = PA15; //JTAG'''

new_porta = '''        //******************************************
        //******** PORTA CONNECTIONS *************** 
        //******************************************
        // PA0 = Fuel Pressure Sensor (ain_1 = pressão combustível)
        // PA1 = Spare Analog (ain_3)
        // PA2 = A/C Request (request a/c)
        // PA3 = Spare
        // PA4 = Oil Pressure Sensor (ain_2 = pressão de óleo)
        // PA5 = Spare
        // PA6 = Spare
        // PA7 = Spare
        // PA8 = VSS (vss)
        // PA9 = Serial1 TX (tx serial)
        // PA10 = Serial1 RX (rx serial)
        // PA11 = USB DM
        // PA12 = USB DP
        // PA13 = SWDIO
        // PA14 = SWCLK
        // PA15 = JTAG
        
        pinAirConRequest = PA2;  // Ar condicionado request
        pinVSS = PA8;            // Velocidade (VSS)'''

if old_porta in content:
    content = content.replace(old_porta, new_porta)
    print("Fixed PORTA section")
else:
    print("PORTA section not found")

# Also fix PC0 (IAT) and PC5 (Vbat) - they were duplicated
old_portc = '''        //******************************************
        //******** PORTC CONNECTIONS *************** 
        //******************************************
        pinIAT = PC0;       // IAT (ADC123_IN10) - iat=pc0
        pinTPS = PC1;       // TPS (ADC123_IN11) - tps=pc1
        pinMAP = PC2;       // MAP (ADC123_IN12) - map=pc2
        pinCLT = PC3;       // CLT (ADC123_IN13) - clt=pc3
        pinO2 = PC4;        // O2 (ADC123_IN14) - o2=pc4
        pinBat = PC5;       // Vbat (ADC123_IN15) - vbat=pc5
        pinAirConComp = PC6; // Compressor AC (rele) - compressor a/c=pc6
        pinRele1 = PC7;      // Rele 1 - rele1=pc7'''

new_portc = '''        //******************************************
        //******** PORTC CONNECTIONS *************** 
        //******************************************
        pinIAT = PC0;       // IAT (ADC123_IN10) - iat=pc0
        pinTPS = PC1;       // TPS (ADC123_IN11) - tps=pc1
        pinMAP = PC2;       // MAP (ADC123_IN12) - map=pc2
        pinCLT = PC3;       // CLT (ADC123_IN13) - clt=pc3
        pinO2 = PC4;        // O2 (ADC123_IN14) - o2=pc4
        pinBat = PC5;       // Vbat (ADC123_IN15) - vbat=pc5
        pinAirConComp = PC6; // Compressor AC (rele) - compressor a/c=pc6
        pinRele1 = PC7;      // Rele 1 - rele1=pc7'''

if old_portc in content:
    content = content.replace(old_portc, new_portc)
    print("Fixed PORTC section")
else:
    print("PORTC section not found")

with open('D:\\speeduino\\speeduino\\init.cpp', 'w', encoding='utf-8') as f:
    f.write(content)

print("Done!")