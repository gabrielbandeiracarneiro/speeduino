#!/usr/bin/env python3
"""Teste novo protocolo lendo tudo disponível"""

import serial
import time
import struct
import zlib

PORT = 'COM3'
BAUD = 115200

def crc32_raw(data):
    return zlib.crc32(data) & 0xFFFFFFFF

def send_cmd(ser, cmd, payload=b''):
    pkt = bytes([cmd]) + payload
    length = struct.pack('<H', len(pkt))
    crc = struct.pack('<I', crc32_raw(pkt))
    full = length + pkt + crc
    
    ser.reset_input_buffer()
    ser.write(full)
    print(f"  TX ({len(full)}): {full.hex()}")
    
    # Lê tudo disponível por até 2s
    time.sleep(0.2)
    resp = b''
    start = time.time()
    while time.time() - start < 2.0:
        chunk = ser.read(256)
        if chunk:
            resp += chunk
            print(f"  Chunk: {chunk.hex()}")
        time.sleep(0.02)
    return resp

try:
    with serial.Serial(PORT, BAUD, timeout=2.0) as ser:
        print("Estabilizando (3s)...")
        time.sleep(3)
        ser.reset_input_buffer()
        ser.reset_output_buffer()
        
        # Teste Q
        print("\n=== Q ===")
        resp = send_cmd(ser, 0x51)
        print(f"  Total RX ({len(resp)}): {resp.hex()}")
        
        time.sleep(1)
        
        # Teste r 0x30
        print("\n=== r 0x30 ===")
        payload = bytes([0x00, 0x30, 0x8c, 0x00, 0x08, 0x00])
        resp = send_cmd(ser, 0x72, payload)
        print(f"  Total RX ({len(resp)}): {resp.hex()}")
        
        if len(resp) >= 2:
            # Tenta parsear
            print(f"  Byte0 (retcode): 0x{resp[0]:02x}")
            if len(resp) >= 9 and resp[0] == 0x00:
                d = resp[1:9]
                trip = d[0] | (d[1] << 8)
                fuel = d[2] | (d[3] << 8)
                avg = d[4] | (d[5] << 8)
                inst = d[6] | (d[7] << 8)
                print(f"  Trip: {trip/100:.2f} km, Fuel: {fuel/1000:.3f} L")
                print(f"  Avg: {avg/100:.2f}, Inst: {inst/100:.2f} km/L")
        
        time.sleep(1)
        
        # Teste p
        print("\n=== p page 0 ===")
        payload = bytes([0x00, 0x00, 0x8c, 0x00, 0x08, 0x00])
        resp = send_cmd(ser, 0x70, payload)
        print(f"  Total RX ({len(resp)}): {resp.hex()}")
        
except Exception as e:
    print(f"Erro: {e}")
    import traceback; traceback.print_exc()