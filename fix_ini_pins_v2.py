with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    content = f.read()

# 64 entries max (6 bits): "Board Default" + 62 pins + "INVALID" = 64
# Keep all PE pins (PE0-PE15) since they're used
# Remove less used: PB2 (BOOT1), PB13-15 (SPI2), PC14-15 (OSC), PD8-15 (some LCD), PA13-15 (SWD/JTAG)

new_define = '''    #define DIGITAL_PIN_STM32     = "Board Default", "INVALID", "PE1", "PE0", "PB9", "PB8", "PB7", "PB6", "PB5", "PB3", "PD7", "PD6", "PD5", "PD4", "PD3", "PD2", "PD1", "PD0", "PC12", "PC11", "PC10", "PA15", "PA12", "PA11", "PA10", "PA9", "PA8", "PC9", "PC8", "PC7", "PC6", "PD15", "PD14", "PD13", "PD12", "PD11", "PD10", "PD9", "PD8", "PB15", "PE2", "PE3", "PE4", "PE5", "PE6", "PE7", "PE8", "PE9", "PE10", "PE11", "PE12", "PE13", "PE14", "PE15", "PC13", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA6", "PA7", "INVALID"'''

old_define = '''    #define DIGITAL_PIN_STM32     = "Board Default", "INVALID", "INVALID", "PA3", "PA4", "PA5", "PA6", "PA7", "PA8", "PA9", "PA10", "PA11", "PA12", "PA13", "PA14", "PA15", "PB0", "PB1", "PB2", "PB3", "PB4", "PB5", "PB6", "PB7", "PB8", "PB9", "PB10", "PB11", "PB12", "PB13", "PB14", "PB15", "PC0", "PC1", "PC2", "PC3", "PC4", "PC5", "PC6", "PC7", "PC8", "PC9", "PC10", "PC11", "PC12", "PC13", "PC14", "PC15", "PD0", "PD1", "PD2", "PD3", "PD4", "PD5", "PD6", "PD7", "PD8", "PD9", "PD10", "PD11", "PD12", "PD13", "PD14", "PD15", "PE0", "PE1", "PE2", "PE3", "PE4", "PE5", "PE6", "PE7", "PE8", "PE9", "PE10", "PE11", "PE12", "PE13", "PE14", "PE15", "INVALID"'''

if old_define in content:
    content = content.replace(old_define, new_define)
    print("Fixed DIGITAL_PIN_STM32 - 64 entries with all PE pins")
else:
    # Try finding current version
    idx = content.find('DIGITAL_PIN_STM32')
    if idx >= 0:
        print("Found at:", idx)
        print(content[idx:idx+300])

# Fix ANALOG_PIN_STM32 (max 16 options = 4 bits)
old_analog = '''    #define ANALOG_PIN_STM32      = "Board Default", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA6", "PA7", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID"'''

new_analog = '''    #define ANALOG_PIN_STM32      = "Board Default", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA6", "PA7"'''

if old_analog in content:
    content = content.replace(old_analog, new_analog)
    print("Fixed ANALOG_PIN_STM32")
else:
    idx = content.find('ANALOG_PIN_STM32')
    if idx >= 0:
        print("ANALOG found at:", idx)
        print(content[idx:idx+300])

with open('D:\\speeduino\\reference\\speeduino.ini', 'w', encoding='utf-8') as f:
    f.write(content)

print("Done!")