with open('D:\\speeduino\\reference\\speeduino.ini', 'r', encoding='utf-8') as f:
    lines = f.readlines()

line = lines[283]
parts = line.split('=')[1].split(',')
print(f'Total parts: {len(parts)}')
for i, p in enumerate(parts[:10]):
    p = p.strip().strip('"')
    print(f'  {i}: {p}')
print('...')
for i, p in enumerate(parts[-5:]):
    p = p.strip().strip('"')
    print(f'  {len(parts)-5+i}: {p}')