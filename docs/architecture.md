# Kiến trúc 0.3.0

## Luồng điều khiển

```text
BOOT ── init OK ──► MENU ── USER ──► PLAYING ◄── USER ──► PAUSED
                                      │   ▲
                        spawn bị chặn │   │ USER
                                      ▼   │
                                    GAME_OVER
Lỗi thiết yếu ──► GAME_ERROR ── kiểm tra nguyên nhân và reset
```

- Firmware/Core/main.c chạy HAL_Init qua board_init, gọi app_init một lần, nhận tick từ SysTick. Vòng lặp chạy ở foreground rồi chờ ngắt bằng WFI. BSP có thời gian chờ lúc khởi tạo. Không vẽ hoặc phát hiệu ứng trong ISR.
- Services/app.c lấy mẫu GPIO mỗi 5 ms, cập nhật game, chuyển hiệu ứng sang buzzer, sau đó so sánh và vẽ. Input/buttons.c xác nhận 25 ms ổn định, lặp trái/phải sau 250 ms rồi mỗi 90 ms. Hai hướng cùng giữ triệt tiêu nhau. Rotate, Drop và USER chỉ phát ở cạnh nhấn đã lọc. Đổi trạng thái chặn các nút đang giữ đến lúc thả. USER có ưu tiên cao nhất. Drop khóa ngay, không xử lý dịch/xoay hay rơi bù cho khối mới.
- Game/game.h công bố GameState, Action, Effect, Fault. game_snapshot trả con trỏ chỉ đọc đến trạng thái hiện tại, có giá trị đến lần cập nhật sau. Game và driver giao tiếp qua RandomSource, ReadPins, PwmWrite và con trỏ pixel. Tất cả bộ đệm có kích thước cố định.
- Dùng hiệu uint32_t qua lúc tick tràn, giới hạn bù 4 bước và kết thúc ngay khi khóa. Đổi tốc độ bỏ phần tích lũy cũ. Pause và Resume xóa tích lũy, dừng PWM. Drop khi tạm dừng hoặc USER khi thua khởi tạo ván mới, chỉ giữ best của phiên và nguồn RNG. Không ghi Flash.

## Từ khối rơi đến điểm

Board lưu 16 hàng × 11 cột, 0 là trống, 1–9 là màu. Piece tách khỏi Board. Hình được căn giữa theo chiều rộng. Xoay (x,y) thành (−y,x), trừ min từng trục rồi thử tất cả tọa độ có dấu trước khi nhận. Không dịch bù ở tường.

Khi khóa, circuit.c quét từ đáy lên. Hàng đủ 11 ô được lưu vào mặt nạ chớp và bỏ qua. Mỗi hàng khác được chép nguyên vẹn xuống vị trí ghi kế tiếp. Cuối cùng xóa các hàng trống ở đầu bàn. Khoảng trống và thứ tự các hàng được giữ nguyên. Mỗi lần khóa chỉ cần quét 176 ô.

Mỗi hàng cộng 110 điểm. Level bằng 1 + số hàng đã xóa chia nguyên cho 3. Chu kỳ 750 ms giảm 50 ms mỗi cấp, chặn ở 150 ms trước phép trừ. Giữ Down dùng 65 ms.

## Ngoại vi và hiển thị

- STM32 dùng HSI 16 MHz với PLL M=16, N=336, P=2, Q=7. Theo cấu hình, SYSCLK/HCLK 168 MHz, APB1 42 MHz, APB2 84 MHz, RNG nhận 48 MHz từ PLLQ. Tránh phụ thuộc cầu nối HSE giữa X3 và MCO. Đây là giá trị tính toán. BSP cấu hình PLLSAI cho LTDC với đầu vào 1 MHz, N=192, R=4, chia tiếp 8 để được 6 MHz.
- Board chỉ gọi HAL_RNG_GenerateRandomNumber. HAL 1.28.3 của gói CubeF4 dùng ngưỡng timeout 2 ms, kiểm tra khi hiệu tick lớn hơn ngưỡng. Mỗi lần đọc kiểm tra status, ErrorCode và bit lỗi clock/seed. Services/random.c loại 16 giá trị từ 0xFFFFFFF0 trở lên. Lấy phần dư của 4.294.967.280 giá trị còn lại khi chia cho 60. Số phần dành cho Basic, Standard, Advanced lần lượt là 30/21/9 ở cấp 1–3, 21/27/12 ở cấp 4–6 và 15/27/18 từ cấp 7. Mỗi khoảng chia hết cho 3 nên lấy phần dư theo 3 để chọn đều trong nhóm. Tối đa 8 lần rút, lỗi HAL dừng ngay. Host dùng seed 4910 và test có thể tiêm lỗi.
- TIM3 có clock 84 MHz, prescaler 83 tạo tick 1 MHz. ARR bằng phần nguyên 1.000.000 / Hz trừ 1, CCR3 xấp xỉ 50%. LOCK 1.050 Hz trong 40 ms, CIRCUIT 2.400 Hz trong 125 ms, END_GAME 440 Hz trong 280 ms. Hiệu ứng mới thay hiệu ứng cũ, ưu tiên kết thúc rồi đến xóa hàng rồi đến khóa. Hết hạn hoặc pause/reset dừng kênh. PC chỉ ghi nhận lệnh PWM trong test.
- BSP_LCD_Init sở hữu ILI9341 qua SPI5, LTDC, FMC và SDRAM bank 2. Không gọi BSP_SDRAM_Init lần nữa. SDCLK 84 MHz, cập nhật refresh thành 1292 theo 84 MHz × 64 ms / 4096 − 20, làm tròn xuống. Kiểm tra 1 KiB sau framebuffer rồi ghi/đọc mẫu toàn vùng trước khi bật layer 1 (LTDC_Layer2). ARGB8888, 960 byte/hàng, 307.200 byte từ 0xD0000000 đến 0xD004AFFF. Scratch từ 0xD004B000 đến 0xD004B3FF. Linker đặt dữ liệu ứng dụng và stack trong SRAM nội. BSP không đọc được ID panel trên kit, cần quan sát thực tế.
- Display/display.c vẽ giao diện FLUX bằng font bitmap. Các đường biên lưới từ (8,46) tới (162,270), cách nhau 14 px. Cột bên phải có tâm x = 204. Khi chơi, chỉ cập nhật các ô và vùng thông tin thay đổi. Hàng đầy chớp 115 ms. Khi đổi màn hình thì vẽ toàn bộ. Một buffer không đồng bộ VSync có thể xé hình, cần thử trên LCD. app.screen.frames đếm lần có vẽ, không phải tốc độ quét panel.
- Khi bắt đầu, game rút khối hiện tại và khối kế tiếp. Mỗi lần sinh thành công dùng khối đã xem trước rồi rút thêm một khối. Khi đạt 9 hoặc 18 hàng đã xóa, giữ khối đã báo trước và dùng tỷ lệ mới cho lần rút kế tiếp. Chơi lại rút cả hai khối theo cấp 1. Renderer không gọi RNG. Ghost và Drop cùng gọi landing trên bản sao của khối. Vẽ Ghost trước khối thật để giữ viền sáng khi hai hình chồng nhau.
