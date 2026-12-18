with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    lines = f.readlines()

# Get the DIGITAL_PIN_STM32 line format (line 284, 0-indexed 283)
digital_line = lines[283]
print(f"Digital line: {digital_line[:100]}...")

# Extract the pin list part (after the 4 metadata fields)
# Digital: bits, U08, 16, [0:5], "Board Default", "INVALID", pins..., "INVALID"
# AirCon: bits, U08, 84, [0:5], "Unused", "INVALID", pins..., "INVALID"

# Split digital line to get the pin list part
parts = digital_line.split('=')[1].split(',')
# First 4 are metadata, rest is pin list
digital_pin_list = parts[4:]  # Should be 60 entries

print(f"Digital pin list entries: {len(digital_pin_list)}")

# Create AirCon pin list matching the same length
# Start with "Unused", "INVALID" then 58 pins, then "INVALID" = 60 entries
aircon_pin_list = [
    '"Unused"', '"INVALID"',
    '"PE1(0)"', '"PE0(1)"', '"PB9(2)"', '"PB8(3)"', '"PB7(4)"', '"PB6(5)"', '"PB5(6)"', '"PB3(7)"',
    '"PD7(8)"', '"PD6(9)"', '"PD5(10)"', '"PD4(11)"', '"PD3(12)"', '"PD2(13)"', '"PD1(14)"', '"PD0(15)"',
    '"PC12(16)"', '"PC11(17)"', '"PC10(18)"', '"PC9(19)"', '"PC8(20)"', '"PC7(21)"', '"PC6(22)"',
    '"PD15(23)"', '"PD14(24)"', '"PD13(25)"', '"PD12(26)"', '"PB15(27)"',
    '"PE2(28)"', '"PE3(29)"', '"PE4(30)"', '"PE5(31)"', '"PE6(32)"', '"PE7(33)"',
    '"PE8(34)"', '"PE9(35)"', '"PE10(36)"', '"PE11(37)"', '"PE12(38)"', '"PE13(39)"', '"PE14(40)"', '"PE15(41)"',
    '"PC13(42)"', '"PC0(A0/43)"', '"PC1(A1/44)"', '"PC2(A2/45)"', '"PC3(A3/46)"',
    '"PA0(A4/47)"', '"PA1(A5/48)"', '"PA2(A6/50)"', '"PA3(A7/51)"', '"PA4(A8/52)"', '"PA5(A9/53)"',
    '"PC4(A10/54)"', '"PC5(A11/55)"', '"PB0(A12/56)"', '"PB1(A13/57)"',
    '"PA8(58)"', '"PA9(59)"', '"PA10(60)"',
    '"INVALID"'
]

print(f"AirCon pin list entries: {len(aircon_pin_list)}")

# Build the full line
metadata = 'bits,    U08,   84,  [0:5]'
aircon_line = f'        airConCompPin                 = {metadata}, {", ".join(aircon_pin_list)}\n'

print(f"AirCon line total entries: {len(metadata.split(', ')) + len(aircon_pin_list)}")

lines[1600] = aircon_line
lines[1602] = aircon_line.replace('airConCompPin', 'airConReqPin')
lines[1617] = aircon_line.replace('airConCompPin', 'airConFanPin')

with open('D:\\speeduino\\reference\\speeduino.ini', 'w', encoding='utf-8') as f:
    f.writelines(lines)

print("Fixed AirCon pins")