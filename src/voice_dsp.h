// SPDX-License-Identifier: AGPL-3.0-or-later
// Tinh toan am thanh khong dinh toi phan cung (kiem thu duoc tren may tinh).
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <algorithm>

namespace voice {
struct Range {
  int lo = 32767, hi = -32768;
  void add(const int16_t* p, size_t n) {
    for (size_t i = 0; i < n; i++) { lo = std::min<int>(lo, p[i]); hi = std::max<int>(hi, p[i]); }
  }
  int span() const { return hi > lo ? hi - lo : 0; }  // khong tinh do lech mot chieu
};

// Bo do lech mot chieu va khuech dai cho vua tai, toi da 8 lan de khong keo tieng on len qua lon
inline void normalize(int16_t* p, size_t n, const Range& r) {
  if (!n || r.span() == 0) return;
  const int mid = (r.lo + r.hi) / 2;
  const float k = std::min(8.0f, 23000.0f / (r.span() / 2.0f));
  for (size_t i = 0; i < n; i++)
    p[i] = (int16_t)std::max(-32767.0f, std::min(32767.0f, (p[i] - mid) * k));
}

// Khi nao thi ngung nghe: noi xong roi im, khong noi gi, hoac noi qua dai
struct Endpoint {
  static constexpr int WAIT_MS = 4000, MAX_MS = 8000;
  bool heard = false;
  bool done(bool speech, int ms) {
    if (speech) heard = true;
    return ms >= MAX_MS || (heard ? !speech : ms >= WAIT_MS);
  }
};
}  // namespace voice
