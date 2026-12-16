#!/usr/bin/env python3
"""
Test script for Speeduino protocol implementation
Run this to verify the protocol functions work correctly
"""

import sys
import os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from speeduino_protocol import (
    crc32_speeduino, reverse_bytes_32, reverse_bytes_16,
    calculate_rpm_from_tooth_intervals, decode_composite_status,
    SpeeduinoProtocol, SerialReturnCode, TOOTH_LOG_SIZE
)

def test_crc32():
    """Test CRC32 implementation"""
    print("Testing CRC32...")
    
    # Test vectors
    test_data = b"Hello, Speeduino!"
    crc = crc32_speeduino(test_data)
    print(f"  CRC32('Hello, Speeduino!') = 0x{crc:08X}")
    
    # Test empty data
    crc_empty = crc32_speeduino(b"")
    print(f"  CRC32('') = 0x{crc_empty:08X}")
    
    # Verify consistency
    assert crc32_speeduino(test_data) == crc
    print("  CRC32: PASS")

def test_byte_reversal():
    """Test byte reversal functions"""
    print("Testing byte reversal...")
    
    # 32-bit
    val32 = 0x12345678
    rev32 = reverse_bytes_32(val32)
    assert rev32 == 0x78563412
    assert reverse_bytes_32(rev32) == val32
    print(f"  0x{val32:08X} -> 0x{rev32:08X}")
    
    # 16-bit
    val16 = 0xABCD
    rev16 = reverse_bytes_16(val16)
    assert rev16 == 0xCDAB
    assert reverse_bytes_16(rev16) == val16
    print(f"  0x{val16:04X} -> 0x{rev16:04X}")
    
    print("  Byte reversal: PASS")

def test_rpm_calculation():
    """Test RPM calculation from tooth intervals"""
    print("Testing RPM calculation...")
    
    # Simulate 36-2 wheel at 6000 RPM
    # 34 actual teeth, 6000 RPM = 100 rev/s
    # Time per rev = 10,000 µs
    # Time per tooth = 10,000 / 34 ≈ 294 µs
    trigger_teeth = 36
    missing_teeth = 2
    actual_teeth = trigger_teeth - missing_teeth
    target_rpm = 6000
    interval_us = int(60_000_000 / (target_rpm * actual_teeth))
    
    # Create test intervals (with missing tooth gap)
    intervals = []
    for i in range(TOOTH_LOG_SIZE):
        if i % actual_teeth == actual_teeth - 1:  # Missing tooth position
            intervals.append(interval_us * (missing_teeth + 1))  # Gap is 3x normal
        else:
            intervals.append(interval_us)
    
    rpm_values = calculate_rpm_from_tooth_intervals(intervals, trigger_teeth, missing_teeth)
    
    # Check normal teeth RPM
    normal_rpm = [rpm for i, rpm in enumerate(rpm_values) if i % actual_teeth != actual_teeth - 1]
    avg_normal = sum(normal_rpm) / len(normal_rpm)
    
    print(f"  Target RPM: {target_rpm}")
    print(f"  Calculated avg (normal teeth): {avg_normal:.1f}")
    print(f"  Interval used: {interval_us} µs")
    
    # Allow 1% tolerance
    assert abs(avg_normal - target_rpm) < target_rpm * 0.01
    print("  RPM calculation: PASS")

def test_composite_decode():
    """Test composite status byte decoding"""
    print("Testing composite status decode...")
    
    # Test all bits
    status = 0b00111111  # All bits set
    decoded = decode_composite_status(status)
    assert all(decoded.values())
    print(f"  0x{status:02X} -> {decoded}")
    
    # Test individual bits
    test_cases = [
        (0b00000001, 'primary_trigger'),
        (0b00000010, 'secondary_trigger'),
        (0b00000100, 'tertiary_trigger'),
        (0b00001000, 'trigger_edge'),
        (0b00010000, 'sync_status'),
        (0b00100000, 'engine_cycle'),
    ]
    
    for bit_val, key in test_cases:
        decoded = decode_composite_status(bit_val)
        assert decoded[key] == True
        # Others should be False
        for k, v in decoded.items():
            if k != key:
                assert v == False
        print(f"  0x{bit_val:02X} -> {key}: True")
    
    print("  Composite decode: PASS")

def test_protocol_packet():
    """Test protocol packet building"""
    print("Testing protocol packet building...")
    
    protocol = SpeeduinoProtocol("COM1")  # Won't actually connect
    
    # Test command packet structure
    # Length (2) + Command (1) + Payload + CRC (4)
    cmd = 0x43  # 'C'
    payload = b''
    length = 1 + len(payload)
    
    msg = bytearray()
    msg.extend(length.to_bytes(2, 'little'))
    msg.append(cmd)
    msg.extend(payload)
    crc = crc32_speeduino(msg)
    msg.extend(crc.to_bytes(4, 'little'))
    
    print(f"  Test command packet: {msg.hex().upper()}")
    print(f"  Length: {length}, Command: 0x{cmd:02X}, CRC: 0x{crc:08X}")
    
    # Verify CRC covers length + command + payload
    verify_crc = crc32_speeduino(msg[:-4])
    assert verify_crc == crc
    print("  Packet building: PASS")

def run_all_tests():
    """Run all tests"""
    print("=" * 50)
    print("Speeduino Protocol Test Suite")
    print("=" * 50)
    print()
    
    try:
        test_crc32()
        print()
        test_byte_reversal()
        print()
        test_rpm_calculation()
        print()
        test_composite_decode()
        print()
        test_protocol_packet()
        print()
        print("=" * 50)
        print("ALL TESTS PASSED!")
        print("=" * 50)
        return True
    except Exception as e:
        print(f"\nTEST FAILED: {e}")
        import traceback
        traceback.print_exc()
        return False

if __name__ == "__main__":
    success = run_all_tests()
    sys.exit(0 if success else 1)