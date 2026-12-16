with open('D:\\speeduino\\speeduino\\engine_watchdog.h', 'r', encoding='utf-8') as f:
    content = f.read()

# Increase main loop timeout from 100ms to 500ms
old_timeout = "    static constexpr uint32_t MAIN_LOOP_TIMEOUT_MS = 100;            // 100ms - main loop hang"
new_timeout = "    static constexpr uint32_t MAIN_LOOP_TIMEOUT_MS = 500;            // 500ms - main loop hang (increased for serial comms)"

if old_timeout in content:
    content = content.replace(old_timeout, new_timeout)
    print("Fixed watchdog timeout")
else:
    print("Watchdog timeout not found")

with open('D:\\speeduino\\speeduino\\engine_watchdog.h', 'w', encoding='utf-8') as f:
    f.write(content)

print("Done!")