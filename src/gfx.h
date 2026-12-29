// Zeichenflaeche 128x128 mit geglaetteten Formen.
#pragma once
#include <Adafruit_GFX.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSansBold24pt7b.h>
#include <math.h>
#include <string.h>

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); }
constexpr uint16_t C_BG = rgb(12, 16, 20), C_TXT = rgb(240, 244, 246), C_DIM = rgb(130, 142, 150);
constexpr uint16_t C_OK = rgb(40, 214, 90), C_WARN = rgb(255, 170, 30), C_RED = rgb(214, 40, 48);

class Canvas : public GFXcanvas16 {
 public:
  Canvas() : GFXcanvas16(128, 128) {}
  static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
  void blend(int x, int y, uint16_t col, float a) {
    if (a <= 0 || x < 0 || y < 0 || x > 127 || y > 127) return;
    uint16_t &p = getBuffer()[y * 128 + x];
    if (a >= 1) { p = col; return; }
    int r = (p >> 11) + a * ((col >> 11) - (p >> 11));
    int g = ((p >> 5) & 63) + a * (((col >> 5) & 63) - ((p >> 5) & 63));
    int b = (p & 31) + a * ((col & 31) - (p & 31));
    p = (r << 11) | (g << 5) | b;
  }
  void disc(float cx, float cy, float r, uint16_t col) {
    for (int y = floorf(cy - r - 1); y <= cy + r + 1; y++)
      for (int x = floorf(cx - r - 1); x <= cx + r + 1; x++)
        blend(x, y, col, clamp01(r + 0.5f - hypotf(x - cx, y - cy)));
  }
  void ring(float cx, float cy, float r, float w, uint16_t col) {
    for (int y = floorf(cy - r - 2); y <= cy + r + 2; y++)
      for (int x = floorf(cx - r - 2); x <= cx + r + 2; x++)
        blend(x, y, col, clamp01(w / 2 + 0.5f - fabsf(hypotf(x - cx, y - cy) - r)));
  }
  // Gedrehtes Quadrat (halbe Kante h) mit Eckradius r
  void roundBox(float cx, float cy, float h, float r, float ang, uint16_t col) {
    float c = cosf(ang), s = sinf(ang), R = h * 1.42f + 1;
    for (int y = floorf(cy - R); y <= cy + R; y++)
      for (int x = floorf(cx - R); x <= cx + R; x++) {
        float dx = x - cx, dy = y - cy;
        float qx = fabsf(dx * c + dy * s) - h + r, qy = fabsf(-dx * s + dy * c) - h + r;
        float d = hypotf(fmaxf(qx, 0), fmaxf(qy, 0)) + fminf(fmaxf(qx, qy), 0) - r;
        blend(x, y, col, clamp01(0.5f - d));
      }
  }
  // Regelmaessiges Vieleck, r = Umkreisradius
  void polygon(float cx, float cy, float r, int n, float ang, uint16_t col) {
    float in = r * cosf(M_PI / n), seg = 2 * M_PI / n;
    for (int y = floorf(cy - r - 1); y <= cy + r + 1; y++)
      for (int x = floorf(cx - r - 1); x <= cx + r + 1; x++) {
        float dx = x - cx, dy = y - cy, a = atan2f(dy, dx) - ang;
        a -= seg * floorf(a / seg) + seg / 2;
        blend(x, y, col, clamp01(0.5f - (hypotf(dx, dy) * cosf(a) - in)));
      }
  }
  void small(const char *t, int cx, int y, uint16_t col) {   // 6x8-Schrift, zentriert
    setFont(nullptr); setTextSize(1); setTextColor(col); setCursor(cx - (int)strlen(t) * 3, y); print(t);
  }
  void big(const char *t, int cx, int cy, uint16_t col, const GFXfont *f) {  // mittig um cx/cy
    int16_t x, y; uint16_t w, h;
    setFont(f); setTextSize(1); setTextColor(col); setTextWrap(false);
    getTextBounds(t, 0, 0, &x, &y, &w, &h);
    setCursor(cx - (int)w / 2 - x, cy - (int)h / 2 - y); print(t);
  }
  void toast(const char *t) { fillRoundRect(6, 50, 116, 28, 6, C_TXT); small(t, 64, 60, C_BG); }
  void message(const char *a, const char *b, const char *c) {
    fillScreen(C_BG); big(a, 64, 46, C_TXT, &FreeSansBold9pt7b); small(b, 64, 72, C_DIM); if (c) small(c, 64, 86, C_DIM);
  }
};
