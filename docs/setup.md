# Thiết lập và vận hành

## Công cụ đã dùng

| Phần | Phiên bản dùng ngày 25/12/2026 |
|---|---|
| Windows | Build 26300, PowerShell, MSYS2 UCRT64 GCC 14.2.0 |
| Host và cross build | CMake/CTest 4.3.1, Ninja 1.13.2 |
| Kiểm tra bộ nhớ | WSL Ubuntu 24.04.4, GCC 13.3.0, ASan + UBSan |
| Firmware | STM32CubeIDE 2.2.0, GNU Tools for STM32 14.3.1, CubeF4 1.28.3 |
| Tạo metadata CubeIDE | Python 3.14.7, thư viện chuẩn, cần Python ≥ 3.10 |
| Phát hiện probe | STM32CubeProgrammer CLI 2.23.0 |
| CubeMX | File STM32CubeMX.exe ghi 6.18.1-RC2, không dùng sinh mã cho BSP |

Cài GCC của MSYS2 UCRT64 để có trình biên dịch PC. Cài STM32CubeIDE với công cụ GNU, CMake, Ninja. Cài trọn gói STM32CubeF4 1.28.3 qua trình quản lý firmware của ST, gồm Projects, Drivers và Utilities. Kiểm tra thư mục gốc của SDK có `Projects/STM32F429I-Discovery/Examples/BSP/STM32CubeIDE/STM32F429ZITX_FLASH.ld`. CMake dùng startup, linker, system, HAL config của ví dụ này, CMSIS, HAL, BSP Discovery và driver ili9341. Không sửa bản SDK của máy.

## Lệnh

Chạy từ gốc. Script chỉ đổi PATH trong phiên chạy, không cài công cụ, không kết nối board. Tham số Target nhận Host (mặc định), Arm hoặc All. Thêm GenerateIDE sẽ build ARM và sinh project. Nếu công cụ ở nơi khác, truyền đường dẫn tới thư mục chứa stm32cubeidec.exe, thư mục gốc CubeF4 và thư mục chứa gcc.exe.

```powershell
powershell -NoProfile -File .\build.ps1 -Target All -GenerateIDE
# Ví dụ tùy chọn khi công cụ ở ổ khác
.\build.ps1 -Target All -GenerateIDE -CubeIDE 'D:\ST\STM32CubeIDE' -CubeF4 'D:\SDK\STM32Cube_FW_F4_V1.28.3' -HostBin 'D:\msys64\ucrt64\bin'
```

Có thể đặt STM32CUBEIDE_HOME, CUBE_F4 và MINGW_BIN thay cho các tham số. Với PATH sẵn, CMake ≥ 3.21 hỗ trợ --toolchain. Ví dụ thủ công cho ARM trên PowerShell dùng thư mục SDK mặc định dưới USERPROFILE, hoặc thêm đối số `"-DCUBE_F4=D:/SDK/STM32Cube_FW_F4_V1.28.3"` khi configure.

```powershell
cmake -S . -B build/arm-Debug -G Ninja --toolchain Firmware/arm-gcc.cmake -DCMAKE_BUILD_TYPE=Debug
cmake --build build/arm-Debug
cmake -S . -B build/arm-Release -G Ninja --toolchain Firmware/arm-gcc.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/arm-Release
python Firmware/cubeide.py
```

Nếu cache cũ dùng generator hoặc compiler khác, chọn thư mục build mới. Sau khi chuyển máy, sinh lại metadata từ manifest tại máy mới. Lệnh `python Firmware/cubeide.py path/to/cubeide.txt` cho phép chỉ định manifest khác. Bản sao linker sinh trong build dự trù 4 KiB stack thay cho 1 KiB trong ví dụ, heap tối thiểu 512 byte. Ứng dụng không cấp phát trong vòng chơi.

## CubeIDE

1. Chọn workspace riêng. File → Import → General → Existing Projects into Workspace. Chọn thư mục gốc `build/cubeide/ThirtySix`, giữ project tại chỗ, bỏ Copy projects into workspace. Tên project là ThirtySix.
2. Project → Build Configurations → Set Active → Debug hoặc Release. Build Project. ELF của IDE nằm ở `build/cubeide/ThirtySix/Debug/ThirtySix.elf` hoặc Release. Các file liên kết trỏ vào nguồn thật trong Firmware và SDK. Chạy lại generator khi thay danh sách nguồn hay SDK, sau đó import lại vào workspace trống. Đừng chỉnh bản sinh trong build nếu cần lưu thay đổi.
3. Để xuất HEX từ ELF của IDE, dùng `arm-none-eabi-objcopy -O ihex ThirtySix.elf ThirtySix.hex` trong thư mục cấu hình. Với CMake, HEX/BIN được sinh tự động. Không ghép ELF của cấu hình này với firmware của cấu hình khác khi debug.
4. Có thể thử build IDE không mở giao diện, thay đường dẫn file thực thi theo máy. Chạy sau bước GenerateIDE và dùng workspace chưa mở.

