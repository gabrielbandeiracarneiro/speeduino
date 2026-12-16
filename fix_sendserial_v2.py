with open('D:\\speeduino\\speeduino\\comms.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# Fix sendSerialPayloadNonBlocking - fully non-blocking with state in serialBytesRxTx
old_func = """static void sendSerialPayloadNonBlocking(uint16_t payloadLength)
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

new_func = """static void sendSerialPayloadNonBlocking(uint16_t payloadLength)
{
  // Start new transmission session - fully non-blocking
  // serialBytesRxTx encoding:
  //   0 = length byte 0 (MSB) not sent
  //   1 = length byte 1 (LSB) not sent
  //   >=2 = payload+CRC index = serialBytesRxTx - 2
  serialStatusFlag = SERIAL_TRANSMIT_INPROGRESS;
  serialPayloadLength = payloadLength;
  serialBytesRxTx = 0;
}"""

if old_func in content:
    content = content.replace(old_func, new_func)
    print("Fixed sendSerialPayloadNonBlocking")
else:
    print("sendSerialPayloadNonBlocking not found")
    idx = content.find('sendSerialPayloadNonBlocking')
    if idx >= 0:
        print(content[idx:idx+300])

# Fix serialTransmit - state machine for length + payload + CRC all non-blocking
old_transmit = """    case SERIAL_TRANSMIT_INPROGRESS:
      // Send payload + CRC (serialBytesRxTx is index into payload+CRC, length already sent blocking)
      if (serialBytesRxTx < serialPayloadLength + sizeof(crc_t)) {
        serialBytesRxTx = sendBufferAndCrcNonBlocking(serialPayload, serialBytesRxTx, serialPayloadLength);
      }
      serialStatusFlag = (serialBytesRxTx >= serialPayloadLength + sizeof(crc_t)) ? SERIAL_INACTIVE : SERIAL_TRANSMIT_INPROGRESS;
      break;"""

new_transmit = """    case SERIAL_TRANSMIT_INPROGRESS:
      // State machine: send length (2 bytes, BE) then payload+CRC, all non-blocking
      if (serialBytesRxTx == 0) {
        // Send length MSB
        byte lenMsb = (byte)(serialPayloadLength >> 8);
        serialBytesRxTx += writeNonBlocking(&lenMsb, 1);
      } else if (serialBytesRxTx == 1) {
        // Send length LSB
        byte lenLsb = (byte)(serialPayloadLength & 0xFF);
        serialBytesRxTx += writeNonBlocking(&lenLsb, 1);
      } else {
        // Send payload + CRC (index = serialBytesRxTx - 2)
        size_t payloadCrcIndex = serialBytesRxTx - 2;
        size_t payloadCrcTotal = serialPayloadLength + sizeof(crc_t);
        if (payloadCrcIndex < payloadCrcTotal) {
          payloadCrcIndex = sendBufferAndCrcNonBlocking(serialPayload, payloadCrcIndex, serialPayloadLength);
          serialBytesRxTx = payloadCrcIndex + 2;
        }
      }
      // Complete when length(2) + payload + CRC all sent
      serialStatusFlag = (serialBytesRxTx >= 2 + serialPayloadLength + sizeof(crc_t)) ? SERIAL_INACTIVE : SERIAL_TRANSMIT_INPROGRESS;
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