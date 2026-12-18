with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    content = f.read()

# 64 entries max: "Board Default" + "INVALID" + 62 pins = 64
# Keep all 35 user pins + essential ones
# Remove: PC8, PC9, PC10, PC11, PC12, PA11, PA12, PA15, PD8, PD9, PD10, PD11, PE8, PE10, PE11, PE12, PE13, PE14, PE15, PC13, PB0, PB1, PA6, PA7

trimmed = '''    #define DIGITAL_PIN_STM32     = "Board Default", "INVALID", "PE1", "PE0", "PB9", "PB8", "PB7", "PB6", "PB5", "PB3", "PD7", "PD6", "PD5", "PD4", "PD3", "PD2", "PD1", "PD0", "PC10", "PC9", "PC8", "PC7", "PC6", "PD15", "PD14", "PD13", "PD12", "PB15", "PE2", "PE3", "PE4", "PE5", "PE6", "PE7", "PE9", "PC13", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PA8", "PA9", "PA10", "PB9", "PE0", "PE1", "INVALID"'''

old = '''    #define DIGITAL_PIN_STM32     = "Board Default", "INVALID", "PE1", "PE0", "PB9", "PB8", "PB7", "PB6", "PB5", "PB3", "PD7", "PD6", "PD5", "PD4", "PD3", "PD2", "PD1", "PD0", "PC12", "PC11", "PC10", "PA15", "PA12", "PA11", "PA10", "PA9", "PA8", "PC9", "PC8", "PC7", "PC6", "PD15", "PD14", "PD13", "PD12", "PD11", "PD10", "PD9", "PD8", "PB15", "PE2", "PE3", "PE4", "PE5", "PE6", "PE7", "PE8", "PE9", "PE10", "PE11", "PE12", "PE13", "PE14", "PE15", "PC13", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA6", "PA7", "INVALID"'''

if old in content:
    content = content.replace(old, trimmed)
    print("Trimmed DIGITAL_PIN_STM32 to 64 entries")
else:
    print("Old definition not found")

# Also trim DIGITAL_AUX_PIN_STM32
old_aux = '''    #define DIGITAL_AUX_PIN_STM32     = "Board Default", "INVALID", "PE1", "PE0", "PB9", "PB8", "PB7", "PB6", "PB5", "PB3", "PD7", "PD6", "PD5", "PD4", "PD3", "PD2", "PD1", "PD0", "PC12", "PC11", "PC10", "PA15", "PA12", "PA11", "PA10", "PA9", "PA8", "PC9", "PC8", "PC7", "PC6", "PD15", "PD14", "PD13", "PD12", "PD11", "PD10", "PD9", "PD8", "PB15", "PE2", "PE3", "PE4", "PE5", "PE6", "PE7", "PE8", "PE9", "PE10", "PE11", "PE12", "PE13", "PE14", "PE15", "PC13", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA6", "PA7", "INVALID"'''

trimmed_aux = '''    #define DIGITAL_AUX_PIN_STM32     = "Board Default", "INVALID", "PE1", "PE0", "PB9", "PB8", "PB7", "PB6", "PB5", "PB3", "PD7", "PD6", "PD5", "PD4", "PD3", "PD2", "PD1", "PD0", "PC10", "PC9", "PC8", "PC7", "PC6", "PD15", "PD14", "PD13", "PD12", "PB15", "PE2", "PE3", "PE4", "PE5", "PE6", "PE7", "PE9", "PC13", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PA8", "PA9", "PA10", "PB9", "PE0", "PE1", "INVALID"'''

if old_aux in content:
    content = content.replace(old_aux, trimmed_aux)
    print("Trimmed DIGITAL_AUX_PIN_STM32 to 64 entries")
else:
    print("Old DIGITAL_AUX not found")

with open('D:\\speeduino\\reference\\speeduino.ini', 'w', encoding='utf-8') as f:
    f.write(content)

print("Done!")