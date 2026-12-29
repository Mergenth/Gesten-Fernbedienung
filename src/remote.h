// Gestenerkennung und Anzeige, am PC testbar.
#pragma once
#include "gfx.h"
#include "ir_codes.h"
#include "motion.h"

struct Gestures {
  Tilt tilt; Shake shake; float x = 0, y = 0;
  int dir = -1; uint32_t since = 0, next = 0, block = 0; bool armed = true;

  void neutral(Vec3 u) { tilt.neutral(u); dir = -1; armed = false; }
  // Liefert die auszuloesende Taste oder -1
  int update(Vec3 acc, Vec3 filt, uint32_t t) {
    if (shake.update(acc, t)) { block = t + 900; dir = -1; armed = false; return MUTE; }
    tilt.get(filt, x, y);
    if ((int32_t)(t - block) < 0 || fabsf(len(acc) - 1) > 0.25f) { dir = -1; return -1; }   // nur ruhige Haltung zaehlt
    float ax = fabsf(x), ay = fabsf(y);
    if (ax < 14 && ay < 14) { armed = true; dir = -1; return -1; }
    int d = ay >= ax ? (y > 0 ? VOL_UP : VOL_DOWN) : (x < 0 ? CH_UP : CH_DOWN);              // rechte Seite tiefer: Kanal +
    if (fmaxf(ax, ay) < 25 || fmaxf(ax, ay) < 1.4f * fminf(ax, ay)) { if (d != dir) dir = -1; return -1; }
    if (d != dir) { dir = d; since = t; next = 0; return -1; }
    if (!armed && !next) return -1;                                                          // erst zurueck zur Ruhelage
    if (!next) { if (t - since < 150) return -1; armed = false; next = t + 600; return d; }
    if ((d == VOL_UP || d == VOL_DOWN) && (int32_t)(t - next) >= 0) { next = t + 280; return d; }  // Lautstaerke wiederholt
    return -1;
  }
};

inline void drawRemote(Canvas &c, const Brand &b, const Gestures &g, bool paused, int last, bool flash) {
  c.fillScreen(C_BG);
  c.fillRoundRect(24, 2, 80, 14, 7, rgb(40, 52, 62)); c.small(b.name, 64, 5, C_TXT);
  const int cx = 64, cy = 62; const uint16_t off = rgb(44, 56, 66);
  auto col = [&](int k) { return flash && last == k ? C_OK : g.dir == k && !paused ? C_WARN : off; };
  c.fillTriangle(cx, cy - 40, cx - 13, cy - 24, cx + 13, cy - 24, col(VOL_UP));
  c.fillTriangle(cx, cy + 40, cx - 13, cy + 24, cx + 13, cy + 24, col(VOL_DOWN));
  c.fillTriangle(cx + 40, cy, cx + 24, cy - 13, cx + 24, cy + 13, col(CH_UP));
  c.fillTriangle(cx - 40, cy, cx - 24, cy - 13, cx - 24, cy + 13, col(CH_DOWN));
  c.small("+", cx, cy - 33, C_TXT); c.small("-", cx + 1, cy + 26, C_TXT);
  c.small("K+", 116, cy - 4, C_DIM); c.small("K-", 12, cy - 4, C_DIM);
  c.disc(cx, cy, 19, rgb(28, 36, 44));
  if (paused) { c.fillRect(cx - 7, cy - 8, 5, 16, C_WARN); c.fillRect(cx + 3, cy - 8, 5, 16, C_WARN); }
  else {
    float dx = -g.x * .45f, dy = g.y * -.45f, d = hypotf(dx, dy); if (d > 13) { dx *= 13 / d; dy *= 13 / d; }
    c.disc(cx + dx, cy + dy, 5, flash ? C_OK : C_TXT);
  }
  c.small(paused ? "Pause - IO48 weiter" : last < 0 ? "Neigen o. schuetteln" : KEY_NAME[last], 64, 114, flash ? C_OK : C_DIM);
}
