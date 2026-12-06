#include "SPI.h"
#include "Adafruit_GFX.h"
#include "Adafruit_ILI9341.h"
#include <WiFi.h>
#include <WebServer.h>

// ================= WI-FI (Access Point) ============
// The ESP32 makes its own Wi-Fi network. Connect your phone to it, then open
// http://192.168.4.1 in the browser.
const char* AP_NAME = "FocusPanda";      // Wi-Fi name your phone will see (no password)

// ================= PINS ============================
#define TFT_DC      15     // SPI TFT screen (MOSI 23, SCK 18, MISO 19 = default SPI pins)
#define TFT_CS      5
#define BUTTON_PIN  4      // start / pause button (to GND, internal pull-up)
#define BUZZER_PIN  26     // active buzzer
#define POT_PIN     34     // knob to set the study time (ADC)
#define LED_PIN     2      // built-in LED = "focus light"

// ================= SETTINGS ========================
#define BREAK_MINUTES 5
#define MIN_STUDY     1    // knob fully left  (1 min is good for demos)
#define MAX_STUDY     60   // knob fully right

Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC);
WebServer server(80);          // web page for your phone, on port 80

const int W = 240;
const int PET_X = 120;     // pet center
const int PET_Y = 135;

// Colors
uint16_t C_BG, C_PANDA, C_BLACK, C_OUTLINE, C_INK, C_CHEEK, C_TONGUE, C_TITLE, C_FOCUS, C_PAUSE, C_BREAK,
         C_GREY, C_BAR, C_BAMBOO, C_BAMBOO_DARK, C_LEAF, C_GRASS;

// ================= STATE ===========================
enum Mode { SETUP_MODE, FOCUS_MODE, PAUSED_MODE, BREAK_MODE };
enum Mood { SLEEPY, HAPPY, PARTY };

Mode mode = SETUP_MODE;
int studyMinutes = 25;
unsigned long totalSeconds = 0;     // length of the current timer
unsigned long secondsLeft = 0;
unsigned long lastTick = 0;
int sessionsDone = 0;
int petLift = 0;                    // for the break-time hop
bool lastButton = HIGH;
String lastMessage = "Starting...";

// ---------------------------------------------------
// Save a message for the phone's web page and print it to Serial
// ---------------------------------------------------
void notify(String text) {
  Serial.println(text);
  lastMessage = text;
}

// ---------------------------------------------------
// TFT text helpers (built-in font: 6 x size pixels per character)
// ---------------------------------------------------
void printCentered(const char* text, int y, int size, uint16_t color) {
  int width = strlen(text) * 6 * size;
  tft.setTextSize(size);
  tft.setTextColor(color, C_BG);          // background color erases old text
  tft.setCursor((W - width) / 2, y);
  tft.print(text);
}

void showStatus(const char* text, uint16_t color) {
  tft.fillRect(40, 48, W - 80, 20, C_BG);   // middle only: keeps the bamboo
  printCentered(text, 50, 2, color);
}

void showTime(unsigned long seconds) {
  char text[8];
  snprintf(text, sizeof(text), "%02lu:%02lu", seconds / 60, seconds % 60);
  printCentered(text, 200, 5, C_INK);
}

void showProgress() {
  int x = 30, y = 252, w = W - 60, h = 12;
  tft.drawRect(x, y, w, h, C_GREY);
  int filled = 0;
  if (totalSeconds > 0) {
    filled = (int)((w - 4) * (totalSeconds - secondsLeft) / totalSeconds);
  }
  uint16_t color = (mode == BREAK_MODE) ? C_BREAK : C_FOCUS;
  tft.fillRect(x + 2, y + 2, filled, h - 4, color);
  tft.fillRect(x + 2 + filled, y + 2, (w - 4) - filled, h - 4, C_BAR);
}

void showSessions() {
  char text[16];
  snprintf(text, sizeof(text), "Done: %d", sessionsDone);
  tft.setTextSize(1);
  tft.setTextColor(C_GREY, C_BG);
  tft.setCursor(W - 60, 4);
  tft.print(text);
}

// ---------------------------------------------------
// Background: bamboo forest on both sides (original drawing)
// ---------------------------------------------------
void drawStalk(int x, int top, int bottom, int width) {
  tft.fillRect(x, top, width, bottom - top, C_BAMBOO);
  tft.drawFastVLine(x + width - 2, top, bottom - top, C_BAMBOO_DARK);    // shading
  for (int y = top + 28; y < bottom; y += 34) {
    tft.fillRect(x - 1, y, width + 2, 3, C_BAMBOO_DARK);               // stalk joints
  }
}

void drawLeaf(int x, int y, int dir) {              // dir = -1 points left, +1 points right
  tft.fillTriangle(x, y, x + dir * 16, y - 6, x + dir * 12, y + 3, C_LEAF);
}

