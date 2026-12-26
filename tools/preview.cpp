// Xuat anh giao dien ra PNG bang dung ma ve cua firmware (xem README).
#include "../src/hud_ui.h"
#include <cstdlib>
int main() {
  lgfx::LGFX_Sprite c;
  c.setColorDepth(16);
  if (!c.createSprite(hud::W, hud::H)) return 1;
  hud::begin();
  const HudData cases[] = {{68, 2150, 90, 14.2f, 80, false, Turn::Right, 300, "Võ Nguyên Giáp"},
                           {108, 5800, 112, 11.8f, 100, true, Turn::Left, 1200, "Phạm Văn Đồng"},
                           {0, 750, 45, 13.9f, 50, true, Turn::UTurn, 50, "Nguyễn Hữu Thọ"}};
  for (int k = 0; k < 3; k++)
    for (int s = 0; s < hud::STYLES; s++) {
      hud::draw(c, s, cases[k]);
      size_t n = 0;
      void* p = c.createPng(&n, 0, 0, hud::W, hud::H);
      char f[64];
      snprintf(f, sizeof f, "ui%d_case%d.png", s + 1, k + 1);
      FILE* o = fopen(f, "wb");
      if (!p || !o) return 1;
      fwrite(p, 1, n, o);
      fclose(o);
      free(p);
    }
}
