#!/usr/bin/env python3
"""
Teste de comunicação serial com Speeduino - PROTOCOLO CORRETO
Protocolo novo (não legacy):
- 2 bytes: length (little endian) 
- N bytes: payload (primeiro byte = comando)
- 4 bytes: CRC32 (little endian, ~CRC dos N bytes do payload)
"""

import serial
import time
import sys
import struct
import zlib

# ============================================
# CONFIGURAÇÃO - AJUSTE A PORTA AQUI
# ============================================
PORT = 'COM3'      # Windows: 'COM3', 'COM4', etc.
                   # Linux: '/dev/ttyUSB0', '/dev/ttyACM0'
                   # macOS: '/dev/tty.usbserial-...'
BAUD = 115200
TIMEOUT = 2.0
# ============================================

def crc32_speeduino(data):
    """Calcula CRC32 como o Speeduino (bitwise reflection)"""
    # Speeduino usa FastCRC32 que é CRC-32/MPEG-2 (polynomial 0x104C11DB7)
    # Com reflexão de entrada e saída, XOR final 0xFFFFFFFF
    crc = zlib.crc32(data) & 0xFFFFFFFF
    # O Speeduino faz ~CRC no final (bitwise NOT)
    return (~crc) & 0xFFFFFFFF

def send_command(ser, cmd_byte, payload_data=b''):
    """
    Envia comando no formato correto do Speeduino
    Formato: [length_lo][length_hi][cmd][payload...][crc_lo][crc_hi][crc_hi2][crc_hi3]
    """
    # Payload = command byte + data
    payload = bytes([cmd_byte]) + payload_data
    length = len(payload)
    
    # Length é little endian (2 bytes)
    length_bytes = struct.pack('<H', length)
    
    # CRC32 do payload
    crc = crc32_speeduino(payload)
    crc_bytes = struct.pack('<I', crc)
    
    # Monta pacote completo
    packet = length_bytes + payload + crc_bytes
    
    print(f"  Enviando ({len(packet)} bytes): {packet.hex()}")
    print(f"    Length: {length} (0x{length:04x})")
    print(f"    Cmd: 0x{cmd_byte:02x} ({chr(cmd_byte) if 32 <= cmd_byte < 127 else '?'})")
    print(f"    Payload: {payload.hex()}")
    print(f"    CRC32: 0x{crc:08x}")
    
    ser.reset_input_buffer()
    ser.write(packet)
    time.sleep(0.1)
    
    # Lê resposta: primeiro 2 bytes = length da resposta
    resp_len_bytes = ser.read(2)
    if len(resp_len_bytes) < 2:
        print(f"  [ERRO] Timeout lendo length da resposta")
        return None
    
    resp_len = struct.unpack('<H', resp_len_bytes)[0]
    print(f"  Resposta length: {resp_len} (0x{resp_len:04x})")
    
    if resp_len == 0:
        print(f"  [ERRO] Resposta com length 0")
        return None
    
    if resp_len > 1024:
        print(f"  [ERRO] Length suspeito: {resp_len}")
        # Tenta ler mesmo assim
    
    # Le payload da resposta
    resp_payload = ser.read(resp_len)
    if len(resp_payload) < resp_len:
        print(f"  [ERRO] Timeout lendo payload: esperado {resp_len}, recebido {len(resp_payload)}")
        return None
    
    # Le CRC da resposta (4 bytes)
    resp_crc_bytes = ser.read(4)
    if len(resp_crc_bytes) < 4:
        print(f"  [ERRO] Timeout lendo CRC da resposta")
        return None
    
    resp_crc = struct.unpack('<I', resp_crc_bytes)[0]
    calc_crc = crc32_speeduino(resp_payload)
    
    print(f"  Resposta payload ({len(resp_payload)} bytes): {resp_payload.hex()}")
    print(f"  CRC recebido: 0x{resp_crc:08x}, calculado: 0x{calc_crc:08x}")
    
    if resp_crc != calc_crc:
        print(f"  [ERRO] CRC MISMATCH!")
        return None
    
    print(f"  [OK] CRC OK")
    return resp_payload

def parse_live_data(resp):
    """Parseia resposta live data (primeiro byte deve ser 0x00 = SERIAL_RC_OK)"""
    if len(resp) < 2:
        return None
    if resp[0] != 0x00:
        print(f"  [ERRO] Return code nao e OK: 0x{resp[0]:02x}")
        return None
    
    d = resp[1:]
    if len(d) < 8:
        print(f"  [ERRO] Dados insuficientes: {len(d)} bytes (esperado >= 8)")
        return None
    
    trip = d[0] | (d[1] << 8)
    fuel = d[2] | (d[3] << 8)
    avg  = d[4] | (d[5] << 8)
    inst = d[6] | (d[7] << 8)
    
    return {
        'trip_dam': trip,
        'trip_km': trip / 100.0,
        'fuel_ml': fuel,
        'fuel_l': fuel / 1000.0,
        'avg_x100': avg,
        'avg_km_l': avg / 100.0,
        'inst_x100': inst,
        'inst_km_l': inst / 100.0
    }

