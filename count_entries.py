aircon_64 = '        airConCompPin                 = bits,    U08,   84,  [0:5], "Unused", "PE1(0)", "PE0(1)", "PB9(2)", "PB8(3)", "PB7(4)", "PB6(5)", "PB5(6)", "PB3(7)", "PD7(8)", "PD6(9)", "PD5(10)", "PD4(11)", "PD3(12)", "PD2(13)", "PD1(14)", "PD0(15)", "PC12(16)", "PC11(17)", "PC10(18)", "PC9(19)", "PC8(20)", "PC7(21)", "PC6(22)", "PD15(23)", "PD14(24)", "PD13(25)", "PD12(26)", "PB15(27)", "PE2(28)", "PE3(29)", "PE4(30)", "PE5(31)", "PE6(32)", "PE7(33)", "PE8(34)", "PE9(35)", "PE10(36)", "PE11(37)", "PE12(38)", "PE13(39)", "PE14(40)", "PE15(41)", "PC13(42)", "PC0(A0/43)", "PC1(A1/44)", "PC2(A2/45)", "PC3(A3/46)", "PA0(A4/47)", "PA1(A5/48)", "PA2(A6/50)", "PA3(A7/51)", "PA4(A8/52)", "PA5(A9/53)", "PC4(A10/54)", "PC5(A11/55)", "PB0(A12/56)", "PB1(A13/57)", "PA8(58)", "PA9(59)", "PA10(60)", "INVALID"'

parts = aircon_64.split('=')[1].split(',')
print(f'Entries: {len(parts)}')
for i, p in enumerate(parts):
    p = p.strip().strip('"')
    print(f'  {i}: {p}')
print(f"\nTotal: {len(parts)} entries")