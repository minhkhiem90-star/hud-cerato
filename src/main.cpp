// SPDX-License-Identifier: AGPL-3.0-or-later
// Chua tung noi dien thoai: chay so gia lap, co chu DEMO. Tu lan noi VietMap Live
// dau tien (nho ca khi tat dien) chi hien so that; thieu so nao thi hien "--". Khong co
// du lieu tu dien thoai thi hien ngay gio. Chua doc OBD.
//   Cham nua trai (hoac nut BOOT): doi giao dien 1 -> 2 -> 3 -> 4
//   Cham nua phai: bat/tat lat guong
//   Noi "Hi ESP", nghe tieng tut thi noi tiep: mach phat lai cau vua nghe (thu micro va loa)
//   Giu nut BOOT 2 giay: bat/tat man hinh kiem tra du lieu goc
#include <Arduino.h>
#include <Preferences.h>
#include <time.h>
#include "board.h"
#include "hud_ui.h"
#include "vml_link.h"
#include "vml_state.h"
#include "voice.h"

// Thu vien font giu nguyen mot chu so trong stack khi ve (so to nhat khoang 14KB),
// vuot 8KB mac dinh cua Arduino va lam mach khoi dong lai lien tuc.
SET_LOOP_TASK_STACK_SIZE(48 * 1024);

static LGFX tft;
static LGFX_Sprite canvas(&tft);
static LGFX_Sprite arrowImg(&tft);
static Preferences prefs;
static int style = 0;
static bool mirror = true;
static bool paired = false;  // da tung noi VietMap Live

// Rotation 4..7 cua LovyanGFX la ban lat guong cua 0..3. Nua trai/phai tinh theo
// toa do cam ung tho, nen khong doi theo trang thai lat guong.
static void applyMirror() { tft.setRotation(mirror ? 5 : 1); }

static HudData simulate(uint32_t ms) {
  float t = fmodf(ms / 1000.0f, 40.0f);
  float v = t < 18 ? 110 * sinf(t / 18 * PI / 2) : t < 24 ? 110 : t < 36 ? 110 * (36 - t) / 12 : 0;
  static const float top[] = {25, 45, 70, 95, 130, 200};
  int g = 0;
  while (v > top[g]) g++;
  int rpm = v < 5 ? 750 : (int)(1100 + 2600 * v / top[g]);
  return {(int)lroundf(v), rpm / 10 * 10, 90, v < 5 ? 13.9f : 14.2f, t < 30 ? 80 : 50, true,
          t < 12 ? Turn::Right : t < 24 ? Turn::Straight : t < 36 ? Turn::Left : Turn::UTurn,
          (int)(12 - fmodf(t, 12)) * 100 + 50, t < 24 ? "Võ Nguyên Giáp" : "Phạm Văn Đồng"};
}

static HudData live() {
  static uint32_t imageId = 0;
  static Turn turn = Turn::None;
  static vml::State s;  // giu chuoi ten duong song toi luc ve xong
  s = vml::snapshot(imageId);
  if (s.imageId != imageId) {
    imageId = s.imageId;
    const char* why = "";
    turn = hud::loadTurnImage(arrowImg, s.image.data(), s.image.size(), &why);
    Serial.printf("[HUD] mui ten: %d %s\n", (int)turn, why);
  }
  HudData d{s.speed(millis()), -1, -100, 0, s.limit, false};
  // iPhone tu noi HUD khi VietMap chay nen, nhung co the chua lay GPS: goi van ve ma toc do
  // khong co hoac dung im. Mach khong tu biet toc do nen nhac mo app. Goi lai sau quang nghi thi dem lai.
  static uint32_t calledAt = 0, knownAt = 0;
  const uint32_t ms = millis();
  if (d.speed >= 0 || ms - calledAt > 1000) knownAt = ms;
  calledAt = ms;
  if (ms - knownAt > 10000) d.status = "Mở VietMap để có tốc độ";
  const time_t now = time(nullptr);
  if (vml::plausibleTime((uint32_t)now)) d.utc = now;
  if (s.guiding) {
    d.turn = turn == Turn::None ? Turn::Image : turn;
    d.turnDist = s.distance;
    d.road = s.road.c_str();
    d.turnImage = turn == Turn::Image ? &arrowImg : nullptr;
  }
  return d;
}

