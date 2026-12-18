with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    lines = f.readlines()

for i, line in enumerate(lines):
    if 'DIGITAL_PIN_STM32' in line and '=' in line:
        parts = line.split('=')[1].split(',')
        print(f"Line {i+1}: DIGITAL_PIN_STM32 = {len(parts)} entries")
        for j, p in enumerate(parts):
            p = p.strip().strip('"')
            print(f"  {j}: {p}")
    elif 'DIGITAL_AUX_PIN_STM32' in line and '=' in line:
        parts = line.split('=')[1].split(',')
        print(f"Line {i+1}: DIGITAL_AUX_PIN_STM32 = {len(parts)} entries")
    elif 'ANALOG_PIN_STM32' in line and '=' in line:
        parts = line.split('=')[1].split(',')
        print(f"Line {i+1}: ANALOG_PIN_STM32 = {len(parts)} entries")
        for j, p in enumerate(parts):
            p = p.strip().strip('"')
            print(f"  {j}: {p}")