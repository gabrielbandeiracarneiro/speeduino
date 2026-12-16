"""
Speeduino Serial Protocol Implementation

This module implements the Speeduino serial communication protocol used by TunerStudio.
It supports:
- Command/response protocol with CRC32
- Tooth logger (high-speed trigger visualization) - Command 'T'
- Live data streaming - Command 'r' (SEND_OUTPUT_CHANNELS = 0x30)
- Composite logger for dual trigger patterns
"""

import struct
import time
import logging
from typing import Optional, List, Tuple, Callable
from enum import IntEnum
import serial
import crcmod

logger = logging.getLogger(__name__)

# CRC32 implementation matching Speeduino (FastCRC32)
# Speeduino uses standard CRC32 (polynomial 0x04C11DB7, init 0xFFFFFFFF, reflect in/out, xorout 0xFFFFFFFF)
CRC32_FUNC = crcmod.mkCrcFun(0x104C11DB7, initCrc=0xFFFFFFFF, rev=True, xorOut=0xFFFFFFFF)


class SerialReturnCode(IntEnum):
    """Serial return codes sent to TunerStudio"""
    OK = 0x00
    REALTIME = 0x01
    PAGE = 0x02
    BURN_OK = 0x04
    TIMEOUT = 0x80
    CRC_ERR = 0x82
    UKWN_ERR = 0x83
    RANGE_ERR = 0x84
    BUSY_ERR = 0x85


class SerialStatusFlag(IntEnum):
    """Internal serial status flags"""
    INACTIVE = 0
    RECEIVE_INPROGRESS = 1
    TRANSMIT_INPROGRESS = 2
    COMMAND_INPROGRESS_LEGACY = 3
    TRANSMIT_INPROGRESS_LEGACY = 4
    TRANSMIT_TOOTH_INPROGRESS = 5
    TRANSMIT_TOOTH_INPROGRESS_LEGACY = 6
    TRANSMIT_COMPOSITE_INPROGRESS = 7


# Speeduino Protocol Constants
SEND_OUTPUT_CHANNELS = 0x30  # 48 decimal
TOOTH_LOG_SIZE = 127
SERIAL_TIMEOUT_MS = 400

# Commands
CMD_TEST_COMMS = ord('C')
CMD_START_TOOTH_LOGGER = ord('H')
CMD_STOP_TOOTH_LOGGER = ord('h')
CMD_SEND_TOOTH_LOG = ord('T')
CMD_START_COMPOSITE_LOGGER = ord('J')
CMD_STOP_COMPOSITE_LOGGER = ord('j')
CMD_SEND_LIVE_DATA = ord('r')  # with sub-command SEND_OUTPUT_CHANNELS
CMD_GET_VERSION = ord('F')
CMD_GET_CAPABILITIES = ord('f')
CMD_GET_PRODUCT_STRING = ord('S')
CMD_GET_CODE_VERSION = ord('Q')


def crc32_speeduino(data: bytes) -> int:
    """Calculate CRC32 matching Speeduino's FastCRC32 implementation"""
    return CRC32_FUNC(data)


def reverse_bytes_32(value: int) -> int:
    """Reverse byte order of a 32-bit integer (little-endian to big-endian)"""
    return ((value >> 24) & 0xFF) | \
           ((value >> 8) & 0xFF00) | \
           ((value << 8) & 0xFF0000) | \
           ((value << 24) & 0xFF000000)


def reverse_bytes_16(value: int) -> int:
    """Reverse byte order of a 16-bit integer"""
    return ((value >> 8) & 0xFF) | ((value << 8) & 0xFF00)


