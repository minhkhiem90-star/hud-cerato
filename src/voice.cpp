// SPDX-License-Identifier: AGPL-3.0-or-later
// Bang thanh ghi ES8311 theo thanh phan es8311 cua ESPHome (GPL-3.0).
#include "voice.h"
#include <Arduino.h>
#include <ESP_I2S.h>
#include <LovyanGFX.hpp>
#include <atomic>
#include <math.h>
#include "esp_afe_sr_models.h"
#include "model_path.h"

namespace voice {
namespace {
constexpr int PIN_MCLK = 4, PIN_BCLK = 5, PIN_WS = 7, PIN_SPK = 8, PIN_MIC = 6;
constexpr int PIN_AMP = 1;  // muc thap = bat ampli
constexpr int I2C_PORT = 1, CODEC = 0x18, I2C_HZ = 400000;
constexpr int RATE = 16000, CHUNK = 320;  // 20 ms
constexpr size_t MAX_N = RATE * (Endpoint::MAX_MS + 200) / 1000;

I2SClass i2s;
int16_t* rec = nullptr;
int16_t* feedBuf = nullptr;
const esp_afe_sr_iface_t* afe = nullptr;
esp_afe_sr_data_t* afeData = nullptr;
std::atomic<State> st{State::Off};
std::atomic<bool> deaf{false};  // dang phat ra loa: bo tieng vao micro
std::atomic<float> lvl{0};
std::atomic<int> span{0};
std::atomic<bool> miss{false};

bool codecInit() {
  auto id = lgfx::i2c::readRegister8(I2C_PORT, CODEC, 0xFD, I2C_HZ);
  if (!id.has_value() || id.value() != 0x83) {
    Serial.printf("[AM] khong thay ES8311 (%d)\n", id.has_value() ? id.value() : -1);
    return false;
  }
  static const uint8_t R[][2] = {
      {0x00, 0x1F}, {0x00, 0x00},                              // khoi dong lai
      {0x01, 0x3F}, {0x02, 0x00}, {0x03, 0x10}, {0x04, 0x20},  // MCLK 4,096 MHz, 16 kHz
      {0x05, 0x00}, {0x06, 0x03}, {0x07, 0x00}, {0x08, 0xFF},
      {0x09, 0x0C}, {0x0A, 0x0C},                              // I2S 16 bit
      {0x14, 0x1A}, {0x16, 0x04}, {0x17, 0xC8},                // micro analog, +24 dB
      {0x32, 0xBF},                                            // loa 0 dB
      {0x0D, 0x01}, {0x0E, 0x02}, {0x12, 0x00}, {0x13, 0x10},
      {0x1C, 0x6A}, {0x37, 0x08}, {0x00, 0x80}};
  for (auto& r : R) {
    if (!lgfx::i2c::writeRegister8(I2C_PORT, CODEC, r[0], r[1], 0, I2C_HZ).has_value()) {
      Serial.printf("[AM] loi ghi ES8311 %02X\n", r[0]);
      return false;
    }
    if (r[0] == 0x00) delay(20);
  }
  return true;
}

size_t readMic(int16_t* p, size_t n) { return i2s.readBytes((char*)p, n * 2) / 2; }
void play(const int16_t* p, size_t n) { i2s.write((const uint8_t*)p, n * 2); }

void silence(int ms) {
  static const int16_t z[CHUNK] = {};
  for (int t = 0; t < ms; t += 20) play(z, CHUNK);
}
void beep() {
  int16_t b[CHUNK];
  for (int k = 0; k < 8; k++) {  // 160 ms, 880 Hz
    for (int i = 0; i < CHUNK; i++) {
      const int t = k * CHUNK + i, edge = std::min(t, 8 * CHUNK - t);
      b[i] = 9000 * std::min(1.0f, edge / 160.0f) * sinf(6.28318f * 880 * t / RATE);
    }
    play(b, CHUNK);
  }
}
void speakerOn() {
  deaf = true;
  digitalWrite(PIN_AMP, LOW);
  silence(60);  // cho ampli on dinh
}
void speakerOff() {
  silence(120);  // day het bo dem DMA ra loa truoc khi tat ampli
  digitalWrite(PIN_AMP, HIGH);
  afe->reset_buffer(afeData);
  deaf = false;
}

void feedTask(void*) {
  const int n = afe->get_feed_chunksize(afeData);
  for (;;) {
    const size_t k = readMic(feedBuf, n);
    if (k < (size_t)n) { vTaskDelay(pdMS_TO_TICKS(100)); continue; }  // I2S khong chay
    Range r;
    r.add(feedBuf, n);
    span = r.span();
    if (!deaf) afe->feed(afeData, feedBuf);
  }
}

void listenTask(void*) {
  size_t n = 0;
  Range all;
  Endpoint end;
  for (;;) {
    afe_fetch_result_t* f = afe->fetch(afeData);
    if (!f || f->ret_value == ESP_FAIL) continue;
    if (st == State::Waiting) {
      if (f->wakeup_state != WAKENET_DETECTED) continue;
      Serial.println("[AM] nghe goi");
      afe->disable_wakenet(afeData);
      st = State::Listening;
      miss = false;
      speakerOn(); beep(); speakerOff();
      afe->reset_vad(afeData);
      n = 0; all = Range(); end = Endpoint();
      continue;
    }
    const size_t k = std::min<size_t>(f->data_size / 2, MAX_N - n);
    memcpy(rec + n, f->data, k * 2);
    Range r;
    r.add(rec + n, k);
    all.add(rec + n, k);
    lvl = std::min(1.0f, r.span() / 20000.0f);
    n += k;
    if (!end.done(f->vad_state == VAD_SPEECH, n * 1000 / RATE) && n < MAX_N) continue;
    lvl = 0;
    Serial.printf("[AM] nghe %u ms, bien do %d, co tieng noi %d\n", (unsigned)(n * 1000 / RATE), all.span(), end.heard);
    if (end.heard) {
      st = State::Playing;
      normalize(rec, n, all);
      speakerOn();
      for (size_t i = 0; i < n; i += CHUNK) play(rec + i, std::min<size_t>(CHUNK, n - i));
      speakerOff();
    } else {
      miss = true;
    }
    afe->enable_wakenet(afeData);
    st = State::Waiting;
  }
}

bool wakeInit() {
  srmodel_list_t* models = esp_srmodel_init("model");
  if (!models || !esp_srmodel_filter(models, ESP_WN_PREFIX, nullptr)) {
    Serial.println("[AM] thieu file tu danh thuc trong bo nho");
    return false;
  }
  afe_config_t* c = afe_config_init("M", models, AFE_TYPE_SR, AFE_MODE_LOW_COST);
  if (!c) return false;
  c->memory_alloc_mode = AFE_MEMORY_ALLOC_MORE_PSRAM;  // de RAM trong cho Bluetooth
  c->vad_init = true;
  c->vad_min_noise_ms = 900;  // im bay lau thi coi nhu noi xong
  afe = esp_afe_handle_from_config(c);
  if (afe) afeData = afe->create_from_config(c);
  afe_config_free(c);
  return afeData != nullptr;
}
}  // namespace

bool begin() {
  gpio_set_level((gpio_num_t)PIN_AMP, 1);  // tat san truoc khi mo chan, khoi keu "bup" ra loa
  pinMode(PIN_AMP, OUTPUT);
  digitalWrite(PIN_AMP, HIGH);
  if (!codecInit()) return false;
  i2s.setPins(PIN_BCLK, PIN_WS, PIN_SPK, PIN_MIC, PIN_MCLK);
  if (!i2s.begin(I2S_MODE_STD, RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) {
    Serial.println("[AM] khong mo duoc I2S");
    return false;
  }
  if (!wakeInit()) return false;
  rec = (int16_t*)ps_malloc(MAX_N * 2);
  feedBuf = (int16_t*)malloc(afe->get_feed_chunksize(afeData) * 2);
  if (!rec || !feedBuf || xTaskCreatePinnedToCore(listenTask, "nghe", 8192, nullptr, 5, nullptr, 1) != pdPASS ||
      xTaskCreatePinnedToCore(feedTask, "micro", 4096, nullptr, 5, nullptr, 0) != pdPASS) {
    Serial.println("[AM] thieu bo nho");
    return false;
  }
  st = State::Waiting;
  Serial.printf("[AM] san sang, RAM trong con %u\n", (unsigned)ESP.getFreeHeap());
  return true;
}
State state() { return st; }
float level() { return lvl; }
int micSpan() { return span; }
bool missed() { return miss; }
}  // namespace voice
