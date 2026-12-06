#include <Wire.h>
#include <U8g2lib.h>
#include <DHT.h>

// ---- Configuration ---------------------------------------------------
#define DHT_PIN  4
#define DHT_TYPE DHT11        // <-- only line that differs from the real-hardware version

const int OLED_SDA = 21;
const int OLED_SCL = 22;

const unsigned long READ_INTERVAL_MS = 2000;

DHT dht(DHT_PIN, DHT_TYPE);
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);

// ---- Setup / loop ----------------------------------------------------
void setup() {
  Serial.begin(115200);
  dht.begin();

  Wire.begin(OLED_SDA, OLED_SCL);
  u8g2.begin();
  u8g2.setFont(u8g2_font_6x12_tf);

  Serial.println("DHT monitor (simulation, DHT22) ready.");
}

void loop() {
  static unsigned long lastReadTime = 0;
  if (millis() - lastReadTime < READ_INTERVAL_MS) return;
  lastReadTime = millis();

  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("Failed to read from DHT sensor!");
    return;
  }

  char tempLine[24];
  char humLine[24];
  snprintf(tempLine, sizeof(tempLine), "Temperature: %.2f C", temperature);
  snprintf(humLine, sizeof(humLine), "Humidity: %.2f %%", humidity);

  Serial.println(tempLine);
  Serial.println(humLine);

  u8g2.clearBuffer();
  u8g2.drawStr(0, 20, tempLine);
  u8g2.drawStr(0, 40, humLine);
  u8g2.sendBuffer();
}