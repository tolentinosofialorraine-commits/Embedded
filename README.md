# Embedded Systems (CPE4B)

ESP32 / Arduino activities for the CPE4B Embedded Systems course: sensors, displays, Bluetooth, Wi-Fi, MQTT, HTTP and CAN bus.

## Activities

| Folder / file | What it does | Main parts |
|---|---|---|
| [activity1](activity1/) | Potentiometer controls LED brightness (PWM) | Potentiometer, LED |
| [activity2](activity2/) | Turn an LED on/off by typing `1` / `0` in the Serial Monitor | LED |
| [activity2.1](activity2.1/) | Read temperature and humidity | DHT11 |
| [activity3.1](activity3.1/) | Control an LED over Bluetooth Low Energy from the RoboRemo app | BLE, LED |
| [activity4](activity4/) | Show temperature and humidity on an OLED | DHT11, SSD1306 OLED |
| [activity4.1](activity4.1/) | Potentiometer sets buzzer level, shown on an OLED | Potentiometer, buzzer, OLED |
| [activity6_wifi-mqtt](activity6_wifi-mqtt/) | Publish temperature and subscribe to a light topic over MQTT | Wi-Fi, MQTT broker |
| [act06.ino](act06.ino) | ESP32 sends JSON to a FastAPI server via HTTP POST | Wi-Fi |
| [act06_1.ino](act06_1.ino) | FastAPI server that receives the ESP32's POST data (**Python**) | PC |
| [act06_2.ino](act06_2.ino) | MQTT subscriber that prints temperature messages (**Python**, paho-mqtt) | PC |
| [act07.ino](act07.ino) | CAN **sender**: reads a DHT11 and sends it over CAN, waits for an ACK | MCP2515, DHT11 |
| [act07_1.ino](act07_1.ino) | CAN **receiver**: shows received data on an OLED and replies with an ACK | MCP2515, SH1106 OLED |
| [finals](finals/) | **FocusPanda** study timer: knob sets study time, button starts/pauses, TFT display, buzzer, and a web page served from the ESP32's own Wi-Fi access point | ILI9341 TFT, button, buzzer, potentiometer |

Other folders:

- [activity5](activity5/): images for activity 5
- [EXP32 ACTIVITY](EXP32%20ACTIVITY/) and [AI - ARDUINO](AI%20-%20ARDUINO/): activity write-ups (PDF)

> `act06_1.ino` and `act06_2.ino` contain Python code, not Arduino code. Run them with Python (rename to `.py`); don't upload them to the board.

## Running the sketches

1. Install the [Arduino IDE](https://www.arduino.cc/en/software) and add the **ESP32** board package (Boards Manager → "esp32" by Espressif).
2. Install the libraries a sketch uses (Library Manager), for example:
   - `DHT sensor library` (Adafruit) or `DHTesp`
   - `U8g2` (OLED)
   - `Adafruit GFX` and `Adafruit ILI9341` (TFT)
   - `PubSubClient` (MQTT)
   - `autowp-mcp2515` (CAN)
3. Open the `.ino` file, select your ESP32 board and port, and upload.

Folders with a `diagram.json` and `wokwi.toml` can also be run in the [Wokwi](https://wokwi.com) simulator (for example, with the Wokwi extension for VS Code).

### Network activities

- Change the Wi-Fi name/password and the server or broker IP to match your own network. The ESP32 only connects to 2.4 GHz Wi-Fi.
- **HTTP (act06):** `pip install fastapi uvicorn`, then run the server code from `act06_1.ino`.
- **MQTT (activity6, act06_2):** run a broker such as Mosquitto. For Mosquitto 2.x, add `listener 1883` and `allow_anonymous true` to `mosquitto.conf` so other devices can connect, and allow port 1883 through the firewall. `pip install paho-mqtt` for the Python subscriber.

## Author

Sofia Lorraine Tolentino
