# DROP 36 · 0.3.0 · 25/12/2026

Chạy lại với môi trường và lệnh ở mục dưới. Windows đạt 8/8, Ubuntu WSL đạt 7/7 với ASan và UBSan. IO kiểm tra diện tích màu của chín khối trên menu và màu tương ứng trong Next. Kiểm tra ảnh 240 × 320 từ framebuffer bằng mắt sau khi tách Hook khỏi Wave. T06 hoàn thành 50.000 bước với 8.251 lần khóa và 961 lần chơi lại.

ARM Debug 40.936 byte và Release 45.720 byte (BIN) đều PASS, HEX khớp BIN. T07–T11 BLOCKED do chưa có kết quả trên kit. Khi thử T07, kiểm tra chữ USER trên nút Start và độ tương phản của chín màu trên LCD.

## Kết quả 0.3.0 trước khi đổi giao diện · 25/12/2026

Windows GCC 14.2.0, CMake/CTest 4.3.1, ARM GCC 14.3.1, CubeF4 1.28.3. Chạy powershell -NoProfile -File .\build.ps1 -Target All đạt 8/8 PASS, 0 FAIL. Chạy wsl -d Ubuntu -- sh Tests/sanitize.sh đạt 7/7 PASS với ASan và UBSan.

| Ca | Cách thử và kết quả quan sát đúng kỳ vọng | Kết quả |
|---|---|---|
| T01 | Xoay 4 lần cả 9 mẫu, kiểm tra số ô, vị trí và va chạm | PASS |
| T02–T04 | Rơi, xóa hàng và chơi lại với Beam 3 ô. NEXT trở thành khối đang chơi | PASS |
| T05 | Duyệt 60 giá trị tại cấp 1, 3, 4, 6, 7 và UINT32_MAX. Số lần cho từng mẫu trong ba nhóm là 10/7/3, 7/9/4 và 5/9/6. Qua hàng 9 và 18 giữ NEXT, đổi tỷ lệ, chơi lại về cấp 1 | PASS |
| T06 | 50.000 bước, 8.251 lần khóa và 961 lần chơi lại, không vi phạm bất biến | PASS |
| IO, WindowsDisplay | Vẽ 9 mẫu, kiểm tra ô đang rơi, Ghost và GDI. Xem ảnh menu và Hook trong NEXT qua check_game.exe IO --dump | PASS |

ARM CMake Debug 39.872 byte, Release 41.244 byte (BIN), cả hai PASS và khớp HEX. Chưa build lại trong IDE. T07–T11 BLOCKED, chưa nạp lên kit. Kiểm tra độ rõ của 9 tên ở T07 và quan sát RNG cùng cấp hiện tại ở T09.

---

# Kết quả 0.2.0 với giao diện FLUX · 25/12/2026

Môi trường và lệnh như bản 0.2.0 bên dưới. Windows PASS 8/8. Ubuntu WSL với ASan và UBSan PASS 7/7. T06 chạy 50.000 bước, 8.314 lần khóa và 806 lần chơi lại. T04 kiểm tra khối Next được sinh đúng sau Drop. IO kiểm tra màu, nét đứt, Ghost chồng khối thật, xóa ảnh cũ và số 10 chữ số. Ảnh PNG xuất từ framebuffer Windows, riêng play.png dùng bàn mẫu.

ARM Debug PASS 39.312 byte và Release PASS 40.424 byte (BIN), đã đối chiếu HEX. T07–T11 BLOCKED do chưa thử kit. Khi chạy T07, kiểm tra bốn góc lưới, độ rõ của nét đứt và chữ nhỏ, màu khối và các nhãn ở mép phải.

## Kết quả 0.2.0 trước FLUX · 25/12/2026

Bản làm việc trên Windows, GCC 14.2.0, CMake/CTest 4.3.1, CubeF4 1.28.3, ARM GCC 14.3.1. Chạy powershell -NoProfile -File .\build.ps1 -Target All. Windows đạt 8/8, không có lỗi. Chạy wsl -d Ubuntu -- sh Tests/sanitize.sh đạt 7/7 ca dùng chung với ASan và UBSan.

| Ca | Cách thử và kết quả quan sát đúng kỳ vọng | Trạng thái |
|---|---|---|
| T01, T02, T05, WindowsDisplay | Xoay, rơi, lọc phím, RNG và vẽ GDI theo các bước ở bảng cũ | PASS |
| T03 | Đường gấp không xóa. Hàng đầy giữ nguyên nhánh và lỗ phía trên. Hai hàng cách nhau cộng 220, bàn đầy cộng 1760 | PASS |
| T04 | Pause lâu không rơi bù. Chơi lại từ Pause và Game Over giữ kỷ lục | PASS |
| T06 | 50.000 bước, 8.302 lần khóa, 804 lần chơi lại. Kiểm tra màu, biên, số hàng xóa và vị trí khối | PASS |
| IO | Bài mẫu README còn một ô vàng, 110 điểm. Giữ Drop khi chơi lại không khóa khối mới. PWM giả lập dừng đúng hạn | PASS |

