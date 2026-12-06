#include <SPI.h>
#include <mcp2515.h>
#include <DHT.h>

// ================= SENSOR SETTINGS =================
#define SENSOR_PIN    21
#define SENSOR_TYPE   DHT11
DHT sensor(SENSOR_PIN, SENSOR_TYPE);

// ================= CAN SETTINGS ====================
#define MCP_CRYSTAL   MCP_8MHZ     // use MCP_16MHZ if the crystal on your module says 16.000
#define MCP_CS_PIN    5
#define SPI_SPEED     1000000      // 1 MHz SPI clock

#define ID_SENSOR_DATA  0x036      // frame we send
#define ID_ACK          0x037      // frame we expect back
#define RETRY_LIMIT     3
#define ACK_TIMEOUT_MS  500
#define READ_INTERVAL   2000       // DHT11 needs at least 1 s between reads

MCP2515 canBus(MCP_CS_PIN, SPI_SPEED);
struct can_frame outFrame;
struct can_frame inFrame;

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

// ---------------------------------------------------
// Pack temperature and humidity into a 4-byte CAN frame.
// Values are multiplied by 100 to keep 2 decimals as integers.
// Layout (big-endian): [0-1] temperature, [2-3] humidity
// ---------------------------------------------------
void packSensorFrame(float tempC, float humidity) {
  int16_t  tempScaled = (int16_t)(tempC * 100);     // 30.70 C -> 3070
  uint16_t humScaled  = (uint16_t)(humidity * 100); // 65.00 % -> 6500

  outFrame.can_id  = ID_SENSOR_DATA;
  outFrame.can_dlc = 4;
  outFrame.data[0] = (tempScaled >> 8) & 0xFF;
  outFrame.data[1] =  tempScaled       & 0xFF;
  outFrame.data[2] = (humScaled  >> 8) & 0xFF;
  outFrame.data[3] =  humScaled        & 0xFF;
}

// ---------------------------------------------------
// Wait up to ACK_TIMEOUT_MS for a frame with ID_ACK.
// ---------------------------------------------------
bool waitForAck() {
  unsigned long start = millis();
  while (millis() - start < ACK_TIMEOUT_MS) {
    if (canBus.readMessage(&inFrame) == MCP2515::ERROR_OK && inFrame.can_id == ID_ACK) {
      return true;
    }
  }
  return false;
}

// ---------------------------------------------------
// Send the frame, retrying until an ACK arrives or the limit is reached.
// ---------------------------------------------------
bool sendWithRetry(float tempC, float humidity) {
  for (int attempt = 0; attempt < RETRY_LIMIT; attempt++) {
    MCP2515::ERROR result = canBus.sendMessage(&outFrame);

    if (result != MCP2515::ERROR_OK) {
      Serial.print("Error sending message, code ");
      Serial.println(result);
      if (result == MCP2515::ERROR_ALLTXBUSY) {
        Serial.println("TX buffers stuck (no node acknowledging). Re-initializing MCP2515...");
        startCAN();
      }
      continue;
    }

    Serial.print("Sent -> Temperature: ");
    Serial.print(tempC);
    Serial.print(" C | Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");

    if (waitForAck()) {
      Serial.println("ACK received");
      return true;
    }

    Serial.println("ACK not received, retrying...");
    startCAN();   // clear any frame stuck in the TX buffer
  }
  return false;
}

// ===================================================
void setup() {
  Serial.begin(115200);
  delay(500);

  sensor.begin();

  SPI.begin(18, 19, 23, -1);   // SCK, MISO, MOSI; CS is handled by the library
  delay(300);                  // give the MCP2515 time to power up

  while (!startCAN()) {
    Serial.println("MCP2515 NOT responding. Check SPI wiring (CS/SI/SO/SCK), 5V and GND.");
    delay(2000);
  }
  Serial.println("MCP2515 OK, CAN transmitter ready");
}

void loop() {
  float tempC    = sensor.readTemperature();
  float humidity = sensor.readHumidity();

  if (isnan(tempC) || isnan(humidity)) {
    Serial.println("DHT11 read failed. Check wiring and pull-up resistor.");
    delay(READ_INTERVAL);
    return;
  }

  packSensorFrame(tempC, humidity);

  if (!sendWithRetry(tempC, humidity)) {
    Serial.println("Failed to send message after retries");
  }

  delay(READ_INTERVAL);
}