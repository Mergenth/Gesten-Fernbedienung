// IR-Telegramme fuer Fernseher, am PC testbar. Zeiten in Mikrosekunden: Puls, Pause, Puls, ...
#pragma once
#include <stdint.h>

enum Key { POWER, VOL_UP, VOL_DOWN, MUTE, CH_UP, CH_DOWN, KEYS };
static const char *const KEY_NAME[KEYS] = {"Ein/Aus", "Lauter", "Leiser", "Stumm", "Kanal +", "Kanal -"};
enum Proto { SAMSUNG32, NEC, SIRC12, RC5 };
struct Brand { const char *name; Proto proto; uint8_t addr, code[KEYS]; uint32_t carrier; uint8_t frames; uint16_t period; };
static const Brand BRANDS[] = {
  {"Samsung", SAMSUNG32, 0x07, {0x02, 0x07, 0x0B, 0x0F, 0x12, 0x10}, 38000, 1, 108},
  {"LG",      NEC,       0x04, {0x08, 0x02, 0x03, 0x09, 0x00, 0x01}, 38000, 1, 108},
  {"Sony",    SIRC12,    0x01, {21, 18, 19, 20, 16, 17},             40000, 3, 45},
  {"Philips", RC5,       0x00, {12, 16, 17, 13, 32, 33},             36000, 1, 114},
};
static const int BRAND_COUNT = sizeof BRANDS / sizeof BRANDS[0];

struct Frame {
  uint16_t us[80]; int n = 0;
  void add(uint16_t mark, uint16_t space) { us[n++] = mark; us[n++] = space; }
};

inline Frame encode(const Brand &b, Key k, bool toggle) {
  Frame f; uint8_t c = b.code[k];
  auto bytes = [&](uint32_t v) { for (int i = 0; i < 32; i++) f.add(560, (v >> i) & 1 ? 1690 : 560); f.add(560, 560); };
  switch (b.proto) {
    case SAMSUNG32: f.add(4500, 4500); bytes(b.addr | b.addr << 8 | c << 16 | (uint32_t)(uint8_t)~c << 24); break;
    case NEC: f.add(9000, 4500); bytes(b.addr | (uint8_t)~b.addr << 8 | c << 16 | (uint32_t)(uint8_t)~c << 24); break;
    case SIRC12: {
      f.add(2400, 600); uint16_t v = (c & 0x7F) | b.addr << 7;
      for (int i = 0; i < 12; i++) f.add((v >> i) & 1 ? 1200 : 600, 600);
      break;
    }
    case RC5: {                              // Manchester: 1 = Pause/Puls, 0 = Puls/Pause
      uint16_t v = 0x3000 | toggle << 11 | (b.addr & 31) << 6 | (c & 63);
      bool lvl[28]; for (int i = 0; i < 14; i++) { bool one = (v >> (13 - i)) & 1; lvl[2 * i] = !one; lvl[2 * i + 1] = one; }
      int i = 1;                             // die erste halbe Pause ist unsichtbar
      while (i < 28) { bool l = lvl[i]; uint16_t d = 0; while (i < 28 && lvl[i] == l) { d += 889; i++; } f.us[f.n++] = d; }
      if (f.n & 1) f.us[f.n++] = 889;
      break;
    }
  }
  return f;
}
