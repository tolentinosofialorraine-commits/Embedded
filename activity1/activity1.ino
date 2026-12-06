// ESP32 Potentiometer to LED Brightness Control

const int potPin = 34;   // Potentiometer signal pin
const int ledPin = 5;    // LED pin

void setup() {
  Serial.begin(115200);

  pinMode(ledPin, OUTPUT);
}

void loop() {

  // Read potentiometer
  int potValue = analogRead(potPin);

  // Convert 0-4095 to 0-255
  int brightness = map(potValue, 0, 4095, 0, 255);

  // Control LED brightness
  analogWrite(ledPin, brightness);

  // Display values in Serial Monitor
  Serial.print("Potentiometer: ");
  Serial.print(potValue);

  Serial.print("  Brightness: ");
  Serial.println(brightness);

  delay(10);
}