with open('D:\\speeduino\\speeduino\\comms.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# Fix 1: generateLiveValues + sendSerialPayloadNonBlocking for 'A' command (line ~608)
old_A = """    case 'A': // send x bytes of realtime values in legacy support format
      generateLiveValues(0, LOG_ENTRY_SIZE); 
      break;"""

new_A = """    case 'A': // send x bytes of realtime values in legacy support format
      if (serialTransmitInProgress()) {
        sendReturnCodeMsg(SERIAL_RC_BUSY_ERR);
      } else {
        generateLiveValues(0, LOG_ENTRY_SIZE);
        sendSerialPayloadNonBlocking(LOG_ENTRY_SIZE + 1U);
      }
      break;"""

if old_A in content:
    content = content.replace(old_A, new_A)
    print("Fixed 'A' command")
else:
    print("'A' command not found")

# Fix 2: 'r' command SEND_OUTPUT_CHANNELS (line ~773)
old_r = """      if(cmd == SEND_OUTPUT_CHANNELS) //Send output channels command 0x30 is 48dec
      {
        generateLiveValues(offset, length);
        sendSerialPayloadNonBlocking(length + 1U);
      }"""

new_r = """      if(cmd == SEND_OUTPUT_CHANNELS) //Send output channels command 0x30 is 48dec
      {
        if (serialTransmitInProgress()) {
          sendReturnCodeMsg(SERIAL_RC_BUSY_ERR);
        } else {
          generateLiveValues(offset, length);
          sendSerialPayloadNonBlocking(length + 1U);
        }
      }"""

if old_r in content:
    content = content.replace(old_r, new_r)
    print("Fixed 'r' SEND_OUTPUT_CHANNELS command")
else:
    print("'r' command not found")

with open('D:\\speeduino\\speeduino\\comms.cpp', 'w', encoding='utf-8') as f:
    f.write(content)

print("Done!")