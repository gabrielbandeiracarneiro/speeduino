with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    lines = f.readlines()

# Fix AirCon pins - need 64 entries (currently 62)
# Line 1601 (0-indexed: 1600) - airConCompPin
# Line 1603 (0-indexed: 1602) - airConReqPin
# Line 1618 (0-indexed: 1617) - airConFanPin

# 64 entries: "Unused" + 62 pins + "INVALID" = 64
aircon_64 = '''        airConCompPin                 = bits,    U08,   84,  [0:5], "Unused", "PE1(0)", "PE0(1)", "PB9(2)", "PB8(3)", "PB7(4)", "PB6(5)", "PB5(6)", "PB3(7)", "PD7(8)", "PD6(9)", "PD5(10)", "PD4(11)", "PD3(12)", "PD2(13)", "PD1(14)", "PD0(15)", "PC12(16)", "PC11(17)", "PC10(18)", "PC9(19)", "PC8(20)", "PC7(21)", "PC6(22)", "PD15(23)", "PD14(24)", "PD13(25)", "PD12(26)", "PB15(27)", "PE2(28)", "PE3(29)", "PE4(30)", "PE5(31)", "PE6(32)", "PE7(33)", "PE8(34)", "PE9(35)", "PE10(36)", "PE11(37)", "PE12(38)", "PE13(39)", "PE14(40)", "PE15(41)", "PC13(42)", "PC0(A0/43)", "PC1(A1/44)", "PC2(A2/44)", "PC3(A3/46)", "PA0(A4/47)", "PA1(A5/48)", "PA2(A6/50)", "PA3(A7/51)", "PA4(A8/52)", "PA5(A9/53)", "PC4(A10/54)", "PC5(A11/55)", "PB0(A12/56)", "PB1(A13/57)", "PA8(58)", "PA9(59)", "PA10(60)", "PB10(61)", "PB11(62)", "INVALID"\n'''

lines[1600] = aircon_64  # Line 1601 (0-indexed: 1600)
lines[1602] = aircon_64.replace('airConCompPin', 'airConReqPin')  # Line 1603 (0-indexed: 1602)
lines[1617] = aircon_64.replace('airConCompPin', 'airConFanPin')  # Line 1618 (0-indexed: 1617)

# Fix comp_IO_Pins - need 256 entries (currently ~177)
# Line 295 (0-indexed: 294) - comp_IO_Pins
comp_io_256 = '''        #define comp_IO_Pins          = "Disabled", "INVALID", "PA3", "PA4", "PA5", "PA6", "PA7", "PA8", "PA9", "PA10", "PA11", "PA12", "PA13", "PA14", "PA15", "PB0", "PB1", "PB2", "PB3", "PB4", "PB5", "PB6", "PB7", "PB8", "PB9", "PB10", "PB11", "PB12", "PB13", "PB14", "PB15", "PC0", "PC1", "PC2", "PC3", "PC4", "PC5", "PC6", "PC7", "PC8", "PC9", "PC10", "PC11", "PC12", "PC13", "PC14", "PC15", "PD0", "PD1", "PD2", "PD3", "PD4", "PD5", "PD6", "PD7", "PD8", "PD9", "PD10", "PD11", "PD12", "PD13", "PD14", "PD15", "PE0", "PE1", "PE2", "PE3", "PE4", "PE5", "PE6", "PE7", "PE8", "PE9", "PE10", "PE11", "PE12", "PE13", "PE14", "PE15", "PF0", "PF1", "PF2", "PF3", "PF4", "PF5", "PF6", "PF7", "PF8", "PF9", "PF10", "PF11", "PF12", "PF13", "PF14", "PF15", "PG0", "PG1", "PG2", "PG3", "PG4", "PG5", "PG6", "PG7", "PG8", "PG9", "PG10", "PG11", "PG12", "PG13", "PG14", "PG15", "PH0", "PH1", "PH2", "PH3", "PH4", "PH5", "PH6", "PH7", "PH8", "PH9", "PH10", "PH11", "PH12", "PH13", "PH14", "PH15", "PI0", "PI1", "PI2", "PI3", "PI4", "PI5", "PI6", "PI7", "PI8", "PI9", "PI10", "PI11", "PI12", "PI13", "PI14", "PI15", "PJ0", "PJ1", "PJ2", "PJ3", "PJ4", "PJ5", "PJ6", "PJ7", "PJ8", "PJ9", "PJ10", "PJ11", "PJ12", "PJ13", "PJ14", "PJ15", "PK0", "PK1", "PK2", "PK3", "PK4", "PK5", "PK6", "PK7", "PK8", "PK9", "PK10", "PK11", "PK12", "PK13", "PK14", "PK15", "INVALID"\n'''

# Find and replace comp_IO_Pins line
for i, line in enumerate(lines):
    if 'comp_IO_Pins' in line and 'define' in line and 'STM32' not in line and 'comp_IO_Pins_0' not in line and 'comp_IO_Pins_1' not in line and 'comp_IO_Pins_2' not in line and 'comp_IO_Pins_3' not in line:
        lines[i] = comp_io_256
        print(f"Fixed comp_IO_Pins at line {i+1}")
        break

# Apply AirCon fixes
lines[1600] = aircon_64
lines[1602] = aircon_64.replace('airConCompPin', 'airConReqPin')
lines[1617] = aircon_64.replace('airConCompPin', 'airConFanPin')

with open('D:\\speeduino\\reference\\speeduino.ini', 'w', encoding='utf-8') as f:
    f.writelines(lines)

print("Fixed AirCon pins (64 entries) and comp_IO_Pins (256 entries)")