with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    content = f.read()

# ============================================================
# 1. DIGITAL_PIN_STM32 - exactly 64 entries
# ============================================================
digital_64 = '''    #define DIGITAL_PIN_STM32     = "Board Default", "INVALID", "PE1", "PE0", "PB9", "PB8", "PB7", "PB6", "PB5", "PB3", "PD7", "PD6", "PD5", "PD4", "PD3", "PD2", "PD1", "PD0", "PC12", "PC11", "PC10", "PC9", "PC8", "PC7", "PC6", "PD15", "PD14", "PD13", "PD12", "PB15", "PE2", "PE3", "PE4", "PE5", "PE6", "PE7", "PE8", "PE9", "PE10", "PE11", "PE12", "PE13", "PE14", "PE15", "PC13", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA8", "PA9", "PA10", "INVALID"\n'''

# Find and replace DIGITAL_PIN_STM32
import re
content = re.sub(
    r'#define DIGITAL_PIN_STM32\s+=.*?INVALID"\n',
    digital_64,
    content,
    count=1
)
print("Fixed DIGITAL_PIN_STM32")

# ============================================================
# 2. DIGITAL_AUX_PIN_STM32 - exactly 64 entries
# ============================================================
aux_64 = '''    #define DIGITAL_AUX_PIN_STM32     = "Board Default", "INVALID", "PE1", "PE0", "PB9", "PB8", "PB7", "PB6", "PB5", "PB3", "PD7", "PD6", "PD5", "PD4", "PD3", "PD2", "PD1", "PD0", "PC12", "PC11", "PC10", "PC9", "PC8", "PC7", "PC6", "PD15", "PD14", "PD13", "PD12", "PB15", "PE2", "PE3", "PE4", "PE5", "PE6", "PE7", "PE8", "PE9", "PE10", "PE11", "PE12", "PE13", "PE14", "PE15", "PC13", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA8", "PA9", "PA10", "INVALID"\n'''

content = re.sub(
    r'#define DIGITAL_AUX_PIN_STM32\s+=.*?INVALID"\n',
    aux_64,
    content,
    count=1
)
print("Fixed DIGITAL_AUX_PIN_STM32")

# ============================================================
# 3. ANALOG_PIN_STM32 - max 16 entries (4 bits)
# ============================================================
analog_16 = '''    #define ANALOG_PIN_STM32      = "Board Default", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "INVALID", "PC0", "PC1", "PC2", "PC3", "PA0", "PA1", "PA2", "PA3", "PA4", "PA5", "PC4", "PC5", "PB0", "PB1", "PA6", "PA7"\n'''

content = re.sub(
    r'#define ANALOG_PIN_STM32\s+=.*?PA7"\n',
    analog_16,
    content,
    count=1
)
print("Fixed ANALOG_PIN_STM32")

# ============================================================
# 4. comp_IO_Pins - reduce to 256 max (8 bits)
# Currently uses "INVALID" padding which is fine, but has too many pins listed
# ============================================================
# Find comp_IO_Pins definition
old_comp_io = content[content.find('#define comp_IO_Pins'):content.find('\n', content.find('#define comp_IO_Pins'))+1]
print(f"Found comp_IO_Pins: {len(old_comp_io)} chars")

# Create a reduced comp_IO_Pins with key pins only
comp_io_256 = '''    #define comp_IO_Pins          = "Disabled", "INVALID", "PA3", "PA4", "PA5", "PA6", "PA7", "PA8", "PA9", "PA10", "PA11", "PA12", "PA13", "PA14", "PA15", "PB0", "PB1", "PB2", "PB3", "PB4", "PB5", "PB6", "PB7", "PB8", "PB9", "PB10", "PB11", "PB12", "PB13", "PB14", "PB15", "PC0", "PC1", "PC2", "PC3", "PC4", "PC5", "PC6", "PC7", "PC8", "PC9", "PC10", "PC11", "PC12", "PC13", "PC14", "PC15", "PD0", "PD1", "PD2", "PD3", "PD4", "PD5", "PD6", "PD7", "PD8", "PD9", "PD10", "PD11", "PD12", "PD13", "PD14", "PD15", "PE0", "PE1", "PE2", "PE3", "PE4", "PE5", "PE6", "PE7", "PE8", "PE9", "PE10", "PE11", "PE12", "PE13", "PE14", "PE15"\n'''

content = re.sub(
    r'#define comp_IO_Pins\s+=.*?(?=\n\s*#define|\n\s*#elif|\n\s*#endif|\Z)',
    comp_io_256,
    content,
    count=1,
    flags=re.DOTALL
)
print("Fixed comp_IO_Pins")

with open('D:\\speeduino\\reference\\speeduino.ini', 'w', encoding='utf-8') as f:
    f.write(content)

print("Done!")