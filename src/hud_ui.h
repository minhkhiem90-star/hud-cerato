// SPDX-License-Identifier: AGPL-3.0-or-later
// Ve giao dien HUD 320x240. Dung chung cho mach that va cho tools/preview.cpp.
#pragma once
#include <LovyanGFX.hpp>
#include <algorithm>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include "hud_fonts.h"
#include "turn_shape.h"

enum class Turn { None, Straight, Left, Right, UTurn, SlightLeft, SlightRight, SharpLeft, SharpRight,
                  RoundLeft, RoundSlightLeft, RoundStraight, RoundSlightRight, RoundRight,
                  Image };  // Image: anh goc cua app, khi khong doc duoc huong

struct HudData {
  int speed;      // km/h; -1 = chua biet
  int rpm;        // vong/phut; -1 = chua biet
  int coolant;    // do C; -100 = chua biet
  float volt;     // V; 0 = chua biet
  int limit;      // toc do cho phep, km/h; 0 = khong ro
  bool demo;      // so gia lap -> luon hien chu DEMO
  Turn turn = Turn::None;
  int turnDist = 0;          // m toi cho re
  const char* road = "";     // ten duong sap vao
  lgfx::LGFX_Sprite* turnImage = nullptr;  // 80x80, dung khi turn == Image
  const char* status = "";   // dong trang thai ket noi
  time_t utc = 0;            // gio hien tai; 0 = chua biet
  uint32_t ms = 0;           // de nhap nhay canh bao
};

