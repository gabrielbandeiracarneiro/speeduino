with open('D:\\speeduino\\speeduino\\comms.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# Fix 'p' command (page read) - line ~757
old_p = """    case 'p':
    {
      //6 bytes required:
      //2 - Page identifier
      //2 - offset
      //2 - Length
      uint16_t length = word(serialPayload[6], serialPayload[5]);

      //Setup the transmit buffer
      serialPayload[0] = SERIAL_RC_OK;
      loadPageValuesToBuffer(serialPayload[2], word(serialPayload[4], serialPayload[3]), &serialPayload[1], length);
      sendSerialPayloadNonBlocking(length + 1U);
      break;
    }"""

new_p = """    case 'p':
    {
      //6 bytes required:
      //2 - Page identifier
      //2 - offset
      //2 - Length
      uint16_t length = word(serialPayload[6], serialPayload[5]);

      //Setup the transmit buffer
      serialPayload[0] = SERIAL_RC_OK;
      loadPageValuesToBuffer(serialPayload[2], word(serialPayload[4], serialPayload[3]), &serialPayload[1], length);
      if (serialTransmitInProgress()) {
        sendReturnCodeMsg(SERIAL_RC_BUSY_ERR);
      } else {
        sendSerialPayloadNonBlocking(length + 1U);
      }
      break;
    }"""

if old_p in content:
    content = content.replace(old_p, new_p)
    print("Fixed 'p' command")
else:
    print("'p' command not found")
    # Debug
    idx = content.find("case 'p':")
    if idx >= 0:
        print(content[idx:idx+300])

with open('D:\\speeduino\\speeduino\\comms.cpp', 'w', encoding='utf-8') as f:
    f.write(content)

print("Done!")