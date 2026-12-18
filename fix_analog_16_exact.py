with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    content = f.read()

# 16 entries exactly: Board Default (0) + 14 pins (1-14) + INVALID (15) = 16
# Using 14 most important analog pins for STM32
analog_16 = '''    #define ANALOG_PIN_STM32      = "Board Default", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "INVALID"'''

# Current 17-entry version
old_analog = '''    #define ANALOG_PIN_STM32      = "Board Default", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA6", "INVALID"'''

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