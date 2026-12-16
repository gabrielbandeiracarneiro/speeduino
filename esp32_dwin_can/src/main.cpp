/**
 * ESP32 DWIN CAN Bridge for Speeduino
 * 
 * Receives HALTECH CAN broadcast from Speeduino
 * Sends data to DWIN display via DGUS protocol
 * Provides CAN tuning commands for VE, Ign, Flex, IAC
 * 
 * Hardware: ESP32 + TJA1050 CAN transceiver + DWIN display (DGUS)
 * Target: Speeduino firmware 202501.7+ with HALTECH CAN protocol
 */

#include <Arduino.h>
#include <driver/twai.h>  // Use TWAI (new CAN driver)
#include "haltech_can_ids.h"
#include "dwin_protocol.h"
#include "haltech_can_handler.h"

// ==================== Pin Definitions ====================
#define CAN_RX_PIN      4   // ESP32 GPIO4 -> TJA1050 RX
#define CAN_TX_PIN      5   // ESP32 GPIO5 -> TJA1050 TX
#define DWIN_RX_PIN     16  // ESP32 GPIO16 -> DWIN TX
#define DWIN_TX_PIN     17  // ESP32 GPIO17 -> DWIN RX

// ==================== Global Objects ====================
HardwareSerial DWINSerial(2);  // UART2 for DWIN
DWINProtocol dwin(DWINSerial);
HaltechCANHandler canHandler(dwin);

// ==================== Timing ====================
uint32_t lastStatusPrint = 0;
uint32_t lastDiagRequest = 0;
uint32_t lastHeartbeat = 0;
bool canConnected = false;

// ==================== Menu System ====================
enum MenuState {
    MENU_MAIN,
    MENU_TUNING,
    MENU_TUNING_VE,
    MENU_TUNING_IGN,
    MENU_TUNING_FLEX,
    MENU_TUNING_IAC,
    MENU_DIAG,
    MENU_SETTINGS
};

MenuState currentMenu = MENU_MAIN;
uint8_t selectedItem = 0;

// Tuning parameters
uint16_t tuneRPM = 3000;
uint16_t tuneLoad = 50;
uint16_t tuneValue = 100;
bool tuneInterp = true;

// ==================== Forward Declarations ====================
void printMenu();
void printHelp();
void printStatus();
void requestDiagData();
void checkCANConnection();
void handleSerialCommands();
void parseVECommand(String cmd);
void parseIgnCommand(String cmd);
void parseIncCommand(String cmd);
void parseFlexCommand(String cmd);
void parseIACCommand(String cmd);
void parseReadCommand(String cmd);

// ==================== Setup ====================
void setup() {
    Serial.begin(115200);
    Serial.println("\n=== ESP32 DWIN CAN Bridge ===");
    Serial.println("Speeduino HALTECH CAN -> DWIN DGUS");
    
    // Initialize DWIN Serial (UART2)
    DWINSerial.begin(115200, SERIAL_8N1, DWIN_RX_PIN, DWIN_TX_PIN);
    dwin.begin(115200);
    Serial.println("DWIN Serial initialized");
    
    // Initialize CAN
    canHandler.begin();
    Serial.println("CAN initialized at 500kbps");
    
    // Initial DWIN test
    dwin.writeString(0x1000, "Speeduino CAN");
    dwin.writeString(0x1100, "DWIN Bridge");
    delay(1000);
    
    printMenu();
    Serial.println("Ready!");
}

void loop() {
    // Process CAN messages
    canHandler.process();
    
    // Process DWIN touch/events
    dwin.process();
    
    // Check CAN connection status
    checkCANConnection();
    
    // Handle serial commands
    handleSerialCommands();
    
    // Periodic status
    if (millis() - lastStatusPrint > 5000) {
        printStatus();
        lastStatusPrint = millis();
    }
    
    // Request diagnostic data periodically
    if (millis() - lastDiagRequest > 10000) {
        requestDiagData();
        lastDiagRequest = millis();
    }
    
    // Heartbeat to DWIN
    if (millis() - lastHeartbeat > 1000) {
        dwin.writeIcon(VP_IND_INJECAO, canConnected ? 1 : 0);
        lastHeartbeat = millis();
    }
}

