# STM32 Lab 5 — Flow and Error Control in Communication

Repo: https://github.com/minhbanngay/VXL_LAB_5

Tiếp tục toàn bộ bài trên **nhánh main**. UART loop-back và đọc ADC định kỳ đã
được kiểm tra trên Proteus. Chương trình hiện tại triển khai hai FSM theo mục 6
của PDF, viết bằng switch-case đơn giản như Lab 3.
Report chỉ làm khi người dùng yêu cầu sau khi hoàn thành bài.

## Thiết kế hai FSM

Thiết kế dưới đây dùng cho hai module riêng, trước khi triển khai code.

Command parser chỉ có hai trạng thái: chờ `!` và gom nội dung. Khi gặp `#` mới
thêm ký tự kết thúc chuỗi, so sánh nội dung với `RST` hoặc `OK` rồi đặt cờ.
Các chữ đang nhập không làm thay đổi trạng thái. Dấu `!` mới xóa phần đang gom.
Lệnh dài quá 3 chữ bị bỏ vì RST là lệnh dài nhất; chỉ nhận đúng chữ hoa.

```mermaid
stateDiagram-v2
    [*] --> WAIT_START
    WAIT_START --> READ_COMMAND: ! / clear text
    READ_COMMAND --> READ_COMMAND: character / append
    READ_COMMAND --> READ_COMMAND: ! / clear text
    READ_COMMAND --> WAIT_START: # / compare RST or OK, set flag
    READ_COMMAND --> WAIT_START: command too long / discard
```

UART communication chốt giá trị ADC khi nhận yêu cầu ở trạng thái chờ. Gửi lại
không đọc ADC mới. Nhận OK khi đang chờ xác nhận hoặc chuẩn bị gửi lại; RST trong
lúc chờ OK bị bỏ qua để giữ nguyên lượt truyền đang diễn ra. Theo yêu cầu mới,
gửi tối đa **3 lần tổng cộng**: lần đầu và hai lần gửi lại. Sau lần thứ ba quay
về chờ yêu cầu mới ngay, không tiếp tục gửi dù chưa có OK.

```mermaid
stateDiagram-v2
    [*] --> WAIT_REQUEST
    WAIT_REQUEST --> SEND_DATA: CMD_RST / read ADC, create packet, send_count=0
    SEND_DATA --> WAIT_ACK: sent, send_count below 3 / setTimer(3000)
    SEND_DATA --> WAIT_REQUEST: third send / stop timer
    SEND_DATA --> WAIT_REQUEST: CMD_OK before retry
    WAIT_ACK --> WAIT_REQUEST: CMD_OK
    WAIT_ACK --> SEND_DATA: timer_flag=1
```

Nếu đọc ADC không thành công, báo `ADC timeout` và tiếp tục chờ yêu cầu mới.
Nếu truyền UART chưa thành công, giữ SEND_DATA để thử truyền lại.
Khi OK và timeout được xử lý cùng lượt, OK được ưu tiên.

## Cấu trúc code

- `Core/Inc/global.h`, `Core/Src/global.c`: buffer, chỉ số đọc/ghi, cờ và mã lệnh,
  giá trị ADC đã chốt, khai báo hai handle ADC/UART do CubeMX tạo trong main.
- `command_parser.h/.c`: lấy một byte từ buffer mỗi lần gọi, nhận diện
  `!RST#` và `!OK#`, đặt `command_flag` và `command_data`.
- `uart_communication.h/.c`: ba trạng thái WAIT_REQUEST, SEND_DATA, WAIT_ACK;
  đọc ADC, gửi gói, chờ ACK và gửi tối đa 3 lần. `send_count` nằm trong global.
- `software_timer.h/.c`: một bộ đếm `timer_counter` và cờ `timer_flag`.
  `setTimer(3000)` nạp 3000 ms; `setTimer(0)` hủy chờ và xóa cờ.
- `main.c`: callback nhận UART, gọi hai FSM và nhấp nháy LED PA5.
- `LAB_5.ioc`, `Drivers/`, `cmake/`: cấu hình và thư viện CubeMX.

Tên hàm `uart_communication_fsm()` dùng đúng chính tả; PDF có một chỗ in thiếu
chữ trong tên hàm và một chỗ ghi RTS, nhưng lệnh yêu cầu của giao thức là `!RST#`.

## Luồng chạy

1. Khởi tạo ngoại vi, start ADC liên tục và đăng ký nhận UART 1 byte.
2. Ngắt UART ghi byte vào buffer 30 byte, bật `buffer_flag`, đăng ký nhận lại.
   Callback không parse lệnh và không gửi echo.
