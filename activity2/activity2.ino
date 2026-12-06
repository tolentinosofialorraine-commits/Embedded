#define LED_PIN 14

void setup() {
  pinMode(LED_PIN, OUTPUT);

  Serial.begin(115200);

  Serial.println("Enter 1 to turn LED ON");
  Serial.println("Enter 0 to turn LED OFF");
}

void loop() {
  if (Serial.available() > 0) {
    char input = Serial.read();

    if (input == '1') {
      digitalWrite(LED_PIN, HIGH);
      Serial.println("LED: ON");
    }
    else if (input == '0') {
      digitalWrite(LED_PIN, LOW);
      Serial.println("LED: OFF");
    }
  }
}