with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    content = f.read()

# STM32 F407 pin mapping (from variant_BLACK_F407VX.h)
# Digital pins 0-74, analog pins named appropriately
stm32_pins = [
    "Unused",
    "PE1(0)", "PE0(1)", "PB9(2)", "PB8(3)", "PB7(4)", "PB6(5)", "PB5(6)", "PB3(7)",
    "PD7(8)", "PD6(9)", "PD5(10)", "PD4(11)", "PD3(12)", "PD2(13)", "PD1(14)", "PD0(15)",
    "PC12(16)", "PC11(17)", "PC10(18)", "PA15(19)", "PA12(20)", "PA11(21)", "PA10(22)", "PA9(23)",
    "PA8(24)", "PC9(25)", "PC8(26)", "PC7(27)", "PC6(28)", "PD15(29)", "PD14(30)", "PD13(31)",
    "PD12(32)", "PD11(33)", "PD10(34)", "PD9(35)", "PD8(36)", "PB15(37)", "PE2(38)", "PE3(39)",
    "PE4(40)", "PE5(41)", "PE6(42)", "PC13(43)",
    "PC0(A0/44)", "PC1(A1/45)", "PC2(A2/46)", "PC3(A3/47)",
    "PA0(A4/48)", "PA1(A5/49)", "PA2(A6/50)", "PA3(A7/51)",
    "PA4(A8/52)", "PA5(A9/53)", "PC4(A10/54)", "PC5(A11/55)",
    "PB0(A12/56)", "PB1(A13/57)", "PA6(A14/58)", "PA7(A15/59)",
    "PE7(60)", "PE8(61)", "PE9(62)", "PE10(63)", "PE11(64)", "PE12(65)", "PE13(66)", "PE14(67)", "PE15(68)",
    "PB10(69)", "PB11(70)", "PB12(71)", "PB13(72)", "PB14(73)", "PB4(74)"
]

pin_list = ", ".join(f'"{p}"' for p in stm32_pins)

# Replace airConCompPin (line 1600)
old_comp = '''       airConCompPin                 = bits,    U08,   84,  [0:5], "Unused", "INVALID", "INVALID", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "30", "31", "32", "33", "34", "35", "36", "37", "38", "39", "40", "41", "42", "43", "44", "45", "46", "47", "48", "49", "50", "51", "52", "53", "INVALID", "A8", "A9", "A10", "A11", "A12", "A13", "A14", "A15", "INVALID"'''

new_comp = f'       airConCompPin                 = bits,    U08,   84,  [0:5], {pin_list}'

if old_comp in content:
    content = content.replace(old_comp, new_comp)
    print("Fixed airConCompPin")
else:
    print("airConCompPin not found")

# Replace airConReqPin (line 1602)
old_req = '''       airConReqPin                  = bits,    U08,   85,  [0:5], "Unused", "INVALID", "INVALID", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "30", "31", "32", "33", "34", "35", "36", "37", "38", "39", "40", "41", "42", "43", "44", "45", "46", "47", "48", "49", "50", "51", "52", "53", "INVALID", "A8", "A9", "A10", "A11", "A12", "A13", "A14", "A15", "INVALID"'''

new_req = f'       airConReqPin                  = bits,    U08,   85,  [0:5], {pin_list}'

if old_req in content:
    content = content.replace(old_req, new_req)
    print("Fixed airConReqPin")
else:
    print("airConReqPin not found")

# Replace airConFanPin (line 1617)
old_fan = '''       airConFanPin                  = bits,    U08,   95,  [0:5], "Unused", "INVALID", "INVALID", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "30", "31", "32", "33", "34", "35", "36", "37", "38", "39", "40", "41", "42", "43", "44", "45", "46", "47", "48", "49", "50", "51", "52", "53", "INVALID", "A8", "A9", "A10", "A11", "A12", "A13", "A14", "A15", "INVALID"'''

new_fan = f'       airConFanPin                  = bits,    U08,   95,  [0:5], {pin_list}'

if old_fan in content:
    content = content.replace(old_fan, new_fan)
    print("Fixed airConFanPin")
else:
    print("airConFanPin not found")

with open('D:\\speeduino\\reference\\speeduino.ini', 'w', encoding='utf-8') as f:
    f.write(content)

print("Done! STM32 pinout applied.")