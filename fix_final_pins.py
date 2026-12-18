with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    content = f.read()

# 64 entries: "Board Default" + "INVALID" + 62 pins
# User pins (35): pd12,pd14,pd13,pc6,pd15,pc7,pa8,pa9,pa10,pd1,pd0,pd3,pd4,pd7,pb9,pe1,pe0,pe9,pe7,pb1,pc5,pc4,pa4,pa2,pa1,pa0,pc3,pc2,pc1,pc0,pc13,pe6,pe5,pe3,pe2
# Essential additions: pb8,pb7,pb6,pb5,pb3, pd6,pd5, pb15, pe4,pe8,pe10,pe11,pe12,pe13,pe14,pe15, pc12,pc11,pc10,pc9,pc8, pa15,pa12,pa11, pa0-pa5, pc3-pc0, pc5,pc4, pb0

final_digital = '''    #define DIGITAL_PIN_STM32     = "Board Default", "INVALID", "PE1", "PE0", "PB9", "PB8", "PB7", "PB6", "PB5", "PB3", "PD7", "PD6", "PD5", "PD4", "PD3", "PD2", "PD1", "PD0", "PC12", "PC11", "PC10", "PC9", "PC8", "PC7", "PC6", "PD15", "PD14", "PD13", "PD12", "PB15", "PE2", "PE3", "PE4", "PE5", "PE6", "PE7", "PE8", "PE9", "PE10", "PE11", "PE12", "PE13", "PE14", "PE15", "PC13", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA8", "PA9", "PA10", "INVALID"'''

# Find and replace
import re
# Find the current DIGITAL_PIN_STM32 line
pattern = r'#define DIGITAL_PIN_STM32\s+=.*?INVALID"'
content = re.sub(pattern, final_digital, content, count=1)
print("Fixed DIGITAL_PIN_STM32")

# DIGITAL_AUX_PIN_STM32
final_aux = '''    #define DIGITAL_AUX_PIN_STM32     = "Board Default", "INVALID", "PE1", "PE0", "PB9", "PB8", "PB7", "PB6", "PB5", "PB3", "PD7", "PD6", "PD5", "PD4", "PD3", "PD2", "PD1", "PD0", "PC12", "PC11", "PC10", "PC9", "PC8", "PC7", "PC6", "PD15", "PD14", "PD13", "PD12", "PB15", "PE2", "PE3", "PE4", "PE5", "PE6", "PE7", "PE8", "PE9", "PE10", "PE11", "PE12", "PE13", "PE14", "PE15", "PC13", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA8", "PA9", "PA10", "INVALID"'''

pattern_aux = r'#define DIGITAL_AUX_PIN_STM32\s+=.*?INVALID"'
content = re.sub(pattern_aux, final_aux, content, count=1)
print("Fixed DIGITAL_AUX_PIN_STM32")

with open('D:\\speeduino\\reference\\speeduino.ini', 'w', encoding='utf-8') as f:
    f.write(content)

print("Done!")