def main():
    print(f"=== Speeduino Serial Test (PROTOCOLO CORRETO) ===")
    print(f"Porta: {PORT} @ {BAUD} baud")
    print()
    
    try:
        with serial.Serial(PORT, BAUD, timeout=2.0) as ser:
            # Aguarda estabilizar (reset do Arduino ao abrir porta)
            print("Aguardando estabilização (2s)...")
            time.sleep(2)
            ser.reset_input_buffer()
            ser.reset_output_buffer()
            
            # ---------------------------------------------------
            # TESTE 1: Comando Q (versão) - cmd 0x51 = 'Q'
            # Payload: apenas o comando 'Q' (sem data extra)
            # ---------------------------------------------------
            print("\n=== TESTE 1: Comando Q (versão) ===")
            resp = send_command(ser, 0x51)  # 'Q'
            if resp:
                print(f"  Resposta completa: {resp.hex()}")
                try:
                    text = resp[1:].decode('ascii', errors='ignore').strip()
                    print(f"  Texto: {text}")
                except:
                    pass
            
            time.sleep(0.2)
            
            # ---------------------------------------------------
            # TESTE 2: Comando 'r' 0x30 - Live Data
            # Formato payload: 'r' + ignored(0x00) + cmd(0x30) + offset_lo + offset_hi + len_lo + len_hi
            # offset=140 (0x008c), length=8 (0x0008)
            # ---------------------------------------------------
            print("\n=== TESTE 2: r 0x30 offset=140 len=8 ===")
            # r + ignored(0x00) + cmd(0x30) + offset_lo(0x8c) + offset_hi(0x00) + len_lo(0x08) + len_hi(0x00)
            payload_r = bytes([0x00, 0x30, 0x8c, 0x00, 0x08, 0x00])
            resp = send_command(ser, 0x72, payload_r)  # 'r' = 0x72
            if resp:
                data = parse_live_data(resp)
                if data:
                    print(f"  [OK] SUCESSO - Live Data valido:")
                    print(f"    Trip Odometer: {data['trip_dam']} dam = {data['trip_km']:.2f} km")
                    print(f"    Total Fuel:    {data['fuel_ml']} ml = {data['fuel_l']:.3f} L")
                    print(f"    Avg Consumption: {data['avg_x100']} = {data['avg_km_l']:.2f} km/L")
                    print(f"    Inst Consumption: {data['inst_x100']} = {data['inst_km_l']:.2f} km/L")
                else:
                    print(f"  [ERRO] Falha ao parsear live data")
            
            time.sleep(0.2)
            
            # ---------------------------------------------------
            # TESTE 3: Comando 'p' page 0 offset 140 len 8
            # Formato payload: 'p' + page_hi + page_lo + offset_lo + offset_hi + len_lo + len_hi
            # page=0, offset=140 (0x008c), length=8 (0x0008)
            # ---------------------------------------------------
            print("\n=== TESTE 3: p page=0 offset=140 len=8 ===")
            payload_p = bytes([0x00, 0x00, 0x8c, 0x00, 0x08, 0x00])
            resp = send_command(ser, 0x70, payload_p)  # 'p' = 0x70
            if resp:
                print(f"  Resposta: {resp.hex()}")
                if len(resp) >= 9 and resp[0] == 0x00:
                    data = parse_live_data(resp)
                    if data:
                        print(f"  [OK] SUCESSO (page 0):")
                        print(f"    Trip: {data['trip_dam']} dam = {data['trip_km']:.2f} km")
                        print(f"    Fuel: {data['fuel_ml']} ml = {data['fuel_l']:.3f} L")
                    else:
                        print(f"  [ERRO] Dados invalidos")
                else:
                    print(f"  [ERRO] Resposta invalida")
            
            time.sleep(0.2)
            
            # ---------------------------------------------------
            # TESTE 4: Comando 'S' (product string)
            # ---------------------------------------------------
            print("\n=== TESTE 4: Comando S (product string) ===")
            resp = send_command(ser, 0x53)  # 'S' = 0x53
            if resp:
                print(f"  Resposta: {resp.hex()}")
                try:
                    text = resp[1:].decode('ascii', errors='ignore').strip()
                    print(f"  Texto: {text}")
                except:
                    pass
            
            print("\n=== TESTES CONCLUIDOS ===")
            
    except serial.SerialException as e:
        print(f"\n[ERRO] ERRO DE PORTA SERIAL: {e}")
        print(f"Verifique se a porta {PORT} está correta e nao esta em uso por outro programa (TunerStudio, Arduino IDE, etc)")
        sys.exit(1)
    except Exception as e:
        print(f"\n[ERRO] ERRO INESPERADO: {e}")
        import traceback
        traceback.print_exc()
        sys.exit(1)

if __name__ == '__main__':
    main()