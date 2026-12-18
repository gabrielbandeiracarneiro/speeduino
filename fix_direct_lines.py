with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    lines = f.readlines()

# Fix specific lines (0-indexed)
# Line 281: ANALOG_PIN_STM32 (0-indexed: 280)
# Line 284: DIGITAL_PIN_STM32 (0-indexed: 283)
# Line 289: DIGITAL_AUX_PIN_STM32 (0-indexed: 288)

# 16 entries for ANALOG (4 bits = 16 values)
lines[280] = '''    #define ANALOG_PIN_STM32      = "Board Default", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA6", "PA7"\n'''

# 64 entries for DIGITAL (6 bits = 64 values)
lines[283] = '''    #define DIGITAL_PIN_STM32     = "Board Default", "INVALID", "PE1", "PE0", "PB9", "PB8", "PB7", "PB6", "PB5", "PB3", "PD7", "PD6", "PD5", "PD4", "PD3", "PD2", "PD1", "PD0", "PC12", "PC11", "PC10", "PC9", "PC8", "PC7", "PC6", "PD15", "PD14", "PD13", "PD12", "PB15", "PE2", "PE3", "PE4", "PE5", "PE6", "PE7", "PE8", "PE9", "PE10", "PE11", "PE12", "PE13", "PE14", "PE15", "PC13", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA8", "PA9", "PA10", "INVALID"\n'''

lines[288] = '''    #define DIGITAL_AUX_PIN_STM32     = "Board Default", "INVALID", "PE1", "PE0", "PB9", "PB8", "PB7", "PB6", "PB5", "PB3", "PD7", "PD6", "PD5", "PD4", "PD3", "PD2", "PD1", "PD0", "PC12", "PC11", "PC10", "PC9", "PC8", "PC7", "PC6", "PD15", "PD14", "PD13", "PD12", "PB15", "PE2", "PE3", "PE4", "PE5", "PE6", "PE7", "PE8", "PE9", "PE10", "PE11", "PE12", "PE13", "PE14", "PE15", "PC13", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA8", "PA9", "PA10", "INVALID"\n'''

with open('D:\\speeduino\\reference\\speeduino.ini', 'w', encoding='utf-8') as f:
    f.writelines(lines)

print("Fixed lines 281, 284, 289 directly")