with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    lines = f.readlines()

# Find line numbers for the 3 defines
digital_line = -1
aux_line = -1
analog_line = -1

for i, line in enumerate(lines):
    if '#define DIGITAL_PIN_STM32' in line and '=' in line:
        digital_line = i
    elif '#define DIGITAL_AUX_PIN_STM32' in line and '=' in line:
        aux_line = i
    elif '#define ANALOG_PIN_STM32' in line and '=' in line:
        analog_line = i

print(f"DIGITAL_PIN_STM32 at line {digital_line + 1}")
print(f"DIGITAL_AUX_PIN_STM32 at line {aux_line + 1}")
print(f"ANALOG_PIN_STM32 at line {analog_line + 1}")

# New definitions (64 entries each)
digital_new = '''    #define DIGITAL_PIN_STM32     = "Board Default", "INVALID", "PE1", "PE0", "PB9", "PB8", "PB7", "PB6", "PB5", "PB3", "PD7", "PD6", "PD5", "PD4", "PD3", "PD2", "PD1", "PD0", "PC12", "PC11", "PC10", "PC9", "PC8", "PC7", "PC6", "PD15", "PD14", "PD13", "PD12", "PB15", "PE2", "PE3", "PE4", "PE5", "PE6", "PE7", "PE8", "PE9", "PE10", "PE11", "PE12", "PE13", "PE14", "PE15", "PC13", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA8", "PA9", "PA10", "INVALID"\n'''

aux_new = '''    #define DIGITAL_AUX_PIN_STM32     = "Board Default", "INVALID", "PE1", "PE0", "PB9", "PB8", "PB7", "PB6", "PB5", "PB3", "PD7", "PD6", "PD5", "PD4", "PD3", "PD2", "PD1", "PD0", "PC12", "PC11", "PC10", "PC9", "PC8", "PC7", "PC6", "PD15", "PD14", "PD13", "PD12", "PB15", "PE2", "PE3", "PE4", "PE5", "PE6", "PE7", "PE8", "PE9", "PE10", "PE11", "PE12", "PE13", "PE14", "PE15", "PC13", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA8", "PA9", "PA10", "INVALID"\n'''

analog_new = '''    #define ANALOG_PIN_STM32      = "Board Default", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA6", "PA7"\n'''

if digital_line >= 0:
    lines[digital_line] = digital_new
    print(f"Replaced DIGITAL_PIN_STM32 at line {digital_line + 1}")

if aux_line >= 0:
    lines[aux_line] = aux_new
    print(f"Replaced DIGITAL_AUX_PIN_STM32 at line {aux_line + 1}")

if analog_line >= 0:
    lines[analog_line] = analog_new
    print(f"Replaced ANALOG_PIN_STM32 at line {analog_line + 1}")

with open('D:\\speeduino\\reference\\speeduino.ini', 'w', encoding='utf-8') as f:
    f.writelines(lines)

print("Done!")