// ==================== Serial Command Handler ====================
void handleSerialCommands() {
    if (!Serial.available()) return;
    
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();
    
    if (cmd == "HELP" || cmd == "?") {
        printHelp();
    }
    else if (cmd == "MENU") {
        currentMenu = MENU_MAIN;
        printMenu();
    }
    else if (cmd.startsWith("VE ")) {
        parseVECommand(cmd);
    }
    else if (cmd.startsWith("IGN ")) {
        parseIgnCommand(cmd);
    }
    else if (cmd.startsWith("INC ")) {
        parseIncCommand(cmd);
    }
    else if (cmd.startsWith("FLEX ")) {
        parseFlexCommand(cmd);
    }
    else if (cmd.startsWith("IAC ")) {
        parseIACCommand(cmd);
    }
    else if (cmd.startsWith("READ ")) {
        parseReadCommand(cmd);
    }
    else if (cmd == "STATUS") {
        printStatus();
    }
    else if (cmd == "DIAG") {
        requestDiagData();
    }
    else if (cmd == "SCAN") {
        canHandler.readTable(0, 3000, 50, true); // Test read VE1
    }
    else {
        Serial.println("Unknown command. Type HELP for list.");
    }
}

void parseVECommand(String cmd) {
    int p1 = cmd.indexOf(' ', 3);
    int p2 = cmd.indexOf(' ', p1 + 1);
    int p3 = cmd.indexOf(' ', p2 + 1);
    int p4 = cmd.indexOf(' ', p3 + 1);
    
    if (p1 < 0 || p2 < 0 || p3 < 0) {
        Serial.println("Usage: VE <table 0/1> <rpm> <load> <value> [interp 0/1]");
        return;
    }
    
    uint8_t table = cmd.substring(3, p1).toInt();
    uint16_t rpm = cmd.substring(p1 + 1, p2).toInt();
    uint16_t load = cmd.substring(p2 + 1, p3).toInt();
    uint16_t value = cmd.substring(p3 + 1, p4 > 0 ? p4 : cmd.length()).toInt();
    bool interp = (p4 > 0) ? cmd.substring(p4 + 1).toInt() : true;
    
    if (table > 1) { Serial.println("Table must be 0 or 1"); return; }
    if (value > 255) { Serial.println("Value max 255"); return; }
    
    canHandler.setVE(table, rpm, load, value, true);
    Serial.printf("VE%d: RPM=%d Load=%d Value=%d Interp=%d\n", table, rpm, load, value, true);
}

void parseIgnCommand(String cmd) {
    int p1 = cmd.indexOf(' ', 4);
    int p2 = cmd.indexOf(' ', p1 + 1);
    int p3 = cmd.indexOf(' ', p2 + 1);
    int p4 = cmd.indexOf(' ', p3 + 1);
    
    if (p1 < 0 || p2 < 0 || p3 < 0) {
        Serial.println("Usage: IGN <table 0/1> <rpm> <load> <value> [interp 0/1]");
        return;
    }
    
    uint8_t table = cmd.substring(4, p1).toInt();
    uint16_t rpm = cmd.substring(p1 + 1, p2).toInt();
    uint16_t load = cmd.substring(p2 + 1, p3).toInt();
    int16_t value = cmd.substring(p3 + 1, p4 > 0 ? p4 : cmd.length()).toInt();
    bool interp = (p4 > 0) ? cmd.substring(p4 + 1).toInt() : true;
    
    if (table > 1) { Serial.println("Table must be 0 or 1"); return; }
    
    canHandler.setIgn(table, rpm, load, value, true);
    Serial.printf("IGN%d: RPM=%d Load=%d Value=%d Interp=%d\n", table, rpm, load, value, true);
}

void parseIncCommand(String cmd) {
    int p1 = cmd.indexOf(' ', 4);
    int p2 = cmd.indexOf(' ', p1 + 1);
    int p3 = cmd.indexOf(' ', p2 + 1);
    int p4 = cmd.indexOf(' ', p3 + 1);
    
    if (p1 < 0 || p2 < 0 || p3 < 0) {
        Serial.println("Usage: INC <type 0-3> <rpm> <load> <amount> [interp]");
        return;
    }
    
    uint8_t type = cmd.substring(4, p1).toInt();
    uint16_t rpm = cmd.substring(p1 + 1, p2).toInt();
    uint16_t load = cmd.substring(p2 + 1, p3).toInt();
    int16_t amount = cmd.substring(p3 + 1, p4 > 0 ? p4 : cmd.length()).toInt();
    bool interp = (p4 > 0) ? cmd.substring(p4 + 1).toInt() : true;
    
    if (type > 3) { Serial.println("Type must be 0-3"); return; }
    
    canHandler.incCell(type, rpm, load, amount, true);
    Serial.printf("INC Type=%d RPM=%d Load=%d Amount=%d\n", type, rpm, load, amount);
}

