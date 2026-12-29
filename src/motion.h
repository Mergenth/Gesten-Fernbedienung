// Lage und Bewegung - ohne Hardwarezugriff, am PC testbar.
#pragma once
#include <math.h>
#include <stdint.h>

struct Vec3 { float x, y, z; };
inline float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(Vec3 a) { return sqrtf(dot(a, a)); }
inline Vec3 norm(Vec3 a) { float n = len(a); return n < 1e-4f ? Vec3{0, 0, 1} : Vec3{a.x / n, a.y / n, a.z / n}; }

// Sensor -> Board. Board-Achsen von vorn: x rechts, y oben, z aus dem Display heraus.
// Der QMI8658C sitzt auf der Rueckseite: X zeigt von vorn gesehen nach links, Y nach oben, Z nach hinten.
// turn/mirror nur fuer abweichende Board-Revisionen (IO0 lang druecken).
inline Vec3 sensorToBoard(Vec3 s, uint8_t turn, bool mirror) {
  Vec3 b = mirror ? s : Vec3{-s.x, s.y, -s.z};
  for (uint8_t i = 0; i < (turn & 3); i++) b = Vec3{b.y, -b.x, b.z};
  return b;
}

// Neigung gegen eine frei gewaehlte Ruhelage, in Grad.
// x > 0: rechte Seite angehoben, y > 0: Oberkante angehoben.
struct Tilt {
  Vec3 n{0, 0, 1}, ex{1, 0, 0}, ey{0, 1, 0};
  void neutral(Vec3 u) {
    n = norm(u);
    Vec3 r = fabsf(n.x) < 0.9f ? Vec3{1, 0, 0} : Vec3{0, 0, n.x > 0 ? -1.f : 1.f};
    float d = dot(r, n);
    ex = norm({r.x - d * n.x, r.y - d * n.y, r.z - d * n.z});
    ey = cross(n, ex);
  }
  void get(Vec3 u, float &x, float &y) const {
    u = norm(u); float c = dot(u, n);
    x = atan2f(dot(u, ex), c) * 57.29578f; y = atan2f(dot(u, ey), c) * 57.29578f;
  }
};

// Schuetteln: mindestens drei Richtungswechsel mit deutlich mehr als 1 g Abweichung in 700 ms.
struct Shake {
  Vec3 slow{0, 0, 1}, last{0, 0, 0}; uint32_t t[3] = {0, 0, 0}; int n = 0; uint32_t block = 0; bool primed = false;
  bool update(Vec3 a, uint32_t ms) {
    if (!primed) { slow = a; primed = true; }
    slow.x += 0.03f * (a.x - slow.x); slow.y += 0.03f * (a.y - slow.y); slow.z += 0.03f * (a.z - slow.z);
    Vec3 d{a.x - slow.x, a.y - slow.y, a.z - slow.z};
    if ((int32_t)(ms - block) < 0 || len(d) < 0.8f) return false;
    if (n && ms - t[n - 1] > 700) n = 0;
    if (n && dot(d, last) >= 0) return false;        // gleiche Richtung: kein neuer Umkehrpunkt
    last = d;
    if (n == 3) { t[0] = t[1]; t[1] = t[2]; n = 2; }
    t[n++] = ms;
    if (n == 3 && t[2] - t[0] <= 700) { n = 0; block = ms + 900; return true; }
    return false;
  }
};
