# Tiến độ Mạch Rơi 0.1.0

## Cập nhật ngôn ngữ · 25/12/2026

Đổi tiêu đề trên PC và LCD thành Circuit Drop, đổi tên tệp chạy thành CircuitDrop.exe và cập nhật ảnh menu từ bài IO. Mã nguồn, giao diện và README dùng tiếng Anh. Tài liệu kỹ thuật giữ tiếng Việt. Chạy lại build.ps1 -Target All -GenerateIDE và CubeIDE headless. Windows đạt 8/8, ARM Debug và Release đều build được. Kích thước và SHA-256 mới nằm trong [kết quả kiểm thử](test_results.md). T07–T11 vẫn chờ kit.

## Mốc 1 · 25/12/2026

- Đã đọc AGENTS.md. `git status --short --branch` báo không có .git. `Get-ChildItem -Force -Recurse` chỉ thấy hướng dẫn, Datasheet và Handout. Không có Excel, firmware, .ioc hay test cũ.
- PATH ban đầu thiếu GCC/CMake. Tìm bằng Get-Command và Get-ChildItem, dùng GCC MSYS2 UCRT64 14.2.0, CMake/CTest 4.3.1, Ninja 1.13.2, GNU Tools for STM32 14.3.1 trong CubeIDE 2.2.0. Có CubeMX (ProductVersion 6.18.1-RC2) và CubeF4 1.28.1/2/3, chọn 1.28.3. WSL Ubuntu 24.04.4 có GCC 13.3.0, thiếu CMake.
- `STM32_Programmer_CLI.exe -l stlink` (2.23.0) trả về No ST-Link detected. Không kết nối/nạp. Đối chiếu Poppler, PyMuPDF và BSP thấy PC6 trùng HSYNC. Đổi sang PC8 AF2. Xem Hardware/pin_mapping.md.
- Tạo lõi C11 và adapter RNG. `cmake -S . -B build/host`, `cmake --build build/host --config Debug`, `ctest --test-dir build/host -C Debug --output-on-failure` chạy được 6/6 bài lõi ban đầu, T05 mới bao gồm tick và lỗi RNG. `build/host/check_game.exe T06` cho 50.000 bước, 8.302 khóa, 804 restart.

## Mốc 2 · 25/12/2026

- Tích hợp BFS 4 hướng, xóa đồng thời và dồn cột, tính điểm theo đợt, state machine, input 5/25 ms, giới hạn bước bù, renderer ARGB8888 và buzzer. Bổ sung T05 với dội, lặp, hai hướng, tràn tick và retry thành công sau khi loại mẫu.
- Build và chạy lại CTest sau khi thêm IO, 7/7 PASS. Thêm kiểm tra GDI ẩn WindowsDisplay, tổng cuối 8/8 PASS. Dùng `wsl -d Ubuntu -- sh Tests/sanitize.sh` do WSL thiếu cmake/ctest. WSL ban đầu báo E_ACCESSDENIED trong sandbox, chạy lại được ngoài sandbox. 7/7 ca dùng chung chạy không báo lỗi bộ nhớ.
- Trong phiên xuất hiện Git main tại 51cd3fa, README và workbook. Giữ nguyên Git, bổ sung README. Đọc Sheet1 dòng 2, 11 và Team list dòng 6, 34 ở chế độ chỉ đọc. Đề 7 yêu cầu nút, hardware RNG và âm thanh. Chưa có mã mượn kit của nhóm ở hai dòng đó. Không đưa dữ liệu sinh viên vào mã hay tài liệu.

## Mốc 3 · 25/12/2026

- Tận dụng ví dụ STM32F429I-Discovery/Examples/BSP của CubeF4 1.28.3 và kiểm tra cấu hình FMC_SDRAM. Đối chiếu cách dùng RNG và PWM ở STM324x9I_EVAL, chọn API HAL_RNG_GenerateRandomNumber có timeout. Cấu hình chân từ tài liệu Discovery. Không sinh .ioc giả. Giữ SDK ngoài kho mã.
- PowerShell tách đuôi .cmake ở đối số -D không có dấu nháy. Đổi sang `--toolchain Firmware/arm-gcc.cmake`. Lỗi biên dịch trùng kiểu Point với LCD đã sửa thành CellPoint. Link trùng Font24 vì BSP đã include font24.c, bỏ nguồn lặp. Dùng syscalls/sysmem đúng mẫu SDK để xử lý cảnh báo newlib. Kiểm tra file .su cho thấy riêng resolve và mark_wave đã cần 400 + 432 byte ở Debug, tăng stack dự trù từ 1 lên 4 KiB trong bản sao linker.
- `powershell -NoProfile -File .\build.ps1 -Target All -GenerateIDE` build Debug, Release, xuất ELF/HEX/BIN/map, kiểm tra vector và symbol RNG bằng arm-none-eabi-nm, đối chiếu HEX bằng arm-none-eabi-objcopy. Cả hai cấu hình qua. Generator Python lấy danh sách nguồn CMake, dựng .project/.cproject từ mẫu SDK. Chạy stm32cubeidec.exe headless theo [setup](setup.md), import và build cả hai cấu hình với 0 lỗi, 0 cảnh báo.
- Chưa thể xác nhận vòng chơi thực, cấp nguồn, GPIO, tần số hay âm thanh trên kit. Không flash, xóa bộ nhớ hoặc push.

