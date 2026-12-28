# Tự làm màn hình HUD hắt kính cho ô tô

Màn hình nhỏ đặt trên taplo, hắt lên kính lái **mũi tên chỉ đường, khoảng cách tới chỗ rẽ, tên đường, tốc độ và tốc độ cho phép**, lấy từ app VietMap Live trên iPhone qua Bluetooth. Không phải hàn, không phải đấu dây vào xe, không cần biết lập trình.

**Hình thật trên kính lái**, quay trong hầm xe, chưa dán phim HUD nên còn bóng đôi:

![Màn hình chào hắt trên kính lái](images/man-hinh-chao.gif)

<img src="images/anh-that.jpg" alt="Ba màn hình thật trên kính: đồng hồ khi chờ kết nối, màn hình chào, và biển tốc độ khi chưa dẫn đường" width="480">

*Từ trên xuống: đang chờ kết nối, màn hình chào, đã nối nhưng chưa dẫn đường (tốc độ hiện `--`).*

**Khi đang dẫn đường** (hình mô phỏng):

![Màn hình chỉ đường](images/chi-duong.png)

*Ban ngày nắng gắt hình sẽ mờ hơn nhiều.*

**Các bước:** [1. Mua đồ](#1-mua-đồ) → [2. Nạp phần mềm](#2-nạp-phần-mềm) → [3. Nối iPhone](#3-nối-iphone) → [4. Lắp lên xe](#4-lắp-lên-xe) → [5. Sử dụng](#5-sử-dụng) → [Gặp lỗi](#gặp-lỗi)

> **Đọc trước khi mua**
> - **Chỉ dùng được với iPhone**, không dùng được với Android.
> - Cần app **VietMap Live** có mục **Cài đặt > HUD**. Hãy mở app xem có mục này chưa rồi mới mua mạch.
> - Đây là đồ tự làm, đang thử nghiệm. Bản 8 đã chạy thử trên một xe thật (chỉ đường, biển tốc độ, tốc độ), chưa thử trên nhiều xe. Luôn lấy đồng hồ của xe làm chuẩn.

## 1. Mua đồ

### Bắt buộc
| Món | Chọn loại nào | Để làm gì |
|---|---|---|
| **Mạch màn hình ES3C28P** | Màn 2.8 inch, chip ESP32-S3, **có cảm ứng**. Tìm đúng mã `ES3C28P` | Chính là chiếc HUD |
| **Cáp USB-C** | Loại **truyền được dữ liệu**, dài khoảng 1,5-2 m để đi dây trên xe | Nạp phần mềm và cấp điện |
| **Nguồn USB 5V trên xe** | Cổng USB của xe hoặc tẩu sạc | Cấp điện |
| **Miếng dán chống trượt hoặc keo 2 mặt chịu nhiệt** | | Giữ mạch trên taplo |

**Dễ mua nhầm:** mã `ES3N28P` là bản **không có cảm ứng**. Các mạch ESP32 2.8 inch khác (ví dụ `ESP32-2432S028`) nhìn giống nhưng **không chạy được** phần mềm này.

### Nên có
| Món | Để làm gì |
|---|---|
| **Phim HUD dán kính** | Hình rõ hơn và đỡ bị bóng đôi, nhất là ban ngày |
| **Miếng kê nhỏ** (cao su, mút) | Chỉnh độ nghiêng để số hiện đúng tầm mắt |

Loa **không cần** cho phần chỉ đường, chỉ dùng cho phần thử giọng nói. Đầu đọc **OBD2 không cần**, vì phần mềm chưa dùng tới.

Để nạp phần mềm, cần thêm một **máy tính** có Chrome hoặc Edge. Điện thoại không nạp được.

## 2. Nạp phần mềm

Chỉ làm một lần, trên bàn, trước khi lắp lên xe.

1. **[Tải file hud-vietmap.bin](https://github.com/minhkhiem90-star/hud-cerato/raw/main/firmware/hud-vietmap.bin)** về máy tính.
2. Cắm mạch vào máy tính bằng cáp USB-C.
3. Mở **https://espressif.github.io/esptool-js/** bằng Chrome hoặc Edge.
4. Ở phần **Program**, bấm **Connect**, chọn cổng của mạch (thường có chữ *USB JTAG* hoặc *COM*).
5. Ô **Flash Address**: xóa số có sẵn, gõ `0x0`
6. Bấm **Choose File**, chọn file vừa tải.
7. Bấm **Program**, chờ chạy tới 100%. Không rút cáp giữa chừng.
8. Bấm nút **RESET** trên mạch.

**Làm đúng thì:** màn hình sáng lên, chạy số giả lập và có chữ **DEMO**. Chữ bị ngược là **bình thường**, vì hình dùng để hắt lên kính.

## 3. Nối iPhone

1. Bật Bluetooth trên iPhone. **Không** ghép đôi trong phần Cài đặt Bluetooth.
2. Mở **VietMap Live > Cài đặt > HUD > Kết nối thiết bị**.
3. Chọn thiết bị có chữ **HUD** (ví dụ `VIETMAP-HUD`, `HUD-CERATO`). Chưa thấy thì bấm **Thử lại**.
4. Nếu app báo không đọc được OBD và sẽ dùng tốc độ GPS, bấm **Đồng ý**.
5. Chọn điểm đến và bắt đầu dẫn đường.

**Làm đúng thì:** màn hình chào chạy khoảng 2 giây, sau đó hiện mũi tên và khoảng cách như trong app.

## 4. Lắp lên xe

![Sơ đồ lắp trên xe](images/lap-tren-xe.png)

1. **Đỗ xe** ở chỗ an toàn. Làm buổi tối hoặc trong hầm xe để dễ thấy hình.
2. Đặt mạch **nằm ngửa** trên taplo, trước cụm đồng hồ, màn hình hướng lên kính.
3. Ngồi vào ghế lái, xê dịch và kê nghiêng mạch đến khi số hiện rõ, nằm **thấp dưới tầm nhìn đường**.
4. Nếu dùng phim HUD, đánh dấu chỗ số hiện lên rồi dán phim vào **mặt trong** kính lái, đúng chỗ đó.
5. Dán cố định mạch, đi dây USB theo khe taplo tới cổng nguồn.

**An toàn**
- Không đặt mạch hoặc đi dây ở **chỗ túi khí bung ra**, và không để dây vướng vô lăng, bàn đạp.
- Không để hình che tầm nhìn đường. Chỉnh mọi thứ khi xe đã đỗ.
- Trời nắng, taplo rất nóng. Nên **cất mạch khi đỗ lâu ngoài nắng**, nhất là nếu có gắn pin.

## 5. Sử dụng

Mỗi lần lên xe: cấp điện cho mạch, mở VietMap Live. Nếu HUD cứ hiện `Đang chờ VietMap Live`, vào lại **Cài đặt > HUD** trong app để nối.

### Tự mở VietMap Live khi lên xe
iPhone có thể tự nối HUD khi VietMap Live chạy nền, nhưng app có thể chưa lấy GPS, nên có biển tốc độ mà tốc độ là `--`. Tốc độ do app gửi, mạch không tự đo được. Chỉnh trên iPhone một lần:

1. Trong phần **Cài đặt** của VietMap Live trên iPhone: **Vị trí** chọn **Luôn luôn**, bật **Vị trí chính xác** và **Làm mới ứng dụng trong nền**.
2. Đừng vuốt tắt hẳn VietMap Live.
3. Mở app **Phím tắt > Tự động hóa**, tạo mới, chọn **CarPlay** (khi kết nối) hoặc **Bluetooth** (chọn Bluetooth của xe), chọn **Chạy ngay**, rồi thêm hành động **Mở ứng dụng > VietMap Live**. iPhone cần đang mở khóa lúc đó. Không chọn được HUD ở đây, vì HUD không ghép đôi trong Cài đặt Bluetooth.

### Thao tác
| Thao tác (khi đã đỗ xe) | Tác dụng |
|---|---|
| Bấm nút **BOOT**, hoặc chạm một nửa màn hình | Đổi giao diện 1, 2, 3, 4 (**số 4** là giao diện chỉ đường) |
| Chạm nửa màn hình còn lại | Lật chữ xuôi hoặc ngược |
| Giữ nút **BOOT** 2 giây | Bật hoặc tắt màn hình kiểm tra dữ liệu |

- **Vượt tốc độ cho phép:** số tốc độ đổi màu cam và biển đỏ nhấp nháy.
- **Không dẫn đường:** hiện ngày giờ thay cho mũi tên.
- **Tốc độ** có thể chậm hơn đồng hồ xe khoảng 2 giây và lệch vài km/h. Đừng dựa vào nó để chạy sát giới hạn.

![Ba giao diện còn lại](images/3-lua-chon.png)

*Vòng tua, nhiệt độ nước và ắc quy sẽ hiện `--`, vì phần mềm chưa đọc OBD2.*

## Gặp lỗi

| Hiện tượng | Cách xử lý |
|---|---|
| Bấm Connect không thấy cổng | Đổi cáp khác (nhiều cáp chỉ sạc). Vẫn không được: giữ **BOOT**, bấm **RESET** một cái, thả **BOOT**, rồi bấm Connect lại |
| Nạp xong màn hình không lên | Bấm **RESET**. Kiểm tra đã gõ đúng `0x0` và đúng mạch **ES3C28P**, rồi nạp lại |
| App không thấy thiết bị HUD | Chờ vài giây rồi bấm **Thử lại**. Kiểm tra mạch chưa nối với iPhone khác |
| Trên kính chữ bị ngược | Chạm một nửa màn hình để lật. Nếu giao diện đổi thay vì lật thì chạm nửa kia |
| Không thấy mũi tên | Bấm **BOOT** tới khi về giao diện 4, và kiểm tra app đang dẫn đường |
| Có biển tốc độ nhưng tốc độ là `--`, mở VietMap Live lên mới chạy, hoặc HUD nhắc `Mở VietMap để có tốc độ` | Mở app lên. Để khỏi phải mở tay, xem [Tự mở VietMap Live khi lên xe](#tự-mở-vietmap-live-khi-lên-xe) |
| Tốc độ hiện `--` | Thường gặp khi chưa dẫn đường. Hãy bật dẫn đường. Ngay sau khi đổi tuyến, `--` hiện vài giây là bình thường |
| Hình mờ, có bóng đôi | Dán phim HUD. Nắng gắt vẫn có thể mờ, do độ sáng của màn hình có hạn |

Vẫn lỗi: đỗ xe, giữ VietMap Live đang mở, giữ **BOOT** 2 giây rồi chụp màn hình kiểm tra gửi cho người chia sẻ link này. Ảnh có thể chứa một phần dữ liệu dẫn đường.

## Thông tin thêm
- Sửa mã, biên dịch, phần thử giọng nói: xem [KY-THUAT.md](KY-THUAT.md).
- Mã nguồn theo giấy phép AGPL-3.0 (xem [LICENSE](LICENSE)), dùng giao thức và một phần mã từ [mzd-vietnav-hud](https://github.com/dangkhoa116/mzd-vietnav-hud). Từ đánh thức trong `models/` theo giấy phép riêng của Espressif.
- Đây **không phải** sản phẩm của VIETMAP.