namespace hud {
constexpr int W = 320, H = 240, RPM_MAX = 7000, RPM_HIGH = 5500, STYLES = 4;
constexpr uint32_t WHITE = 0xFFFFFFu, GREEN = 0x00FF60u, CYAN = 0x00E0FFu,
                   AMBER = 0xFFB000u, RED = 0xFF3030u, DIM = 0x18382Cu;

struct Font {
  lgfx::PointerWrapper data;
  lgfx::VLWfont font;
  void load(const uint8_t* p, uint32_t n) { data.set(p, n); font.loadFont(&data); }
};
static Font fHuge, fBig, fSport, fLimit2, fLimit3, fMid, fDate, fText;

inline void begin() {
  fHuge.load(font_huge, sizeof(font_huge));
  fBig.load(font_big, sizeof(font_big));
  fSport.load(font_sport, sizeof(font_sport));
  fLimit2.load(font_limit2, sizeof(font_limit2));
  fLimit3.load(font_limit3, sizeof(font_limit3));
  fMid.load(font_mid, sizeof(font_mid));
  fDate.load(font_date, sizeof(font_date));
  fText.load(font_text, sizeof(font_text));
}

// y = duong chan chu
inline void text(lgfx::LovyanGFX& g, Font& f, const char* s, int x, int y, uint32_t c,
                 lgfx::textdatum_t d = lgfx::textdatum_t::baseline_center) {
  g.setFont(&f.font);
  g.setTextDatum(d);
  g.setTextColor(c);
  g.drawString(s, x, y);
}
inline void num(char* s, size_t n, int v, bool known) {
  if (known) snprintf(s, n, "%d", v);
  else snprintf(s, n, "--");
}
inline bool over(const HudData& d) { return d.limit > 0 && d.speed > d.limit; }
inline uint32_t speedColor(const HudData& d) { return over(d) ? AMBER : WHITE; }
inline uint32_t rpmColor(int rpm) { return rpm < 0 ? DIM : rpm >= RPM_HIGH ? RED : rpm >= 4000 ? AMBER : GREEN; }
inline uint32_t tempColor(int t) { return t <= -100 ? DIM : t >= 110 ? RED : t < 60 ? CYAN : GREEN; }
inline uint32_t voltColor(float v) { return v <= 0 ? DIM : v < 12.0f || v > 15.2f ? RED : GREEN; }

inline void bar(lgfx::LovyanGFX& g, int x, int y, int w, int h, int n, int rpm) {
  int on = rpm < 0 ? 0 : (rpm * n + RPM_MAX / 2) / RPM_MAX;
  for (int i = 0; i < n; i++) {
    int a = x + i * w / n, b = x + (i + 1) * w / n - 3;
    g.fillRect(a, y, b - a, h, i < on ? rpmColor((i + 1) * RPM_MAX / n) : DIM);
  }
}

// 1: Toi gian - chi toc do that to
inline void minimal(lgfx::LovyanGFX& g, const HudData& d) {
  char s[16];
  num(s, sizeof s, d.speed, d.speed >= 0);
  text(g, fHuge, s, W / 2, 178, speedColor(d));
  text(g, fText, "km/h", W / 2, 210, GREEN);
  bar(g, 20, 222, 283, 10, 28, d.rpm);
}

// 2: The thao - vong cung vong tua quanh toc do
inline void sport(lgfx::LovyanGFX& g, const HudData& d) {
  char s[16];
  const int cx = W / 2, cy = 126, n = 42;
  int on = d.rpm < 0 ? 0 : (d.rpm * n + RPM_MAX / 2) / RPM_MAX;
  for (int i = 0; i < n; i++) {
    float a = 150 + i * 240.0f / n;
    g.fillArc(cx, cy, 119, 103, a, a + 4.2f,
              i < on ? rpmColor((i + 1) * RPM_MAX / n) : DIM);
  }
  num(s, sizeof s, d.speed, d.speed >= 0);
  text(g, fSport, s, cx, 156, speedColor(d));
  text(g, fText, "km/h", cx, 190, GREEN);
  if (d.rpm >= 0) snprintf(s, sizeof s, "%.1f", d.rpm / 1000.0f);
  else snprintf(s, sizeof s, "--");
  text(g, fMid, s, cx, 236, rpmColor(d.rpm));
  if (d.coolant > -100) snprintf(s, sizeof s, "%d°C", d.coolant);
  else snprintf(s, sizeof s, "--°C");
  text(g, fText, s, 4, 234, tempColor(d.coolant), lgfx::textdatum_t::baseline_left);
  if (d.volt > 0) snprintf(s, sizeof s, "%.1fV", d.volt);
  else snprintf(s, sizeof s, "--V");
  text(g, fText, s, W - 4, 234, voltColor(d.volt), lgfx::textdatum_t::baseline_right);
}

// 3: Day du - toc do ben trai, ba thong so ben phai
inline void full(lgfx::LovyanGFX& g, const HudData& d) {
  char s[16];
  num(s, sizeof s, d.speed, d.speed >= 0);
  text(g, fBig, s, 102, 146, speedColor(d));
  text(g, fText, "km/h", 102, 180, GREEN);
  g.fillRect(208, 8, 2, 184, DIM);
  const auto L = lgfx::textdatum_t::baseline_left;
  text(g, fText, "Vòng tua", 222, 18, CYAN, L);
  num(s, sizeof s, d.rpm, d.rpm >= 0);
  text(g, fMid, s, 222, 58, rpmColor(d.rpm), L);
  text(g, fText, "Nước °C", 222, 85, CYAN, L);
  num(s, sizeof s, d.coolant, d.coolant > -100);
  text(g, fMid, s, 222, 125, tempColor(d.coolant), L);
  text(g, fText, "Ắc quy V", 222, 152, CYAN, L);
  if (d.volt > 0) snprintf(s, sizeof s, "%.1f", d.volt);
  else snprintf(s, sizeof s, "--");
  text(g, fMid, s, 222, 192, voltColor(d.volt), L);
  bar(g, 10, 212, 303, 22, 28, d.rpm);
}

// Tam giac bo tron ba dinh, vien min
inline void softTri(lgfx::LovyanGFX& g, int x0, int y0, int x1, int y1, int x2, int y2, uint32_t c) {
  g.fillTriangle(x0, y0, x1, y1, x2, y2, c);
  g.drawWideLine(x0, y0, x1, y1, 4, c);
  g.drawWideLine(x1, y1, x2, y2, 4, c);
  g.drawWideLine(x2, y2, x0, y0, 4, c);
}

// Dau mui ten cung co voi bon mui ten chinh, mui tai (tx, ty), huong a do (0 = len)
inline void head(lgfx::LovyanGFX& g, float tx, float ty, float a, float len, float half, uint32_t c) {
  const float s = sinf(a * 0.0174533f), k = -cosf(a * 0.0174533f), bx = tx - s * len, by = ty - k * len;
  softTri(g, lroundf(tx), lroundf(ty), lroundf(bx - k * half), lroundf(by + s * half),
          lroundf(bx + k * half), lroundf(by - s * half), c);
}
// Than cong muot (Bezier bac hai), hai dau tron
inline void curve(lgfx::LovyanGFX& g, float x0, float y0, float x1, float y1, float x2, float y2,
                  float rad, uint32_t c) {
  float px = x0, py = y0;
  for (int i = 1; i <= 12; i++) {
    const float t = i / 12.0f, u = 1 - t;
    const float x = u * u * x0 + 2 * u * t * x1 + t * t * x2, y = u * u * y0 + 2 * u * t * y1 + t * t * y2;
    g.drawWideLine(lroundf(px), lroundf(py), lroundf(x), lroundf(y), rad, c);
    px = x; py = y;
  }
}
// Vong xuyen: vao tu duoi, di nguoc chieu kim dong ho, ra o huong a do; doan khong di de mo
inline void roundabout(lgfx::LovyanGFX& g, int x, int y, float a, uint32_t c) {
  const float cx = x + 40, cy = y + 42, s = sinf(a * 0.0174533f), k = -cosf(a * 0.0174533f);
  g.fillArc(cx, cy, 21, 13, 0, 360, DIM);
  g.fillArc(cx, cy, 21, 13, a - 90 < 0 ? a + 270 : a - 90, 90, c);
  g.drawWideLine(cx, cy + 19, cx, y + 76, 4, c);
  g.drawWideLine(lroundf(cx + s * 18), lroundf(cy + k * 18), lroundf(cx + s * 26), lroundf(cy + k * 26), 4, c);
  head(g, cx + s * 39, cy + k * 39, a, 14, 12, c);
}

// Mui ten trong o 80x80, goc tren trai (x, y). Nen phai la mau den.
inline void arrow(lgfx::LovyanGFX& g, Turn t, int x, int y, uint32_t c) {
  if (t == Turn::Straight) {
    g.fillSmoothRoundRect(x + 33, y + 30, 14, 50, 4, c);
    softTri(g, x + 40, y + 5, x + 17, y + 34, x + 63, y + 34, c);
  } else if (t == Turn::Left || t == Turn::Right) {
    const bool r = t == Turn::Right;
    // Than cong: khung bo goc to mau, khoet long den, chi giu goc ngoai
    g.setClipRect(r ? x + 8 : x + 28, y + 20, 44, 60);
    g.fillSmoothRoundRect(r ? x + 8 : x - 28, y + 23, 100, 100, 27, c);
    g.fillSmoothRoundRect(r ? x + 22 : x - 28, y + 37, 86, 86, 13, 0x000000u);
    g.clearClipRect();
    if (r) softTri(g, x + 75, y + 30, x + 50, y + 8, x + 50, y + 52, c);
    else softTri(g, x + 4, y + 30, x + 29, y + 8, x + 29, y + 52, c);
  } else if (t == Turn::SlightLeft || t == Turn::SlightRight) {
    const int m = t == Turn::SlightLeft ? -1 : 1, cx = x + 40;
    curve(g, cx - m * 13, y + 73, cx - m * 13, y + 48, cx + m * 8, y + 27, 7, c);
    head(g, cx + m * 27, y + 8, m * 45, 27, 21, c);
  } else if (t == Turn::SharpLeft || t == Turn::SharpRight) {
    const int m = t == Turn::SharpLeft ? -1 : 1, cx = x + 40;
    g.drawWideLine(cx - m * 22, y + 73, cx - m * 22, y + 22, 7, c);
    curve(g, cx - m * 22, y + 22, cx - m * 20, y + 4, cx - m * 6, y + 18, 7, c);
    g.drawWideLine(cx - m * 6, y + 18, cx + m * 12, y + 36, 7, c);
    head(g, cx + m * 32, y + 56, m * 135, 27, 21, c);
  } else if (t >= Turn::RoundLeft && t <= Turn::RoundRight) {
    roundabout(g, x, y, ((int)t - (int)Turn::RoundStraight) * 45, c);
  } else if (t == Turn::UTurn) {
    g.setClipRect(x + 14, y, 57, 80);
    g.fillSmoothRoundRect(x + 14, y, 57, 120, 28, c);
    g.fillSmoothRoundRect(x + 28, y + 14, 29, 120, 14, 0x000000u);
    g.fillRect(x + 14, y + 46, 14, 34, 0x000000u);
    g.clearClipRect();
    softTri(g, x + 21, y + 70, x + 3, y + 48, x + 39, y + 48, c);
  }
}

// Giai ma JPEG cua app vao sprite 80x80 roi to lai: phan khac mau nen thanh xanh la,
// nen thanh den. Khong phu thuoc app gui mui ten sang tren nen toi hay nguoc lai.
// Tra ve huong de HUD tu ve mui ten mem; Image = giu anh goc; None = khong co hinh.
inline Turn loadTurnImage(lgfx::LGFX_Sprite& sp, const uint8_t* jpg, uint32_t len, const char** why = nullptr) {
  constexpr int N = shape::N;
  if (why) *why = "khong co anh";
  sp.fillScreen(0x000000u);
  if (!len || !sp.drawJpg(jpg, len, 0, 0, N, N, 0, 0, 0, 0)) return Turn::None;
  std::vector<uint8_t> g(N * N);
  for (int i = 0; i < N * N; i++) {
    auto c = sp.readPixelRGB(i % N, i / N);
    g[i] = (c.R8() * 3 + c.G8() * 6 + c.B8()) / 10;
  }
  auto at = [&](int x, int y) { return (int)g[y * N + x]; };
  const int bg = (at(2, 2) + at(N - 3, 2) + at(2, N - 3) + at(N - 3, N - 3)) / 4;
  int peak = 0;
  for (int v : g) peak = std::max(peak, abs(v - bg));
  if (peak < 40) return Turn::None;  // anh gan nhu mot mau
  for (int i = 0; i < N * N; i++) {
    int k = abs(g[i] - bg) * 255 / peak;
    if (k < 40) k = 0;  // nhieu nen JPEG
    g[i] = k;
    sp.drawPixel(i % N, i / N, sp.color888(0, k, k * 96 / 255));
  }
  const auto r = shape::read(g.data());
  if (why) *why = r.why;
  if (!r.ok) return Turn::Image;
  if (r.roundabout) return (Turn)((int)Turn::RoundStraight + r.angle / 45);
  switch (r.angle) {
    case 0: return Turn::Straight;
    case -45: return Turn::SlightLeft;
    case 45: return Turn::SlightRight;
    case -90: return Turn::Left;
    case 90: return Turn::Right;
    case -135: return Turn::SharpLeft;
    case 135: return Turn::SharpRight;
    case -180: return Turn::UTurn;
  }
  return Turn::Image;  // quay dau sang phai: chua co hinh rieng
}

static const char* const DAY[] = {"Chủ Nhật", "Thứ Hai", "Thứ Ba", "Thứ Tư", "Thứ Năm", "Thứ Sáu", "Thứ Bảy"};
inline struct tm vnTime(time_t utc) {
  const time_t local = utc + 7 * 3600;  // gio Viet Nam
  struct tm t;
  gmtime_r(&local, &t);
  return t;
}

// 4: Chi duong - mui ten, khoang cach, ten duong, toc do va bien toc do cho phep
inline void navigation(lgfx::LovyanGFX& g, const HudData& d) {
  char s[16];
  const auto L = lgfx::textdatum_t::baseline_left;
  if (d.turn != Turn::None) {
    if (d.turn == Turn::Image) {
      if (d.turnImage) d.turnImage->pushSprite(&g, 14, 26);
    } else {
      arrow(g, d.turn, 14, 28, GREEN);
    }
    if (d.turnDist >= 1000) snprintf(s, sizeof s, "%.1f", d.turnDist / 1000.0f);
    else snprintf(s, sizeof s, "%d", d.turnDist);
    text(g, fMid, s, 116, 66, WHITE, L);
    text(g, fText, d.turnDist >= 1000 ? "km" : "m", 124 + g.textWidth(s), 66, WHITE, L);
    g.setClipRect(116, 72, W - 120, 34);  // ten duong qua dai thi cat
    text(g, fText, d.road, 116, 97, CYAN, L);
    g.clearClipRect();
  } else if (d.utc) {  // khong dan duong: ngay gio
    const struct tm t = vnTime(d.utc);
    snprintf(s, sizeof s, "%02d:%02d", t.tm_hour, t.tm_min);
    text(g, fLimit2, s, 18, 72, WHITE, L);
    const int x = 18 + g.textWidth(s) + 20;
    text(g, fText, DAY[t.tm_wday], x, 44, CYAN, L);
    char date[24];
    snprintf(date, sizeof date, "%02d/%02d/%d", t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
    text(g, fText, date, x, 72, CYAN, L);
  }
  num(s, sizeof s, d.speed, d.speed >= 0);
  text(g, fSport, s, 105, 210, speedColor(d));
  text(g, fText, "km/h", 105, 236, GREEN);
  if (d.limit > 0) {
    g.fillSmoothCircle(258, 176, 56, RED);
    // Vuot toc do: ca bien do nhap nhay
    if (!over(d) || d.ms / 350 % 2) g.fillSmoothCircle(258, 176, 45, 0x000000u);
    snprintf(s, sizeof s, "%d", d.limit);
    if (d.limit < 100) text(g, fLimit2, s, 258, 200, WHITE);
    else text(g, fLimit3, s, 258, 195, WHITE);
  }
}

// Man hinh cho khi khong co du lieu tu VietMap. utc = 0: chua biet gio.
inline void idle(lgfx::LovyanGFX& g, time_t utc, uint32_t ms, const char* status) {
  g.fillScreen(0x000000u);
  if (utc) {
    const struct tm t = vnTime(utc);
    char s[40];
    snprintf(s, sizeof s, "%02d:%02d", t.tm_hour, t.tm_min);
    text(g, fBig, s, W / 2, 132, WHITE);
    snprintf(s, sizeof s, "%s, %02d/%02d/%d", DAY[t.tm_wday], t.tm_mday, t.tm_mon + 1, t.tm_year + 1900);
    text(g, fDate, s, W / 2, 182, CYAN);
    text(g, fText, status, W / 2, 226, 0x4A6A60u);
  } else {
    for (int i = 0; i < 3; i++)  // ba cham sang dan
      g.fillSmoothCircle(W / 2 + (i - 1) * 34, 100, 8, (int)(ms / 500 % 3) == i ? CYAN : DIM);
    text(g, fText, status, W / 2, 158, WHITE);
  }
}

// Man hinh chao: tia sang lao toi, vong toc do chay het vach roi tut ve 0.
// t = giay tu luc bat dau, dai SPLASH_S.
constexpr float SPLASH_S = 2.2f;
inline float ease(float x) { x = x < 0 ? 0 : x > 1 ? 1 : x; return x * x * (3 - 2 * x); }
inline uint32_t fade(uint32_t c, float k) {
  k = k < 0 ? 0 : k > 1 ? 1 : k;
  return (uint32_t)((c >> 16) * k) << 16 | (uint32_t)((c >> 8 & 255) * k) << 8 | (uint32_t)((c & 255) * k);
}
inline void splash(lgfx::LovyanGFX& g, float t) {
  g.fillScreen(0x000000u);
  const int cx = W / 2, cy = 118;
  // 0 -> 1 trong 0,9 s, giu 0,2 s, ve 0 trong 0,9 s
  const float v = t < 1.1f ? ease(t / 0.9f) : 1 - ease((t - 1.1f) / 0.9f), u = t - 1.1f;
  const float dist = t < 1.1f ? t * t * 1.1f : 1.33f + u * 2.0f - u * u * 0.9f;
  uint32_t r = 12345;  // day so co dinh: moi tia giu nguyen huong giua cac khung hinh
  auto rnd = [&] { r = r * 1103515245u + 12345u; return (r >> 16 & 1023) / 1023.0f; };
  for (int i = 0; i < 90; i++) {
    const float a = rnd() * 6.2832f, z = 1 - fmodf(rnd() + dist * 0.8f, 1.0f);
    const float r1 = 26 / (z + 0.08f), r2 = 26 / (z + 0.1f + 0.25f * v), c = cosf(a), q = sinf(a) * 0.8f;
    if (r2 > 230 || r1 < 62) continue;  // ngoai man hinh, hoac nam gon sau vong toc do
    g.drawWideLine(cx + c * r1, cy + q * r1, cx + c * r2, cy + q * r2, z < 0.3f ? 2 : 1,
                   fade(i % 4 ? CYAN : WHITE, (1.1f - z) * (0.25f + 0.75f * v)));
  }
  g.fillSmoothCircle(cx, cy, 78, 0x000000u);
  g.fillArc(cx, cy, 78, 73, 135, 405, DIM);
  if (v > 0.01f) g.fillArc(cx, cy, 78, 73, 135, 135 + 270 * v, v > 0.82f ? RED : v > 0.6f ? AMBER : GREEN);
  char s[8];
  snprintf(s, sizeof s, "%d", (int)lroundf(v * 220));
  text(g, fLimit2, s, cx, 142, WHITE);
  text(g, fText, "km/h", cx, 174, GREEN);
}

// Dai trang thai giong noi tren cung, khong che toc do. level < 0: khong ve vach am luong.
inline void voiceStrip(lgfx::LovyanGFX& g, const char* s, float level, uint32_t c) {
  g.fillRect(0, 0, W, 27, 0x000000u);
  text(g, fText, s, 4, 20, c, lgfx::textdatum_t::baseline_left);
  if (level >= 0)
    for (int i = 0; i < 16; i++) g.fillRect(190 + i * 8, 5, 6, 16, i < level * 16 ? c : DIM);
}

// Man hinh kiem tra: in nguyen cac dong chu
inline void lines(lgfx::LovyanGFX& g, const char* s) {
  g.fillScreen(0x000000u);
  char row[64];
  for (int y = 24; *s; y += 29) {
    size_t n = 0;
    while (*s && *s != '\n') { if (n < sizeof row - 1) row[n++] = *s; s++; }
    row[n] = 0;
    if (*s) s++;
    text(g, fText, row, 6, y, y == 24 ? CYAN : WHITE, lgfx::textdatum_t::baseline_left);
  }
}

inline void draw(lgfx::LovyanGFX& g, int style, const HudData& d) {
  g.fillScreen(0x000000u);
  if (style == 0) minimal(g, d);
  else if (style == 1) sport(g, d);
  else if (style == 2) full(g, d);
  else navigation(g, d);
  if (d.status[0]) text(g, fText, d.status, 4, 20, AMBER, lgfx::textdatum_t::baseline_left);
  else if (d.demo) text(g, fText, "DEMO", 4, 20, CYAN, lgfx::textdatum_t::baseline_left);
}
}  // namespace hud