void drawBackground() {
  tft.fillScreen(C_BG);

  // left bamboo
  drawStalk(6, 70, 246, 10);
  drawStalk(24, 96, 246, 8);
  drawLeaf(16, 110, 1);  drawLeaf(16, 180, 1);  drawLeaf(6, 140, -1);
  drawLeaf(32, 150, 1);  drawLeaf(32, 214, 1);

  // right bamboo
  drawStalk(224, 70, 246, 10);
  drawStalk(208, 96, 246, 8);
  drawLeaf(224, 120, -1); drawLeaf(224, 196, -1); drawLeaf(234, 160, 1);
  drawLeaf(208, 140, -1); drawLeaf(208, 226, -1);

  // grass along the bottom of the bamboo
  for (int x = 0; x < W; x += 8) {
    tft.fillTriangle(x, 247, x + 4, 240, x + 8, 247, C_GRASS);
  }
}

// ---------------------------------------------------
// The pet: an original cartoon panda
// ---------------------------------------------------
void drawPet(Mood mood, int lift) {
  int cx = PET_X, cy = PET_Y - lift;

  tft.fillRect(PET_X - 50, PET_Y - 62, 100, 112, C_BG);           // clear old pet

  tft.fillCircle(cx - 28, cy - 30, 12, C_BLACK);                   // ears
  tft.fillCircle(cx + 28, cy - 30, 12, C_BLACK);
  tft.fillCircle(cx, cy, 39, C_OUTLINE);                           // thin outline
  tft.fillCircle(cx, cy, 38, C_PANDA);                             // white head

  tft.fillCircle(cx - 16, cy, 9, C_BLACK);                         // eye patches
  tft.fillCircle(cx - 13, cy - 4, 9, C_BLACK);
  tft.fillCircle(cx + 16, cy, 9, C_BLACK);
  tft.fillCircle(cx + 13, cy - 4, 9, C_BLACK);

  tft.fillCircle(cx - 27, cy + 13, 4, C_CHEEK);                    // cheeks
  tft.fillCircle(cx + 27, cy + 13, 4, C_CHEEK);
  tft.fillTriangle(cx - 5, cy + 8, cx + 5, cy + 8, cx, cy + 13, C_BLACK);   // nose

  if (mood == SLEEPY) {                                            // closed eyes + "z"
    tft.fillRect(cx - 20, cy - 2, 10, 2, C_PANDA);
    tft.fillRect(cx + 10, cy - 2, 10, 2, C_PANDA);
    tft.fillRect(cx - 4, cy + 18, 8, 2, C_BLACK);
    tft.setTextSize(2);
    tft.setTextColor(C_GREY, C_BG);
    tft.setCursor(cx + 36, cy - 44);
    tft.print("z");
  } else if (mood == HAPPY) {                                      // open eyes + smile
    tft.fillCircle(cx - 14, cy - 3, 4, C_PANDA);
    tft.fillCircle(cx + 14, cy - 3, 4, C_PANDA);
    tft.fillCircle(cx - 14, cy - 2, 2, C_BLACK);
    tft.fillCircle(cx + 14, cy - 2, 2, C_BLACK);
    tft.fillCircle(cx, cy + 18, 5, C_BLACK);                       // smile
    tft.fillRect(cx - 6, cy + 12, 12, 6, C_PANDA);
  } else {                                                         // PARTY: ^ ^ eyes + open mouth
    tft.fillTriangle(cx - 20, cy, cx - 14, cy - 7, cx - 8, cy, C_PANDA);
    tft.fillTriangle(cx - 17, cy, cx - 14, cy - 4, cx - 11, cy, C_BLACK);
    tft.fillTriangle(cx + 8, cy, cx + 14, cy - 7, cx + 20, cy, C_PANDA);
    tft.fillTriangle(cx + 11, cy, cx + 14, cy - 4, cx + 17, cy, C_BLACK);
    tft.fillCircle(cx, cy + 20, 8, C_BLACK);                       // open mouth
    tft.fillRect(cx - 9, cy + 11, 18, 8, C_PANDA);
    tft.fillCircle(cx, cy + 24, 3, C_TONGUE);
  }
}

// ---------------------------------------------------
// Mode changes
// ---------------------------------------------------
void beep(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(120);
    digitalWrite(BUZZER_PIN, LOW);
    delay(120);
  }
}

void enterSetup() {
  mode = SETUP_MODE;
  digitalWrite(LED_PIN, LOW);
  showStatus("SET YOUR TIME", C_TITLE);
  drawPet(SLEEPY, 0);
  totalSeconds = 0;
  secondsLeft = studyMinutes * 60UL;
  showTime(secondsLeft);
  showProgress();
}

