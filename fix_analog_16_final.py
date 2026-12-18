with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    content = f.read()

# 16 entries for 4-bit field: Board Default + 14 pins + INVALID = 16 entries (indices 0-15)
analog_16 = '''    #define ANALOG_PIN_STM32      = "Board Default", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA6", "PA7", "INVALID"'''

# Current 19-entry version
old_analog = '''    #define ANALOG_PIN_STM32      = "Board Default", "INVALID", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA6", "PA7", "INVALID"'''

if old_analog in content:
    content = content.replace(old_analog, analog_16)
    print("Replaced with 16-entry analog")
else:
    print("Old analog not found")
    idx = content.find('ANALOG_PIN_STM32')
    if idx >= 0:
        print(content[idx:idx+300])

with open('D:\\speeduino\\reference\\speeduino.ini', 'w', encoding='utf-8') as f:
    f.write(content)

print("Done!")