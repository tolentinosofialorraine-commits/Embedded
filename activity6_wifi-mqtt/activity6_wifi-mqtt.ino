#include <WiFi.h>
#include <PubSubClient.h>

// ---------- Network settings ----------
const char* WIFI_SSID     = "WIFI_NAME";
const char* WIFI_PASS     = "WIFI_PASSWORD";
const char* BROKER_IP     = "192.168.1.27";   // IP address of the MQTT broker
const int   BROKER_PORT   = 1883;

// ---------- MQTT topics ----------
const char* TOPIC_LIGHT   = "home/livingroom/light";
const char* TOPIC_TEMP    = "home/livingroom/temperature";

WiFiClient   netClient;
PubSubClient mqtt(netClient);

// Connect the ESP32 to the Wi-Fi network
void connectToWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("WiFi connected");
}

// Runs whenever a message arrives on a subscribed topic
void onMessageReceived(char* topic, byte* payload, unsigned int length) {
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  for (unsigned int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
  }
  Serial.println();
}

// Keep trying until connected to the broker, then subscribe
void connectToBroker() {
  while (!mqtt.connected()) {
    if (mqtt.connect("ESP32Client")) {
      mqtt.subscribe(TOPIC_LIGHT);
    } else {
      delay(5000);   // wait before retrying
    }
  }
}

void setup() {
  Serial.begin(115200);
  connectToWiFi();
  mqtt.setServer(BROKER_IP, BROKER_PORT);
  mqtt.setCallback(onMessageReceived);
}

void loop() {
  if (!mqtt.connected()) {
    connectToBroker();
  }
  mqtt.loop();

  // Send the temperature reading
  mqtt.publish(TOPIC_TEMP, "28.5");
  delay(5000);
}