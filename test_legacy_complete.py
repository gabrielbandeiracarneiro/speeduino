#!/usr/bin/env python3
"""
Teste completo usando modo LEGACY (funciona no STM32)
Formato legacy 'r': 'r' + ignored + cmd + offset_lo + offset_hi + len_lo + len_hi
"""

import serial
import time

PORT = 'COM3'
BAUD = 115200

def parse_live_data(resp):
    """Espera: return_code(0x00) + 8 bytes de dados"""
    if len(resp) < 9:
        return None
    if resp[0] != 0x00:
        return None
    d = resp[1:9]
    trip = d[0] | (d[1] << 8)
    fuel = d[2] | (d[3] << 8)
    avg  = d[4] | (d[5] << 8)
    inst = d[6] | (d[7] << 8)
    return {
        'trip_dam': trip, 'trip_km': trip / 100.0,
        'fuel_ml': fuel, 'fuel_l': fuel / 1000.0,
        'avg_x100': avg, 'avg_km_l': avg / 100.0,
        'inst_x100': inst, 'inst_km_l': inst / 100.0
    }

try:
    with serial.Serial(PORT, BAUD, timeout=3.0) as ser:
        print("=== SPEEDUINO LEGACY TEST ===")
        print(f"Porta: {PORT} @ {BAUD} baud\n")
        
        print("Estabilizando (3s)...")
        time.sleep(3)
        ser.reset_input_buffer()
        ser.reset_output_buffer()
        
        # TESTE 1: Comando Q (versão)
        print("\n=== TESTE 1: Comando Q (versão) ===")
        ser.write(b'Q')
        time.sleep(0.2)
        resp = ser.read(64)
        print(f"  RX ({len(resp)} bytes): {resp.hex()}")
        if resp:
            try:
                text = resp.decode('ascii', errors='ignore').strip()
                print(f"  Texto: {text}")
            except:
                pass
        
        time.sleep(0.5)
        ser.reset_input_buffer()
        
        # TESTE 2: Comando 'r' 0x30 - Live Data
        print("\n=== TESTE 2: r 0x30 offset=140 len=8 ===")
        # r(0x72) + ignored(0x00) + cmd(0x30) + offset_lo(0x8c) + offset_hi(0x00) + len_lo(0x08) + len_hi(0x00)
        cmd_r = bytes([0x72, 0x00, 0x30, 0x8c, 0x00, 0x08, 0x00])
        ser.write(cmd_r)
        print(f"  TX: {cmd_r.hex()}")
        
        # Aguarda transmissão completa (legacy usa sendValues que pode precisar de múltiplos loops)
        print("  Aguardando resposta (3s)...")
        time.sleep(3)
        
        resp = ser.read(256)
        print(f"  RX ({len(resp)} bytes): {resp.hex()}")
        
        data = parse_live_data(resp)
        if data:
            print(f"  [OK] Trip: {data['trip_dam']} dam = {data['trip_km']:.2f} km")
            print(f"       Fuel: {data['fuel_ml']} ml = {data['fuel_l']:.3f} L")
            print(f"       Avg:  {data['avg_km_l']:.2f} km/L")
            print(f"       Inst: {data['inst_km_l']:.2f} km/L")
        elif len(resp) > 0:
            print(f"  [AVISO] Dados recebidos mas formato inesperado")
        
        time.sleep(0.5)
        ser.reset_input_buffer()
        
        # TESTE 3: Comando 'p' page 0
        print("\n=== TESTE 3: p page=0 offset=140 len=8 ===")
        # p(0x70) + page_hi(0x00) + page_lo(0x00) + offset_lo(0x8c) + offset_hi(0x00) + len_lo(0x08) + len_hi(0x00)
        cmd_p = bytes([0x70, 0x00, 0x00, 0x8c, 0x00, 0x08, 0x00])
        ser.write(cmd_p)
        print(f"  TX: {cmd_p.hex()}")
        
        print("  Aguardando resposta (3s)...")
        time.sleep(3)
        
        resp = ser.read(256)
        print(f"  RX ({len(resp)} bytes): {resp.hex()}")
        
        data = parse_live_data(resp)
        if data:
            print(f"  [OK] Trip: {data['trip_dam']} dam = {data['trip_km']:.2f} km")
            print(f"       Fuel: {data['fuel_ml']} ml = {data['fuel_l']:.3f} L")
        elif len(resp) > 0:
            print(f"  [AVISO] Dados recebidos mas formato inesperado")
        
        time.sleep(0.5)
        ser.reset_input_buffer()
        
        # TESTE 4: Comando S (product string)
        print("\n=== TESTE 4: Comando S (product string) ===")
        ser.write(b'S')
        time.sleep(0.2)
        resp = ser.read(64)
        print(f"  RX ({len(resp)} bytes): {resp.hex()}")
        if resp:
            try:
                text = resp.decode('ascii', errors='ignore').strip()
                print(f"  Texto: {text}")
            except:
                pass
        
        print("\n=== TESTES CONCLUÍDOS ===")
        
except serial.SerialException as e:
    print(f"[ERRO] Porta serial: {e}")
except Exception as e:
    print(f"[ERRO] {e}")
    import traceback; traceback.print_exc()