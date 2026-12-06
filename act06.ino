#include <WiFi.h>
#include <HTTPClient.h>

// ================= NETWORK SETTINGS ================
const char* WIFI_SSID = "Liebe";
const char* WIFI_PASS = "GuianM22";

// FastAPI server address (change the IP to your laptop's IPv4)
const char* SERVER_URL = "http://172.20.10.14:8000/esp32/post-data";

#define POST_INTERVAL 10000   // ms between POST requests

// ---------------------------------------------------
// Connect the ESP32 to Wi-Fi and print its IP address
// ---------------------------------------------------
void connectToWiFi() {
  Serial.println("Connecting to WiFi...");
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi connected!");
  Serial.print("ESP32 IP Address: ");
  Serial.println(WiFi.localIP());
}

// ---------------------------------------------------
// Build the JSON body that will be sent to the server
// ---------------------------------------------------
String buildPayload() {
  return "{\"Temperature\":\"<reading from BMP520>\",\"Humidity\":\"<Reading from BMP520>\"}";
}

// ---------------------------------------------------
// Send the JSON to the FastAPI server and print the reply
// ---------------------------------------------------
void postToServer() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected");
    return;
  }

  HTTPClient http;
  http.begin(SERVER_URL);
  http.addHeader("Content-Type", "application/json");

  int statusCode = http.POST(buildPayload());

  if (statusCode > 0) {
    Serial.println("Server Response:");
    Serial.println(http.getString());
  } else {
    Serial.print("Error on sending POST: ");
    Serial.println(statusCode);
  }

  http.end();
}

// ===================================================
void setup() {
  Serial.begin(115200);
  delay(1000);
  connectToWiFi();
}

void loop() {
  postToServer();
  delay(POST_INTERVAL);
}