// SPDX-License-Identifier: AGPL-3.0-or-later
// Kiem thu duong di: byte BLE -> giai ma -> man hinh. Doi so: thu muc co dark.jpg, light.jpg; thu muc tests/arrows
#include <openssl/evp.h>
#include <fstream>
#include <iterator>
#include "../src/hud_ui.h"
#include "../src/vml_state.h"
using Bytes = std::vector<uint8_t>;
static int bad = 0;
#define CHECK(x) do { if (!(x)) { bad++; printf("FAIL %d: %s\n", __LINE__, #x); } } while (0)

static bool sum(const uint8_t* p, size_t n, const uint8_t* uid, uint8_t* out) {
  Bytes b(p, p + n); b.insert(b.end(), uid, uid + 16);
  uint8_t d[16];
  EVP_Digest(b.data(), b.size(), d, nullptr, EVP_md5(), nullptr);
  vmhud::put32(out, vmhud::be32(d) + vmhud::be32(d + 4) + vmhud::be32(d + 8) + vmhud::be32(d + 12));
  return true;
}
static vmhud::Receiver<8192> rx;
static uint32_t now = 1000;
static void send(vml::State& s, uint8_t cmd, const Bytes& p, bool corrupt = false) {
  Bytes f(p.size() + 21);
  size_t n = vmhud::build(cmd, p.data(), p.size(), 1, f.data(), f.size(), sum);
  if (corrupt) f[14] ^= 1;
  for (size_t i = 0; i < n; i += 20)
    rx.feed(&f[i], std::min<size_t>(20, n - i), sum,
            [](const vmhud::Frame& fr, void* u) { vml::apply(*(vml::State*)u, fr, now); }, &s);
}
static Bytes hex(const char* h) {
  Bytes b; unsigned v; int k;
  while (sscanf(h, " %2x%n", &v, &k) == 1) { b.push_back(v); h += k; }
  return b;
}
static Bytes nav40(const Bytes& img, uint32_t dist, const std::string& road) {
  Bytes b{0xFE};
  auto u32 = [&](uint32_t v) { for (int i = 24; i >= 0; i -= 8) b.push_back(v >> i); };
  if (img.empty()) { u32(1); b.push_back(1); } else { u32(img.size()); b.insert(b.end(), img.begin(), img.end()); }
  u32(dist); b.push_back(road.size()); b.insert(b.end(), road.begin(), road.end());
  b.push_back(0); b.insert(b.end(), 10, 0);
  return b;
}
static Bytes file(std::string p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
static void png(lgfx::LGFX_Sprite& c, const char* name) {
  size_t n; void* p = c.createPng(&n, 0, 0, hud::W, hud::H);
  FILE* o = fopen(name, "wb"); fwrite(p, 1, n, o); fclose(o); free(p);
}
int main(int, char** v) {
  const std::string dir = v[1];
  vml::State s;
  // Mau that chup tu iPhone (tai lieu mzd-vietnav-hud, muc 10.1, 10.4, 10.5, 10.6)
  send(s, 0x00, hex("FE 00000096 0E 5175E1BB91 63204CE1BB99 203133 00 0000 19 26 0000203D 0000"));
  CHECK(s.guiding && s.distance == 150 && s.road == "Quốc Lộ 13");
  send(s, 0x02, hex("0027")); send(s, 0x02, hex("0028")); CHECK(s.speed(now) == 40);
  send(s, 0x02, hex("FFFF")); CHECK(s.beat.v == -1 && s.speed(now) == 0);
  send(s, 0x01, hex("0186A00000000000")); CHECK(s.limit == 0);
  send(s, 0x01, hex("0186A00000006432")); CHECK(s.limit == 50);
  send(s, 0x01, hex("0100C83C")); CHECK(s.limit == 0);  // camera phia truoc, khong phai gioi han hien tai
  // Dang chay khong co OBD: goi nhip dung 0, toc do GPS nam o duoi goi dan duong (mau that, muc 10.7)
  send(s, 0x02, hex("0000")); CHECK(s.speed(now) == 0);
  send(s, 0x40, hex("FE0000000101FFFFFFFF0F3330C2B0206DC6B0612076E1BBAB610000000000000000000028"));
  CHECK(s.speed(now) == 40 && !s.guiding);
  send(s, 0x02, hex("0037")); CHECK(s.speed(now) == 55);   // co OBD thi uu tien
  send(s, 0x02, hex("FFFF")); CHECK(s.speed(now) == 40);
  send(s, 0x00, hex("FE 00000096 0E 5175E1BB91 63204CE1BB99 203133 00 0000 19 26 0000203D 0000"));
  send(s, 0x02, hex("0000")); CHECK(s.speed(now) == 0);    // dung xe
  std::string wx = "31° mây đen u ám";
  Bytes idle = hex("FE FFFFFFFF"); idle.push_back(wx.size());
  idle.insert(idle.end(), wx.begin(), wx.end()); idle.insert(idle.end(), 11, 0);
  send(s, 0x00, idle); CHECK(!s.guiding && s.road.empty());
  // Goi hong bi bo, goi sau van doc duoc
  send(s, 0x02, hex("0063"), true); CHECK(s.beat.v == 0);
  send(s, 0x02, hex("0032")); send(s, 0x02, hex("0032")); CHECK(s.speed(now) == 50);
  {  // So 40 ket o duoi goi dan duong
    const char* W40 = "FE0000000101FFFFFFFF0F3330C2B0206DC6B0612076E1BBAB610000000000000000000028";
    const char* W41 = "FE0000000101FFFFFFFF0F3330C2B0206DC6B0612076E1BBAB610000000000000000000029";
    const uint32_t keep = now;
    vml::State k;
    auto beat = [&](const char* h) { now += 1000; send(k, 0x02, hex(h)); };
    auto nav = [&](const char* h) { send(k, 0x40, hex(h)); };
    for (int i = 0; i < 20; i++) { beat("0000"); nav(W40); CHECK(k.speed(now) == -1); }  // chua tung doi: khong tin
    beat("0000"); nav(W41); CHECK(k.speed(now) == 41);                                  // GPS chay that
    for (int i = 0; i < 12; i++) { beat("0000"); nav(W41); }
    CHECK(k.speed(now) == -1);                                                          // roi lai ket
    beat("0019"); nav(W41); CHECK(k.speed(now) == 25);                                  // goi nhip chay that
    beat("0000"); nav(W41); CHECK(k.speed(now) == 0);                                   // xe dung, khong hien 41
    CHECK(k.beat.lo == 0 && k.beat.hi == 25 && k.gps.lo == 40 && k.gps.hi == 41);
    beat("0032"); for (int i = 0; i < 25; i++) beat("0032");
    CHECK(k.speed(now) == 50);                                                          // ga tu dong
    now = keep;
  }
  {  // Toc do app gui bi ket o 40, goi nhip dung 0: tinh tu quang duong con lai
    const uint32_t keep = now;
    vml::State k;
    float rem = 5000;
    auto step = [&](float kmh, int jitter = 0) {
      now += 1000 + jitter; rem -= kmh / 3.6f * (1000 + jitter) / 1000;
      send(k, 0x02, hex("0000"));
      Bytes b = nav40({}, 2200, "Nguyễn Văn Cừ");
      const uint32_t r = (uint32_t)rem;
      for (int i = 0; i < 4; i++) b[b.size() - 6 + i] = r >> (24 - 8 * i);
      b[b.size() - 1] = 40;
      send(k, 0x40, b);
    };
    auto near = [&](int v) { const int g = k.speed(now); if (abs(g - v) > 2) printf("  do %d, can %d\n", g, v); return abs(g - v) <= 2; };
    for (int i = 0; i < 5; i++) { step(0); CHECK(k.speed(now) == -1); }  // chua tung doi: khong doan
    for (int i = 0; i < 6; i++) step(37);
    for (int i = 0; i < 40; i++) { step(37, i % 3 * 150 - 150); CHECK(near(37)); }
    for (int i = 0; i < 6; i++) step(90);
    CHECK(near(90));
    for (int i = 0; i < 6; i++) step(0);
    CHECK(k.speed(now) == 0);                                            // den do
    for (int i = 0; i < 6; i++) step(50);
    CHECK(near(50));
    rem += 3000; step(50); CHECK(k.speed(now) == -1);                    // doi tuyen: do lai, khong hien so vo ly
    for (int i = 0; i < 4; i++) step(50);
    CHECK(near(50));
    now += 1000; send(k, 0x02, hex("0028")); for (int i = 0; i < 6; i++) step(50);
    CHECK(near(50));                                                     // goi nhip loe 40 roi ve 0 (muc 10.5)
    now += 6000; k.expire(now); CHECK(k.speed(now) == -1);
    now = keep;
  }
  lgfx::LGFX_Sprite c, a;
  c.setColorDepth(16); c.createSprite(hud::W, hud::H);
  a.setColorDepth(16); a.createSprite(80, 80);
  hud::begin();
  int k = 0;
  for (const char* f : {"/dark.jpg", "/light.jpg"}) {
    const Bytes j = file(dir + f);
    const uint32_t id = s.imageId;
    send(s, 0x40, nav40(j, 300, "Võ Nguyên Giáp"));
    CHECK(s.imageId == id + 1 && s.image == j && s.guiding);
    send(s, 0x40, nav40({}, 250, "Võ Nguyên Giáp"));
    CHECK(s.imageId == id + 1 && s.image == j && s.distance == 250);
    CHECK(hud::loadTurnImage(a, s.image.data(), s.image.size()) != Turn::None);
    send(s, 0x01, hex("0186A00000006432"));
    HudData d{s.speed(now), -1, -100, 0, s.limit, false, Turn::Image, (int)s.distance, s.road.c_str(), &a};
    hud::draw(c, 3, d);
    png(c, k++ ? "live_light.png" : "live_dark.png");
  }
  CHECK(hud::loadTurnImage(a, (const uint8_t*)"rac", 3) == Turn::None);
  // Doc huong tu hinh mau (Mapbox directions-icons, CC0; vietmap_left cat tu anh chup HUD that).
  // Hinh khong chac huong phai tra ve Image, khong duoc doan.
  const struct { const char* f; Turn t; } arrows[] = {
      {"vietmap_left", Turn::Left}, {"turn_straight", Turn::Straight}, {"turn_left", Turn::Left},
      {"turn_right", Turn::Right}, {"turn_slight_left", Turn::SlightLeft}, {"turn_slight_right", Turn::SlightRight},
      {"turn_sharp_left", Turn::SharpLeft}, {"turn_sharp_right", Turn::SharpRight}, {"uturn", Turn::UTurn},
      {"end_of_road_left", Turn::Left}, {"fork_slight_left", Turn::SlightLeft}, {"off_ramp_right", Turn::Right},
      {"roundabout_left", Turn::RoundLeft}, {"roundabout_slight_left", Turn::RoundSlightLeft},
      {"roundabout_straight", Turn::RoundStraight}, {"roundabout_slight_right", Turn::RoundSlightRight},
      {"roundabout_right", Turn::RoundRight}, {"roundabout_sharp_left", Turn::Image},
      {"fork", Turn::Image}, {"merge_left", Turn::Image}, {"arrive", Turn::Image}};
  lgfx::LGFX_Sprite sheet;
  sheet.setColorDepth(16); sheet.createSprite(90 * 7, 180 * 3);
  int n = 0;
  for (auto& t : arrows) {
    const Bytes j = file(std::string(v[2]) + "/" + t.f + ".jpg");
    const char* why = "";
    const Turn got = hud::loadTurnImage(a, j.data(), j.size(), &why);
    if (got != t.t) { bad++; printf("FAIL %s: %d, can %d (%s)\n", t.f, (int)got, (int)t.t, why); }
    const int x = n % 7 * 90 + 5, y = n / 7 * 180 + 5;
    n++;
    a.pushSprite(&sheet, x, y);
    if (got == Turn::Image) a.pushSprite(&sheet, x, y + 85);
    else hud::arrow(sheet, got, x, y + 85, hud::GREEN);
    if (got == Turn::Left && n == 1) {
      HudData d{0, -1, -100, 0, 30, false, got, 30, "Đại Tây Dương"};
      hud::draw(c, 3, d); png(c, "new_left.png");
    }
  }
  { size_t z; void* p = sheet.createPng(&z, 0, 0, sheet.width(), sheet.height());
    FILE* o = fopen("arrows.png", "wb"); fwrite(p, 1, z, o); fclose(o); free(p); }
  now += 6000; s.expire(now);
  CHECK(s.speed(now) == -1 && s.limit == 0 && !s.guiding);
  CHECK(!vml::plausibleTime(0) && !vml::plausibleTime(86400) && vml::plausibleTime(1798190820u));
  hud::idle(c, 1798190820, 0, "Đang chờ VietMap Live"); png(c, "idle_clock.png");  // 25/12/2026 16:27 VN
  hud::idle(c, 0, 0, "Đang chờ VietMap Live"); png(c, "idle_wait.png");
  HudData cr{52, -1, -100, 0, 60, false}; cr.utc = 1798190820;
  hud::draw(c, 3, cr); png(c, "cruise.png");
  cr.speed = 108; cr.limit = 60; hud::draw(c, 3, cr); png(c, "cruise_over1.png");
  cr.ms = 400; hud::draw(c, 3, cr); png(c, "cruise_over2.png");
  hud::lines(c, "MIC 1234  C 37  gh 60\nA 0 (0..52)  B 40 (40..40)\n02/2 0000 0s\n40/51 0000191B0000203D0028 0s\n01/8 0186A0000000003C 1s\n"); png(c, "diag.png");
  for (int i = 0; i <= 6; i++) {
    hud::splash(c, i * hud::SPLASH_S / 6);
    char f[32]; snprintf(f, sizeof f, "splash%d.png", i); png(c, f);
  }
  printf(bad ? "%d loi\n" : "tat ca dat\n", bad);
  return bad != 0;
}
