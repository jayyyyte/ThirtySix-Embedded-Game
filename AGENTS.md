# ThirtySix · Embedded Systems 2026.1 · STM32F429I Discovery

## 1. Nhiệm vụ cho coding agent

Hãy trực tiếp triển khai, build, kiểm thử và viết hướng dẫn vận hành cho game xếp khối rơi trên STM32. Đọc toàn bộ tài liệu này trước khi sửa repo. Bắt đầu bằng việc kiểm tra mã hiện có và công cụ khả dụng. Sau đó thực hiện lần lượt các mốc ở mục 8. Tiếp tục mọi phần có thể làm khi thiếu board hoặc bộ công cụ ARM. Trả lời nhóm bằng tiếng Việt, dùng tiếng Anh cho định danh trong code.

- Nhóm ThirtySix có hai người. Chu Tuấn Linh phụ trách điều phối, logic, RNG, thời gian, tích hợp và test trên PC. Nguyễn Đức Hoàng phụ trách phần cứng, cấu hình CubeMX, LCD, nút bấm và buzzer. Cả hai cùng test trên kit và chuẩn bị vấn đáp.
- Nguồn yêu cầu là `Final project.xlsx`, sheet `Sheet1`, dòng 2 và dòng 11, đề tài số 7 đăng ký với tên “Tetris”. Sheet `Team list`, dòng 6 và 34 chưa ghi mã kit của nhóm tại thời điểm lập kế hoạch. Không lấy mã thiết bị của nhóm khác.
- Giảng viên yêu cầu điều khiển bằng **nút bấm**, sinh ngẫu nhiên bằng **hardware RNG** và **có âm thanh**. Phải chứng minh được cả ba trên kit. MCU tương tác trực tiếp với ngoại vi và người chơi, hoạt động offline.
- Sản phẩm đề xuất mang tên **Mạch Rơi**. Dùng luật kết nối mạch ở mục 3, hình khối, màu sắc và giao diện tự thiết kế. Không sao chép game thương mại, logo, tài nguyên hay nhạc. Vì biến thể này thay đổi điều kiện ghi điểm, Linh cần xác nhận với giảng viên trước khi chốt phạm vi bảo vệ. Giữ luật tính điểm tách khỏi driver.
- Các con số về kích thước bàn, thời gian, tiến độ và hiệu năng dưới đây là mặc định kỹ thuật do nhóm có thể điều chỉnh. File đề bài không quy định deadline cụ thể. Chưa có bằng chứng đã mượn kit, build firmware hay chạy thử phần cứng.

## 2. Bắt đầu trong repo

1. Đọc hướng dẫn tại repo, kiểm tra `git status --short`, cây thư mục, README, file .ioc, .project, .cproject, startup, linker script, HAL/BSP, target build và test hiện tại. Giữ nguyên thay đổi của người dùng. Không ghi đè cấu hình có sẵn, tự push, flash hoặc xóa bộ nhớ board.
2. Môi trường dự kiến là Windows 11, STM32CubeIDE, STM32CubeMX, STM32CubeF4 HAL và BSP cho STM32F429I Discovery. Kiểm tra phiên bản thực tế của trình biên dịch C trên PC, CMake, CTest, ARM GCC và SDK. Ghi lại công cụ đã dùng. Không giả định IDE nằm ở một đường dẫn cố định.
3. Nếu repo trống, dựng lõi C11 và test chạy trên máy tính trước. Tạo cấu hình firmware dựa trên đúng board và dự án mẫu tương thích nếu SDK có sẵn. Nếu thiếu SDK, hoàn thiện logic, mô phỏng, lớp giao tiếp và tài liệu tạo project CubeMX. Liệt kê chính xác dependency còn thiếu. Không giả lập kết quả build ARM.
4. Nếu có dự án CubeIDE, tích hợp vào dự án đó. Đặt logic riêng ngoài file sinh tự động. Trong file do CubeMX quản lý, chỉ sửa vùng USER CODE thích hợp. Thống nhất một nơi khởi tạo từng ngoại vi, tránh việc BSP và HAL cấu hình lại cùng phần cứng.
5. Mỗi mốc cần có thay đổi chạy được hoặc bằng chứng về trở ngại. Ghi lệnh đã chạy, kết quả, lỗi và việc còn lại trong `docs/progress.md`. Không dừng sau khi chỉ đưa ra kế hoạch.

