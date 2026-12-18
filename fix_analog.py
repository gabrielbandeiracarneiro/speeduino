with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    content = f.read()

# Fix ANALOG_PIN_STM32 at line 281
old_analog = '''    #define ANALOG_PIN_STM32      = "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PA6", "PA7", "PB0", "PB1", "PC0", "PC1", "PC2", "PC3", "PC4", "PC5", $invalid_x32, $invalid_x16'''

new_analog = '''    #define ANALOG_PIN_STM32      = "Board Default", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA6", "PA7"'''

if old_analog in content:
    content = content.replace(old_analog, new_analog)
    print("Fixed ANALOG_PIN_STM32")
else:
    print("ANALOG_PIN_STM32 not found")
    idx = content.find('ANALOG_PIN_STM32')
    if idx >= 0:
        print(content[idx:idx+200])

with open('D:\\speeduino\\reference\\speeduino.ini', 'w', encoding='utf-8') as f:
    f.write(content)

print("Done!")