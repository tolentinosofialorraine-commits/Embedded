#include <Wire.h>
#include <U8g2lib.h>

// ---- Pin Configuration -----------------------------------------------

#define POT_PIN 34
#define BUZZER_PIN 5

#define OLED_SDA 21
#define OLED_SCL 22

// ---- ADC Settings -----------------------------------------------------

#define ADC_MAX_VALUE 4095

// ---- Buzzer PWM Settings ---------------------------------------------

#define BUZZER_FREQ_HZ 2000
#define BUZZER_RESOLUTION 8

// ---- Update Interval --------------------------------------------------

const unsigned long UPDATE_INTERVAL_MS = 100;

// ---- OLED -------------------------------------------------------------

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(
  U8G2_R0,
  U8X8_PIN_NONE
);

// ---- Display Function -------------------------------------------------

void displayVolume(int volume) {

  u8g2.clearBuffer();

  // Title
  u8g2.setFont(u8g2_font_7x13_tf);
  u8g2.drawStr(15, 13, "VOLUME CONTROL");

  // Volume percentage
  char volumeText[10];

  snprintf(
    volumeText,
    sizeof(volumeText),
    "%d%%",
    volume
  );

  u8g2.setFont(u8g2_font_logisoso16_tf);
  u8g2.drawStr(45, 38, volumeText);

  // Progress bar
  int barX = 5;
  int barY = 48;
  int barWidth = 118;
  int barHeight = 12;

  u8g2.drawFrame(
    barX,
    barY,
    barWidth,
    barHeight
  );

  int fillWidth =
    (barWidth - 2) * volume / 100;

  u8g2.drawBox(
    barX + 1,
    barY + 1,
    fillWidth,
    barHeight - 2
  );

  u8g2.sendBuffer();
}

// ---- Setup ------------------------------------------------------------

void setup() {

  Serial.begin(115200);

  // Start I2C OLED
  Wire.begin(
    OLED_SDA,
    OLED_SCL
  );

  // Start OLED
  u8g2.begin();

  // Configure buzzer PWM
  ledcAttach(
    BUZZER_PIN,
    BUZZER_FREQ_HZ,
    BUZZER_RESOLUTION
  );

  Serial.println("-------------------------");
  Serial.println("VOLUME CONTROL");
  Serial.println("-------------------------");
  Serial.println("System Ready");
}

// ---- Loop -------------------------------------------------------------

void loop() {

  static unsigned long lastUpdateTime = 0;

  // Update every 100 milliseconds
  if (
    millis() - lastUpdateTime <
    UPDATE_INTERVAL_MS
  ) {
    return;
  }

  lastUpdateTime = millis();

  // Read potentiometer
  int potValue = analogRead(POT_PIN);

  // Convert ADC value to percentage
  int volumePercent = map(
    potValue,
    0,
    ADC_MAX_VALUE,
    0,
    100
  );

  // Keep value between 0 and 100
  volumePercent = constrain(
    volumePercent,
    0,
    100
  );

  // Convert volume to PWM duty cycle
  int dutyCycle = map(
    volumePercent,
    0,
    100,
    0,
    127
  );

  // Control buzzer
  ledcWrite(
    BUZZER_PIN,
    dutyCycle
  );

  // Update OLED
  displayVolume(volumePercent);

  // Serial Monitor
  Serial.print("Potentiometer: ");
  Serial.print(potValue);

  Serial.print(" | Volume: ");
  Serial.print(volumePercent);

  Serial.println("%");
}