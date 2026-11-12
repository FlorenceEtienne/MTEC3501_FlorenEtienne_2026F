#include <SPI.h>
#include <MFRC522.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

// Unique Pins for RC522 RFID
#define RFID_CS_PIN    10
#define RFID_RST_PIN   9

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

// 1. Create a custom hardware SPI bus instance for the Display
SPIClass tftSPI(HSPI); // HSPI works out-of-the-box as an integer shorthand core identifier

// 2. Initialize device instances
// The RFID uses the standard library constructor
MFRC522 rfid(RFID_CS_PIN, RFID_RST_PIN); 

// The ILI9341 uses the special constructor: (SPI pointer, DC, CS, RST)
Adafruit_ILI9341 tft(&tftSPI, TFT_DC_PIN, TFT_CS_PIN, TFT_RST_PIN);

void setup() {
  Serial.begin(115200);
  while (!Serial); // Wait for Serial Monitor

  // 1. Initialize default global SPI bus for the RFID Reader
  SPI.begin(RFID_SCK, RFID_MISO, RFID_MOSI);

  // 2. Initialize custom SPI bus for the ILI9341 Display
  tftSPI.begin(TFT_SCK, TFT_MISO, TFT_MOSI);

  // 3. Initialize the ILI9341 Display
  tft.begin();
  tft.setRotation(1); // Landscape view
  drawWelcomeScreen();

  // 4. Initialize the RC522 RFID Reader
  rfid.PCD_Init();
  Serial.println("Dual-Bus System Initialized. Ready to scan...");
}

void loop() {
  // Look for new RFID tags
  if (!rfid.PICC_IsNewCardPresent()) {
    return;
  }

  // Verify if the UID has been read
  if (!rfid.PICC_ReadCardSerial()) {
    return;
  }

  // Convert the UID bytes to a readable Hex string
  String tagUID = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    tagUID += String(rfid.uid.uidByte[i] < 0x10 ? " 0" : " ");
    tagUID += String(rfid.uid.uidByte[i], HEX);
  }
  tagUID.toUpperCase();
  tagUID.trim(); // Remove leading space

  // Print to Serial Monitor
  Serial.print("Card Scanned! UID: ");
  Serial.println(tagUID);

  // Update the ILI9341 Screen
  displayScannedTag(tagUID);

  // Halt PICC & Stop encryption on PCD to prepare for next scan
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  delay(2000); // Hold the screen message for 2 seconds
  drawWelcomeScreen(); // Reset screen back to waiting state
}

// Helper function to draw the idle/waiting screen
void drawWelcomeScreen() {
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(2);
  
  tft.setCursor(20, 40);
  tft.println("RFID ACCESS CONTROL");
  
  tft.drawFastHLine(20, 70, 280, ILI9341_BLUE);
  
  tft.setTextColor(ILI9341_YELLOW);
  tft.setCursor(40, 120);
  tft.println("Ready to Scan...");
}

// Helper function to draw the scanned UID screen
void displayScannedTag(String uid) {
  tft.fillScreen(ILI9341_NAVY);
  tft.setTextColor(ILI9341_GREEN);
  tft.setTextSize(2);
  
  tft.setCursor(20, 40);
  tft.println("TAG DETECTED!");
  
  tft.drawFastHLine(20, 70, 280, ILI9341_WHITE);
  
  tft.setTextColor(ILI9341_WHITE);
  tft.setCursor(20, 110);
  tft.print("UID: ");
  
  tft.setTextColor(ILI9341_CYAN);
  tft.println(uid);
}
