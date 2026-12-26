// SPDX-License-Identifier: AGPL-3.0-or-later
// Kiem thu phan tinh toan am thanh: g++ -std=c++17 tests/test_voice.cpp && ./a.out
#include <stdio.h>
#include <math.h>
#include <vector>
#include "../src/voice_dsp.h"
static int bad = 0;
#define CHECK(x) do { if (!(x)) { bad++; printf("FAIL %d: %s\n", __LINE__, #x); } } while (0)
static std::vector<int16_t> sine(float amp, int dc) {
  std::vector<int16_t> v(16000);
  for (int i = 0; i < 16000; i++) v[i] = dc + amp * sinf(i * 0.1f);
  return v;
}
static voice::Range range(const std::vector<int16_t>& v) { voice::Range r; r.add(v.data(), v.size()); return r; }
int main() {
  CHECK(voice::Range().span() == 0);
  CHECK(range(sine(0, 5000)).span() == 0);  // chi lech mot chieu
  { voice::Endpoint e; CHECK(!e.done(false, 3900)); CHECK(e.done(false, 4000)); CHECK(!e.heard); }  // khong noi gi
  { voice::Endpoint e; CHECK(!e.done(false, 500)); CHECK(!e.done(true, 600)); CHECK(!e.done(true, 5000)); CHECK(e.done(false, 5100)); CHECK(e.heard); }
  { voice::Endpoint e; CHECK(!e.done(true, 7900)); CHECK(e.done(true, 8000)); }  // on lien tuc
  auto a = sine(4000, 1500); voice::normalize(a.data(), a.size(), range(a));
  auto r = range(a); CHECK(abs(r.hi - 23000) < 50 && abs(r.lo + 23000) < 50);
  auto b = sine(100, 0); voice::normalize(b.data(), b.size(), range(b));
  CHECK(range(b).hi <= 800);  // khong khuech dai qua 8 lan
  auto c = sine(32767, 0); voice::normalize(c.data(), c.size(), range(c)); CHECK(range(c).hi < 23100);
  voice::normalize(nullptr, 0, voice::Range());
  auto z = sine(0, 0); voice::normalize(z.data(), z.size(), range(z)); CHECK(range(z).span() == 0);
  puts(bad ? "CO LOI" : "OK");
  return bad;
}
