#include <DHTesp.h>

#define DHT_PIN 32

DHTesp dht;

void setup() {
  Serial.begin(115200);

  dht.setup(DHT_PIN, DHTesp::DHT11);

  Serial.println("DHT22 Sensor");
  Serial.println("Reading temperature and humidity...");
}

void loop() {
  TempAndHumidity data = dht.getTempAndHumidity();

  Serial.print("Temperature: ");
  Serial.print(data.temperature);
  Serial.println(" °C");

  Serial.print("Humidity: ");
  Serial.print(data.humidity);
  Serial.println(" %");

  Serial.println("--------------------");

  delay(2000);
}