## 3. Luật mặc định cho bản chơi thử Mạch Rơi

Mục tiêu là dẫn điện từ cạnh trái sang cạnh phải bằng những cụm ô rơi. Một đường dẫn có thể đi lên hoặc xuống qua nhiều hàng. Điều này cho phép người chơi hoàn thành mạch theo nhiều hình dạng.

| Thành phần | Quy tắc kiểm thử được |
|---|---|
| Bàn chơi | 11 cột × 16 hàng. Gốc trên trái, x tăng sang phải, y tăng xuống dưới. Mỗi ô đã khóa đều dẫn điện, màu chỉ để phân biệt. |
| Bộ khối | Dùng 5 mẫu tọa độ tương đối bên dưới, xác suất bằng nhau. Khối đang rơi được lưu riêng. |
| Sinh khối | Căn giữa theo chiều rộng, hàng đầu ở y = 0. Nếu vị trí sinh bị chiếm, chuyển GAME_OVER. |
| Điều khiển | Trái/phải dịch một ô. Xoay 90 độ theo chiều kim đồng hồ quanh gốc tương đối rồi dịch tọa độ về min x = min y = 0. Hủy thao tác nếu bất kỳ ô nào ra biên hoặc va chạm. |
| Rơi | Chu kỳ ban đầu 750 ms. Giữ Down giảm chu kỳ còn 65 ms. Khi bước xuống bị chặn, khóa khối. Drop đưa ngay xuống vị trí hợp lệ cuối cùng rồi khóa đúng một lần. |
| Kết nối | Sau khi khóa, duyệt từng thành phần liên thông 4 hướng trên các ô đã khóa. Đánh dấu tất cả thành phần chạm cả hai mép trái và phải. Đường chéo không nối điện. |
| Xử lý mạch | Xóa đồng thời toàn bộ ô thuộc các thành phần được đánh dấu, kể cả nhánh. Dồn từng cột xuống, giữ thứ tự dọc. Quét lại đến khi hết mạch, sau đó mới sinh khối mới. Khi không có mạch, không dồn cột. |
| Điểm | Mỗi đợt xóa cộng 10 × số ô xóa × thứ tự đợt trong lần khóa này. Đợt đầu hệ số 1. Một đợt có thể xóa nhiều mạch. |
| Cấp độ | Bắt đầu từ 1. Cứ 3 mạch đã xóa tăng 1 cấp. Chu kỳ rơi bằng max(150, 750 − 50 × (cấp − 1)) ms. Tránh trừ tràn số không dấu. |
| Kết thúc | Hiện điểm, số mạch và kỷ lục trong phiên bật nguồn. Chơi lại xóa bàn, điểm, bộ đếm và sự kiện tồn đọng, giữ kỷ lục. |

Mẫu khối theo cặp (x,y), mỗi dòng là một mẫu độc lập.

~~~text
Cầu ngắn   (0,0) (1,0)
Góc        (0,0) (0,1) (1,1)
Thanh      (0,0) (1,0) (2,0)
Chạc       (1,0) (0,1) (1,1) (2,1) (1,2)
Bậc        (0,0) (0,1) (1,1) (1,2) (2,2)
~~~

Ví dụ nghiệm thu logic. Đặt ô tại hàng 15 từ x = 0 đến 5, hàng 14 từ x = 5 đến 10. Hai ô ở cột 5 nối hai đoạn. Phải xóa 12 ô, cộng 120 điểm và ghi nhận 1 mạch. Nếu bỏ ô (5,14), hai đoạn chỉ chạm chéo, không xóa ô nào.

