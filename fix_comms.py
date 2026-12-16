import re

with open('D:\\speeduino\\speeduino\\comms.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

old = """static void sendSerialPayloadNonBlocking(uint16_t payloadLength)
{
  //Start new transmission session
  serialStatusFlag = SERIAL_TRANSMIT_INPROGRESS;
  serialWrite(payloadLength);
  serialPayloadLength = payloadLength;
  serialBytesRxTx = sendBufferAndCrcNonBlocking(serialPayload, 0, payloadLength);
  serialStatusFlag = serialBytesRxTx==payloadLength+sizeof(crc_t) ? SERIAL_INACTIVE : SERIAL_TRANSMIT_INPROGRESS;
}"""

new = """static void sendSerialPayloadNonBlocking(uint16_t payloadLength)
{
  // Start new transmission session - everything non-blocking
  serialStatusFlag = SERIAL_TRANSMIT_INPROGRESS;
  serialPayloadLength = payloadLength;
  serialBytesRxTx = 0;  // Reset counter: 0-1 = length bytes, 2+ = payload+CRC
  // Note: length will be sent by serialTransmit() on first call
}"""

if old in content:
    content = content.replace(old, new)
    with open('D:\\speeduino\\speeduino\\comms.cpp', 'w', encoding='utf-8') as f:
        f.write(content)
    print("Done!")
else:
    print("NOT FOUND")
    # Find similar
    idx = content.find('sendSerialPayloadNonBlocking')
    if idx >= 0:
        print("Found at:", idx)
        print(content[idx:idx+400])