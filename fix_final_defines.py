with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    content = f.read()

# DIGITAL_PIN_STM32 - exactly 64 entries (0-63)
# 0: Board Default, 1: INVALID, 2-61: 60 pins, 62: INVALID, 63: (need one more)
# Need 62 pins between Board Default and final INVALID = 64 total
digital_64 = '''    #define DIGITAL_PIN_STM32     = "Board Default", "INVALID", "PE1", "PE0", "PB9", "PB8", "PB7", "PB6", "PB5", "PB3", "PD7", "PD6", "PD5", "PD4", "PD3", "PD2", "PD1", "PD0", "PC12", "PC11", "PC10", "PC9", "PC8", "PC7", "PC6", "PD15", "PD14", "PD13", "PD12", "PB15", "PE2", "PE3", "PE4", "PE5", "PE6", "PE7", "PE8", "PE9", "PE10", "PE11", "PE12", "PE13", "PE14", "PE15", "PC13", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA8", "PA9", "PA10", "INVALID"\n'''

# DIGITAL_AUX_PIN_STM32 - same 64 entries
aux_64 = '''    #define DIGITAL_AUX_PIN_STM32     = "Board Default", "INVALID", "PE1", "PE0", "PB9", "PB8", "PB7", "PB6", "PB5", "PB3", "PD7", "PD6", "PD5", "PD4", "PD3", "PD2", "PD1", "PD0", "PC12", "PC11", "PC10", "PC9", "PC8", "PC7", "PC6", "PD15", "PD14", "PD13", "PD12", "PB15", "PE2", "PE3", "PE4", "PE5", "PE6", "PE7", "PE8", "PE9", "PE10", "PE11", "PE12", "PE13", "PE14", "PE15", "PC13", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA8", "PA9", "PA10", "INVALID"\n'''

# ANALOG_PIN_STM32 - exactly 16 entries (4 bits = 16 values)
# 0: Board Default, 1: INVALID, 2-13: 12 pins, 14: INVALID, 15: (one more)
analog_16 = '''    #define ANALOG_PIN_STM32      = "Board Default", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA6", "PA7"\n'''

import re

# Replace using line-based approach
lines = content.split('\n')
new_lines = []
for line in lines:
    if '#define DIGITAL_PIN_STM32' in line and '=' in line:
        new_lines.append(digital_64.rstrip('\n'))
        print("Replaced DIGITAL_PIN_STM32")
    elif '#define DIGITAL_AUX_PIN_STM32' in line and '=' in line:
        new_lines.append(aux_64.rstrip('\n'))
        print("Replaced DIGITAL_AUX_PIN_STM32")
    elif '#define ANALOG_PIN_STM32' in line and '=' in line:
        new_lines.append(analog_16.rstrip('\n'))
        print("Replaced ANALOG_PIN_STM32")
    else:
        new_lines.append(line)

content = '\n'.join(new_lines)

with open('D:\\speeduino\\reference\\speeduino.ini', 'w', encoding='utf-8') as f:
    f.write(content)

print("Done!")