Trạng thái chính là BOOT → MENU → PLAYING ↔ PAUSED và PLAYING → GAME_OVER → PLAYING. Nút USER thực hiện Start, Pause, Resume hoặc Restart tùy trạng thái. Khi tạm dừng, đóng băng logic và xóa thời gian chờ tích lũy khi tiếp tục. Nếu ngoại vi thiết yếu lỗi, vào trạng thái ERROR, hiện nguyên nhân qua LCD hoặc mã LED nếu LCD lỗi.

## 4. Danh sách mượn và chuẩn bị

| Thiết bị | SL | Cách chuẩn bị |
|---|---:|---|
| STM32F429I-DISC1 Discovery, MCU STM32F429ZI | 1 | Ưu tiên mượn. Kiểm tra mã board MB1075, revision, chân header, LCD và ST-LINK. |
| Cáp dữ liệu USB Type-A sang Mini-B | 1 | Mượn cùng kit. Kiểm tra đầu cắm ST-LINK trên board thực tế và cáp có truyền dữ liệu. |
| Breadboard 400 hoặc 830 lỗ | 1 | Mượn hoặc tự chuẩn bị. |
| Nút nhấn thường hở 12 × 12 mm | 6 | 5 nút dùng ngoài và 1 dự phòng. Kiểm tra hai cặp chân bằng đồng hồ. |
| Module passive buzzer có transistor, dùng được với nguồn và tín hiệu 3,3 V | 1 | Kiểm tra mã module, pinout, dòng tiêu thụ và cực tính trước khi cấp nguồn. |
| Dupont đực–cái | 20 | Nối header với breadboard, đổi loại nếu header thực tế khác. |
| Dupont đực–đực | 20 | Đi dây trên breadboard. |
| Điện trở 10 kΩ, tụ 100 nF | 10 và 5 | Dự phòng, chưa cần lắp khi pull-up nội và chống dội phần mềm hoạt động tốt. |
| Đồng hồ vạn năng | 1 | Mượn lúc kiểm tra dây và nguồn. |

Kit đã tích hợp LCD TFT 2,4 inch 240 × 320, SDRAM 8 MB và ST-LINK. MCU có RNG phần cứng. Không cần mượn LCD, bộ nạp, RNG rời, joystick, RTC, EEPROM, Wi-Fi hay cảm biến cho bản cơ bản. Cấp nguồn qua cổng ST-LINK trong giới hạn của kit. Ngắt nguồn khi đổi dây. Không cấp tải buzzer trực tiếp từ chân GPIO.

### Pinout dự kiến, cần xác minh trước khi đấu

| Tín hiệu | MCU | Vị trí | Cấu hình dự kiến |
|---|---|---|---|
| Left | PE2 | P1-15 | Input pull-up |
| Right | PE3 | P1-16 | Input pull-up |
| Rotate | PE4 | P1-13 | Input pull-up |
| Down | PE5 | P1-14 | Input pull-up |
| Drop | PE6 | P1-11 | Input pull-up |
| Start/Pause/Resume/Restart | PA0 | USER trên kit | Active high, theo mạch sẵn có |
| Buzzer SIG | PC6 | P1-57 | TIM3_CH1 PWM, kiểm tra AF và xung đột LTDC |
| Buzzer VCC và GND | 3V3 và GND | Xác minh theo revision | Dùng chung GND với STM32 |

Mỗi nút ngoài nối một phía vào GPIO và phía kia vào GND. Thả đọc 1, nhấn đọc 0. Chọn hai tiếp điểm khác phía của công tắc. Trước khi bật PWM kiểm tra PC6 có thực sự rảnh trong cấu hình màn hình. Nếu xung đột, chọn kênh timer khả dụng khác và đồng bộ .ioc, mã, bảng chân và sơ đồ. Không vô hiệu hóa SWD để giải phóng chân.

## 5. Kiến trúc phần mềm

Dùng một vòng lặp chính không chặn, thời gian tính bằng mili giây, không cần RTOS cho bản đầu. Cấu trúc gợi ý khi tạo mới, có thể ánh xạ sang thư mục hiện có.

