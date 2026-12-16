#!/usr/bin/env python3
"""Teste comando Q no formato LEGACY (sem length/CRC)"""

import serial
import time

PORT = 'COM3'
BAUD = 115200

try:
    with serial.Serial(PORT, BAUD, timeout=2.0) as ser:
        print("Estabilizando (2s)...")
        time.sleep(2)
        ser.reset_input_buffer()
        ser.reset_output_buffer()
        
        # Formato LEGACY: apenas envia 'Q' (0x51)
        print("\n=== TESTE LEGACY: Comando Q ===")
        ser.write(b'Q')
        time.sleep(0.1)
        resp = ser.read(64)
        print(f"Recebido ({len(resp)} bytes): {resp.hex()}")
        try:
            print(f"Texto: {resp.decode('ascii', errors='ignore').strip()}")
        except:
            pass
        
        time.sleep(0.5)
        
        # Testa 'r' legacy (formato antigo)
        print("\n=== TESTE LEGACY: Comando r 0x30 ===")
        # Formato legacy r: 'r' + ignored + cmd + offset_lo + offset_hi + len_lo + len_hi
        cmd = bytes([0x72, 0x00, 0x30, 0x8c, 0x00, 0x08, 0x00])
        ser.write(cmd)
        time.sleep(0.15)
        resp = ser.read(64)
        print(f"Recebido ({len(resp)} bytes): {resp.hex()}")
        
except Exception as e:
    print(f"Erro: {e}")
    import traceback; traceback.print_exc()