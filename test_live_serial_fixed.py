#!/usr/bin/env python3
"""
Teste de comunicação serial com Speeduino - FORMATO CORRETO
Comando 'r' fixado: r + ignored(0x00) + cmd(0x30) + offset(2) + length(2)
"""

import serial
import time
import sys

# ============================================
# CONFIGURAÇÃO - AJUSTE A PORTA AQUI
# ============================================
PORT = 'COM3'      # Windows: 'COM3', 'COM4', etc.
                   # Linux: '/dev/ttyUSB0', '/dev/ttyACM0'
                   # macOS: '/dev/tty.usbserial-...'
BAUD = 115200
TIMEOUT = 2.0
# ============================================

def send_cmd(ser, data, wait=0.1):
    """Envia comando e lê resposta"""
    ser.reset_input_buffer()
    ser.write(data)
    time.sleep(wait)
    return ser.read(256)

def parse_live_data(resp):
    """Parseia resposta live data (offset 140, len 8)"""
    if len(resp) < 9:
        return None
    if resp[0] != 0x00:
        return None
    
    d = resp[1:]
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
    print(f"=== Speeduino Serial Test (FORMATO CORRETO) ===")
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
            # TESTE 1: Comando Q (versão)
            # ---------------------------------------------------
            print("\n=== TESTE 1: Comando Q (versão) ===")
            resp = ser.read(32)  # limpa buffer
            ser.write(b'Q')
            time.sleep(0.05)
            resp = ser.read(32)
            print(f"Bytes recebidos: {len(resp)}")
            print(f"Hex: {resp.hex()}")
            try:
                text = resp.decode('ascii', errors='ignore').strip()
                print(f"Texto: {text}")
            except:
                pass
            
            # ---------------------------------------------------
            # TESTE 2: Comando 'r' 0x30 - Live Data (FORMATO CORRETO)
            # Formato: r + ignored(0x00) + cmd(0x30) + offset_lo + offset_hi + len_lo + len_hi
            # offset=140 (0x008c), length=8 (0x0008)
            # ---------------------------------------------------
            print("\n=== TESTE 2: r 0x30 offset=140 len=8 (FORMATO CORRETO) ===")
            # r + ignored(0x00) + cmd(0x30) + offset_lo(0x8c) + offset_hi(0x00) + len_lo(0x08) + len_hi(0x00)
            cmd_r = bytes([0x72, 0x00, 0x30, 0x8c, 0x00, 0x08, 0x00])
            print(f"Enviando: {cmd_r.hex()} (r + ignored + 0x30 + offset=140 + len=8)")
            
            resp = send_cmd(ser, cmd_r, wait=0.15)
            print(f"Bytes recebidos: {len(resp)}")
            print(f"Hex: {resp.hex()}")
            
            data = parse_live_data(resp)
            if data:
                print(f"✓ SUCESSO - Live Data válido:")
                print(f"  Trip Odometer: {data['trip_dam']} dam = {data['trip_km']:.2f} km")
                print(f"  Total Fuel:    {data['fuel_ml']} ml = {data['fuel_l']:.3f} L")
                print(f"  Avg Consumption: {data['avg_x100']} = {data['avg_km_l']:.2f} km/L")
                print(f"  Inst Consumption: {data['inst_x100']} = {data['inst_km_l']:.2f} km/L")
            else:
                print("✗ FALHA - Resposta inválida ou timeout")
                if len(resp) > 0:
                    print(f"  Primeiro byte: 0x{resp[0]:02x} (esperado 0x00)")
                    print(f"  Len: {len(resp)} (esperado >= 9)")
            
            # ---------------------------------------------------
            # TESTE 3: Comando 'p' page 0 offset 140 len 8
            # ---------------------------------------------------
            print("\n=== TESTE 3: p page=0 offset=140 len=8 ===")
            # p + page_hi(0) + page_lo(0) + offset_lo(0x8c) + offset_hi(0x00) + len_lo(0x08) + len_hi(0x00)
            cmd_p = bytes([0x70, 0x00, 0x00, 0x8c, 0x00, 0x08, 0x00])
            print(f"Enviando: {cmd_p.hex()}")
            
            resp = send_cmd(ser, cmd_p, wait=0.1)
            print(f"Bytes recebidos: {len(resp)}")
            print(f"Hex: {resp.hex()}")
            
            if len(resp) >= 8:
                data = parse_live_data(bytes([0x00]) + resp[:8])
                if data:
                    print(f"✓ SUCESSO (page 0):")
                    print(f"  Trip: {data['trip_dam']} dam = {data['trip_km']:.2f} km")
                    print(f"  Fuel: {data['fuel_ml']} ml = {data['fuel_l']:.3f} L")
                else:
                    print("✗ Dados inválidos")
            else:
                print(f"✗ Resposta curta: {len(resp)} bytes")
                
    except serial.SerialException as e:
        print(f"\n✗ ERRO DE PORTA SERIAL: {e}")
        print(f"Verifique se a porta {PORT} está correta e não está em uso por outro programa (TunerStudio, Arduino IDE, etc)")
        sys.exit(1)
    except Exception as e:
        print(f"\n✗ ERRO INESPERADO: {e}")
        sys.exit(1)

if __name__ == '__main__':
    # Helper functions
    def send_cmd(ser, data, wait=0.1):
        ser.reset_input_buffer()
        ser.write(data)
        time.sleep(wait)
        return ser.read(256)

    def parse_live_data(resp):
        if len(resp) < 9:
            return None
        if resp[0] != 0x00:
            return None
        
        d = resp[1:]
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
    
    main()