~~~text
CMakeLists.txt                 build và test trên PC
Firmware/
  Core/                        startup ứng dụng và vùng tích hợp CubeMX
  Drivers/                     CMSIS, HAL, BSP theo SDK
  App/
    Game/                      game, board, shapes, circuit, score
    Input/                     button, debounce, repeat
    Display/                   layout, renderer, menu
    Audio/                     sự kiện và điều khiển buzzer
    Services/                  random, clock, scheduler
    Platform/                  adapter STM32 và adapter host tách biệt
  ThirtySix.ioc                khi đã có cấu hình hợp lệ
Tests/                         unit test, mô phỏng thời gian và RNG
Hardware/                      pin_mapping.md, schematic
docs/                          setup, architecture, test_results, progress, demo
README.md                      hướng dẫn build, nạp và chơi
~~~

### Hợp đồng giữa hai người

- Linh quản lý GameState, mảng ô đã khóa, khối hiện tại, điểm, cấp, số mạch và cờ trạng thái. Cung cấp giao diện khởi tạo, tiếp nhận thao tác, cập nhật theo thời gian và đọc ảnh chụp trạng thái. Game không include HAL hoặc BSP.
- Hoàng chuyển trạng thái chân thành các sự kiện LEFT, RIGHT, ROTATE, DOWN_PRESS, DOWN_RELEASE, DROP, USER. Renderer chỉ đọc trạng thái. Driver buzzer nhận sự kiện ngắn như LOCK, CIRCUIT, GAME_OVER. Dùng cùng header cho host và board.
- RNG được truyền qua hàm đọc có trạng thái thành công/thất bại. Build host nhận dãy mẫu xác định cho test. Build board chỉ dùng RNG thật. Không liên kết mock vào firmware.
- Không cấp phát động trong vòng chơi. Dùng hàng đợi cố định tối đa 176 vị trí cho duyệt mạch, đánh dấu ngay khi đưa vào hàng đợi. Kiểm tra chỉ số có dấu trước khi truy cập mảng. Giới hạn số lần xử lý bù sau một frame chậm.

## 6. Tích hợp ngoại vi

1. **Clock và RNG** — Kiểm tra nguồn clock RNG theo clock tree của project, khởi tạo HAL RNG và đọc số 32 bit bằng API có kiểm tra trạng thái. Dùng rejection sampling để ánh xạ đều về 5 mẫu. Giới hạn retry và thời gian chờ, lưu mã lỗi để debug. Khi thất bại, báo lỗi rõ ràng. Không thay bằng rand(), tick hay hằng số trên board.
2. **Nút bấm** — Đọc mỗi 5 ms, xác nhận mức ổn định khoảng 25 ms. Rotate, Drop và USER chỉ phát một lần mỗi lần nhấn. Trái/phải lặp sau 250 ms, sau đó mỗi 90 ms. Nhấn đồng thời trái và phải thì đứng yên. Sau Drop, bỏ các thao tác gameplay còn lại của cùng lượt cập nhật để bảo vệ khối mới.
3. **Timing** — Dùng tick đơn điệu và hiệu hai giá trị uint32_t để xử lý tràn. Trong vòng lặp lần lượt đọc nút, xử lý trạng thái, cập nhật gameplay, xử lý sự kiện, cập nhật buzzer và vẽ nếu cần. Không dùng HAL_Delay kéo dài, không vẽ LCD trong ISR.
4. **LCD** — Dựa trên ví dụ BSP đúng phiên bản board. Kiểm tra clock, FMC/SDRAM, giao tiếp điều khiển LCD, LTDC, pixel format, stride và địa chỉ framebuffer. Xác minh SDRAM hoạt động trước khi ghi framebuffer. Một buffer RGB565 240 × 320 cần 153.600 byte. Nếu BSP dùng format khác, tính lại kích thước. Kiểm tra vùng nhớ không trùng dữ liệu khác.
5. **Giao diện** — Bản dọc 240 × 320, thanh điểm trên cùng cao 32 px, bàn 11 × 16 ô cạnh 16 px tại (32,40), kết thúc tại (207,295). Vẽ hai thanh dẫn điện sát hai mép ngoài. Dùng màu nền tối, khối đang rơi có viền sáng, mạch hoàn thành đổi độ sáng ngắn. Dành vùng cuối cho trạng thái. Dùng nhãn ASCII nếu font BSP thiếu tiếng Việt. Vẽ lại ô thay đổi, tránh xóa toàn màn hình mỗi frame.
6. **Âm thanh** — Điều khiển module bằng timer PWM không chặn. Chỉ dùng hiệu ứng báo sự kiện ngắn, không dùng nhạc. Dừng PWM khi hết thời lượng, khi pause và khi reset. Xác minh cực tính tắt thực tế. Cho phép kiểm thử trình tự bật/tắt bằng mock dù chưa có kit.

