with open('D:\\speeduino\\speeduino\\comms.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# Revert 'A' command to original (no busy check)
old_A = """    case 'A': // send x bytes of realtime values in legacy support format
      if (serialTransmitInProgress()) {
        sendReturnCodeMsg(SERIAL_RC_BUSY_ERR);
      } else {
        generateLiveValues(0, LOG_ENTRY_SIZE);
        sendSerialPayloadNonBlocking(LOG_ENTRY_SIZE + 1U);
      }
      break;"""

new_A = """    case 'A': // send x bytes of realtime values in legacy support format
      generateLiveValues(0, LOG_ENTRY_SIZE); 
      sendSerialPayloadNonBlocking(LOG_ENTRY_SIZE + 1U);
      break;"""

if old_A in content:
    content = content.replace(old_A, new_A)
    print("Reverted 'A' command")
else:
    print("'A' command not found for revert")

# Revert 'r' SEND_OUTPUT_CHANNELS to original
old_r = """      if(cmd == SEND_OUTPUT_CHANNELS) //Send output channels command 0x30 is 48dec
      {
        if (serialTransmitInProgress()) {
          sendReturnCodeMsg(SERIAL_RC_BUSY_ERR);
        } else {
          generateLiveValues(offset, length);
          sendSerialPayloadNonBlocking(length + 1U);
        }
      }"""

new_r = """      if(cmd == SEND_OUTPUT_CHANNELS) //Send output channels command 0x30 is 48dec
      {
        generateLiveValues(offset, length);
        sendSerialPayloadNonBlocking(length + 1U);
      }"""

if old_r in content:
    content = content.replace(old_r, new_r)
    print("Reverted 'r' SEND_OUTPUT_CHANNELS command")
else:
    print("'r' command not found for revert")

# Revert 'p' command to original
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
      if (serialTransmitInProgress()) {
        sendReturnCodeMsg(SERIAL_RC_BUSY_ERR);
      } else {
        sendSerialPayloadNonBlocking(length + 1U);
      }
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
      sendSerialPayloadNonBlocking(length + 1U);
      break;
    }"""

if old_p in content:
    content = content.replace(old_p, new_p)
    print("Reverted 'p' command")
else:
    print("'p' command not found for revert")

with open('D:\\speeduino\\speeduino\\comms.cpp', 'w', encoding='utf-8') as f:
    f.write(content)

print("Done!")