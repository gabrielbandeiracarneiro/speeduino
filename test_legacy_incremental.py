#!/usr/bin/env python3
"""Teste legacy com leitura incremental (múltiplos reads)"""

import serial
import time

PORT = 'COM3'
BAUD = 115200

try:
    with serial.Serial(PORT, BAUD, timeout=5.0) as ser:
        print("=== SPEEDUINO LEGACY INCREMENTAL ===")
        time.sleep(3)
        ser.reset_input_buffer()
        ser.reset_output_buffer()
        
        # Teste r 0x30 com leitura contínua
        print("\n=== r 0x30 - leitura contínua 10s ===")
        cmd = bytes([0x72, 0x00, 0x30, 0x8c, 0x00, 0x08, 0x00])
        ser.write(cmd)
        print(f"TX: {cmd.hex()}")
        
        all_data = b''
        start = time.time()
        while time.time() - start < 10:
            chunk = ser.read(64)
            if chunk:
                all_data += chunk
                print(f"  [{time.time()-start:.1f}s] Chunk ({len(chunk)}): {chunk.hex()}")
            time.sleep(0.1)
        
        print(f"\nTotal: {len(all_data)} bytes: {all_data.hex()}")
        
        if len(all_data) >= 9 and all_data[0] == 0x00:
            d = all_data[1:9]
            trip = d[0] | (d[1] << 8)
            fuel = d[2] | (d[3] << 8)
            avg = d[4] | (d[5] << 8)
            inst = d[6] | (d[7] << 8)
            print(f"\n[OK] Trip: {trip} dam = {trip/100:.2f} km")
            print(f"     Fuel: {fuel} ml = {fuel/1000:.3f} L")
            print(f"     Avg:  {avg/100:.2f} km/L")
            print(f"     Inst: {inst/100:.2f} km/L")
        elif len(all_data) > 0:
            print(f"\nDados parciais recebidos")
        
except Exception as e:
    print(f"Erro: {e}")
    import traceback; traceback.print_exc()