static void voiceStatus() {
  static uint32_t busyAt = 0;
  switch (voice::state()) {
    case voice::State::Off:
      if (millis() < 12000) hud::voiceStrip(canvas, "Lỗi âm thanh", -1, hud::RED);
      return;
    case voice::State::Listening:
      busyAt = millis() | 1;
      return hud::voiceStrip(canvas, "Đang nghe...", voice::level(), hud::GREEN);
    case voice::State::Playing:
      busyAt = 0;
      return hud::voiceStrip(canvas, "Đang phát lại", -1, hud::CYAN);
    case voice::State::Waiting:
      if (busyAt && voice::missed() && millis() - busyAt < 3000)
        hud::voiceStrip(canvas, "Không nghe thấy gì", -1, hud::AMBER);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  prefs.begin("hud");
  style = prefs.getInt("style", 3) % hud::STYLES;
  mirror = prefs.getBool("mirror", true);
  paired = prefs.getBool("paired", false);
  tft.init();
  tft.setBrightness(255);
  applyMirror();
  canvas.setPsram(true);
  canvas.setColorDepth(16);
  if (!canvas.createSprite(hud::W, hud::H)) {
    tft.setTextSize(2);
    tft.print("Loi: thieu bo nho PSRAM");
    while (true) delay(1000);
  }
  arrowImg.setColorDepth(16);
  arrowImg.createSprite(80, 80);
  hud::begin();
  vml::begin();
  voice::begin();  // sau Bluetooth: loi thi HUD van chay, chi mat phan giong noi
}

void loop() {
  static bool wasDown = false;
  static uint32_t lastTap = 0;
  lgfx::touch_point_t tp;
  bool touched = tft.getTouchRaw(&tp, 1) > 0;
  bool boot = digitalRead(0) == LOW;
  bool down = touched || boot;
  if (down && !wasDown && millis() - lastTap > 250) {
    lastTap = millis();
    // Truc dai cua man hinh la y tho (0..319); cam ung gan nguoc 180 do so voi LCD.
    if (boot || tp.y >= 160) {
      style = (style + 1) % hud::STYLES;
      prefs.putInt("style", style);
    } else {
      mirror = !mirror;
      prefs.putBool("mirror", mirror);
      applyMirror();
    }
    Serial.printf("style=%d mirror=%d raw=%d,%d\n", style + 1, mirror, tp.x, tp.y);
  }
  wasDown = down;
  // Giu nut BOOT 2 giay: bat/tat man hinh kiem tra du lieu goc
  static uint32_t bootAt = 0;
  static bool diag = false, held = false;
  if (!boot) { bootAt = 0; held = false; }
  else if (!bootAt) bootAt = millis() | 1;
  else if (!held && millis() - bootAt > 2000) { held = true; diag = !diag; }
  if (!paired && vml::everConnected()) {
    paired = true;
    prefs.putBool("paired", true);
  }
  vml::poll();
  const bool bleError = !vml::connected() && !vml::advertising();
  // Chao mot lan sau khi co dien; rot roi noi lai luc dang lai thi vao thang HUD.
  static bool greeted = false;
  static uint32_t greetAt = 0;
  if (!greeted && vml::receiving()) {
    greeted = true;
    greetAt = millis();
  }
  static bool greeting = true;
  const float greetT = (millis() - greetAt) / 1000.0f;
  if (greeted && greetT >= hud::SPLASH_S) greeting = false;
  if (diag) {
    const std::string mic = voice::state() == voice::State::Off ? "MIC lỗi  " : "MIC " + std::to_string(voice::micSpan()) + "  ";
    hud::lines(canvas, (mic + vml::diagnostics()).c_str());
  } else if (greeted && greeting) {
    hud::splash(canvas, greetT);
  } else if (paired && !vml::receiving()) {
    const time_t now = time(nullptr);
    hud::idle(canvas, vml::plausibleTime((uint32_t)now) ? now : 0, millis(),
              bleError ? "Lỗi Bluetooth" : "Đang chờ VietMap Live");
  } else {
    HudData d = paired ? live() : simulate(millis());
    if (bleError) d.status = "Lỗi Bluetooth";
    d.ms = millis();
    hud::draw(canvas, style, d);
  }
  voiceStatus();
  canvas.pushSprite(0, 0);
  delay(15);
}
