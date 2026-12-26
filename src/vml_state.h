// SPDX-License-Identifier: AGPL-3.0-or-later
// Doi khung VietMap Live thanh du lieu hien thi. Khong phu thuoc Arduino/BLE nen
// kiem thu duoc tren may tinh (tests/test_vml.cpp).
#pragma once
#include <string.h>
#include <algorithm>
#include <string>
#include <vector>
#include "hud_codec.h"

namespace vml {
// Moi khung moi mang gio Unix cua dien thoai. Bo gia tri vo ly (0, dem tu luc bat may...).
inline bool plausibleTime(uint32_t t) { return t > 1750000000u && t < 4000000000u; }
constexpr uint32_t NO_DISTANCE = 0xFFFFFFFFu, STALE_MS = 5000;

// Mot nguon toc do, kem dau vet de biet so co dang bi ket hay khong. km/h; -1 = chua biet.
struct Source {
  int v = -1, lo = 999, hi = -1;  // lo..hi: khoang da thay tu luc noi
  uint32_t changedAt = 0;
  bool moved = false;             // da tung doi gia tri
  void set(int x, uint32_t now) {
    if (x < 0) { v = -1; return; }
    if (hi >= 0 && x != last) { moved = true; changedAt = now; }
    if (hi < 0) changedAt = now;
    v = last = x;
    lo = std::min(lo, x); hi = std::max(hi, x);
  }
  bool live(uint32_t now, uint32_t ms) const { return v > 0 && moved && now - changedAt < ms; }
 private:
  int last = -1;
};

// Tu tinh toc do tu quang duong con lai (m) trong goi dan duong, khi app gui toc do bi ket.
// Do doc trung binh ~4 giay nen cham hon dong ho xe khoang 2 giay.
struct Odometer {
  void add(uint32_t remain, uint32_t now) {
    if (n) {
      const Point& e = p[n - 1];
      if (now - e.at < 300) return;  // hai goi lien nhau: khong du chinh xac
      const float ms = (now - e.at) / 1000.0f;
      // Doi tuyen (nhay xa) hoac mat goi lau: do lai tu dau
      if (now - e.at > 3000 || remain > e.remain + 30 || (float)e.remain - remain > 60 * ms + 30) reset();
      else if (remain != e.remain) moved = true;
    }
    while (n && (n == MAX || now - p[0].at > 4500)) { std::copy(p + 1, p + n, p); n--; }
    p[n++] = {now, remain};
  }
  void reset() { n = 0; moved = false; }
  // -1 = chua du du lieu, hoac so chua tung doi nen khong biet la xe dung hay so bi ket
  int kmh() const {
    if (!moved || n < 3 || p[n - 1].at - p[0].at < 2500) return -1;
    float st = 0, sd = 0, stt = 0, std = 0;
    for (size_t i = 0; i < n; i++) {
      const float t = (p[i].at - p[0].at) / 1000.0f, d = (float)p[0].remain - (float)p[i].remain;
      st += t; sd += d; stt += t * t; std += t * d;
    }
    const float v = (n * std - st * sd) / (n * stt - st * st) * 3.6f;
    return v < 2 ? 0 : (int)(v + 0.5f);
  }
 private:
  static constexpr size_t MAX = 16;
  struct Point { uint32_t at, remain; } p[MAX] = {};
  size_t n = 0;
  bool moved = false;
};

struct State {
  // App gui toc do o hai noi: goi nhip 0x02 (toc do OBD, dung 0 neu khong co OBD) va duoi
  // goi dan duong (toc do GPS). Duoi goi dan duong co the ket o mot so (da gap: 40 khi xe dung yen).
  Source beat, gps;
  Odometer odo;
  int limit = 0;                // km/h; 0 = chua biet
  bool guiding = false;
  uint32_t distance = 0;        // m toi cho re
  std::string road;
  std::vector<uint8_t> image;   // JPEG mui ten gan nhat
  uint32_t imageId = 0;         // tang moi khi co anh moi
  uint32_t beatAt = 0, limitAt = 0, navAt = 0;

  // Tha hien "--" con hon hien mot toc do sai: so khac 0 ma dung im qua lau thi khong tin.
  int speed(uint32_t now) const {
    if (beat.live(now, 30000)) return beat.v;
    if (gps.live(now, 10000)) return gps.v;
    // Truoc nhanh "goi nhip ve 0": khong co OBD thi goi nhip co the loe mot so roi dung 0 ca khi xe chay
    if (odo.kmh() >= 0) return odo.kmh();
    if (beat.v == 0 && (beat.moved || gps.v <= 0)) return 0;  // goi nhip tung chay, nay ve 0: xe dung
    return beat.v < 0 && gps.v == 0 ? 0 : -1;
  }
  void expire(uint32_t now) {
    if (now - beatAt > STALE_MS) beat.v = -1;
    if (now - navAt > STALE_MS) gps.v = -1;
    if (now - limitAt > STALE_MS) limit = 0;
    if (now - navAt > STALE_MS) { guiding = false; odo.reset(); }
  }
};

inline void apply(State& s, const vmhud::Frame& f, uint32_t now) {
  const uint8_t* p = f.payload;
  if (f.command == 0x00 || f.command == 0x40) {
    vmhud::Nav n;
    if (!vmhud::navigation(f, n)) return;
    if (f.command == 0x40) {
      // 1 = khong kem anh: byte sau la 1 (giu anh cu) hoac 0 (khong co anh)
      const uint32_t len = vmhud::be32(p + 1);
      if (len > 1) {
        s.image.assign(p + 5, p + 5 + len);
        s.imageId++;
      } else if (p[5] == 0 && !s.image.empty()) {
        s.image.clear();
        s.imageId++;
      }
    }
    // Khi khong dan duong, khoang cach la FFFFFFFF va "ten duong" la thoi tiet.
    s.guiding = n.distance != NO_DISTANCE && n.direction != 0xFF;
    s.distance = s.guiding ? n.distance : 0;
    s.road = s.guiding ? std::string((const char*)n.next, strnlen((const char*)n.next, n.nextSize)) : "";
    s.gps.set(n.speed > 300 ? -1 : n.speed, now);  // co ca khi khong dan duong
    if (s.guiding && n.remainingDistance) s.odo.add(n.remainingDistance, now);
    else s.odo.reset();
    s.navAt = now;
  } else if (f.command == 0x01 && (f.size == 4 || f.size == 8)) {
    // Moi o: loai u8, khoang cach u16, gioi han u8. Loai 0 co gioi han > 0 la
    // toc do cho phep dang hien tren app; loai khac la camera phia truoc.
    int limit = 0;
    for (size_t i = 0; i < f.size; i += 4)
      if (p[i] == 0 && p[i + 3] > 0) limit = p[i + 3];
    s.limit = limit;
    s.limitAt = now;
  } else if (f.command == 0x02 && (f.size == 1 || f.size == 2)) {
    const int v = f.size == 1 ? p[0] : vmhud::be16(p);
    s.beat.set(v == (f.size == 1 ? 0xFF : 0xFFFF) || v > 300 ? -1 : v, now);
    s.beatAt = now;
  }
}
}  // namespace vml
