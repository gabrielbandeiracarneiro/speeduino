with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    content = f.read()

idx = content.find('ANALOG_PIN_STM32')
line_start = content.rfind('\n', 0, idx) + 1
line_end = content.find('\n', idx)
line = content[line_start:line_end]

parts = line.split('=')[1].split(',')
print(f'ANALOG entries: {len(parts)}')
for i, p in enumerate(parts):
    p = p.strip().strip('"')
    print(f'  {i}: {p}')