3. Vòng lặp chính gọi `command_parser_fsm()` khi buffer có dữ liệu, sau đó gọi
   `uart_communication_fsm()` ở mỗi lượt. Mỗi lượt chỉ parse một byte, nhờ vậy
   các lệnh liên tiếp trong cùng buffer được chuyển đến FSM giao tiếp theo thứ tự.
4. LED PA5 đảo mỗi 500 ms bằng `HAL_GetTick()`, không dùng `HAL_Delay(500)`.
   SysTick đang có chu kỳ 1 ms gọi `timerRun()` để giảm bộ đếm software timer.
   Khi đếm về 0, `timer_flag = 1`; FSM UART kiểm tra cờ này để gửi lại, không
   tự tính chênh lệch `HAL_GetTick()` trong FSM nữa. Không thêm timer phần cứng.

`send_count` tăng sau mỗi lần truyền thành công. Mỗi RST mới ở trạng thái chờ
đặt lại biến này về 0. Không nhận OK thì ba gói xuất hiện khoảng t=0 s, t=3 s,
t=6 s rồi dừng. Nhận OK trước đó thì hủy software timer và dừng sớm.

Buffer vòng có hai chỉ số, giữ được tối đa 29 byte chưa đọc để phân biệt đầy/rỗng.
Nếu đầy, callback đánh dấu tràn; parser bỏ dữ liệu đang chờ và chờ dấu `!` mới,
không ghép các mảnh lệnh có byte bị mất. Vùng lấy byte/cập nhật cờ được bảo vệ
ngắn bằng khóa ngắt và khôi phục trạng thái ngắt trước đó.

## Kiểm tra trên Proteus

1. Stop rồi Run lại với `build/Debug/LAB_5.hex`.
2. PA2 (TX) nối RXD của Virtual Terminal; PA3 (RX) nối TXD. Terminal 9600–8N1.
3. Sau khi Run, LED nhấp nháy; **terminal chờ lệnh, chưa tự gửi số ADC**.
4. Bấm vào vùng đen và gõ chính xác `!RST#`, không cần Enter.
   STM32 trả về một dòng như `!ADC=2048#` nếu PA0 khoảng 1.65 V.
5. Chưa gửi OK: sau 3 giây STM32 gửi lại cùng dòng; sau 3 giây nữa gửi lần ba
   rồi tự dừng. Xoay biến trở trong lượt này vẫn phải nhận cùng số cũ.
6. Gõ `!OK#` sau lần một hoặc lần hai để dừng sớm. Sau khi kết thúc, xoay biến
   trở rồi gửi `!RST#` mới để lấy số mới và bắt đầu lại bộ đếm 3 lần.

Echo Typed Characters đang tắt thì lệnh bạn gõ không tự hiện trên màn hình;
chỉ gói trả về xuất hiện. Có thể bật tùy chọn này để nhìn thấy lệnh đang gõ.
Gói kết thúc bằng `\r\n`; bật Auto Line Feed nếu số liệu ghi đè cùng dòng.

## Cấu hình đã đối chiếu PDF

| Thành phần | Cấu hình |
|---|---|
| MCU | STM32F103C6Tx, LQFP48 |
| Clock | HSI 8 MHz, không PLL, APB1/APB2 8 MHz |
| ADC | PA0, ADC1_IN0; continuous, 1 kênh, scan tắt, right alignment |
| ADC clock/sampling | APB2 / 2 = 4 MHz; sampling 1.5 cycles |
| UART | USART2 asynchronous; PA2 TX, PA3 RX; 9600–8N1, không hardware flow control |
| UART interrupt | NVIC bật; handler gọi HAL_UART_IRQHandler(&huart2) |
| LED | PA5, nhãn LED_YELLOW, output push-pull |

Bản mô phỏng giữ cách start ADC đã chạy được và không gọi calibration bổ sung
trước vòng lặp. Chân và cấu hình CubeMX giữ như ban đầu. SYS Debug hiện No Debug;
nếu debug board thật bằng ST-Link thì chọn Serial Wire trong CubeMX.

ADC là 12 bit, có 4096 mức, trả mã 0–4095; PDF nhầm thành 13 bit và dùng ví dụ
5 V. Với VDDA/VREF+ = 3.3 V, PA0 dùng dải 0–3.3 V. Tham khảo
[datasheet STM32F103x4/x6 của ST](https://www.st.com/resource/en/datasheet/stm32f103c6.pdf).

## Build

Chạy từ thư mục gốc repo:

```powershell
cmake --preset Debug
cmake --build --preset Debug -j 4
```

File nạp cố định: `build/Debug/LAB_5.hex`. Tất cả chỉnh sửa ứng dụng trong main
nằm trong USER CODE; thêm module ở CMakeLists.txt cấp gốc để giữ khi CubeMX generate.
