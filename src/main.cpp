// Gesten-Fernbedienung fuer das LOLIN S3 Mini Pro (IR-LED an IO9)
// Oberkante anheben: lauter, senken: leiser     nach rechts neigen: Kanal +, nach links: Kanal -     schuetteln: stumm
// IO47 kurz: Ein/Aus     IO48 kurz: Pause / weiter (setzt die Ruhelage neu)     IO0 kurz: Marke     IO0 lang: Achsen drehen
#include "board.h"
#include "remote.h"

constexpr int IR = 9;
Board b; Gestures g;
int brand = 0, last = -1; bool paused = false, toggle = false; uint32_t tSent = 0;

void setCarrier() { rmtSetCarrier(IR, true, false, BRANDS[brand].carrier, 0.33f); }

void send(Key k) {
  const Brand &p = BRANDS[brand];
  toggle = !toggle;
  Frame f = encode(p, k, toggle);
  static rmt_data_t d[40];
  for (int i = 0; i < f.n; i += 2) { d[i / 2].level0 = 1; d[i / 2].duration0 = f.us[i]; d[i / 2].level1 = 0; d[i / 2].duration1 = f.us[i + 1]; }
  for (int r = 0; r < p.frames; r++) {
    uint32_t t = millis();
    rmtWrite(IR, d, f.n / 2, 200);
    if (r + 1 < p.frames) while (millis() - t < p.period) delay(1);
  }
  last = k; tSent = millis(); b.led(0, 0, 24);
  Serial.printf("%s: %s\n", p.name, KEY_NAME[k]);
}

void setup() {
  pinMode(IR, OUTPUT); digitalWrite(IR, LOW);
  b.begin("Gesten-FB");
  brand = constrain(b.prefs.getInt("brand", 0), 0, BRAND_COUNT - 1);
  rmtInit(IR, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, 1000000);
  rmtSetEOT(IR, LOW);
  setCarrier();
  g.neutral(b.filt);
}

void loop() {
  static uint32_t tD = 0; uint32_t t = millis();
  bool fresh = b.tick();
  if (!b.imuOk) return;
  if (fresh && !paused) { int k = g.update(b.acc, b.filt, t); if (k >= 0) send((Key)k); }
  if (b.ok.poll() == Button::SHORT) send(POWER);
  if (b.right.poll() == Button::SHORT) { paused = !paused; if (!paused) { g.neutral(b.filt); last = -1; } }
  switch (b.left.poll()) {
    case Button::SHORT: brand = (brand + 1) % BRAND_COUNT; b.prefs.putInt("brand", brand); setCarrier(); last = -1; break;
    case Button::LONG: b.turnAxes(); g.neutral(b.filt); break;
    default: break;
  }
  bool flash = last >= 0 && millis() - tSent < 250; static bool lit = false;
  if (flash) lit = true; else if (lit) { lit = false; b.led(0, 0, 0); }
  if (t - tD >= 33) { tD = t; drawRemote(b.c, BRANDS[brand], g, paused, last, flash); b.drawToast(); b.show(); }
}
