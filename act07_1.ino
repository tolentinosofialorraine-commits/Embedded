#include <SPI.h>
#include <Wire.h>
#include <mcp2515.h>
#include <U8g2lib.h>

// ================= OLED SETTINGS ===================
#define OLED_SDA      21
#define OLED_SCL      22
#define SCREEN_WIDTH  128
U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);

// ================= CAN SETTINGS ====================
#define MCP_CRYSTAL   MCP_8MHZ     // use MCP_16MHZ if the crystal on your module says 16.000
#define MCP_CS_PIN    5
#define SPI_SPEED     1000000      // 1 MHz SPI clock

#define ID_SENSOR_DATA   0x036     // frame we receive
#define ID_ACK           0x037     // frame we send back
#define NO_DATA_TIMEOUT  10000     // ms without data before showing a warning

MCP2515 canBus(MCP_CS_PIN, SPI_SPEED);
struct can_frame inFrame;
struct can_frame ackFrame;

unsigned long lastFrameTime = 0;
bool warningDisplayed = false;

// ---------------------------------------------------
// Reset and configure the MCP2515. Returns true if all steps succeed.
// ---------------------------------------------------
bool startCAN() {
  MCP2515::ERROR resetResult   = canBus.reset();
  MCP2515::ERROR bitrateResult = canBus.setBitrate(CAN_500KBPS, MCP_CRYSTAL);
  MCP2515::ERROR modeResult    = canBus.setNormalMode();

  Serial.print("reset=");       Serial.print(resetResult);
  Serial.print(" bitrate=");    Serial.print(bitrateResult);
  Serial.print(" normalMode="); Serial.println(modeResult);

  return resetResult   == MCP2515::ERROR_OK &&
         bitrateResult == MCP2515::ERROR_OK &&
         modeResult    == MCP2515::ERROR_OK;
}

// ================= DISPLAY HELPERS =================
// Text centered horizontally at baseline y
void printCenter(const char *text, int y) {
  int width = oled.getStrWidth(text);
  oled.drawStr((SCREEN_WIDTH - width) / 2, y, text);
}

// Text aligned to the right edge at baseline y
void printRight(const char *text, int y) {
  int width = oled.getStrWidth(text);
  oled.drawStr(SCREEN_WIDTH - width - 2, y, text);
}

// Two-line status screen
void displayStatus(const char *top, const char *bottom) {
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x12_tf);
  printCenter(top, 28);
  printCenter(bottom, 46);
  oled.sendBuffer();
}

// One row: small label on the left, big value on the right
void drawRow(const char *label, const char *value, int labelY, int valueY) {
  oled.setFont(u8g2_font_6x12_tf);
  oled.drawStr(2, labelY, label);
  oled.setFont(u8g2_font_logisoso16_tr);
  printRight(value, valueY);
}

// Temperature and humidity screen
void displayReadings(float tempC, float humidity) {
  char number[12];
  char tempText[16];
  char humText[16];

  dtostrf(tempC, 4, 1, number);                          // "30.7"
  snprintf(tempText, sizeof(tempText), "%s C", number);

  dtostrf(humidity, 4, 1, number);                       // "65.0"
  snprintf(humText, sizeof(humText), "%s %%", number);

  oled.clearBuffer();
  drawRow("Temp", tempText, 24, 26);
  oled.drawHLine(0, 33, SCREEN_WIDTH);                   // divider line
  drawRow("Humidity", humText, 56, 58);
  oled.sendBuffer();
}

// ================= CAN HELPERS =====================
// Unpack the 4-byte frame (big-endian, values x100)
// Layout: [0-1] temperature, [2-3] humidity
void unpackSensorFrame(const can_frame &frame, float &tempC, float &humidity) {
  int16_t  tempScaled = (int16_t)((frame.data[0] << 8) | frame.data[1]);
  uint16_t humScaled  = (uint16_t)((frame.data[2] << 8) | frame.data[3]);

  tempC    = tempScaled / 100.0;
  humidity = humScaled  / 100.0;
}

// Reply with an empty ACK frame (separate frame, inFrame is not reused)
void replyWithAck() {
  ackFrame.can_id  = ID_ACK;
  ackFrame.can_dlc = 0;

  MCP2515::ERROR result = canBus.sendMessage(&ackFrame);
  if (result == MCP2515::ERROR_OK) {
    Serial.println("ACK sent");
  } else {
    Serial.print("ACK send error, code ");
    Serial.println(result);
  }
}

// ===================================================
void setup() {
  Serial.begin(115200);
  delay(500);

  Wire.begin(OLED_SDA, OLED_SCL);
  oled.begin();
  displayStatus("CAN Receiver", "Starting...");

  SPI.begin(18, 19, 23, -1);   // SCK, MISO, MOSI; CS is handled by the library
  delay(300);                  // give the MCP2515 time to power up

  while (!startCAN()) {
    Serial.println("MCP2515 NOT responding. Check SPI wiring (CS/SI/SO/SCK), 5V and GND.");
    displayStatus("MCP2515 ERROR", "Check wiring");
    delay(2000);
  }

  Serial.println("MCP2515 OK, CAN receiver ready");
  displayStatus("CAN Receiver", "Waiting for data");
  lastFrameTime = millis();
}

void loop() {
  bool gotFrame = canBus.readMessage(&inFrame) == MCP2515::ERROR_OK;

  if (gotFrame && inFrame.can_id == ID_SENSOR_DATA && inFrame.can_dlc >= 4) {
    float tempC, humidity;
    unpackSensorFrame(inFrame, tempC, humidity);

    Serial.print("Received -> Temperature: ");
    Serial.print(tempC);
    Serial.print(" C | Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");

    displayReadings(tempC, humidity);
    lastFrameTime = millis();
    warningDisplayed = false;

    replyWithAck();
  }

  // Warn once if nothing has arrived for NO_DATA_TIMEOUT ms
  if (!warningDisplayed && millis() - lastFrameTime > NO_DATA_TIMEOUT) {
    displayStatus("No data", "Check CAN H / L");
    warningDisplayed = true;
  }
}