ARM CMake Debug 37.336 byte và Release 31.328 byte (BIN) đều PASS, HEX khớp BIN. Chưa build lại trong IDE. T07–T11 BLOCKED, chưa nạp hoặc đo trên kit. Các bước đo ở cuối tài liệu vẫn áp dụng, CIRCUIT hiện báo xóa hàng.

---

# Kết quả kiểm thử Mạch Rơi 0.1.0

Ngày 25/12/2026. Mã trong working tree trên nền 5083f74, chưa commit bản triển khai. Áp dụng cùng phiên bản này cho toàn bộ bảng. Xem [môi trường và lệnh build](setup.md). Không gộp số lần chạy lại hay build vào số bài kiểm thử.

## PC

Windows build 26300, GCC 14.2.0, CMake/CTest 4.3.1, Ninja 1.13.2, Debug. Chạy `powershell -NoProfile -File .\build.ps1` ở gốc. Chọn một ca bằng `ctest --test-dir build/host -C Debug -R T03 --output-on-failure` với CTest trong PATH. Kiểm tra chi tiết ở Tests/check_game.c và Tests/check_io.c.

| ID | Cách thử và kỳ vọng | Quan sát | Kết quả |
|---|---|---|---|
| T01 | Xoay từng mẫu 4 lần. Chặn xoay khi chạm tường hoặc chồng ô | 5 mẫu trở về vị trí tương đối cũ. Dịch/đổi hướng không hợp lệ giữ nguyên | PASS |
| T02 | So sánh tick trước và tại 750/65 ms. Drop sát đáy, khi bị chặn, lúc có lệnh khác. Chờ rơi tự nhiên | 749/64 ms chưa rơi, tới hạn đi 1 ô. Tối đa 4 bước bù. 3 lần khóa ứng với 2 Drop và 1 rơi bị chặn | PASS |
| T03 | Xóa đường gấp, chéo, nhánh, mạch rời và bàn đầy. Thử dồn ổn định, hệ số và cấp | 12 ô = 120 điểm. Bỏ (5,14) được 0. Nhánh 130, hai mạch 220, bàn đầy 1760, hàng đợi 176. Hai đợt 330, mốc cấp 2 là 700 ms và sàn 150 ms | PASS |
| T04 | Pause dài, resume, chặn spawn, chơi lại kèm Drop | Không bù thời gian pause. GAME_OVER rồi PLAYING. Bàn, điểm và bộ đếm về 0, giữ best 120 | PASS |
| T05 | Dội 5 ms, lọc 25 ms, giữ nút, hai hướng, tràn tick, lỗi RNG và lỗi boot | Sự kiện đơn, lặp sau 250/90 ms, hai hướng triệt tiêu. Tick qua 0 đúng. Loại một mẫu rồi nhận mẫu hợp lệ, báo lỗi sau 8 lần loại hoặc dừng ngay khi đọc lỗi | PASS |
| T06 | Seed 36, 50.000 bước. Kiểm tra biên, màu, khối và hàng đợi ở từng bước | 8.302 khóa, 804 chơi lại, không vi phạm bất biến | PASS |
| IO | Đưa mức nút qua app_step, kiểm tra màn hình, lịch PWM, lỗi và chơi lại | Bốn khối nối 20 ô, 200 điểm, PWM 2400 Hz giả lập. Các xung dừng đúng hạn, pause và restart tắt ngay. Lỗi PWM vào ERROR. Không tăng frames khi hình đứng yên | PASS |
| WindowsDisplay | Chạy CircuitDrop.exe --smoke, tạo cửa sổ ẩn và vẽ vào bitmap GDI | Tiến trình trả 0, đã chuyển DIB. Không kiểm tra thao tác tay bằng phím thật | PASS |

**Tổng PC Windows 8 PASS, 0 FAIL.** Chạy `wsl -d Ubuntu -- sh Tests/sanitize.sh` trên Ubuntu 24.04.4 với GCC 13.3.0 cho 7/7 ca dùng chung, không có báo lỗi ASan/UBSan. WindowsDisplay chỉ áp dụng trên Windows. Chạy từ build/host với `check_game.exe IO --dump` để xuất PPM. Đã xem menu, bàn mẫu, hình trước/sau khi nối và màn thua. Hình trong README là từ renderer PC.

## ARM

Lệnh `powershell -NoProfile -File .\build.ps1 -Target All -GenerateIDE` và lệnh headless ở setup.md. Cortex-M4F hard float, STM32F429ZITx, CubeF4 1.28.3 và ARM GCC 14.3.1. Mỗi cấu hình cần tạo ELF đúng MCU. CMake cần xuất thêm HEX/BIN có nội dung khớp. Các số đều tính bằng byte.

