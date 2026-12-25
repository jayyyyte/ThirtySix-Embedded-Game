# Đấu thử trên MB1075

**Chỉ áp dụng sau khi đối chiếu revision của kit, chiều P1/P2 và thông số module.** Sơ đồ bên dưới dựa trên MB1075 E-01. PC6/P1-57 đang xuất HSYNC cho LCD. Đấu SIG vào **PC8/P1-55**. Không dùng PC6 kể cả lúc màn hình đang trống.

| Chức năng | MCU | Chân header | Kiểu |
|---|---|---|---|
| Left | PE2 | P1-15 | Input pull-up |
| Right | PE3 | P1-16 | Input pull-up |
| Rotate | PE4 | P1-13 | Input pull-up |
| Down | PE5 | P1-14 | Input pull-up |
| Drop | PE6 | P1-11 | Input pull-up |
| USER | PA0 | B1 có sẵn | BSP BUTTON_KEY, nhấn mức 1 |
| Buzzer SIG | PC8 | P1-55 | AF2 TIM3_CH3, pull-down, active high |
| Buzzer VCC | 3V | P2-1 hoặc P2-2 trên E-01 | Đo và đối chiếu trước khi dùng |
| Mass chung | GND | P1-63 hoặc P1-64 trên E-01 | Chung mass nút và module |

### Sơ đồ nguyên lý

```text
  STM32F429I-DISC1                        Breadboard
  P1-15  PE2  ──────[ Left   NO ]────┐
  P1-16  PE3  ──────[ Right  NO ]────┤
  P1-13  PE4  ──────[ Rotate NO ]────┤
  P1-14  PE5  ──────[ Down   NO ]────┤
  P1-11  PE6  ──────[ Drop   NO ]────┤
  P1-63  GND  ───────────────────────┴──── GND ┐
  P1-55  PC8  ──────────────────────────── SIG ├─ Module buzzer thụ động
  P2-1   3V   ── sau khi đo nguồn ──────── VCC ┘  có transistor
```

NO là tiếp điểm thường hở. Dùng đồng hồ tìm hai chân chỉ thông khi nhấn. Nối nút qua rãnh breadboard, không mắc hai chân luôn thông. Nút thả đọc 1, nhấn đọc 0. Pull-up nội và debounce phần mềm đủ cho thử nghiệm đầu.

1. Ngắt nguồn khi đổi dây. Để trống header, kiểm tra mã MB1075, revision và cổng ST-LINK. Cấp điện qua USB dữ liệu, kiểm tra menu/LED rồi đo 3V so với GND. Không dùng 5V ở P1-1/2.
2. Ngắt nguồn. Gắn từng nút, đọc GPIOE IDR bit 2–6 và PA0. Giữ SWD, tắt trace song song trên PE2–6. PC8 không dùng SDIO hay TIM8. LCD dùng PC6, PC7, PC10. SDRAM dùng PE0, PE1 và PE7–15.
3. Đo xung PC8 không tải. Xác nhận nghỉ mức thấp. Chỉ nối module khi tài liệu của nó cho phép điện áp đo được, dòng tải nằm trong ngân sách nguồn kit và SIG mức cao kích hoạt. Ký hiệu 3V trên sơ đồ chưa đảm bảo đúng 3,3 V. Không cấp dòng cho còi trực tiếp từ GPIO. Nếu module active low, cần sửa cực tính, pull và mức nghỉ trước khi nối.
4. Chuẩn bị 5 nút và 1 dự phòng, module trên, dây Dupont theo kiểu header, breadboard, đồng hồ, cáp Mini-B truyền dữ liệu và kit có ST-LINK. Danh mục đầy đủ ở mục 4 của AGENTS.md.

### Căn cứ

- [UM1670 của ST, bảng 7](https://www.st.com/resource/en/user_manual/dm00093903-discovery-kit-with-stm32f429zi-mcu-stmicroelectronics.pdf#page=26) và bản Rev 5 tại máy trang 24–26. MB1075 E-01, sheet 2/8 cho số chân nguồn và P1/P2, sheet 3/8 cho MCU.
- [Datasheet STM32F429ZI của ST](https://www.st.com/resource/en/datasheet/stm32f429zi.pdf#page=65), bảng alternate function của bản DocID024030 Rev 10 tại máy, trang 78. PC8 hỗ trợ AF2 TIM3_CH3.
- Đối chiếu hàm BSP_LCD_MspInit và BSP_SDRAM_MspInit trong CubeF4 1.28.3. Bảng này thay đề xuất PC6 ở AGENTS.md. Chưa có kết quả đo điện trên kit.
