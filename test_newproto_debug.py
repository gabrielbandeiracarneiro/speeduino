#!/usr/bin/env python3
"""Debug do novo protocolo - testa com delays maiores"""

import serial
import time
import struct
import zlib

PORT = 'COM3'
BAUD = 115200

def crc32_raw(data):
    return zlib.crc32(data) & 0xFFFFFFFF

def send_cmd(ser, cmd, payload=b'', wait_after=0.5):
    pkt = bytes([cmd]) + payload
    length = struct.pack('<H', len(pkt))
    crc = struct.pack('<I', crc32_raw(pkt))
    ser.reset_input_buffer()
    ser.write(length + pkt + crc)
    print(f"  TX: { (length + pkt + crc).hex() }")
    time.sleep(wait_after)
    
    # Lê tudo que estiver disponível
    resp = b''
    for _ in range(10):
        chunk = ser.read(256)
        if chunk:
            resp += chunk
        time.sleep(0.05)
    return resp

try:
    with serial.Serial(PORT, BAUD, timeout=2.0) as ser:
        print("Estabilizando (3s)...")
        time.sleep(3)
        ser.reset_input_buffer()
        ser.reset_output_buffer()
        
        # Teste 1: Q com delay longo
        print("\n=== Q (delay 500ms) ===")
        resp = send_cmd(ser, 0x51, wait_after=0.5)
        print(f"  RX ({len(resp)}): {resp.hex()}")
        
        time.sleep(1)
        
        # Teste 2: r 0x30
        print("\n=== r 0x30 (delay 1s) ===")
        payload = bytes([0x00, 0x30, 0x8c, 0x00, 0x08, 0x00])
        resp = send_cmd(ser, 0x72, payload, wait_after=1.0)
        print(f"  RX ({len(resp)}): {resp.hex()}")
        
        time.sleep(1)
        
        # Teste 3: p page 0
        print("\n=== p page 0 (delay 1s) ===")
        payload = bytes([0x00, 0x00, 0x8c, 0x00, 0x08, 0x00])
        resp = send_cmd(ser, 0x70, payload, wait_after=1.0)
        print(f"  RX ({len(resp)}): {resp.hex()}")
        
except Exception as e:
    print(f"Erro: {e}")
    import traceback; traceback.print_exc()