| Build | text | data | bss | RAM nội theo linker | BIN | Trạng thái |
|---|---:|---:|---:|---:|---:|---|
| CMake Debug | 37696 | 96 | 6024 | 6120 | 37792 | PASS |
| CMake Release | 33748 | 96 | 6032 | 6128 | 33848 | PASS |
| CubeIDE Debug | 37696 | 96 | 6024 | 6120 | Chỉ xuất ELF | PASS |
| CubeIDE Release | 25200 | 92 | 6028 | 6120 | Chỉ xuất ELF | PASS |

- Cả hai build IDE báo 0 errors, 0 warnings. IDE Release dùng -Os và CMake Release dùng -O3. bss đã gồm vùng dự phòng stack và heap, không tính SDRAM ngoài. Kích thước file ELF có thể thay đổi theo đường dẫn và thông tin debug.
- Cả hai bản CMake đã qua kiểm tra SP = 0x20030000, vector reset Thumb nằm trong ảnh Flash, đối chiếu HEX chuyển lại BIN và kiểm tra symbol HAL_RNG_GenerateRandomNumber, board_word, không có host_word/mock_pwm/rand/srand/malloc. Kiểm tra tĩnh không thay cho quan sát thanh ghi.
- Dựng lại từ thư mục chỉ chứa CMakeLists.txt, build.ps1, Firmware và Tests. 8/8 ca qua và SHA-256 của từng BIN trùng lần build tại gốc.
- Debug BIN SHA-256 `FFF03FB5EFA25B02D59C3A21848E285DAF6995C56DA051FA2D85D6ACD5F4BCCA`.
- Release BIN SHA-256 `511E12AC3F0A4C5A30AEC1C212E9E1D8F3FA42E72A0EBA1F6E820E76D340F7AC`.

## Kit STM32F429I-DISC1

**5 BLOCKED.** CubeProgrammer 2.23.0 báo No ST-Link detected. Chưa nạp. Cần ghi mã kit, revision, module, người đo, cấu hình build, số đo và bằng chứng khi chạy. Dùng [pinout](../Hardware/pin_mapping.md) trước khi đấu.

| ID | Trình tự thử và kỳ vọng trên kit | Quan sát thực tế | Trạng thái |
|---|---|---|---|
| T07 | Bật nguồn với header trống, PG13 sáng, menu dưới 3 giây, đúng hướng, màu và bốn biên. Kiểm tra SDRAM và layer 1 | Chưa có thời gian boot hoặc ảnh LCD | BLOCKED |
| T08 | Kiểm tra USER trước, ngắt nguồn đấu 5 nút. Nhấn, giữ, thả từng nút và hai hướng. Rotate/Drop một lần mỗi nhấn, phản hồi dưới 100 ms | Chưa đo mức chân và độ trễ | BLOCKED |
| T09 | Debug bản Debug, dừng trong board_word sau đọc. Theo dõi rng_status = HAL_OK, rng_error = 0, rng_sr và rng_word trong nhiều lần spawn | Đã kiểm tra ELF, chưa đọc thanh ghi thật | BLOCKED |
| T10 | Đo PC8 trước khi ghép module. Kiểm tra LOCK, CIRCUIT, END_GAME, xử lý nút trong lúc kêu, nghỉ im khi pause/restart | Chưa biết module và cực tính nghỉ, chưa nghe hoặc đo | BLOCKED |
| T11 | Chơi đến hết ván, pause/resume, restart, giữ best. Chạy 30 phút và đo mục tiêu ≥ 20 FPS khi hình thay đổi liên tục | Chưa chạy bền hay đo FPS LCD | BLOCKED |

### Phương pháp đo

- Quay chậm đồng thời nút và LCD ở 120 fps hoặc hơn. Đếm số frame từ lúc nhấn tới lần đổi ô đầu rồi nhân 1000 chia fps camera. Lặp 10 lần mỗi nút, ghi trung vị và lớn nhất. Nếu có máy hiện sóng và photodiode, đo từ cạnh GPIO đến đổi sáng trên ô. Đo boot từ lúc cấp điện tới menu nhìn đầy đủ.
- Đo PWM bằng scope hoặc logic analyzer giữa PC8 và GND. So sánh tần số, độ rộng xung và thời gian với [bảng hiệu ứng](architecture.md). Sau đó mới nghe thử module phù hợp.
- Đếm chênh lệch app.screen.frames chia số giây từ tick ở hai đầu đoạn đo. Không dừng CPU bằng breakpoint trong đoạn đo. Giữ Down một mình chỉ gây khoảng 15 bước/s. Để kiểm tra thông lượng, kết hợp giữ Down và liên tục dịch hoặc xoay, chọn đoạn có ít nhất 20 yêu cầu thay đổi mỗi giây, đối chiếu video đếm các hình khác nhau trên LCD. Nếu không tạo đủ thay đổi, ghi chưa đủ tải để kết luận. Không lấy nhịp vòng lặp, FPS trên PC hoặc tần số LTDC thay cho FPS có đổi hình.
