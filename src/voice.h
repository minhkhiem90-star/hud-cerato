// SPDX-License-Identifier: AGPL-3.0-or-later
// Goi bang giong noi, khong can cham: noi "Hi ESP", nghe tieng tut thi noi tiep.
// Hien moi phat lai cau vua nghe, de thu micro va loa. Nhan tu danh thuc ngay tren mach.
#pragma once
#include "voice_dsp.h"

namespace voice {
enum class State { Off, Waiting, Listening, Playing };

bool begin();    // goi sau tft.init(), vi dung chung I2C voi cam ung
State state();   // Off = phan am thanh khong chay
float level();   // 0..1, do lon tieng dang nghe
int micSpan();   // bien do micro gan nhat, cho man hinh kiem tra
bool missed();   // lan goi gan nhat khong nghe thay cau nao
}  // namespace voice