```powershell
$ide = (Get-ChildItem 'C:\ST\*\STM32CubeIDE\stm32cubeidec.exe' | Select-Object -First 1).FullName
& $ide --launcher.suppressErrors -nosplash -application org.eclipse.cdt.managedbuilder.core.headlessbuild -data "$PWD\build\ide-workspace" -import "$PWD\build\cubeide\ThirtySix" -build 'ThirtySix/Debug' -build 'ThirtySix/Release'
```

### Nếu nhóm cần chuyển sang CubeMX

Bản này build trực tiếp từ BSP, không có .ioc đã xác thực. Để tái tạo, tạo project thử riêng bằng Board Selector STM32F429I-DISC1 hoặc MCU STM32F429ZITx. Giữ Serial Wire, SysTick 1 ms và chọn đúng CubeF4. Dùng [clock tree](architecture.md) và [pinout](../Hardware/pin_mapping.md). Khi giữ board_init, để board.c sở hữu clock, PA0, PE2–6, TIM3_CH3 trên PC8 và RNG, BSP sở hữu màn hình và bộ nhớ. Không phát sinh thêm lời gọi MX_Init cho các ngoại vi đó. Nếu chuyển HAL_Init và clock sang main do CubeMX sinh, tách hai lời gọi tương ứng khỏi board_init và chỉ gọi app_init/app_step trong vùng USER CODE thích hợp. Giữ duy nhất một SysTick_Handler, HardFault_Handler, startup và linker. Kiểm tra lại AF, SDRAM, PLLQ, map và toàn bộ T07–T11 trước khi dùng bản mới.

## Nạp thủ công sau khi nhận kit

1. Xác nhận đúng thiết bị nhóm được mượn, tên MCU, revision, cáp dữ liệu Mini-B và jumper ST-LINK theo manual. Thử đầu tiên không cắm mạch ngoài. Nếu cần giữ firmware có sẵn trên kit mượn, thống nhất cách lưu và khôi phục với bên cấp kit trước khi ghi.
2. Dùng cổng ST-LINK. Kiểm tra `STM32_Programmer_CLI.exe -l stlink`. Nếu chưa thấy probe, kiểm tra cáp, cổng USB, driver, nguồn và jumper.
3. CubeProgrammer → ST-LINK → SWD → Connect. Đối chiếu MCU. Chọn Erasing & Programming, mở **ThirtySix.hex**, bật Verify programming, Start Programming rồi reset sau khi verify thành công. Dùng địa chỉ trong HEX. Không mass erase. Chỉ nạp khi nhóm đã quyết định ghi lên kit.
4. Để debug, chọn ELF Debug khớp, Debug As → STM32 C/C++ Application, ST-LINK SWD. Debug có thể nạp lại Flash. Quan sát app.game.state, rng_word, rng_status, rng_error, rng_sr và app.screen.frames. Gỡ breakpoint trước khi đo.
5. Kiểm tra theo [T07–T11](test_results.md). Ngắt nguồn trước khi gắn các nút và buzzer. Sau khi mở lại, bấm USER để vào ván.

## Chẩn đoán

Khi có lỗi, dừng chơi và kiểm tra rồi reset. LED PG14 nháy từng nhóm lặp lại mỗi 3 giây. Khi LCD còn hoạt động, đọc thêm dòng ERROR. PG13 sáng sau khởi tạo thành công.

| Số nháy | Nguyên nhân | Kiểm tra |
|---|---|---|
| 1 | HAL/clock | HSI, PLL, VOS, SysTick |
| 2 | LCD | PLLSAI, LTDC, kích thước, stride, PC6 và SPI5 |
| 3 | SDRAM | Nguồn, FMC, SDCLK, refresh, vùng 0xD0000000 |
| 4 | PWM | TIM3, PC8, AF2, xung đột timer |
| 5 | RNG | PLLQ, rng_status, rng_error, rng_sr, lỗi seed hoặc timeout |
| 6 | RNG retry | 8 lần liên tiếp bị loại, dừng và điều tra RNG |
| Sáng liên tục | Có thể HardFault | Dừng debugger, xem SCB CFSR/HFSR và địa chỉ lỗi, kiểm tra SDRAM |

Màn trắng dù LED xanh sáng có thể do panel hay đường điều khiển SPI. BSP không xác nhận được mọi lỗi vật lý. Nếu buzzer kêu liên tục, ngắt nguồn và kiểm tra cực tính active high, GND, transistor và trạng thái PC8. Không thử cấp tải trực tiếp.
