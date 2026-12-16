#!/usr/bin/env python3
"""Teste legacy 'r' com espera longa para transmissão completar"""

import serial
import time

PORT = 'COM3'
BAUD = 115200

try:
    with serial.Serial(PORT, BAUD, timeout=5.0) as ser:
        print("Estabilizando (3s)...")
        time.sleep(3)
        ser.reset_input_buffer()
        ser.reset_output_buffer()
        
        # Legacy 'r' command
        print("\n=== LEGACY: r 0x30 offset=140 len=8 ===")
        # r + ignored(0) + cmd(0x30) + offset_lo(0x8c) + offset_hi(0x00) + len_lo(0x08) + len_hi(0x00)
        cmd = bytes([0x72, 0x00, 0x30, 0x8c, 0x00, 0x08, 0x00])
        ser.write(cmd)
        print(f"  Enviado: {cmd.hex()}")
        
        # Espera longa - o firmware transmite em múltiplos loops
        print("  Aguardando resposta (5s)...")
        time.sleep(5)
        
        resp = ser.read(256)
        print(f"  Recebido ({len(resp)} bytes): {resp.hex()}")
        
        if len(resp) >= 9 and resp[0] == 0x00:
            d = resp[1:9]
            trip = d[0] | (d[1] << 8)
            fuel = d[2] | (d[3] << 8)
            avg = d[4] | (d[5] << 8)
            inst = d[6] | (d[7] << 8)
            print(f"  Trip: {trip} dam = {trip/100:.2f} km")
            print(f"  Fuel: {fuel} ml = {fuel/1000:.3f} L")
            print(f"  Avg:  {avg/100:.2f} km/L")
            print(f"  Inst: {inst/100:.2f} km/L")
        elif len(resp) > 0:
            print(f"  Dados brutos: {resp.hex()}")
        
except Exception as e:
    print(f"Erro: {e}")
    import traceback; traceback.print_exc()