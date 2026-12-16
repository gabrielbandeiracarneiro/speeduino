#!/usr/bin/env python3
"""Teste múltiplos offsets para confirmar comunicação"""

import serial
import time

PORT = 'COM3'
BAUD = 115200

def send_legacy_r(ser, offset, length=8):
    """Envia comando 'r' legacy para offset específico"""
    # r + ignored + cmd(0x30) + offset_lo + offset_hi + len_lo + len_hi
    cmd = bytes([0x72, 0x00, 0x30, offset & 0xFF, (offset >> 8) & 0xFF, length & 0xFF, (length >> 8) & 0xFF])
    ser.write(cmd)
    time.sleep(2)  # Aguarda transmissão legacy completar
    resp = ser.read(256)
    return resp

def parse_bytes(resp, offset_name):
    if len(resp) >= 9 and resp[0] == 0x00:
        data = resp[1:9]
        vals = [f"0x{b:02x}" for b in data]
        print(f"  {offset_name}: {vals} = bytes: {data.hex()}")
        # Tenta interpretar como valores conhecidos
        if len(data) >= 2:
            v16_0 = data[0] | (data[1] << 8)
            v16_1 = data[2] | (data[3] << 8) if len(data) >= 4 else 0
            v16_2 = data[4] | (data[5] << 8) if len(data) >= 6 else 0
            v16_3 = data[6] | (data[7] << 8) if len(data) >= 8 else 0
            print(f"    u16: [{v16_0}, {v16_1}, {v16_2}, {v16_3}]")
        return True
    elif len(resp) > 0:
        print(f"  {offset_name}: {len(resp)} bytes = {resp.hex()}")
    else:
        print(f"  {offset_name}: SEM RESPOSTA")
    return False

try:
    with serial.Serial(PORT, BAUD, timeout=5.0) as ser:
        print("=== TESTE MÚLTIPLOS OFFSETS ===")
        time.sleep(3)
        ser.reset_input_buffer()
        ser.reset_output_buffer()
        
        # Offsets conhecidos do logger.cpp
        offsets = [
            (0, "secl + status1 + engine + syncLoss"),
            (4, "MAP (2 bytes)"),
            (6, "IAT + Coolant"),
            (8, "batCorr + battery10 + O2 + egoCorr"),
            (14, "RPM (2 bytes)"),
            (24, "advance + TPS"),
            (76, "PW1-PW4 (8 bytes)"),
            (104, "VSS (speed) + gear"),
            (107, "fuelPressure + oilPressure"),
            (140, "Trip/Fuel Consumption (zeros se motor parado)"),
        ]
        
        for offset, desc in offsets:
            print(f"\n=== Offset {offset} ({desc}) ===")
            resp = send_legacy_r(ser, offset, 8)
            parse_bytes(resp, f"offset_{offset}")
            
            ser.reset_input_buffer()
            time.sleep(0.3)
        
        print("\n=== CONCLUÍDO ===")
        
except Exception as e:
    print(f"Erro: {e}")
    import traceback; traceback.print_exc()