# ThirtySix · Game Tetris trên STM32

**Bản 0.1.0** chơi được trên Windows. Đã build ARM Debug và Release bằng CMake và CubeIDE. Chưa nạp firmware hay đo trên kit. Xem [kết quả kiểm thử](docs/test_results.md).

![Menu](docs/menu.png) ![Chuẩn bị nối mạch](docs/before.png) ![Xóa 20 ô](docs/link.png)

Các ảnh lấy từ framebuffer của bài kiểm thử PC. Đưa khối viền trắng xuống để nối thanh xanh bên trái với thanh vàng bên phải. Các ô đã khóa dẫn điện theo bốn hướng, kể cả ô khác màu. Khi nối được hai mép, toàn bộ cụm và các nhánh biến mất. Mỗi cột dồn xuống rồi bàn được quét lại. Điểm mỗi đợt bằng 10 × số ô × thứ tự đợt trong lần khóa. Cứ ba mạch tăng một cấp. Nếu không còn chỗ sinh khối thì hết ván.

## Chạy ngay trên Windows

Từ thư mục gốc sau khi clone, dùng GCC UCRT64, CMake và Ninja. Script [build.ps1](build.ps1) tự tìm công cụ trong PATH và một số vị trí cài đặt phổ biến. Cách chỉ định đường dẫn khác ở [hướng dẫn thiết lập](docs/setup.md).

```powershell
powershell -NoProfile -File .\build.ps1
.\build\host\MachRoi.exe
```

| Thao tác | Trên PC | Trên kit |
|---|---|---|
| Bắt đầu, tạm dừng, tiếp tục, chơi lại | Enter | USER |
| Dịch trái, phải | ← và → | PE2 và PE3 |
| Xoay thuận 90° | ↑ | PE4 |
| Rơi nhanh | Giữ ↓ | Giữ PE5 |
| Thả và khóa | Space | PE6 |

Thử ngay sau khi mở ứng dụng. Nhấn Enter, dịch lần lượt **trái 4, trái 2, phải 4, phải 1** cho bốn khối liên tiếp, nhấn Space sau mỗi khối. Kết quả là 1 mạch, 200 điểm. Bản PC dùng chuỗi cố định khi mở lại ứng dụng và mô phỏng PWM im lặng. Kit dùng RNG phần cứng nên thứ tự khối thay đổi.

### Build và kiểm thử C11 thủ công

```sh
cmake -S . -B build/host
cmake --build build/host --config Debug
ctest --test-dir build/host -C Debug --output-on-failure
```

Linux chạy được các bài logic và I/O. Bản cửa sổ dùng Win32. Có thể chạy thêm `sh Tests/sanitize.sh` trong Linux với GCC hỗ trợ ASan và UBSan. Không cần workbook hay thư mục bài giảng để build.

## Build và nạp cho kit

```powershell
powershell -NoProfile -File .\build.ps1 -Target All -GenerateIDE
```

1. Dùng CubeF4 1.28.3, ARM GCC và Python 3.10+ cho bước tạo project. Hai thư mục `build/arm-Debug` và `build/arm-Release` chứa ThirtySix.elf, .hex, .bin và .map. Import `build/cubeide/ThirtySix` bằng Existing Projects into Workspace khi cần debug.
2. **Xem [sơ đồ dây](Hardware/pin_mapping.md) trước khi đấu.** PC6 dành cho LCD. Buzzer dùng PC8/P1-55. Kiểm tra nguồn module và revision. Thử khởi động với header trống trước.
3. Khi nhóm chủ động nạp, dùng ST-LINK qua USB dữ liệu, SWD và CubeProgrammer. Kiểm tra đúng STM32F429ZI, chọn ThirtySix.hex, bật Verify, nạp rồi reset. Xem [quy trình và mã LED](docs/setup.md) nếu LCD trống, hiện ERROR hoặc buzzer không tắt.

## Tính năng trên kit cần nghiệm thu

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

Xem [đặc tả](AGENTS.md), [kiến trúc](docs/architecture.md), [tiến độ](docs/progress.md) và [kịch bản demo 3 phút](docs/demo.md).
