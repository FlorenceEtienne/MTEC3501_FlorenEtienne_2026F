#include <SPI.h>
#include <MFRC522.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

// --- BUS 1 (Global SPI): RC522 RFID Pins ---
#define RFID_SCK       4
#define RFID_MISO      3
#define RFID_MOSI      2
#define RFID_CS_PIN    10
#define RFID_RST_PIN   9

// --- BUS 2 (Custom SPI): ILI9341 Display Pins ---
#define TFT_SCK        12
#define TFT_MISO       11
#define TFT_MOSI       13
#define TFT_CS_PIN     7
#define TFT_DC_PIN     6
#define TFT_RST_PIN    5 

// Hardcoded Tag UIDs - REPLACE WITH YOUR ACTUAL TAG HEX VALUES
const String TAG_HERO   = "A3 B2 C1 D0"; 
const String TAG_MAGE   = "14 25 36 47"; 
const String TAG_GOBLIN = "F9 E8 D7 C6"; 

SPIClass tftSPI(HSPI);
MFRC522 rfid(RFID_CS_PIN, RFID_RST_PIN); 
Adafruit_ILI9341 tft(&tftSPI, TFT_DC_PIN, TFT_CS_PIN, TFT_RST_PIN);

// Non-blocking display timer
unsigned long screenResetTimer = 0;
const unsigned long displayDuration = 2000; 
bool screenNeedsReset = false;

// Prevent spamming Godot if the toy stays on the reader
String lastScannedUID = "";
unsigned long lastScanTime = 0;
const unsigned long scanCooldown = 1500;

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(10); // Fast serial read timeout for Godot responsiveness

  SPI.begin(RFID_SCK, RFID_MISO, RFID_MOSI);
  tftSPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI);

  tft.begin();
  tft.setRotation(1); 
  drawIdleScreen();

  rfid.PCD_Init();
}

void loop() {
  // 1. Listen for incoming messages from Godot
  readGodotCommands();

  // 2. Return screen to idle state after 2 seconds without blocking
  if (screenNeedsReset && (millis() - screenResetTimer >= displayDuration)) {
    drawIdleScreen();
    screenNeedsReset = false;
  }

  // 3. Scan for RFID toys
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
    return;
  }

  String tagUID = getFormattedUID();

  // Avoid sending duplicate signals while toy sits on pedestal
  if (tagUID == lastScannedUID && (millis() - lastScanTime < scanCooldown)) {
    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();
    return;
  }

  lastScannedUID = tagUID;
  lastScanTime = millis();

  // Match UID and notify both TFT screen and Godot
  if (tagUID == TAG_HERO) {
    triggerCharacter("Knight", "CHAR:1", ILI9341_GREEN);
  } 
  else if (tagUID == TAG_MAGE) {
    triggerCharacter("Mage", "CHAR:2", ILI9341_MAGENTA);
  } 
  else if (tagUID == TAG_GOBLIN) {
    triggerCharacter("Goblin Enemy", "CHAR:3", ILI9341_RED);
  } 
  else {
    triggerCharacter("Unknown", "CHAR:0", ILI9341_ORANGE);
    sendToGodot("UID:" + tagUID);
  }

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}

String getFormattedUID() {
  String uidStr = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    uidStr += String(rfid.uid.uidByte[i] < 0x10 ? " 0" : " ");
    uidStr += String(rfid.uid.uidByte[i], HEX);
  }
  uidStr.toUpperCase();
  uidStr.trim();
  return uidStr;
}

void sendToGodot(String payload) {
  // Always send with '\n' so Godot's read_buffer splits lines cleanly
  Serial.print(payload);
  Serial.print('\n');
}

void readGodotCommands() {
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();

    if (cmd == "PING") {
      sendToGodot("PONG");
    }
    else if (cmd == "DAMAGE") {
      showAlertScreen("TAKING DAMAGE!", ILI9341_RED);
    } 
    else if (cmd == "HEAL") {
      showAlertScreen("HEALTH RESTORED", ILI9341_CYAN);
    }
    else if (cmd.startsWith("HP:")) {
      String hpValue = cmd.substring(3);
      showHPUpdate(hpValue);
    }
    else if (cmd == "RESET") {
      lastScannedUID = "";
      drawIdleScreen();
    }
  }
}

void drawIdleScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  tft.setCursor(30, 50);
  tft.println("GODOT TOY READER");
  tft.drawFastHLine(20, 80, 280, ILI9341_CYAN);
  
  tft.setTextColor(ILI9341_YELLOW);
  tft.setCursor(35, 140);
  tft.println("Place toy on pedestal...");
}

void triggerCharacter(String charName, String godotCmd, uint16_t themeColor) {
  tft.fillScreen(themeColor);
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(3);
  tft.setCursor(20, 50);
  tft.println("SUMMONING...");
  
  tft.setTextSize(2);
  tft.setCursor(20, 130);
  tft.print("Character: ");
  tft.println(charName);

  sendToGodot(godotCmd);

  screenResetTimer = millis();
  screenNeedsReset = true;
}

void showAlertScreen(String alertText, uint16_t bgColor) {
  tft.fillScreen(bgColor);
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(3);
  tft.setCursor(25, 100);
  tft.println(alertText);

  screenResetTimer = millis();
  screenNeedsReset = true;
}

void showHPUpdate(String hp) {
  tft.fillScreen(ILI9341_NAVY);
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(3);
  tft.setCursor(40, 70);
  tft.println("CURRENT HP");
  
  tft.setTextSize(4);
  tft.setCursor(110, 130);
  tft.print(hp);
  tft.println("%");

  screenResetTimer = millis();
  screenNeedsReset = true;
}