## 7. Build và kiểm thử

Nếu tạo mới, cung cấp target CMake cho host chạy được từ thư mục gốc bằng các lệnh sau. Nếu repo đã có hệ build tương đương, giữ quy trình đó và ghi lệnh thực tế vào README.

~~~sh
cmake -S . -B build/host
cmake --build build/host --config Debug
ctest --test-dir build/host -C Debug --output-on-failure
~~~

Bật cảnh báo cho code nhóm viết. Chạy kiểm tra bộ nhớ với sanitizer khi compiler hỗ trợ. Đối với ARM, ghi đúng tên project, cấu hình Debug/Release, cách import và build trong CubeIDE, cách tạo ELF/HEX nếu có, kích thước binary và các bước nạp qua ST-LINK. Chỉ báo build thành công khi đã chạy build tương ứng.

| ID | Nơi thử | Tiêu chí nghiệm thu |
|---|---|---|
| T01 | PC | Tất cả mẫu xoay 4 lần trở lại hình ban đầu. Va biên hoặc chồng ô giữ nguyên trạng thái. |
| T02 | PC | Rơi theo tick, giữ Down, Drop sát đáy và Drop khi đã chạm đáy đều khóa đúng một lần. |
| T03 | PC | Thử đường gấp và đường chéo ở mục 3, mạch có nhánh, hai mạch tách biệt, bàn đầy và chuỗi xóa liên tiếp. Kiểm tra điểm, dồn cột và cấp. |
| T04 | PC | Spawn bị chặn dẫn tới GAME_OVER. Restart reset dữ liệu đúng, giữ kỷ lục. Pause lâu không gây rơi bù. |
| T05 | PC | Mô phỏng dội nút, nhấn giữ, trái/phải đồng thời, tick tràn và lỗi RNG. Retry có giới hạn. |
| T06 | PC | Chạy mô phỏng ít nhất 10.000 bước với đầu vào tái lập, kiểm tra biên mảng, hàng đợi và tính hợp lệ của khối. |
| T07 | Kit | Khởi động tới menu, mục tiêu dưới 3 giây. Quan sát chữ, màu, biên màn hình và hướng tọa độ. |
| T08 | Kit | Kiểm tra 5 nút ngoài và USER. Một lần nhấn Rotate/Drop tương ứng một hành động. Mục tiêu phản hồi dưới 100 ms. |
| T09 | Kit | Dùng debugger quan sát trạng thái HAL RNG và giá trị đọc khi sinh khối. Kiểm tra bản firmware không dùng mock. |
| T10 | Kit | Nghe được hiệu ứng khi khóa, nối mạch và kết thúc. Game vẫn nhận nút trong khi buzzer hoạt động. |
| T11 | Kit | Chơi trọn ván, pause/resume, thua, chơi lại không reset MCU. Chạy 30 phút không treo. Đo mục tiêu ≥ 20 FPS khi khung hình thay đổi liên tục. |

Mỗi test ghi phiên bản code, môi trường, bước tái hiện, kỳ vọng, kết quả quan sát và trạng thái PASS, FAIL, BLOCKED hoặc NOT RUN. Tách riêng kết quả host, biên dịch ARM và đo trên board. Không dùng FPS trên PC làm số đo LCD. Ghi cách đo độ trễ và tốc độ hiển thị.

## 8. Lộ trình 4 tuần dự kiến

