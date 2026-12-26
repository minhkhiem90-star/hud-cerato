// SPDX-License-Identifier: AGPL-3.0-or-later
#include "vml_link.h"
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <atomic>
#include <mutex>
#include <sys/time.h>
#include "mbedtls/md5.h"

namespace vml {
namespace {
// Tren iPhone, app khong liet ke thiet bi phat mot ten co dinh; doi ten trong luc app
// quet thi thiet bi moi hien ra (da ghi nhan voi ten VIETMAP-HUD). Moi ten deu phai chua "HUD".
constexpr const char* NAMES[] = {"VIETMAP-HUD", "HUD-CERATO", "VIETMAP_HUD", "CERATO-HUD"};
constexpr uint32_t NAME_MS = 2000;
// PROTOCOL 2.2.2 (khong co chu S) thi app moi gui anh mui ten.
constexpr char INFO[] = "MODEL:H50,HW:1.0.0,FW:1.0.0,PROTOCOL:2.2.2,OBDV:0_1.0,SID:CERATOHUD001";

std::mutex mtx;
State state;
std::atomic<uint32_t> frameAt{0};
std::atomic<bool> linked{false}, ever{false}, advOk{false};
struct Raw { uint8_t cmd; size_t size; uint32_t at; char hex[25]; };
Raw raws[7];
size_t rawCount = 0;
uint16_t conn = BLE_HS_CONN_HANDLE_NONE;
struct Route {
  NimBLECharacteristic* notify = nullptr;
  bool subscribed = false;
  vmhud::Receiver<8192> rx;
};
Route routes[2];  // 0: dich vu FFF0, 1: dich vu FFFF

bool checksum(const uint8_t* p, size_t n, const uint8_t* uid, uint8_t* out) {
  uint8_t d[16];
  mbedtls_md5_context c;
  mbedtls_md5_init(&c);
  const bool ok = !mbedtls_md5_starts(&c) && !mbedtls_md5_update(&c, p, n) &&
                  !mbedtls_md5_update(&c, uid, 16) && !mbedtls_md5_finish(&c, d);
  mbedtls_md5_free(&c);
  if (ok) vmhud::put32(out, vmhud::be32(d) + vmhud::be32(d + 4) + vmhud::be32(d + 8) + vmhud::be32(d + 12));
  return ok;
}

void sendInfo(const vmhud::Frame& req, Route& r) {
  if (!r.subscribed) return;
  uint8_t out[160];
  const size_t n = vmhud::build(0x0E, (const uint8_t*)INFO, sizeof(INFO) - 1, req.timestamp, out,
                                sizeof out, checksum, req.legacy);
  for (size_t i = 0; i < n; i += 20)
    if (!r.notify->notify(out + i, std::min<size_t>(20, n - i), conn)) return;  // app se hoi lai
  Serial.println("[VML] da gui thong tin HUD");
}

// Mach khong co pin nuoi dong ho: lay gio tu dien thoai, mat ket noi thi tu dem tiep.
void syncClock(uint32_t t) {
  if (!plausibleTime(t)) return;
  const int64_t diff = (int64_t)time(nullptr) - t;
  if (diff > -2 && diff < 2) return;
  const timeval tv{(time_t)t, 0};
  settimeofday(&tv, nullptr);
  Serial.printf("[VML] chinh gio: %u\n", (unsigned)t);
}

void onFrame(const vmhud::Frame& f, void* user) {
  frameAt = millis();
  if (!f.legacy) syncClock(f.timestamp);
  if (f.command == 0x0E) return sendInfo(f, *(Route*)user);
  // Nhat ky goi du lieu goc, de doi chieu khi app hien khac HUD.
  Serial.printf("[VML] cmd=%02X len=%u ", f.command, (unsigned)f.size);
  for (size_t i = 0; i < f.size && i < 48; i++) Serial.printf("%02X", f.payload[i]);
  Serial.println();
  std::lock_guard<std::mutex> g(mtx);
  apply(state, f, millis());
  size_t k = 0;
  while (k < rawCount && raws[k].cmd != f.command) k++;
  if (k == rawCount) {
    if (rawCount == 7) return;
    rawCount++;
  }
  raws[k].cmd = f.command; raws[k].size = f.size; raws[k].at = millis(); raws[k].hex[0] = 0;
  const size_t n = std::min<size_t>(f.size, 12);  // 12 byte cuoi: duoi goi dan duong co toc do
  for (size_t i = 0; i < n; i++) snprintf(raws[k].hex + 2 * i, 3, "%02X", f.payload[f.size - n + i]);
}

struct ServerCb : NimBLEServerCallbacks {
  void onConnect(NimBLEServer* s, NimBLEConnInfo& c) override {
    if (linked) { s->disconnect(c.getConnHandle()); return; }
    conn = c.getConnHandle();
    for (auto& r : routes) { r.subscribed = false; r.rx.reset(); }
    frameAt = millis();
    linked = ever = true;
    Serial.println("[VML] da ket noi");
  }
  void onDisconnect(NimBLEServer*, NimBLEConnInfo& c, int reason) override {
    if (c.getConnHandle() != conn) return;
    linked = false;
    conn = BLE_HS_CONN_HANDLE_NONE;
    {
      std::lock_guard<std::mutex> g(mtx);
      const uint32_t id = state.imageId + 1;
      state = State();
      state.imageId = id;
    }
    Serial.printf("[VML] mat ket noi, ma %d\n", reason);
  }
} serverCb;  // poll() phat lai quang ba

struct NotifyCb : NimBLECharacteristicCallbacks {
  Route& r;
  explicit NotifyCb(Route& x) : r(x) {}
  void onSubscribe(NimBLECharacteristic*, NimBLEConnInfo& c, uint16_t v) override {
    if (c.getConnHandle() == conn) r.subscribed = v & 1;
  }
};
struct WriteCb : NimBLECharacteristicCallbacks {
  Route& r;
  explicit WriteCb(Route& x) : r(x) {}
  void onWrite(NimBLECharacteristic* ch, NimBLEConnInfo& c) override {
    if (c.getConnHandle() != conn) return;
    const std::string v = ch->getValue();
    r.rx.feed((const uint8_t*)v.data(), v.size(), checksum, onFrame, &r);
  }
};
void addService(NimBLEServer* s, Route& r, const char* svc, const char* notify,
                std::initializer_list<const char*> writes) {
  auto* v = s->createService(svc);
  r.notify = v->createCharacteristic(notify, NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
  r.notify->setCallbacks(new NotifyCb(r));
  auto* cb = new WriteCb(r);
  for (auto* w : writes)
    v->createCharacteristic(w, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR)->setCallbacks(cb);
  if (!strcmp(svc, "FFF0"))
    v->createCharacteristic("FFF4", NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY);
  v->start();
}
void advertise(size_t i) {
  auto* adv = NimBLEDevice::getAdvertising();
  adv->stop();
  if (linked) return;
  NimBLEDevice::setDeviceName(NAMES[i]);
  NimBLEAdvertisementData ad;
  ad.setFlags(0x06);
  ad.addServiceUUID(NimBLEUUID("FFF0"));
  ad.addServiceUUID(NimBLEUUID("FFFF"));
  ad.setName(NAMES[i]);
  const bool ok = adv->setAdvertisementData(ad) && adv->start();
  if (linked) adv->stop();  // dien thoai vua noi xen vao giua
  if (ok != advOk) Serial.printf("[VML] phat Bluetooth: %s\n", ok ? "OK" : "LOI");
  advOk = ok;
}
}  // namespace

void begin() {
  NimBLEDevice::init(NAMES[0]);
  auto* s = NimBLEDevice::createServer();
  s->setCallbacks(&serverCb, false);
  s->advertiseOnDisconnect(false);
  addService(s, routes[0], "FFF0", "FFF1", {"FFF2", "FFF3"});
  addService(s, routes[1], "FFFF", "1234", {"9ABC"});
  auto* adv = NimBLEDevice::getAdvertising();
  adv->enableScanResponse(false);
  adv->setMinInterval(32);  // 20-30 ms, de dien thoai bat duoc nhanh
  adv->setMaxInterval(48);
  advertise(0);
}

void poll() {
  static uint32_t last = 0;
  static size_t i = 0;
  if (linked || millis() - last < NAME_MS) return;
  last = millis();
  i = (i + 1) % (sizeof(NAMES) / sizeof(NAMES[0]));
  advertise(i);
}
bool receiving() { return linked && millis() - frameAt < STALE_MS; }
bool advertising() { return advOk; }
bool connected() { return linked; }
bool everConnected() { return ever; }
std::string diagnostics() {
  std::lock_guard<std::mutex> g(mtx);
  char line[64];
  // lo..hi giu lai sau khi xe da dung, de do xong moi xem
  snprintf(line, sizeof line, "C %d  gh %d\n", state.odo.kmh(), state.limit);
  std::string out = line;
  for (auto* x : {&state.beat, &state.gps}) {
    snprintf(line, sizeof line, "%s %d (%d..%d)  ", x == &state.beat ? "A" : "B", x->v, x->hi < 0 ? -1 : x->lo, x->hi);
    out += line;
  }
  out += "\n";
  for (size_t i = 0; i < rawCount; i++) {
    snprintf(line, sizeof line, "%02X/%u %s %us\n", raws[i].cmd, (unsigned)raws[i].size, raws[i].hex,
             (unsigned)((millis() - raws[i].at) / 1000));
    out += line;
  }
  return out;
}
State snapshot(uint32_t known) {
  std::lock_guard<std::mutex> g(mtx);
  state.expire(millis());
  State s;
  s.beat = state.beat; s.gps = state.gps; s.odo = state.odo; s.limit = state.limit; s.guiding = state.guiding;
  s.distance = state.distance; s.road = state.road; s.imageId = state.imageId;
  if (state.imageId != known) s.image = state.image;
  return s;
}
}  // namespace vml
