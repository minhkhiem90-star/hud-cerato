// Cau hinh man hinh + cam ung cua mach ES3C28P (LCDwiki 2.8", ESP32-S3)
#pragma once
#include <LovyanGFX.hpp>

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9341 panel_;
  lgfx::Bus_SPI bus_;
  lgfx::Light_PWM light_;
  lgfx::Touch_FT5x06 touch_;  // FT6336G dung chung tap thanh ghi

 public:
  LGFX() {
    auto b = bus_.config();
    b.spi_host = SPI2_HOST;
    b.freq_write = 40000000;
    b.freq_read = 16000000;
    b.dma_channel = SPI_DMA_CH_AUTO;
    b.pin_sclk = 12;
    b.pin_mosi = 11;
    b.pin_miso = 13;
    b.pin_dc = 46;
    bus_.config(b);
    panel_.setBus(&bus_);

    auto p = panel_.config();
    p.pin_cs = 10;
    p.pin_rst = -1;  // noi chung voi EN
    p.panel_width = 240;
    p.panel_height = 320;
    p.invert = true;  // tam nen IPS
    p.bus_shared = false;
    panel_.config(p);

    auto l = light_.config();
    l.pin_bl = 45;
    l.freq = 44100;
    l.pwm_channel = 7;
    light_.config(l);
    panel_.setLight(&light_);

    auto t = touch_.config();
    t.x_min = 0; t.x_max = 239;
    t.y_min = 0; t.y_max = 319;
    t.pin_int = 17;
    t.pin_rst = 18;
    t.bus_shared = false;
    t.i2c_port = 1;
    t.i2c_addr = 0x38;
    t.pin_sda = 16;
    t.pin_scl = 15;
    t.freq = 400000;
    touch_.config(t);
    panel_.setTouch(&touch_);
    setPanel(&panel_);
  }
};