Các tuần là mốc quản lý của nhóm. Agent thực hiện liên tục những phần khả thi, không cần chờ tới ngày tương ứng.

| Mốc | Linh | Hoàng | Điều kiện hoàn thành |
|---|---|---|---|
| Tuần 1 · ngày 1–7 | Chốt luật, API, tạo host test và kiểm tra RNG | Mượn kit, cấu hình, thử LED, LCD, GPIO và PWM độc lập | Host build được, có checklist kết quả từng ngoại vi và pinout đã đối chiếu |
| Tuần 2 · ngày 8–14 | Xử lý khối, duyệt mạch, tính điểm, trạng thái và timing | Hoàn thiện input, dựng giao diện từ dữ liệu mẫu, xử lý buzzer | T01–T06 chạy được, hai phía dùng chung API |
| Tuần 3 · ngày 15–21 | Ghép game loop, RNG và xử lý lỗi | Tích hợp LCD, nút, âm thanh và menu | Chơi được từ lúc bật nguồn đến khi chơi lại trên kit |
| Tuần 4 · ngày 22–28 | Kiểm thử, tổng hợp báo cáo và kịch bản demo | Tối ưu hiển thị, đo độ trễ, hoàn thiện sơ đồ | T07–T11 có kết quả thực tế, bàn giao bản build và hướng dẫn tái lập |

Sau khi bản cơ bản ổn định mới cân nhắc xem trước khối, mute, chế độ giới hạn thời gian, thống kê UART hoặc lưu kỷ lục bền vững. Chưa cần EEPROM, FreeRTOS hay kết nối mạng. Không ghi Flash lưu điểm khi chưa có thiết kế phân vùng và giới hạn số lần ghi.

## 9. Bàn giao và demo

- [ ] Mã nguồn, cấu hình build và dependency có phiên bản cụ thể. Không commit cache, thư mục build, thông tin tài khoản hoặc danh sách sinh viên trong Excel.
- [ ] README có quy trình từ clone đến chạy test, build, nạp, thao tác nút, xử lý lỗi và giới hạn đã biết.
- [ ] Sơ đồ đấu dây, pinout, kiến trúc, state machine và giải thích ngắn về RNG, PWM, debounce, SDRAM, LTDC, thuật toán duyệt mạch.
- [ ] Bảng kết quả kiểm thử thực tế và danh sách phần còn phải xác minh. Chỉ đính kèm ELF/HEX nếu đã tạo thành công.
- [ ] Kịch bản demo khoảng 3 phút. Giới thiệu mạch → khởi động → minh họa RNG trong debugger → điều khiển → hoàn thành một đường dẫn có góc rẽ và nghe buzzer → pause/resume → game over → restart. Nhóm quay video và chuẩn bị slide sau khi chạy thật.
- [ ] Khi kết thúc phiên làm việc, báo cáo ngắn các file chính đã thay đổi, lệnh đã chạy, số test từng trạng thái, tình trạng build ARM, phần đã xác minh trên kit và bước thực tế tiếp theo. Nếu không có kit, chỉ rõ thứ tự thử và kết quả cần quan sát.

## 10. Tài liệu đối chiếu khi có sẵn

- `Final project.xlsx` — phạm vi môn học, đề tài số 7 và nhóm ThirtySix. Không cần đưa workbook vào repo để chạy game.
- `discovery-kit-with-stm32f429zi-mcu-stmicroelectronics.pdf` — user manual, nguồn USB, ST-LINK, nút USER và bảng chân P1/P2.
- `mb1075-f429i-e01_schematic.pdf` — sơ đồ MB1075 revision E01. Đối chiếu đúng revision của board được cấp trước khi chốt dây.
- `stm32f429zi.pdf` — datasheet MCU, mục 3.36 về RNG, bảng chân và alternate functions.
- Ví dụ LCD, SDRAM, RNG, TIM PWM trong phiên bản STM32CubeF4 thực tế của nhóm. Nếu tài liệu hoặc SDK thiếu, ghi rõ phần chưa đối chiếu và tiếp tục các test độc lập.
