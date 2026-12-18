with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    content = f.read()

idx = content.find('DIGITAL_PIN_STM32')
line_start = content.rfind('\n', 0, idx) + 1
line_end = content.find('\n', idx)
line = content[line_start:line_end]

parts = line.split('=')[1].split(',')
print(f'Total entries: {len(parts)}')

user_pins = ["pd12","pd14","pd13","pc6","pd15","pc7","pa8","pa9","pa10","pd1","pd0","pd3","pd4","pd7","pb9","pe1","pe0","pe9","pe7","pb1","pc5","pc4","pa4","pa2","pa1","pa0","pc3","pc2","pc1","pc0","pc13","pe6","pe5","pe3","pe2"]

found = []
missing = []
for i, p in enumerate(parts):
    p = p.strip().strip('"')
    if p.lower() in [x.lower() for x in user_pins]:
        found.append(f"{i}: {p}")

print(f"Found {len(found)}/{len(user_pins)} user pins:")
for f in found:
    print(f"  {f}")

# Check missing
all_pins_lower = [p.strip().strip('"').lower() for p in parts]
for up in user_pins:
    if up.lower() not in all_pins_lower:
        missing.append(up)

if missing:
    print(f"\nMISSING: {missing}")
else:
    print("\nAll user pins present!")