void parseFlexCommand(String cmd) {
    String param = cmd.substring(5);
    param.trim();
    
    if (param == "AUTO") {
        canHandler.setFlexAuto();
        Serial.println("Flex mode: AUTO (sensor)");
    } else {
        uint8_t pct = param.toInt();
        if (pct > 100) { Serial.println("PCT max 100"); return; }
        canHandler.setFlexManual(pct);
        Serial.printf("Flex manual: %d%% ethanol\n", pct);
    }
}

void parseIACCommand(String cmd) {
    String param = cmd.substring(4);
    param.trim();
    
    if (param == "SAVE") {
        canHandler.saveIAC();
        Serial.println("IAC positions saved to EEPROM");
        return;
    }
    
    int p1 = param.indexOf(' ');
    int p2 = param.indexOf(' ', p1 + 1);
    
    if (p1 < 0) {
        Serial.println("Usage: IAC <bin 0-9> <pos> [rel 0/1]  or  IAC SAVE");
        return;
    }
    
    uint8_t bin = param.substring(0, p1).toInt();
    int16_t pos = param.substring(p1 + 1, p2 > 0 ? p2 : param.length()).toInt();
    bool rel = (p2 > 0) ? param.substring(p2 + 1).toInt() : false;
    
    if (bin > 9) { Serial.println("Bin max 9"); return; }
    
    canHandler.setIACPosition(bin, pos, rel);
    Serial.printf("IAC Bin=%d Pos=%d Rel=%d\n", bin, pos, rel);
}

void parseReadCommand(String cmd) {
    int p1 = cmd.indexOf(' ', 5);
    int p2 = cmd.indexOf(' ', p1 + 1);
    int p3 = cmd.indexOf(' ', p2 + 1);
    
    if (p1 < 0 || p2 < 0) {
        Serial.println("Usage: READ <type 0-3> <rpm> <load> [interp]");
        return;
    }
    
    uint8_t type = cmd.substring(5, p1).toInt();
    uint16_t rpm = cmd.substring(p1 + 1, p2).toInt();
    uint16_t load = cmd.substring(p2 + 1, p3 > 0 ? p3 : cmd.length()).toInt();
    bool interp = (p3 > 0) ? cmd.substring(p3 + 1).toInt() : true;
    
    canHandler.readTable(type, rpm, load, interp);
    Serial.printf("Read Table=%d RPM=%d Load=%d Interp=%d\n", type, rpm, load, interp);
}

// ==================== Utility Functions ====================
void checkCANConnection() {
    bool nowConnected = (millis() - canHandler.getLastBroadcast() < 2000);
    if (nowConnected != canConnected) {
        canConnected = nowConnected;
        Serial.printf("CAN %s\n", canConnected ? "CONNECTED" : "DISCONNECTED");
    }
}

void requestDiagData() {
    canHandler.readTable(0, 3000, 50, true);  // VE1 at 3000 RPM, 50% load
}

void printStatus() {
    Serial.printf("\n=== STATUS ===\n");
    Serial.printf("CAN: %s (last msg %d ms ago)\n", canConnected ? "OK" : "NO", millis() - canHandler.getLastBroadcast());
    Serial.printf("Free heap: %d bytes\n", ESP.getFreeHeap());
    Serial.printf("Uptime: %d s\n", millis() / 1000);
}

void printMenu() {
    Serial.println("\n=== ESP32 DWIN CAN Bridge ===");
    Serial.println("Commands:");
    Serial.println("  VE <table> <rpm> <load> <value> [interp]  - Set VE table");
    Serial.println("  IGN <table> <rpm> <load> <value> [interp] - Set Ignition table");
    Serial.println("  INC <type> <rpm> <load> <amount>          - Increment cell");
    Serial.println("    type: 0=VE1, 1=VE2, 2=Ign1, 3=Ign2");
    Serial.println("  FLEX <0-100|AUTO>                          - Flex fuel manual/auto");
    Serial.println("  IAC <bin 0-9> <pos> [rel]                  - Set IAC stepper pos");
    Serial.println("  IAC SAVE                                   - Save IAC to EEPROM");
    Serial.println("  READ <type> <rpm> <load> [interp]          - Read table value");
    Serial.println("  STATUS                                     - Show status");
    Serial.println("  DIAG                                       - Request diag data");
    Serial.println("  SCAN                                       - Test read VE1");
    Serial.println("  HELP or ?                                  - This help");
}

void printHelp() {
    printMenu();
}