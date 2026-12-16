with open('D:\\speeduino\\speeduino\\comms.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

old = """    case SERIAL_TRANSMIT_INPROGRESS:
      serialBytesRxTx = sendBufferAndCrcNonBlocking(serialPayload, serialBytesRxTx, serialPayloadLength);
      serialStatusFlag = serialBytesRxTx==serialPayloadLength+sizeof(crc_t) ? SERIAL_INACTIVE : SERIAL_TRANSMIT_INPROGRESS;
      break;"""

new = """    case SERIAL_TRANSMIT_INPROGRESS:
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

if old in content:
    content = content.replace(old, new)
    with open('D:\\speeduino\\speeduino\\comms.cpp', 'w', encoding='utf-8') as f:
        f.write(content)
    print("Done!")
else:
    print("NOT FOUND")
    idx = content.find('SERIAL_TRANSMIT_INPROGRESS:')
    if idx >= 0:
        print("Found at:", idx)
        print(content[idx:idx+300])