with open('D:\\speeduino\\speeduino\\comms.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# Fix sendSerialPayloadNonBlocking - send length blocking like original
old_func = """static void sendSerialPayloadNonBlocking(uint16_t payloadLength)
{
  // Start new transmission session - everything non-blocking
  serialStatusFlag = SERIAL_TRANSMIT_INPROGRESS;
  serialPayloadLength = payloadLength;
  serialBytesRxTx = 0;  // Reset counter: 0-1 = length bytes, 2+ = payload+CRC
  // Note: length will be sent by serialTransmit() on first call
}"""

new_func = """static void sendSerialPayloadNonBlocking(uint16_t payloadLength)
{
  // Start new transmission session - send length BLOCKING (like original) for atomicity
  serialStatusFlag = SERIAL_TRANSMIT_INPROGRESS;
  // Send length prefix (2 bytes, big endian for response) - BLOCKING
  writeByteReliableBlocking((byte)(payloadLength >> 8));
  writeByteReliableBlocking((byte)(payloadLength & 0xFF));
  serialPayloadLength = payloadLength;
  serialBytesRxTx = 0;  // Payload+CRC starts at index 0
  // Payload+CRC will be sent by serialTransmit() non-blocking
}"""

if old_func in content:
    content = content.replace(old_func, new_func)
    print("Fixed sendSerialPayloadNonBlocking")
else:
    print("sendSerialPayloadNonBlocking not found")
    idx = content.find('sendSerialPayloadNonBlocking')
    if idx >= 0:
        print(content[idx:idx+300])

# Fix serialTransmit - only handle payload+CRC (length already sent)
old_transmit = """    case SERIAL_TRANSMIT_INPROGRESS:
      // Handle length prefix (2 bytes, big endian for response) + payload + CRC
      if (serialBytesRxTx < 2) {
        // Send length bytes (big endian)
        uint16_t len = serialPayloadLength;
        byte lenBytes[2] = { (byte)(len >> 8), (byte)(len & 0xFF) };
        serialBytesRxTx += writeNonBlocking(&lenBytes[serialBytesRxTx], 2 - serialBytesRxTx);
      } else {
        // Send payload + CRC (serialBytesRxTx - 2 is the index into payload+CRC)
        size_t payloadCrcIndex = serialBytesRxTx - 2;
        size_t payloadCrcTotal = serialPayloadLength + sizeof(crc_t);
        if (payloadCrcIndex < payloadCrcTotal) {
          payloadCrcIndex = sendBufferAndCrcNonBlocking(serialPayload, payloadCrcIndex, serialPayloadLength);
          serialBytesRxTx = payloadCrcIndex + 2;
        }
      }
      serialStatusFlag = (serialBytesRxTx >= 2 + serialPayloadLength + sizeof(crc_t)) ? SERIAL_INACTIVE : SERIAL_TRANSMIT_INPROGRESS;
      break;"""

new_transmit = """    case SERIAL_TRANSMIT_INPROGRESS:
      // Send payload + CRC (serialBytesRxTx is index into payload+CRC, length already sent blocking)
      if (serialBytesRxTx < serialPayloadLength + sizeof(crc_t)) {
        serialBytesRxTx = sendBufferAndCrcNonBlocking(serialPayload, serialBytesRxTx, serialPayloadLength);
      }
      serialStatusFlag = (serialBytesRxTx >= serialPayloadLength + sizeof(crc_t)) ? SERIAL_INACTIVE : SERIAL_TRANSMIT_INPROGRESS;
      break;"""

if old_transmit in content:
    content = content.replace(old_transmit, new_transmit)
    print("Fixed serialTransmit")
else:
    print("serialTransmit not found")
    idx = content.find('SERIAL_TRANSMIT_INPROGRESS:')
    if idx >= 0:
        print(content[idx:idx+400])

with open('D:\\speeduino\\speeduino\\comms.cpp', 'w', encoding='utf-8') as f:
    f.write(content)

print("Done!")