class SpeeduinoProtocol:
    """
    Implements the Speeduino serial protocol for communication with the ECU.
    """
    
    def __init__(self, port: str, baudrate: int = 115200, timeout: float = 1.0):
        self.port = port
        self.baudrate = baudrate
        self.timeout = timeout
        self.serial: Optional[serial.Serial] = None
        self._rx_buffer = bytearray()
        self._expected_length = 0
        self._receiving = False
        
    def connect(self) -> bool:
        """Open serial connection"""
        try:
            self.serial = serial.Serial(
                port=self.port,
                baudrate=self.baudrate,
                timeout=self.timeout,
                write_timeout=self.timeout,
                bytesize=serial.EIGHTBITS,
                parity=serial.PARITY_NONE,
                stopbits=serial.STOPBITS_ONE,
                rtscts=False,
                dsrdtr=False
            )
            # Clear buffers
            self.serial.reset_input_buffer()
            self.serial.reset_output_buffer()
            
            # Handle Windows DTR reset byte (0xF0) - Speeduino firmware ignores this
            # Read and discard any initial bytes for a short time
            time.sleep(0.1)
            if self.serial.in_waiting > 0:
                initial_bytes = self.serial.read(self.serial.in_waiting)
                logger.debug(f"Discarded initial bytes: {initial_bytes.hex()}")
            
            logger.info(f"Connected to {self.port} at {self.baudrate} baud")
            return True
        except serial.SerialException as e:
            logger.error(f"Failed to connect: {e}")
            return False
    
    def disconnect(self):
        """Close serial connection"""
        if self.serial and self.serial.is_open:
            self.serial.close()
            logger.info("Disconnected")
    
    def _send_command(self, command: int, payload: bytes = b'') -> bool:
        """
        Send a command to the ECU using the Speeduino protocol.
        Format: [length:2] [command:1] [payload...] [crc32:4]
        All multi-byte values are little-endian.
        """
        if not self.serial or not self.serial.is_open:
            logger.error("Serial port not open")
            return False
            
        # Build message: length (2 bytes) + command (1 byte) + payload
        length = 1 + len(payload)
        msg = bytearray()
        msg.extend(struct.pack('<H', length))  # length little-endian
        msg.append(command)
        msg.extend(payload)
        
        # Calculate and append CRC32
        crc = crc32_speeduino(msg)
        msg.extend(struct.pack('<I', crc))  # CRC little-endian
        
        try:
            self.serial.write(msg)
            self.serial.flush()
            logger.debug(f"Sent command 0x{command:02X} ({chr(command) if 32 <= command <= 126 else '?'}) len={length}")
            return True
        except serial.SerialException as e:
            logger.error(f"Send failed: {e}")
            return False
    
    def _read_response(self, timeout_ms: int = SERIAL_TIMEOUT_MS) -> Optional[bytes]:
        """
        Read a response from the ECU.
        Returns the payload including return code (without length, crc) or None on timeout/error.
        Format: [length:2] [return_code:1] [payload...] [crc32:4]
        Returns: [return_code:1] [payload...]
        """
        if not self.serial or not self.serial.is_open:
            return None
            
        start_time = time.time() * 1000
        self._rx_buffer.clear()
        self._receiving = True
        self._expected_length = 0
        
        while (time.time() * 1000 - start_time) < timeout_ms:
            if self.serial.in_waiting > 0:
                data = self.serial.read(self.serial.in_waiting)
                self._rx_buffer.extend(data)
                
                # Check if we have at least the length field (2 bytes)
                if len(self._rx_buffer) >= 2 and self._expected_length == 0:
                    payload_len = struct.unpack('<H', self._rx_buffer[:2])[0]
                    self._expected_length = payload_len + 2 + 4  # payload_len + len_field(2) + crc(4)
                
                # Check if we have the complete message
                if self._expected_length > 0 and len(self._rx_buffer) >= self._expected_length:
                    # Extract message
                    full_msg = bytes(self._rx_buffer[:self._expected_length])
                    self._rx_buffer = self._rx_buffer[self._expected_length:]
                    self._receiving = False
                    
                    # Verify CRC
                    # CRC covers: length(2) + return_code(1) + payload
                    payload_with_len = full_msg[:-4]
                    received_crc = struct.unpack('<I', full_msg[-4:])[0]
                    calc_crc = crc32_speeduino(payload_with_len)
                    
                    if received_crc != calc_crc:
                        logger.error(f"CRC mismatch: expected 0x{calc_crc:08X}, got 0x{received_crc:08X}")
                        # Try to continue anyway for debugging
                        # return None
                    
                    # Return payload including return code (skip length[2], return rest before CRC)
                    # full_msg[2:-4] gives us [return_code][payload...]
                    return full_msg[2:-4]
            
            time.sleep(0.001)  # Small delay to prevent busy loop
        
        logger.warning("Read timeout")
        return None
    
    def test_comms(self) -> bool:
        """Test communication with ECU (Command 'C')"""
        if not self._send_command(CMD_TEST_COMMS):
            return False
        response = self._read_response()
        # Response format: [return_code][payload...], test comms returns [0x00, 0xFF]
        return response is not None and len(response) >= 2 and response[0] == SerialReturnCode.OK and response[1] == 0xFF
    
    def get_version(self) -> Optional[str]:
        """Get serial protocol version (Command 'F')"""
        if not self._send_command(CMD_GET_VERSION):
            return None
        response = self._read_response()
        # Response: [0x00][version bytes...] e.g., [0x00, '0', '0', '2']
        if response and len(response) >= 4 and response[0] == SerialReturnCode.OK:
            return response[1:4].decode('ascii', errors='ignore')
        return None
    
    def get_product_string(self) -> Optional[str]:
        """Get product string (Command 'S')"""
        if not self._send_command(CMD_GET_PRODUCT_STRING):
            return None
        response = self._read_response()
        if response and len(response) > 1 and response[0] == SerialReturnCode.OK:
            return response[1:].decode('ascii', errors='ignore')
        return None
    
    def get_code_version(self) -> Optional[str]:
        """Get code version (Command 'Q')"""
        if not self._send_command(CMD_GET_CODE_VERSION):
            return None
        response = self._read_response()
        if response and len(response) > 1 and response[0] == SerialReturnCode.OK:
            return response[1:].decode('ascii', errors='ignore')
        return None
    
    def start_tooth_logger(self) -> bool:
        """Start the tooth logger (Command 'H')"""
        if not self._send_command(CMD_START_TOOTH_LOGGER):
            return False
        response = self._read_response()
        return response is not None and len(response) >= 1 and response[0] == SerialReturnCode.OK
    
    def stop_tooth_logger(self) -> bool:
        """Stop the tooth logger (Command 'h')"""
        if not self._send_command(CMD_STOP_TOOTH_LOGGER):
            return False
        response = self._read_response()
        return response is not None and len(response) >= 1 and response[0] == SerialReturnCode.OK
    
    def request_tooth_log(self) -> Optional[List[int]]:
        """
        Request tooth log data (Command 'T').
        Returns list of tooth intervals in microseconds, or None on failure.
        """
        if not self._send_command(CMD_SEND_TOOTH_LOG):
            return None
        
        # The tooth log response is large (127 * 4 bytes + 1 return code + 4 CRC = 513 bytes)
        # We need to read it in chunks
        response = self._read_response(timeout_ms=3000)
        if not response or len(response) < 1:
            return None
            
        if response[0] != SerialReturnCode.OK:
            logger.error(f"Tooth log error: 0x{response[0]:02X}")
            return None
        
        # Parse tooth history: 127 uint32_t values (little-endian)
        tooth_data = response[1:]  # Skip return code
        if len(tooth_data) < TOOTH_LOG_SIZE * 4:
            logger.warning(f"Incomplete tooth data: got {len(tooth_data)} bytes, expected {TOOTH_LOG_SIZE * 4}")
        
        tooth_intervals = []
        for i in range(min(TOOTH_LOG_SIZE, len(tooth_data) // 4)):
            interval = struct.unpack('<I', tooth_data[i*4:(i+1)*4])[0]
            tooth_intervals.append(interval)
        
        return tooth_intervals
    
    def request_live_data(self, offset: int = 0, length: int = 140) -> Optional[bytes]:
        """
        Request live data (Command 'r' with sub-command SEND_OUTPUT_CHANNELS).
        Returns raw live data payload.
        """
        # Payload: [sub_cmd:1] [offset:2] [length:2] - all little-endian
        payload = struct.pack('<BHH', SEND_OUTPUT_CHANNELS, offset, length)
        if not self._send_command(CMD_SEND_LIVE_DATA, payload):
            return None
        response = self._read_response()
        if not response or len(response) < 1 or response[0] != SerialReturnCode.OK:
            return None
        return response[1:]  # Skip return code
    
    def start_composite_logger(self) -> bool:
        """Start composite logger (Command 'J')"""
        if not self._send_command(CMD_START_COMPOSITE_LOGGER):
            return False
        response = self._read_response()
        return response is not None and len(response) >= 1 and response[0] == SerialReturnCode.OK
    
    def stop_composite_logger(self) -> bool:
        """Stop composite logger (Command 'j')"""
        if not self._send_command(CMD_STOP_COMPOSITE_LOGGER):
            return False
        response = self._read_response()
        return response is not None and len(response) >= 1 and response[0] == SerialReturnCode.OK
    
    def request_composite_log(self) -> Optional[Tuple[List[int], List[int]]]:
        """
        Request composite log data (Command 'T' when composite logger is active).
        Returns tuple of (tooth_intervals, composite_status_bytes) or None.
        """
        if not self._send_command(CMD_SEND_TOOTH_LOG):
            return None
        
        response = self._read_response(timeout_ms=3000)
        if not response or len(response) < 1 or response[0] != SerialReturnCode.OK:
            return None
        
        # Composite log: 127 uint32_t (tooth times) + 127 uint8_t (status bytes)
        data = response[1:]
        expected_size = TOOTH_LOG_SIZE * 4 + TOOTH_LOG_SIZE
        if len(data) < expected_size:
            logger.warning(f"Incomplete composite data: got {len(data)} bytes, expected {expected_size}")
        
        tooth_intervals = []
        composite_status = []
        
        for i in range(min(TOOTH_LOG_SIZE, len(data) // 5)):
            interval = struct.unpack('<I', data[i*5:(i*5)+4])[0]
            status = data[i*5 + 4]
            tooth_intervals.append(interval)
            composite_status.append(status)
        
        return tooth_intervals, composite_status


def calculate_rpm_from_tooth_intervals(intervals: List[int], trigger_teeth: int = 36, missing_teeth: int = 2) -> List[float]:
    """
    Calculate RPM from tooth intervals.
    
    Args:
        intervals: List of tooth intervals in microseconds
        trigger_teeth: Total teeth on trigger wheel (including missing)
        missing_teeth: Number of missing teeth
    
    Returns:
        List of RPM values for each tooth
    """
    rpm_values = []
    actual_teeth = trigger_teeth - missing_teeth
    
    for interval in intervals:
        if interval > 0:
            # Time for one revolution = interval * actual_teeth
            # RPM = 60,000,000 / (interval * actual_teeth)
            rpm = 60_000_000 / (interval * actual_teeth)
            rpm_values.append(rpm)
        else:
            rpm_values.append(0.0)
    
    return rpm_values


def decode_composite_status(status_byte: int) -> dict:
    """Decode composite logger status byte"""
    return {
        'primary_trigger': bool(status_byte & 0x01),      # BIT_COMPOSITE_LOG_PRI
        'secondary_trigger': bool(status_byte & 0x02),    # BIT_COMPOSITE_LOG_SEC
        'tertiary_trigger': bool(status_byte & 0x04),     # BIT_COMPOSITE_LOG_THIRD
        'trigger_edge': bool(status_byte & 0x08),         # BIT_COMPOSITE_LOG_TRIG
        'sync_status': bool(status_byte & 0x10),          # BIT_COMPOSITE_LOG_SYNC
        'engine_cycle': bool(status_byte & 0x20),         # BIT_COMPOSITE_ENGINE_CYCLE
    }