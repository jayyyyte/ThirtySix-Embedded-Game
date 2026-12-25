# ThirtySix · Game xếp khối trên STM32

Đồ án cuối kỳ môn **Embedded Systems 2026.1**. Nhóm đăng ký đề tài số 7 **Tetris** và dự kiến phát triển game trên kit STM32F429I Discovery.

**Trạng thái** — Đang thiết kế. Nhóm đề xuất biến thể *Mạch Rơi*, trong đó người chơi xếp các khối để tạo đường dẫn nối hai cạnh bàn chơi. Luật ghi điểm này cần được giảng viên xác nhận.

## Tính năng dự kiến

- Điều khiển bằng 5 nút vật lý để di chuyển trái, phải, xoay, tăng tốc và thả nhanh.
- Dùng nút USER trên kit để bắt đầu, tạm dừng, tiếp tục hoặc chơi lại.
- Sinh khối ngẫu nhiên bằng bộ RNG phần cứng của STM32.
- Hiển thị bàn chơi, điểm và cấp độ trên LCD 240 × 320 tích hợp.
- Phát hiệu ứng âm thanh qua buzzer điều khiển bằng PWM.

## Thiết bị và công cụ

- **Phần cứng** — STM32F429I Discovery, cáp USB Mini-B truyền dữ liệu, 5 nút nhấn, module buzzer thụ động 3,3 V, breadboard và dây nối.
- **Phần mềm** — C, STM32CubeIDE, STM32CubeMX và STM32CubeF4 HAL/BSP.

## Thành viên

| Thành viên | Phụ trách |
|---|---|
| Chu Tuấn Linh (trưởng nhóm) | Logic trò chơi, RNG, tích hợp và kiểm thử trên PC |
| Nguyễn Đức Hoàng | Mạch điều khiển, cấu hình kit, LCD, nút bấm và âm thanh |

Xem [AGENTS.md](./AGENTS.md) để tra sơ đồ chân dự kiến, kế hoạch triển khai và các ca kiểm thử.
