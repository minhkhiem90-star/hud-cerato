# Ghi chú kỹ thuật

Dành cho người muốn sửa mã hoặc tìm lỗi sâu. Chỉ muốn làm và lắp thì xem [README.md](README.md).

## Biên dịch
Cài [PlatformIO](https://platformio.org/), cắm mạch rồi chạy `pio run -t upload` trong thư mục này.
`firmware/hud-vietmap.bin` là bản gộp đủ bootloader, bảng phân vùng, chương trình và từ đánh thức, nạp ở `0x0`.

## Dữ liệu từ VietMap Live
Nếu số hiện sai, mở cổng Serial 115200: các dòng `[VML]` ghi nguyên gói dữ liệu app gửi (có tên đường anh đi).

Mạch đổi tên Bluetooth mỗi 2 giây vì app không liệt kê thiết bị phát một tên cố định.
Android không dùng được: theo tài liệu tham khảo, app Android tìm HUD bằng Bluetooth Classic, ESP32-S3 không có.
Chưa đọc OBD2, nên vòng tua, nhiệt độ nước và ắc quy hiện `--`.

## Điều khiển
- Nút BOOT, hoặc chạm một nửa màn hình: đổi giao diện 1, 2, 3, 4
- Chạm nửa còn lại: bật/tắt lật gương (mặc định đang bật, nên nhìn thẳng sẽ thấy chữ ngược)

Lựa chọn được lưu lại khi tắt điện.

Khi không dẫn đường, giao diện 4 hiện ngày giờ thay cho mũi tên. Vượt tốc độ cho phép thì số tốc độ đổi màu cam và biển đỏ nhấp nháy.

Giữ nút **BOOT** 2 giây để bật/tắt màn hình kiểm tra: `A` = tốc độ trong gói nhịp, `B` = tốc độ ở gói dẫn đường, trong ngoặc là số thấp nhất..cao nhất từ lúc bật máy, `C` = tốc độ tự tính, `gh` = giới hạn; dưới là 12 byte cuối của từng lệnh app gửi.
Tốc độ khác 0 mà đứng im quá lâu (gói dẫn đường 10 giây, gói nhịp 30 giây) thì coi là số kẹt, vì app có lúc gửi mãi một số cũ.
Khi đó, nếu đang dẫn đường, mạch tự tính tốc độ từ quãng đường còn lại (chậm khoảng 2 giây, có thể lệch vài km/h; ngay sau khi đổi tuyến hiện `--` vài giây). Không dẫn đường thì hiện `--`.
Sau 10 giây liền không có tốc độ dù vẫn nhận gói từ app, HUD nhắc `Mở VietMap để có tốc độ`.

## Gọi bằng giọng nói
Không cần chạm. Nói **"Hi ESP"** ("hai, i ét pi"), nghe tiếng tút rồi nói tiếp. Ngừng khoảng 1 giây thì mạch phát lại câu vừa nghe.
Đây mới là bản thử micro và loa, chưa nối AI. Từ đánh thức nhận ngay trên mạch, không cần mạng và không gửi âm thanh đi đâu.
Trạng thái hiện ở dải nhỏ trên cùng, không che tốc độ.

- Có tiếng tút nhưng không nghe lại giọng: tiếng thu quá nhỏ hoặc quá ồn.
- Gọi mà không có tiếng tút: giữ BOOT 2 giây, xem dòng `MIC`. Số tăng khi nói là micro chạy.
- `Lỗi âm thanh` lúc mới bật: không mở được phần âm thanh, HUD vẫn chạy.

Chân: MCLK 4, BCLK 5, WS 7, loa 8, micro 6, ampli 1 (mức thấp = bật), ES8311 ở I2C 0x18.
Từ đánh thức `models/wakeword.bin` lấy từ ESP-SR của Espressif (`tools/make_wakeword.py`), theo giấy phép riêng của Espressif, chỉ dùng trên chip của họ.

**Chưa thử trên mạch thật:** máy ảo không chạy được phần nhận "Hi ESP". Phần nghe, ngắt câu và phát lại đã thử trên máy ảo.

## Sửa giao diện
Phần vẽ nằm ở `src/hud_ui.h`. `tools/preview.cpp` dùng cùng mã đó để xuất ảnh trên máy tính
(biên dịch với LovyanGFX, `-DLGFX_SDL` và SDL2), rồi `tools/make_mockups.py <thư mục ảnh>` tạo hình minh họa.

Font: Barlow Condensed, giấy phép OFL (`tools/BarlowCondensed-OFL.txt`).

## Kiểm thử
`tests/test_vml.cpp` (biên dịch như `tools/preview.cpp`, thêm `-lcrypto`; đối số là thư mục có `dark.jpg`, `light.jpg`, rồi `tests/arrows`).
`tests/test_voice.cpp`: phần tính toán âm thanh, chỉ cần `g++ -std=c++17`.

## Giấy phép
AGPL-3.0 (xem `LICENSE`), vì dùng `src/hud_codec.h` và giao thức từ
<https://github.com/dangkhoa116/mzd-vietnav-hud>. Đây không phải sản phẩm của VIETMAP.
