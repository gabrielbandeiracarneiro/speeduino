with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    lines = f.readlines()

# STM32 F407 pin mapping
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

# Replace lines 1600, 1602, 1616 (0-indexed: 1599, 1601, 1615)
# Line 1600: airConCompPin
if 'airConCompPin' in lines[1599]:
    indent = '       '
    lines[1599] = f'{indent}airConCompPin                 = bits,    U08,   84,  [0:5], {pin_list}\n'
    print("Fixed airConCompPin (line 1600)")

# Line 1602: airConReqPin
if 'airConReqPin' in lines[1601]:
    indent = '       '
    lines[1601] = f'{indent}airConReqPin                  = bits,    U08,   85,  [0:5], {pin_list}\n'
    print("Fixed airConReqPin (line 1602)")

# Line 1617: airConFanPin (0-indexed: 1616)
if 'airConFanPin' in lines[1616]:
    indent = '       '
    lines[1616] = f'{indent}airConFanPin                  = bits,    U08,   95,  [0:5], {pin_list}\n'
    print("Fixed airConFanPin (line 1617)")

with open('D:\\speeduino\\reference\\speeduino.ini', 'w', encoding='utf-8') as f:
    f.writelines(lines)

print("Done!")