void startFocus() {
  mode = FOCUS_MODE;
  totalSeconds = studyMinutes * 60UL;
  secondsLeft = totalSeconds;
  lastTick = millis();
  digitalWrite(LED_PIN, HIGH);
  showStatus("FOCUS!", C_FOCUS);
  drawPet(HAPPY, 0);
  showTime(secondsLeft);
  showProgress();
  beep(1);
  notify("Focus started: " + String(studyMinutes) + " min. You got this!");
}

void togglePause() {
  if (mode == FOCUS_MODE) {
    mode = PAUSED_MODE;
    digitalWrite(LED_PIN, LOW);
    showStatus("PAUSED", C_PAUSE);
    drawPet(SLEEPY, 0);
    notify("Paused. Press Start to continue.");
  } else if (mode == PAUSED_MODE) {
    mode = FOCUS_MODE;
    lastTick = millis();
    digitalWrite(LED_PIN, HIGH);
    showStatus("FOCUS!", C_FOCUS);
    drawPet(HAPPY, 0);
    notify("Back to focus!");
  }
}

void startBreak() {
  mode = BREAK_MODE;
  sessionsDone++;
  totalSeconds = BREAK_MINUTES * 60UL;
  secondsLeft = totalSeconds;
  lastTick = millis();
  digitalWrite(LED_PIN, LOW);
  showSessions();
  showStatus("BREAK TIME!", C_BREAK);
  drawPet(PARTY, 0);
  showTime(secondsLeft);
  showProgress();
  beep(3);
  notify("Great job! Session " + String(sessionsDone) + " done. Break time: stretch and drink water!");
}

// One button/command does the right thing for the current mode
void pressStart() {
  if (mode == SETUP_MODE)                            startFocus();
  else if (mode == FOCUS_MODE || mode == PAUSED_MODE) togglePause();
  else if (mode == BREAK_MODE)                       enterSetup();   // skip the break
}

// ---------------------------------------------------
// Inputs: button (digital), knob (analog), Serial
// ---------------------------------------------------
void checkButton() {
  bool now = digitalRead(BUTTON_PIN);
  if (lastButton == HIGH && now == LOW) {   // just pressed
    pressStart();
    delay(50);                              // simple debounce
  }
  lastButton = now;
}

void checkKnob() {
  if (mode != SETUP_MODE) return;
  int minutes = map(analogRead(POT_PIN), 0, 4095, MIN_STUDY, MAX_STUDY);
  if (minutes != studyMinutes) {
    studyMinutes = minutes;
    secondsLeft = studyMinutes * 60UL;
    showTime(secondsLeft);
  }
}

void checkCommands() {
  if (!Serial.available()) return;
  int c = Serial.read();

  c = toupper(c);
  if (c == 'S') pressStart();
  if (c == 'R') {
    notify("Timer reset.");
    enterSetup();
  }
  if (c == '?') {
    notify("Time left: " + String(secondsLeft / 60) + " min " + String(secondsLeft % 60) + " s");
  }
}

// ---------------------------------------------------
// Timer: runs once per second using millis()
// ---------------------------------------------------
void updateTimer() {
  if (mode != FOCUS_MODE && mode != BREAK_MODE) return;
  if (millis() - lastTick < 1000) return;
  lastTick += 1000;

  if (secondsLeft > 0) secondsLeft--;
  showTime(secondsLeft);
  showProgress();

  // the pet hops during the break
  if (mode == BREAK_MODE) {
    petLift = (petLift == 0) ? 10 : 0;
    drawPet(PARTY, petLift);
  }

  // a reminder every 5 minutes while focusing
  if (mode == FOCUS_MODE && secondsLeft > 0 && secondsLeft % 300 == 0) {
    notify("Keep going! " + String(secondsLeft / 60) + " min left.");
  }

  if (secondsLeft == 0) {
    if (mode == FOCUS_MODE) {
      startBreak();
    } else {
      beep(2);
      notify("Break over! Ready for another round? Press start.");
      enterSetup();
    }
  }
}