## Mốc 4 · 25/12/2026

- `check_game.exe IO --dump` tại build/host, xem hình menu, bàn, đường dẫn 20 ô, chớp sáng và game over. Đưa ba ảnh của renderer vào README. Viết [demo](demo.md), [sơ đồ](../Hardware/pin_mapping.md) và [hồ sơ test](test_results.md).
- Chạy lại build.ps1 với Target All và GenerateIDE từ build/repro chỉ có nguồn, test và cấu hình. 8/8 PASS, hai BIN trùng SHA-256 với build ở gốc. `git diff --check` không phát hiện lỗi khoảng trắng. Git cảnh báo không đọc được global ignore trong sandbox, `git check-ignore` xác nhận quy tắc cục bộ bỏ qua Excel và sản phẩm build.
- Còn 5 BLOCKED từ T07 đến T11. Hoàng cần đối chiếu revision, nguồn và module. Thử boot và LCD trước, sau đó nút, RNG, PWM, chơi bền và đo FPS. Linh xác nhận luật mạch với giảng viên. Chưa có bằng chứng đã mượn kit hay đã phê duyệt biến thể.

## 25/12/2026 · 0.2.0

Theo yêu cầu mới, thay xóa cụm trong đặc tả ban đầu bằng xóa hàng đầy. Thêm bộ khối vào menu và hướng dẫn theo trạng thái. Seed PC 2038 cho bài mẫu. T04 ban đầu thất bại vì Drop khi pause nay chơi lại. Đã tách ca bỏ qua thao tác di chuyển và ca chơi lại. Chạy powershell -NoProfile -File .\build.ps1 -Target All đạt 8/8 và hai bản ARM. WSL bị chặn lần đầu, chạy lại wsl -d Ubuntu -- sh Tests/sanitize.sh đạt 7/7. Xuất ảnh bằng check_game.exe IO --dump và kiểm tra menu, pause, thua, trước và sau xóa. Chưa thử kit, tiếp theo T07–T11.
## 25/12/2026 · Giao diện FLUX

Giữ tên Circuit Drop và luật xóa hàng hiện có. Đã thay bốn màn hình, thêm Next và Ghost, cập nhật bài thử và ảnh README. Chạy `powershell -NoProfile -File .\build.ps1 -Target All` đạt 8/8 trên Windows và xác minh hai bản ARM. Chạy `wsl -d Ubuntu -- sh Tests/sanitize.sh` ban đầu gặp E_ACCESSDENIED trong sandbox, chạy lại có quyền truy cập WSL đạt 7/7. Dùng `check_game.exe IO --dump` trong build/host để xem ảnh 240 × 320. Đã sửa lỗi hộp thoại che một phần chữ bằng màn hình Pause và Game Over riêng. Chưa nạp board. Cần thử T07–T11 theo docs/test_results.md.


## 25/12/2026 · 0.3.0

Thêm 9 mẫu chia ba nhóm, chọn Gate cho dòng Advanced còn trống. Cập nhật menu, NEXT, màu và cờ hiển thị. Đổi seed PC thành 4910 để giữ bài mẫu. Chạy powershell -NoProfile -File .\build.ps1 -Target All đạt 8/8 và hai bản ARM. Chạy wsl -d Ubuntu -- sh Tests/sanitize.sh đạt 7/7. Kiểm tra ảnh từ check_game.exe IO --dump. Chưa flash. Thử tiếp T07–T11 theo test_results.md.

## 25/12/2026 · DROP 36

Đổi tên hiển thị trên LCD và Windows, giữ tên tệp CircuitDrop.exe cho quy trình build hiện có. Vẽ logo bitmap, chín khối vát góc, nền sao và lưới phối cảnh bằng C. Menu chỉ vẽ khi đổi trạng thái. Giữ hình học và xác suất của bản 0.3.0. Chạy powershell -NoProfile -File .\build.ps1 -Target All đạt 8/8 và xác minh hai bản ARM. Chạy wsl -d Ubuntu -- sh Tests/sanitize.sh đạt 7/7. Dùng check_game.exe IO --dump để kiểm tra và cập nhật ảnh README. Chưa flash, chờ T07–T11.
