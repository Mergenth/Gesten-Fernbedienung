// LOLIN S3 Mini Pro: Display (ST7789/GC9107), QMI8658C, Taster, RGB-LED.
#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <SPI.h>
#include <Wire.h>
#include "gfx.h"
#include "motion.h"

namespace pin {
constexpr int SCK_ = 40, MOSI_ = 38, CS = 35, DC = 36, RST = 34, BL = 33;
constexpr int SDA_ = 12, SCL_ = 11, LED = 8, LED_PWR = 7, B_LEFT = 0, B_OK = 47, B_RIGHT = 48;
}

// ---------- Display (ST7789 oder GC9107, wird beim Start erkannt) ----------
class Display {
 public:
  const char *name = "?";
  void begin() {
    for (int p : {pin::CS, pin::DC, pin::RST, pin::SCK_, pin::MOSI_}) pinMode(p, OUTPUT);
    digitalWrite(pin::CS, HIGH);
    reset();
    bool gc = readIsGC9107();
    name = gc ? "GC9107" : "ST7789";
    reset();
    SPI.begin(pin::SCK_, -1, pin::MOSI_, -1);
    SPI.beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0));
    if (gc) initGC9107(); else initGeneric();
    window(0, 0, 129, 128);                       // auch den Speicherrand loeschen
    static uint8_t z[260] = {0};
    for (int i = 0; i < 129; i++) SPI.writeBytes(z, sizeof z);
    digitalWrite(pin::CS, HIGH);
  }
  void push(const uint16_t *src) {
    for (int i = 0; i < 128 * 128; i++) out_[i] = __builtin_bswap16(src[i]);
    window(2, 1, 129, 128);
    SPI.writeBytes((const uint8_t *)out_, sizeof out_);
    digitalWrite(pin::CS, HIGH);
  }

 private:
  uint16_t out_[128 * 128];
  void reset() {
    digitalWrite(pin::RST, HIGH); delay(5);
    digitalWrite(pin::RST, LOW); delay(10);
    digitalWrite(pin::RST, HIGH); delay(130);
  }
  // Kennung (Befehl 04h) ueber die gemeinsame Datenleitung lesen. Nur eine eindeutige
  // GC9107-Kennung schaltet um, sonst gilt die allgemeine Initialisierung.
  bool readIsGC9107() {
    digitalWrite(pin::SCK_, LOW); digitalWrite(pin::DC, LOW); digitalWrite(pin::CS, LOW);
    for (int i = 7; i >= 0; i--) {
      digitalWrite(pin::MOSI_, (0x04 >> i) & 1); delayMicroseconds(1);
      digitalWrite(pin::SCK_, HIGH); delayMicroseconds(1);
      digitalWrite(pin::SCK_, LOW);
    }
    pinMode(pin::MOSI_, INPUT); digitalWrite(pin::DC, HIGH);
    uint64_t v = 0;
    for (int i = 0; i < 40; i++) {
      delayMicroseconds(1);
      digitalWrite(pin::SCK_, HIGH); delayMicroseconds(1);
      v = (v << 1) | digitalRead(pin::MOSI_);
      digitalWrite(pin::SCK_, LOW);
    }
    digitalWrite(pin::CS, HIGH); pinMode(pin::MOSI_, OUTPUT);
    Serial.printf("Display-ID: %010llX\n", v);
    for (int s = 0; s <= 16; s++) if (((v >> s) & 0xFFFFFF) == 0x009107) return true;
    return false;
  }
  void cmd(uint8_t c, std::initializer_list<uint8_t> d = {}) {
    digitalWrite(pin::CS, LOW);
    digitalWrite(pin::DC, LOW); SPI.write(c);
    digitalWrite(pin::DC, HIGH); for (uint8_t b : d) SPI.write(b);
  }
  void window(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1) {
    cmd(0x2A, {0, x0, 0, x1}); cmd(0x2B, {0, y0, 0, y1}); cmd(0x2C);
  }
  void initGeneric() {
    cmd(0x11); delay(150);
    cmd(0x3A, {0x55}); cmd(0x36, {0x08}); cmd(0x21); cmd(0x13); delay(10);
    cmd(0x29); delay(50);
  }
  void initGC9107() {
    cmd(0xFE); cmd(0xEF);
    cmd(0xB0, {0xC0}); cmd(0xB2, {0x2F}); cmd(0xB3, {0x03}); cmd(0xB6, {0x19}); cmd(0xB7, {0x01});
    cmd(0xAC, {0xCB}); cmd(0xAB, {0x0E}); cmd(0xB4, {0x04}); cmd(0xA8, {0x19}); cmd(0xB8, {0x08});
    cmd(0xE8, {0x24}); cmd(0xE9, {0x48}); cmd(0xEA, {0x22}); cmd(0xC6, {0x30}); cmd(0xC7, {0x18});
    cmd(0xF0, {0x01, 0x2B, 0x23, 0x3C, 0xB7, 0x12, 0x17, 0x60, 0x00, 0x06, 0x0C, 0x17, 0x12, 0x1F});
    cmd(0xF1, {0x05, 0x2E, 0x2D, 0x44, 0xD6, 0x15, 0x17, 0xA0, 0x02, 0x0D, 0x0D, 0x1A, 0x18, 0x1F});
    cmd(0x3A, {0x55}); cmd(0x36, {0x08}); cmd(0x21);
    cmd(0x11); delay(120); cmd(0x29); delay(20);
  }
};

