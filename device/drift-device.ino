/*
  DRIFT — bedside device
  Board: ESP32-2424S012C (ESP32-C3, 1.28" round GC9A01 240x240, CST816D touch)

  Arduino IDE setup:
    1. Boards Manager: install "esp32" by Espressif.
    2. Library Manager: install "GFX Library for Arduino" (by Moon On Our Nation) and "U8g2" (by oliver).
    3. Tools > Board: "ESP32C3 Dev Module"
       Tools > USB CDC On Boot: "Enabled"   <-- required, or the browser can't talk to it
    4. Upload. Then open drift-hologram.html in Chrome and press U to connect.

  Serial protocol (115200, one message per line)
    from the page:  S idle | S wake | S learn | S browse | S preview|<category>|<title>[|<hint>] | S sleep
                    H <title>   (card the hand is over, empty to clear)
    to the page:    DRIFT       (hello)
                    T <0..1>    (touch-and-hold progress)
                    C           (confirmed: embed)
                    X           (let go early: cancelled)
*/
#include <Arduino_GFX_Library.h>
#include <U8g2lib.h>
#include <Wire.h>

// ---- pins of this board ----
#define PIN_DC   2
#define PIN_CS   10
#define PIN_SCK  6
#define PIN_MOSI 7
#define PIN_BL   3
#define TP_SDA   4
#define TP_SCL   5
#define TP_INT   0
#define TP_RST   1
#define TP_ADDR  0x15

Arduino_DataBus *bus = new Arduino_ESP32SPI(PIN_DC, PIN_CS, PIN_SCK, PIN_MOSI, GFX_NOT_DEFINED);
Arduino_GFX *panel = new Arduino_GC9A01(bus, GFX_NOT_DEFINED, 0 /* rotation */, true /* IPS */);
Arduino_Canvas *gfx = new Arduino_Canvas(240, 240, panel);   // draw off-screen, no flicker

#define C565(r, g, b) ((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))
const uint16_t INK = C565(243, 233, 223);
const uint16_t DIM = C565(150, 136, 124);
const uint16_t FAINT = C565(52, 44, 38);
uint16_t amber(float k) { k = constrain(k, 0, 1); return C565((int)(232 * k), (int)(131 * k), (int)(74 * k)); }

const float HOLD_SECS = 3.0;
const float SLEEP_SECS = 12.0;

String st = "idle", cat = "", title = "", hover = "", hint = "";
unsigned long stT = 0, lastT = 0, lastSend = 0;
float hold = 0;
bool confirmed = false;
String inBuf = "";

// ---------- touch (CST816D) ----------
bool readTouch() {
  Wire.beginTransmission(TP_ADDR);
  Wire.write(0x02);                                   // number of fingers
  if (Wire.endTransmission(false) != 0) return false; // asleep / no answer = no touch
  if (Wire.requestFrom((uint8_t)TP_ADDR, (uint8_t)1) != 1) return false;
  return (Wire.read() & 0x0F) > 0;
}
volatile unsigned long lastIrq = 0;
void IRAM_ATTR onTouchIrq() { lastIrq = millis(); }    // the touch chip pulses INT while a finger is down
unsigned long lastTouchSeen = 0;
bool touching() {                                     // either signal counts; smooth over short gaps
  if (readTouch() || millis() - lastIrq < 60) lastTouchSeen = millis();
  return millis() - lastTouchSeen < 150;
}

// ---------- drawing helpers ----------
void ringArc(float from, float to, int r1, int r2, uint16_t c) {   // degrees, 0 = top, clockwise
  if (to <= from) return;
  float a = from - 90, b = to - 90;                                  // GFX: 0 = 3 o'clock
  while (a < 0) { a += 360; b += 360; }
  if (b > 360) { gfx->fillArc(120, 120, r1, r2, a, 360, c); gfx->fillArc(120, 120, r1, r2, 0, b - 360, c); }
  else gfx->fillArc(120, 120, r1, r2, a, b, c);
}
void centerText(const String &s, int baseline, const uint8_t *font, uint16_t c) {
  gfx->setFont(font);
  gfx->setTextColor(c);
  int16_t x1, y1; uint16_t w, h;
  gfx->getTextBounds(s.c_str(), 0, 0, &x1, &y1, &w, &h);
  gfx->setCursor(120 - (int)w / 2 - x1, baseline);
  gfx->print(s);
}
int textW(const String &s, const uint8_t *font) {
  gfx->setFont(font);
  int16_t x1, y1; uint16_t w, h;
  gfx->getTextBounds(s.c_str(), 0, 0, &x1, &y1, &w, &h);
  return w;
}
void titleLines(const String &t, int y, const uint8_t *font, uint16_t c) {   // wrap into two lines if wide
  if (textW(t, font) <= 168 || t.indexOf(' ') < 0) { centerText(t, y, font, c); return; }
  int mid = t.length() / 2, best = -1;
  for (int i = 0; i < (int)t.length(); i++) if (t[i] == ' ' && (best < 0 || abs(i - mid) < abs(best - mid))) best = i;
  centerText(t.substring(0, best), y - 11, font, c);
  centerText(t.substring(best + 1), y + 13, font, c);
}

