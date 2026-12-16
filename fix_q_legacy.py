with open('D:\\speeduino\\speeduino\\comms.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# Allow Q and S commands in legacy mode even after ALLOW_LEGACY_COMMS is cleared
# These are used for initial connection detection
old_legacy_check = """    else if( (((highByte >= 'A') && (highByte <= 'z')) || (highByte == '?')) && (BIT_CHECK(currentStatus.status4, BIT_STATUS4_ALLOW_LEGACY_COMMS)) )
    {
      //Handle legacy cases here
      legacySerialCommand();
      return;
    }"""

new_legacy_check = """    else if( (((highByte >= 'A') && (highByte <= 'z')) || (highByte == '?')) && (BIT_CHECK(currentStatus.status4, BIT_STATUS4_ALLOW_LEGACY_COMMS)) )
    {
      //Handle legacy cases here
      legacySerialCommand();
      return;
    }
    // Always allow Q and S in legacy mode for connection detection (even after ALLOW_LEGACY_COMMS cleared)
    else if( (highByte == 'Q') || (highByte == 'S') )
    {
      legacySerialCommand();
      return;
    }"""

if old_legacy_check in content:
    content = content.replace(old_legacy_check, new_legacy_check)
    print("Added Q/S legacy fallback")
else:
    print("Legacy check not found")
    idx = content.find('ALLOW_LEGACY_COMMS')
    if idx >= 0:
        print(content[idx:idx+300])

with open('D:\\speeduino\\speeduino\\comms.cpp', 'w', encoding='utf-8') as f:
    f.write(content)

print("Done!")