// ---------- Lagesensor QMI8658C ----------
class Imu {
 public:
  bool begin() {
    for (uint8_t a : {0x6B, 0x6A}) {
      addr_ = a; uint8_t id = 0;
      if (!read(0x00, &id, 1) || id != 0x05) continue;
      write(0x60, 0xB0); delay(50);     // Soft-Reset
      return write(0x02, 0x40)          // CTRL1: Adresse automatisch erhoehen, Little Endian
          && write(0x03, 0x26)          // CTRL2: +-8 g, 125 Hz
          && write(0x06, 0x07)          // CTRL5: Tiefpass fuer die Beschleunigung
          && write(0x08, 0x01);         // CTRL7: nur Beschleunigungssensor
    }
    return false;
  }
  bool accel(Vec3 &v) {
    uint8_t b[6];
    if (!read(0x35, b, 6)) return false;
    auto g = [&](int i) { return (int16_t)(b[i] | (b[i + 1] << 8)) / 4096.0f; };
    v = {g(0), g(2), g(4)};
    return true;
  }

 private:
  uint8_t addr_ = 0x6B;
  bool write(uint8_t r, uint8_t v) {
    Wire.beginTransmission(addr_); Wire.write(r); Wire.write(v); return Wire.endTransmission() == 0;
  }
  bool read(uint8_t r, uint8_t *d, uint8_t n) {
    Wire.beginTransmission(addr_); Wire.write(r);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(addr_, n) != n) return false;
    while (n--) *d++ = Wire.read();
    return true;
  }
};

// ---------- Taster ----------
class Button {
 public:
  enum Event { NONE, SHORT, LONG };
  explicit Button(int p) : p_(p) {}
  void begin() { pinMode(p_, INPUT_PULLUP); }
  Event poll() {
    bool d = digitalRead(p_) == LOW; uint32_t t = millis();
    if (d != raw_) { raw_ = d; t_ = t; }
    if (t - t_ < 25) return NONE;
    if (d && !down_) { down_ = true; fired_ = false; start_ = t; }
    if (d && !fired_ && t - start_ > 2000) { fired_ = true; return LONG; }
    if (!d && down_) { down_ = false; return fired_ ? NONE : SHORT; }
    return NONE;
  }

 private:
  int p_; bool raw_ = false, down_ = false, fired_ = false; uint32_t t_ = 0, start_ = 0;
};


// ---------- Gemeinsamer Ablauf ----------
class Board {
 public:
  Display tft; Canvas c; Imu imu; Preferences prefs;
  Button left{pin::B_LEFT}, ok{pin::B_OK}, right{pin::B_RIGHT};
  uint8_t turn = 0; bool mirror = false, imuOk = false;
  Vec3 acc{0, 0, 1}, filt{0, 0, 1};   // Board-Achsen, in g; filt ist geglaettet

  void begin(const char *name) {
    Serial.begin(115200);
    Serial.setTxTimeoutMs(0);
    pinMode(pin::BL, OUTPUT); digitalWrite(pin::BL, LOW);
    pinMode(pin::LED_PWR, OUTPUT); digitalWrite(pin::LED_PWR, HIGH);
    left.begin(); ok.begin(); right.begin();
    prefs.begin("app", false);
    turn = prefs.getUChar("turn", 0) & 3; mirror = prefs.getBool("mir", false);
    tft.begin();
    c.message(name, "LOLIN S3 Mini Pro", "Carenuity"); show();
    digitalWrite(pin::BL, HIGH);
    Wire.begin(pin::SDA_, pin::SCL_, 400000);
    imuOk = imu.begin();
    Serial.printf("%s | Display %s | IMU %s\n", name, tft.name, imuOk ? "ok" : "FEHLT");
    led(0, 0, 0);
    delay(900);
    for (int i = 0; i < 20 && imuOk; i++) { sample(); delay(10); }
  }
  void show() { tft.push(c.getBuffer()); }
  void led(uint8_t r, uint8_t g, uint8_t b) { rgbLedWriteOrdered(pin::LED, LED_COLOR_ORDER_RGB, r, g, b); }

  // Alle 10 ms true, wenn ein neuer Messwert da ist. Ohne Sensor erscheint ein Hinweis.
  bool tick() {
    uint32_t t = millis();
    if (!imuOk) {
      if (t - tRetry_ > 1000) {
        tRetry_ = t; c.message("Kein Sensor", "QMI8658C antwortet", "nicht (I2C 0x6B)"); show();
        imuOk = imu.begin();
      }
      delay(10); return false;
    }
    if (t - tS_ < 10) return false;
    tS_ = t;
    if (sample()) { fails_ = 0; return true; }
    if (++fails_ > 50) { fails_ = 0; imuOk = false; }
    return false;
  }
  // IO0 lang: Achsen fuer abweichende Revisionen drehen
  void turnAxes() {
    turn = (turn + 1) & 3; if (turn == 0) mirror = !mirror;
    prefs.putUChar("turn", turn); prefs.putBool("mir", mirror);
    char b[20]; snprintf(b, sizeof b, "Achsen %d%s", turn * 90, mirror ? " gesp." : ""); say(b);
    for (int i = 0; i < 20; i++) { sample(); delay(10); }
  }
  void say(const char *t) { strlcpy(msg_, t, sizeof msg_); until_ = millis() + 1200; }
  void drawToast() { if ((int32_t)(until_ - millis()) > 0) c.toast(msg_); }

 private:
  uint32_t tS_ = 0, tRetry_ = 0, until_ = 0; int fails_ = 0; char msg_[20] = "";
  bool sample() {
    Vec3 s; if (!imu.accel(s)) return false;
    acc = sensorToBoard(s, turn, mirror);
    const float k = 0.2f;
    filt.x += k * (acc.x - filt.x); filt.y += k * (acc.y - filt.y); filt.z += k * (acc.z - filt.z);
    return true;
  }
};