// ---------- serial from the page ----------
void setState(const String &s) {
  st = s; stT = millis(); hold = 0; confirmed = false;
}
void handleLine(String line) {
  line.trim();
  if (line.startsWith("S ")) {
    String rest = line.substring(2);
    if (rest.startsWith("preview")) {
      int a = rest.indexOf('|'), b = rest.indexOf('|', a + 1), c = rest.indexOf('|', b + 1);
      cat = (a > 0 && b > a) ? rest.substring(a + 1, b) : "";
      title = (b > 0) ? (c > b ? rest.substring(b + 1, c) : rest.substring(b + 1)) : "";
      hint = (c > b) ? rest.substring(c + 1) : "touch & hold to embed";   // optional 4th field
      cat.toUpperCase();
      setState("preview");
    } else { setState(rest); if (rest != "browse") hover = ""; }
  } else if (line.startsWith("H")) {
    hover = line.length() > 2 ? line.substring(2) : "";
  } else if (line == "?") {
    Serial.println("DRIFT");
  }
}
void readSerial() {
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n') { handleLine(inBuf); inBuf = ""; }
    else if (ch != '\r' && inBuf.length() < 200) inBuf += ch;
  }
}

// ---------- setup / loop ----------
void setup() {
  Serial.begin(115200);
  pinMode(PIN_BL, OUTPUT); digitalWrite(PIN_BL, HIGH);
  pinMode(TP_INT, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(TP_INT), onTouchIrq, FALLING);
  pinMode(TP_RST, OUTPUT); digitalWrite(TP_RST, LOW); delay(10); digitalWrite(TP_RST, HIGH); delay(60);
  Wire.begin(TP_SDA, TP_SCL);
  Wire.beginTransmission(TP_ADDR); Wire.write(0xFE); Wire.write(0x01); Wire.endTransmission();   // keep touch awake
  gfx->begin();
  gfx->setUTF8Print(true);
  stT = lastT = millis();
  Serial.println("DRIFT");
}

void loop() {
  unsigned long now = millis();
  float dt = (now - lastT) / 1000.0; lastT = now;
  float t = (now - stT) / 1000.0;
  readSerial();

  // ---- touch: hold to embed (only while a memory is selected) ----
  bool touch = touching();
  static bool wasTouch = false;
  if (touch != wasTouch) { Serial.println(touch ? "touch" : "release"); wasTouch = touch; }
  if (st == "preview" && !confirmed) {
    if (touch) {
      hold = min(1.0f, hold + dt / HOLD_SECS);
      if (now - lastSend > 50) { Serial.printf("T %.2f\n", hold); lastSend = now; }
      if (hold >= 1) { confirmed = true; Serial.println("C"); }
    } else if (hold > 0) {
      if (hold > 0.08) Serial.println("X");
      hold = 0; Serial.println("T 0");
    }
  }

  // ---- draw ----
  gfx->fillScreen(BLACK);
  gfx->drawCircle(120, 120, 110, FAINT);

  if (st == "idle") {
    float k = 0.55 + 0.45 * sin(now / 800.0);
    ringArc(200, 320, 112, 106, amber(k));
    centerText("22:30", 132, u8g2_font_ncenR24_tr, INK);
    centerText("drift", 165, u8g2_font_ncenR12_tr, DIM);
  }
  else if (st == "wake" || st == "learn" || st == "browse") {
    float a = fmod(now / 40.0, 360);
    ringArc(a, a + 70, 112, 108, amber(0.45));
    if (hover.length()) titleLines(hover, 128, u8g2_font_ncenR14_tr, INK);
    else centerText(st == "learn" ? "learning your hand" : "choose a memory", 126, u8g2_font_helvR10_tr, DIM);
  }
  else if (st == "preview") {
    ringArc(0, 360 * hold, 114, 102, amber(1));
    if (hold == 0) {                                  // invite the touch: a slow pulse
      float k = 0.35 + 0.3 * sin(now / 450.0);
      gfx->drawCircle(120, 120, 100, amber(k));
    }
    centerText(cat, 78, u8g2_font_helvR08_tr, amber(1));
    titleLines(title, 124, u8g2_font_ncenR14_tr, INK);
    centerText(confirmed ? "embedding..." : (hold > 0 ? "keep holding" : hint), 176, u8g2_font_helvR08_tr, DIM);
  }
  else if (st == "sleep") {
    float p = min(1.0f, t / SLEEP_SECS);
    ringArc(0, 360 * p, 112, 108, amber(1));
    centerText("22:30", 132, u8g2_font_ncenR24_tr, INK);
    if (t > 3) centerText("sleep well", 168, u8g2_font_ncenR12_tr, DIM);
  }
  if (touch) gfx->fillCircle(120, 214, 4, amber(1));   // touch indicator (for checking)
  gfx->flush();
  delay(16);
}
