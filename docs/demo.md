# Demo khoảng 3 phút

| Thời gian | Thao tác và nội dung nói |
|---|---|
| 0–20 s | Hoàng giới thiệu DROP 36, năm nút, USER và module có transistor. Chỉ khối Cross màu hồng ở giữa menu và giải thích mục tiêu lấp đủ 11 ô trên một hàng ngang. |
| 20–45 s | Khởi động tới menu. Linh đặt breakpoint sau HAL_RNG_GenerateRandomNumber trong board_word. Bấm USER, chỉ giá trị rng_word sau khi gán, rng_status, rng_error và phép loại mẫu. Tiếp tục, bỏ breakpoint trước khi chơi. |
| 45–85 s | Dịch, xoay và giữ Down. Chỉ vị trí nét đứt và khối Next. Nhấn Drop để đối chiếu vị trí khóa và khối mới. |
| 85–125 s | Lấp hàng đáy. Chỉ hàng chớp sáng, 110 điểm, tiếng PWM và các ô còn lại sau khi dồn hàng. |
| 125–145 s | Nhấn USER để mở màn hình Pause và kiểm tra còi tắt. Nhấn USER lần nữa, đối chiếu vị trí khối trước và sau khi tạm dừng. |
| 145–175 s | Drop liên tiếp cùng vùng giữa để chặn spawn. Đọc điểm, LINES, kỷ lục. Nhấn USER chơi lại, kiểm tra bàn mới và kỷ lục còn giữ trong RAM. |
| 175–180 s | Chốt ba bằng chứng trên kit gồm nút thật, RNG thật và hiệu ứng PWM. |

### Tập trước trên PC

Mở mới CircuitDrop.exe, nhấn Enter. Không xoay. Dịch lần lượt trái 4, trái 1, phải 2, phải 5 ô. Nhấn Space sau mỗi khối. Ba Beam và một Corner lấp hàng đáy, cộng 110 điểm và còn một ô vàng. Enter tạm dừng, Enter tiếp tục. Muốn chơi lại giữa ván, nhấn Enter để tạm dừng rồi Space. Sau khi thua, nhấn Enter. Chơi lại không tua lại RNG.

![Trước](before.png) ![Xóa hàng](link.png) ![Sau](after.png)

Trên kit, để RNG thật chọn khối. Ghi video và làm slide sau khi chạy thử.
