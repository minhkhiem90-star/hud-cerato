// SPDX-License-Identifier: AGPL-3.0-or-later
// Ket noi BLE voi VietMap Live tren iPhone. Giao thuc: github.com/dangkhoa116/mzd-vietnav-hud
#pragma once
#include "vml_state.h"
namespace vml {
void begin();
void poll();         // goi trong loop(): doi ten quang ba khi chua noi
bool receiving();    // dang noi va co goi du lieu trong 5 giay gan day
bool advertising();  // false = Bluetooth khong phat duoc
bool connected();
bool everConnected();
std::string diagnostics();  // du lieu goc gan nhat cua tung lenh, moi lenh mot dong
State snapshot(uint32_t knownImageId);  // image chi duoc dien khi imageId khac knownImageId
}
