#!/usr/bin/env python3
"""
Teste de comunicação serial com Speeduino - PROTOCOLO CORRETO v3
Descobertas:
- Request (PC->FW): Length LE, Payload, CRC LE (RAW, NÃO invertido)
- Response (FW->PC): Length BE, Payload, CRC BE (às vezes RAW, às vezes ~CRC)
- Firmware usa FastCRC32 (polinômio padrão 0x04C11DB7 = mesmo zlib.crc32)
"""

import serial
import time
import sys
import struct
import zlib

# ============================================
PORT = 'COM3'
BAUD = 115200
# ============================================

def crc32_raw(data):
    """CRC32 RAW (padrão zlib/FastCRC32), sem inversão"""
    return zlib.crc32(data) & 0xFFFFFFFF

def crc32_inverted(data):
    """CRC32 invertido (~CRC) - usado pelo firmware em alguns responses"""
    return (~zlib.crc32(data)) & 0xFFFFFFFF

def send_command(ser, cmd_byte, payload_data=b''):
    payload = bytes([cmd_byte]) + payload_data
    length = len(payload)
    
    # Request: Length LE
    length_bytes = struct.pack('<H', length)
    
    # Request: CRC RAW (NÃO invertido) - LE
    crc = crc32_raw(payload)
    crc_bytes = struct.pack('<I', crc)
    
    packet = length_bytes + payload + crc_bytes
    
    print(f"  [TX] {len(packet)} bytes: {packet.hex()}")
    print(f"       Len: {length} (0x{length:04x}) LE | Cmd: 0x{cmd_byte:02x} | CRC: 0x{crc:08x} LE (RAW)")
    
    ser.reset_input_buffer()
    ser.write(packet)
    time.sleep(0.15)
    
    # Response: Length BE
    resp_len_bytes = ser.read(2)
    if len(resp_len_bytes) < 2:
        print(f"  [ERRO] Timeout lendo length")
        return None
    resp_len = struct.unpack('>H', resp_len_bytes)[0]
    print(f"  [RX] Len: {resp_len} (0x{resp_len:04x}) BE")
    
    if resp_len == 0 or resp_len > 1024:
        print(f"  [ERRO] Length inválido: {resp_len}")
        return None
    
    resp_payload = ser.read(resp_len)
    if len(resp_payload) < resp_len:
        print(f"  [ERRO] Payload incompleto: {len(resp_payload)}/{resp_len}")
        if resp_payload:
            print(f"       Parcial: {resp_payload.hex()}")
        return None
    
    # Response: CRC BE
    resp_crc_bytes = ser.read(4)
    if len(resp_crc_bytes) < 4:
        print(f"  [ERRO] Timeout lendo CRC")
        return None
    resp_crc = struct.unpack('>I', resp_crc_bytes)[0]
    
    # Tenta validar CRC (pode ser RAW ou INVERTIDO)
    calc_raw = crc32_raw(resp_payload)
    calc_inv = crc32_inverted(resp_payload)
    
    crc_ok = False
    crc_type = ""
    if resp_crc == calc_raw:
        crc_ok = True
        crc_type = "RAW"
    elif resp_crc == calc_inv:
        crc_ok = True
        crc_type = "INVERTIDO"
    
    print(f"  [RX] Payload ({len(resp_payload)}): {resp_payload.hex()}")
    print(f"       CRC recv: 0x{resp_crc:08x} BE | calc RAW: 0x{calc_raw:08x} | calc INV: 0x{calc_inv:08x}")
    if crc_ok:
        print(f"       [OK] CRC OK ({crc_type})")
    else:
        print(f"       [AVISO] CRC mismatch")
    
    return resp_payload

def parse_live_data(resp):
    if len(resp) < 2 or resp[0] != 0x00:
        if len(resp) > 0:
            print(f"  [ERRO] Return code: 0x{resp[0]:02x} (esperado 0x00)")
        return None
    d = resp[1:]
    if len(d) < 8:
        print(f"  [ERRO] Dados curtos: {len(d)} bytes")
        return None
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

def main():
    print(f"=== Speeduino Test v3 ===")
    print(f"Porta: {PORT} @ {BAUD} baud\n")
    
    try:
        with serial.Serial(PORT, BAUD, timeout=2.0) as ser:
            print("Estabilizando (2s)...")
            time.sleep(2)
            ser.reset_input_buffer()
            ser.reset_output_buffer()
            
            # TESTE 1: Q (versão)
            print("\n=== TESTE 1: Comando Q ===")
            resp = send_command(ser, 0x51)
            if resp and len(resp) > 1:
                try:
                    print(f"  Texto: {resp[1:].decode('ascii', errors='ignore').strip()}")
                except:
                    pass
            time.sleep(0.2)
            
            # TESTE 2: r 0x30 (Live Data offset 140, len 8)
            print("\n=== TESTE 2: r 0x30 offset=140 len=8 ===")
            payload_r = bytes([0x00, 0x30, 0x8c, 0x00, 0x08, 0x00])
            resp = send_command(ser, 0x72, payload_r)
            if resp:
                data = parse_live_data(resp)
                if data:
                    print(f"  [OK] Trip: {data['trip_km']:.2f} km | Fuel: {data['fuel_l']:.3f} L")
                    print(f"       Avg: {data['avg_km_l']:.2f} km/L | Inst: {data['inst_km_l']:.2f} km/L")
            time.sleep(0.2)
            
            # TESTE 3: p page 0
            print("\n=== TESTE 3: p page=0 offset=140 len=8 ===")
            payload_p = bytes([0x00, 0x00, 0x8c, 0x00, 0x08, 0x00])
            resp = send_command(ser, 0x70, payload_p)
            if resp:
                data = parse_live_data(resp)
                if data:
                    print(f"  [OK] Trip: {data['trip_km']:.2f} km | Fuel: {data['fuel_l']:.3f} L")
            time.sleep(0.2)
            
            # TESTE 4: S (product string)
            print("\n=== TESTE 4: Comando S ===")
            resp = send_command(ser, 0x53)
            if resp and len(resp) > 1:
                try:
                    print(f"  Texto: {resp[1:].decode('ascii', errors='ignore').strip()}")
                except:
                    pass
            
            print("\n=== CONCLUÍDO ===")
            
    except serial.SerialException as e:
        print(f"[ERRO] Porta: {e}")
        sys.exit(1)
    except Exception as e:
        print(f"[ERRO] {e}")
        import traceback; traceback.print_exc()
        sys.exit(1)

if __name__ == '__main__':
    main()