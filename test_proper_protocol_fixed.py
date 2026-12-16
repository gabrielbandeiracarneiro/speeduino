#!/usr/bin/env python3
"""
Teste de comunicação serial com Speeduino - PROTOCOLO CORRETO (corrigido)
Protocolo Speeduino é ASSIMÉTRICO:
- Request (PC->FW): Length e CRC em LITTLE ENDIAN
- Response (FW->PC): Length e CRC em BIG ENDIAN
"""

import serial
import time
import sys
import struct
import zlib

# ============================================
# CONFIGURAÇÃO - AJUSTE A PORTA AQUI
# ============================================
PORT = 'COM3'
BAUD = 115200
TIMEOUT = 2.0
# ============================================

def crc32_speeduino(data):
    """Calcula CRC32 como o Speeduino (~CRC32 standard)"""
    crc = zlib.crc32(data) & 0xFFFFFFFF
    return (~crc) & 0xFFFFFFFF

def send_command(ser, cmd_byte, payload_data=b''):
    """
    Envia comando no formato Request (Little Endian para length e CRC)
    """
    payload = bytes([cmd_byte]) + payload_data
    length = len(payload)
    
    # Request: Length em LITTLE ENDIAN
    length_bytes = struct.pack('<H', length)
    
    # Request: CRC em LITTLE ENDIAN
    crc = crc32_speeduino(payload)
    crc_bytes = struct.pack('<I', crc)
    
    packet = length_bytes + payload + crc_bytes
    
    print(f"  [TX] Enviando ({len(packet)} bytes): {packet.hex()}")
    print(f"       Length: {length} (0x{length:04x}) LE")
    print(f"       Cmd: 0x{cmd_byte:02x} ({chr(cmd_byte) if 32 <= cmd_byte < 127 else '?'})")
    print(f"       Payload: {payload.hex()}")
    print(f"       CRC32: 0x{crc:08x} LE")
    
    ser.reset_input_buffer()
    ser.write(packet)
    time.sleep(0.15)
    
    # Lê resposta: Length em BIG ENDIAN (protocolo assimétrico!)
    resp_len_bytes = ser.read(2)
    if len(resp_len_bytes) < 2:
        print(f"  [ERRO] Timeout lendo length da resposta")
        return None
    
    # Response: Length em BIG ENDIAN
    resp_len = struct.unpack('>H', resp_len_bytes)[0]
    print(f"  [RX] Resposta length: {resp_len} (0x{resp_len:04x}) BE")
    
    if resp_len == 0:
        print(f"  [ERRO] Resposta com length 0")
        return None
    
    if resp_len > 1024:
        print(f"  [AVISO] Length grande: {resp_len}, limitando a 1024")
        resp_len = 1024
    
    # Lê payload da resposta
    resp_payload = ser.read(resp_len)
    if len(resp_payload) < resp_len:
        print(f"  [ERRO] Timeout lendo payload: esperado {resp_len}, recebido {len(resp_payload)}")
        # Retorna o que conseguiu ler para debug
        if len(resp_payload) > 0:
            print(f"       Dados parciais: {resp_payload.hex()}")
        return None
    
    # Lê CRC da resposta (4 bytes, BIG ENDIAN)
    resp_crc_bytes = ser.read(4)
    if len(resp_crc_bytes) < 4:
        print(f"  [ERRO] Timeout lendo CRC da resposta")
        return None
    
    # Response: CRC em BIG ENDIAN
    resp_crc = struct.unpack('>I', resp_crc_bytes)[0]
    calc_crc = crc32_speeduino(resp_payload)
    
    print(f"  [RX] Resposta payload ({len(resp_payload)} bytes): {resp_payload.hex()}")
    print(f"       CRC recebido: 0x{resp_crc:08x} BE, calculado: 0x{calc_crc:08x} LE")
    
    # CRC no firmware é calculado igual, mas transmitido em BE
    # Precisamos comparar: resp_crc (BE) vs calc_crc (host order)
    # O firmware faz reverse_bytes no CRC antes de enviar (BE na wire)
    # Então resp_crc (já convertido de BE para host) deve igualar calc_crc
    if resp_crc != calc_crc:
        print(f"  [AVISO] CRC MISMATCH (pode ser normal se firmware usa CRC diferente)")
        # Não retorna None, continua para ver os dados
    else:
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
    print(f"=== Speeduino Serial Test (PROTOCOLO CORRETO v2) ===")
    print(f"Porta: {PORT} @ {BAUD} baud")
    print()
    
    try:
        with serial.Serial(PORT, BAUD, timeout=2.0) as ser:
            print("Aguardando estabilização (2s)...")
            time.sleep(2)
            ser.reset_input_buffer()
            ser.reset_output_buffer()
            
            # TESTE 1: Comando Q (versão) - cmd 0x51 = 'Q'
            print("\n=== TESTE 1: Comando Q (versão) ===")
            resp = send_command(ser, 0x51)
            if resp:
                print(f"  Resposta completa: {resp.hex()}")
                try:
                    text = resp[1:].decode('ascii', errors='ignore').strip()
                    print(f"  Texto: {text}")
                except:
                    pass
            
            time.sleep(0.2)
            
            # TESTE 2: Comando 'r' 0x30 - Live Data
            print("\n=== TESTE 2: r 0x30 offset=140 len=8 ===")
            payload_r = bytes([0x00, 0x30, 0x8c, 0x00, 0x08, 0x00])
            resp = send_command(ser, 0x72, payload_r)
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
            
            # TESTE 3: Comando 'p' page 0 offset 140 len 8
            print("\n=== TESTE 3: p page=0 offset=140 len=8 ===")
            payload_p = bytes([0x00, 0x00, 0x8c, 0x00, 0x08, 0x00])
            resp = send_command(ser, 0x70, payload_p)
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
            
            # TESTE 4: Comando 'S' (product string)
            print("\n=== TESTE 4: Comando S (product string) ===")
            resp = send_command(ser, 0x53)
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
        print(f"Verifique se a porta {PORT} esta correta e nao esta em uso por outro programa")
        sys.exit(1)
    except Exception as e:
        print(f"\n[ERRO] ERRO INESPERADO: {e}")
        import traceback
        traceback.print_exc()
        sys.exit(1)

if __name__ == '__main__':
    main()