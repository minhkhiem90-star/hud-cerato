// SPDX-License-Identifier: AGPL-3.0-or-later
// Doc huong re tu anh mui ten cua app. App khong gui ma huong (byte direction luon la
// 0xFE) nen phai nhin hinh: di doc than mui ten tu goc, tim co mui ten roi do goc tu
// co toi tam phan dau. Khong chac thi tra ve ok = false de HUD hien anh goc.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <algorithm>
#include <vector>

namespace shape {
constexpr int N = 80;
struct Result {
  bool ok = false;
  bool roundabout = false;
  int angle = 0;           // 0 = thang, am = trai, duong = phai, 180 = quay dau
  const char* why = "";    // ly do tu choi, de ghi nhat ky
};

// Danh so cac vung lien nhau co in(i) dung; tra ve dien tich tung vung.
template <class F>
std::vector<int> label(std::vector<uint8_t>& id, F in) {
  std::vector<int> area;
  std::vector<uint16_t> stack;
  id.assign(N * N, 0xFF);
  for (int s = 0; s < N * N; s++) {
    if (id[s] != 0xFF || !in(s)) continue;
    const uint8_t k = std::min<size_t>(area.size(), 0xFE);
    if (k == area.size()) area.push_back(0);
    stack.push_back(s);
    id[s] = k;
    while (!stack.empty()) {
      const int p = stack.back(), x = p % N, y = p / N;
      stack.pop_back();
      if (k < area.size()) area[k]++;
      const int q[4] = {x ? p - 1 : -1, x < N - 1 ? p + 1 : -1, y ? p - N : -1, y < N - 1 ? p + N : -1};
      for (int n : q)
        if (n >= 0 && id[n] == 0xFF && in(n)) { id[n] = k; stack.push_back(n); }
    }
  }
  return area;
}

// g: anh N x N, 0 = nen, 255 = net dam nhat
inline Result read(const uint8_t* src) {
  Result r;
  auto no = [&](const char* w) { r.why = w; return r; };
  // Phong hinh cho vua khung truoc, vi app co the ve to nho khac nhau
  int l = N, t = N, rr = -1, bb = -1;
  for (int y = 0; y < N; y++)
    for (int x = 0; x < N; x++)
      if (src[y * N + x] >= 90) { l = std::min(l, x); rr = std::max(rr, x); t = std::min(t, y); bb = std::max(bb, y); }
  const int span = std::max(rr - l, bb - t) + 1;
  if (span < 20) return no("trong");
  std::vector<uint8_t> scaled(N * N, 0);
  const uint8_t* g = scaled.data();
  const float k0 = span / (N - 4.0f);
  auto px = [&](int x, int y) { return x < 0 || y < 0 || x >= N || y >= N ? 0 : src[y * N + x]; };
  for (int y = 0; y < N; y++)
    for (int x = 0; x < N; x++) {
      const float u = (x - N / 2) * k0 + (l + rr) / 2.0f, v = (y - N / 2) * k0 + (t + bb) / 2.0f;
      const int i = (int)floorf(u), j = (int)floorf(v);
      const float a = u - i, b = v - j;
      scaled[y * N + x] = (uint8_t)((px(i, j) * (1 - a) + px(i + 1, j) * a) * (1 - b) +
                                    (px(i, j + 1) * (1 - a) + px(i + 1, j + 1) * a) * b);
    }
  // Net dam la duong phai di; net mo la nhanh duong khac.
  std::vector<uint8_t> id, bgId;
  const auto area = label(id, [&](int i) { return g[i] >= 150; });
  if (area.empty()) return no("trong");
  const int m = std::max_element(area.begin(), area.end()) - area.begin();
  if (area[m] < 200) return no("qua nho");
  for (int k = 0; k < (int)area.size(); k++)
    if (k != m && area[k] * 100 > area[m] * 8) return no("nhieu hinh");
  auto in = [&](int x, int y) { return x >= 0 && y >= 0 && x < N && y < N && id[y * N + x] == m; };

  int x0 = N, x1 = 0, y0 = N, y1 = 0;
  for (int y = 0; y < N; y++)
    for (int x = 0; x < N; x++)
      if (in(x, y)) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
  const float size = std::max(x1 - x0, y1 - y0) + 1;
  if (size < 30) return no("qua nho");

  // Vong xuyen: co lo tron du lon ben trong (tinh ca net mo)
  // Vien vong manh hay bi dut net khi thu nho anh, nen lam day them 2 diem truoc.
  std::vector<uint8_t> ink(N * N, 0);
  for (int i = 0; i < N * N; i++)
    if (g[i] >= 45)
      for (int y = std::max(0, i / N - 2); y <= std::min(N - 1, i / N + 2); y++)
        for (int x = std::max(0, i % N - 2); x <= std::min(N - 1, i % N + 2); x++) ink[y * N + x] = 1;
  const auto holes = label(bgId, [&](int i) { return !ink[i]; });
  float cx = 0, cy = 0;
  for (int k = 0; k < (int)holes.size(); k++) {
    if (holes[k] < size * size * 0.02f) continue;
    int a0 = N, a1 = 0, b0 = N, b1 = 0;
    for (int i = 0; i < N * N; i++)
      if (bgId[i] == k) {
        a0 = std::min(a0, i % N); a1 = std::max(a1, i % N);
        b0 = std::min(b0, i / N); b1 = std::max(b1, i / N);
      }
    if (!a0 || !b0 || a1 == N - 1 || b1 == N - 1) continue;  // la nen ben ngoai
    const float hw = a1 - a0 + 1, hh = b1 - b0 + 1;
    if (hw > hh * 2.2f || hh > hw * 2.2f || holes[k] < hw * hh * 0.6f) continue;
    r.roundabout = true;
    cx = (a0 + a1) / 2.0f; cy = (b0 + b1) / 2.0f;
  }

  // Goc: trong phan duoi cua hinh, chon chan rong nhat (dau nhon thi hep).
  int baseRow = 0, bx0 = 0, bx1 = 0, bestW = 0;
  const int low = y1 - (int)(size * 0.25f);
  for (int y = low; y <= y1 - 2; y++)
    for (int x = x0; x <= x1; x++) {
      if (!in(x, y) || in(x - 1, y)) continue;
      int e = x;
      while (in(e + 1, y)) e++;
      bool foot = true;  // chan: 3 hang ben duoi da het hinh
      for (int i = x; i <= e; i++) foot = foot && !in(i, y + 3);
      if (foot && e - x + 1 > bestW) { bestW = e - x + 1; baseRow = y; bx0 = x; bx1 = e; }
    }
  if (bestW < 3) return no("khong thay goc");
  const float bx = (bx0 + bx1) / 2.0f;

  // Khoang cach di trong hinh tinh tu goc (5 = mot diem anh)
  std::vector<uint16_t> d(N * N, 0xFFFF);
  for (int x = bx0; x <= bx1; x++) d[baseRow * N + x] = 0;
  for (bool more = true; more;) {
    more = false;
    for (int pass = 0; pass < 2; pass++)
      for (int k = 0; k < N * N; k++) {
        const int i = pass ? N * N - 1 - k : k, x = i % N, y = i / N;
        if (id[i] != m) continue;
        for (int dy = -1; dy <= 1; dy++)
          for (int dx = -1; dx <= 1; dx++) {
            if (!in(x + dx, y + dy)) continue;
            const uint16_t v = d[(y + dy) * N + x + dx];
            const int c = v + (dx && dy ? 7 : 5);
            if (v != 0xFFFF && c < d[i]) { d[i] = c; more = true; }
          }
      }
  }
  int far = 0;
  for (int i = 0; i < N * N; i++)
    if (id[i] == m) far = std::max<int>(far, d[i]);

  // Do be ngang doc theo duong di. Co mui ten la cho hep ma ngay sau do xoe rong nhat.
  constexpr int STEP = 10;  // 2 diem anh
  const int bands = far / STEP + 1;
  std::vector<int> w(bands, 0);
  for (int i = 0; i < N * N; i++)
    if (id[i] == m) w[d[i] / STEP]++;
  std::vector<float> flare(bands, 0);
  float best = 0;
  for (int t = bands - 2, after = w[bands - 1]; t > bands / 5; t--) {
    if (t < bands * 0.92f && w[t]) flare[t] = (float)after / w[t];
    best = std::max(best, flare[t]);
    after = std::max(after, w[t]);
  }
  if (best < 1.35f) return no("khong co dau mui ten");
  int neck = bands - 2;
  while (flare[neck] < best * 0.85f) neck--;

  // Phan dau phai la mot khoi; hai khoi la nga ba chua ro huong
  std::vector<uint8_t> headId;
  const auto heads = label(headId, [&](int i) { return id[i] == m && d[i] / STEP > neck; });
  const int h = std::max_element(heads.begin(), heads.end()) - heads.begin();
  for (int k = 0; k < (int)heads.size(); k++)
    if (k != h && heads[k] * 4 > heads[h]) return no("hai dau");
  float hx = 0, hy = 0, nx = 0, ny = 0;
  int nn = 0;
  for (int i = 0; i < N * N; i++) {
    if (headId[i] == h) { hx += i % N; hy += i / N; }
    if (id[i] == m && d[i] / STEP <= neck && d[i] / STEP > neck - 2) { nx += i % N; ny += i / N; nn++; }
  }
  hx /= heads[h]; hy /= heads[h]; nx /= nn; ny /= nn;
  const float dx = hx - nx, dy = hy - ny;
  if (hypotf(dx, dy) < size * 0.05f) return no("khong ro dau");
  // Dau nhon phai nam tren truc; neu lech han sang ben thi la hinh hai nhanh
  float top = -1e9f, off = 0;
  int cnt = 0;
  const float len = hypotf(dx, dy);
  for (int pass = 0; pass < 2; pass++)
    for (int i = 0; i < N * N; i++) {
      if (headId[i] != h) continue;
      const float ex = i % N - hx, ey = i / N - hy, f = (ex * dx + ey * dy) / len;
      if (!pass) top = std::max(top, f);
      else if (f > top - 2.5f) { off += fabsf(ex * dy - ey * dx) / len; cnt++; }
    }
  if (off / cnt > size * 0.13f) return no("hai nhanh");
  if (r.roundabout) {  // huong ra = vi tri dau mui ten so voi tam vong
    r.angle = (int)lroundf(atan2f(hx - cx, cy - hy) * 57.29578f / 45) * 45;
    if (abs(r.angle) > 90) return no("vong xuyen ngoat gat");  // de doc nham ben
    r.ok = true;
    return r;
  }
  const float a = atan2f(dx, -dy) * 57.29578f;
  const float side = (hx - bx) / size;
  if (fabsf(a) > 157) {  // quay dau: ben nao thi nhin vi tri dau so voi goc
    if (fabsf(side) < 0.2f) return no("quay dau la");
    r.angle = side < 0 ? -180 : 180;
  } else {
    r.angle = (int)lroundf(a / 45) * 45;
    if (r.angle == 0 && fabsf(side) > 0.15f) return no("nhap lan");
    if (r.angle != 0 && side * r.angle < 0) return no("huong trai nguoc");
  }
  r.ok = true;
  return r;
}
}  // namespace shape
