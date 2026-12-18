with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    lines = f.readlines()

# 64 entries for 6-bit field [0:5]
# Format: "Unused", "PE1(0)", "PE0(1)", ... up to 62 pins + "INVALID" = 64 total
aircon_64 = '''        airConCompPin                 = bits,    U08,   84,  [0:5], "Unused", "PE1(0)", "PE0(1)", "PB9(2)", "PB8(3)", "PB7(4)", "PB6(5)", "PB5(6)", "PB3(7)", "PD7(8)", "PD6(9)", "PD5(10)", "PD4(11)", "PD3(12)", "PD2(13)", "PD1(14)", "PD0(15)", "PC12(16)", "PC11(17)", "PC10(18)", "PC9(19)", "PC8(20)", "PC7(21)", "PC6(22)", "PD15(23)", "PD14(24)", "PD13(24)", "PD12(26)", "PB15(27)", "PE2(28)", "PE3(29)", "PE4(30)", "PE5(31)", "PE6(32)", "PE7(33)", "PE8(34)", "PE9(35)", "PE10(36)", "PE11(37)", "PE12(38)", "PE13(39)", "PE14(40)", "PE15(41)", "PC13(42)", "PC0(A0/43)", "PC1(A1/44)", "PC2(A2/45)", "PC3(A3/46)", "PA0(A4/47)", "PA1(A5/48)", "PA2(A6/49)", "PA3(A7/50)", "PA4(A8/51)", "PA5(A9/52)", "PC4(A10/53)", "PC5(A11/54)", "PB0(A12/55)", "PB1(A13/56)", "PA8(57)", "PA9(58)", "PA10(59)", "INVALID"\n'''

lines[1600] = aircon_64  # Line 1601 (0-indexed: 1600)
lines[1602] = aircon_64.replace('airConCompPin', 'airConReqPin')  # Line 1603 (0-indexed: 1602)
lines[1617] = aircon_64.replace('airConCompPin', 'airConFanPin')  # Line 1618 (0-indexed: 1617)

with open('D:\\speeduino\\reference\\speeduino.ini', 'w', encoding='utf-8') as f:
    f.writelines(lines)

print("Fixed airConCompPin, airConReqPin, airConFanPin")