// ---------------------------------------------------
// Wi-Fi web page: open the ESP32's IP address on your phone
// ---------------------------------------------------
const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Focus Panda</title>
<style>
  body { font-family: sans-serif; text-align: center; background: #e2f4de; color: #283c2d; margin: 0; padding: 20px; }
  h1 { color: #28783c; }
  #time { font-size: 64px; font-weight: bold; margin: 10px 0; }
  #mode { font-size: 22px; font-weight: bold; }
  #msg { background: #ffffff; border-radius: 12px; padding: 12px; margin: 16px auto; max-width: 320px; }
  button { font-size: 20px; padding: 14px 26px; margin: 6px; border: none; border-radius: 12px; color: #fff; }
  .start { background: #28a05a; } .reset { background: #9696a0; }
</style></head><body>
  <h1>Focus Panda</h1>
  <div id="mode">...</div>
  <div id="time">--:--</div>
  <div>Sessions done: <b id="done">0</b></div>
  <div id="msg">...</div>
  <button class="start" onclick="send('/start')">Start / Pause</button>
  <button class="reset" onclick="send('/reset')">Reset</button>
<script>
  const colors = { "SET YOUR TIME": "#28783c", "FOCUS!": "#28a05a", "PAUSED": "#e68c28", "BREAK TIME!": "#3c8ce6" };
  function show(d) {
    document.getElementById('mode').textContent = d.mode;
    document.getElementById('mode').style.color = colors[d.mode] || '#322832';
    document.getElementById('time').textContent = d.time;
    document.getElementById('done').textContent = d.done;
    document.getElementById('msg').textContent = d.message;
  }
  function refresh() { fetch('/status').then(r => r.json()).then(show); }
  function send(path) { fetch(path).then(r => r.json()).then(show); }
  setInterval(refresh, 1000);
  refresh();
</script></body></html>
)rawliteral";

const char* modeName() {
  if (mode == FOCUS_MODE)  return "FOCUS!";
  if (mode == PAUSED_MODE) return "PAUSED";
  if (mode == BREAK_MODE)  return "BREAK TIME!";
  return "SET YOUR TIME";
}

// JSON the web page reads every second (REST-style GET /status)
void sendStatus() {
  char timeText[8];
  snprintf(timeText, sizeof(timeText), "%02lu:%02lu", secondsLeft / 60, secondsLeft % 60);
  String message = lastMessage;
  message.replace("\"", "'");
  String json = "{\"mode\":\"" + String(modeName()) + "\",\"time\":\"" + String(timeText) +
                "\",\"done\":" + String(sessionsDone) + ",\"message\":\"" + message + "\"}";
  server.send(200, "application/json", json);
}

void setupWebServer() {
  server.on("/", []() { server.send_P(200, "text/html", PAGE); });
  server.on("/status", sendStatus);
  server.on("/start", []() { pressStart(); sendStatus(); });
  server.on("/reset", []() { notify("Timer reset."); enterSetup(); sendStatus(); });
  server.begin();
}

// ESP32 creates its own open Wi-Fi network (Access Point mode, no password)
void connectToWiFi() {
  WiFi.softAP(AP_NAME);                    // no password = open network
  IPAddress ip = WiFi.softAPIP();          // always 192.168.4.1

  tft.setTextSize(1);
  tft.setTextColor(C_TITLE, C_BG);
  tft.setCursor(16, 288);
  String info = "WiFi: " + String(AP_NAME) + "  http://" + ip.toString();
  tft.print(info.c_str());

  Serial.println("Connect your phone to Wi-Fi \"" + String(AP_NAME) + "\" (no password)");
  Serial.println("Then open http://" + ip.toString());
}

// ===================================================
void setup() {
  Serial.begin(115200);

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  tft.begin();
  tft.setRotation(0);                      // portrait, 240 x 320

  C_BG          = tft.color565(226, 244, 222);   // soft mint sky
  C_PANDA       = tft.color565(255, 255, 255);
  C_BLACK       = tft.color565(35, 35, 40);
  C_OUTLINE     = tft.color565(170, 175, 170);
  C_INK         = tft.color565(40, 60, 45);
  C_CHEEK       = tft.color565(255, 170, 180);
  C_TONGUE      = tft.color565(240, 110, 120);
  C_TITLE       = tft.color565(40, 120, 60);
  C_BAMBOO      = tft.color565(120, 190, 90);
  C_BAMBOO_DARK = tft.color565(70, 140, 60);
  C_LEAF        = tft.color565(60, 160, 70);
  C_GRASS       = tft.color565(90, 170, 80);
  C_FOCUS    = tft.color565(40, 160, 90);
  C_PAUSE    = tft.color565(230, 140, 40);
  C_BREAK    = tft.color565(60, 140, 230);
  C_GREY     = tft.color565(150, 150, 160);
  C_BAR      = tft.color565(235, 230, 225);

  drawBackground();
  printCentered("FOCUS PANDA", 14, 3, C_TITLE);
  showSessions();

  tft.setTextSize(1);
  tft.setTextColor(C_GREY, C_BG);
  tft.setCursor(16, 274);
  tft.print("Knob: set time   Button: start/pause");
  tft.setCursor(68, 304);
  tft.print("Test on SPI comm!");

  connectToWiFi();
  setupWebServer();

  enterSetup();
  notify("Focus Panda ready! Turn the knob to set your study time, then press Start.");
}

void loop() {
  server.handleClient();      // answer the phone's web page
  checkButton();
  checkKnob();
  checkCommands();
  updateTimer();
}