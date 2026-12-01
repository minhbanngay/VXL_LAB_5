# STM32 Lab 5 — Flow and Error Control in Communication

Repo: https://github.com/minhbanngay/VXL_LAB_5

## Trạng thái

Tiếp tục triển khai toàn bộ Lab 5 trên **một nhánh `main`**, không tách thêm
branch exercise. Cấu hình GPIO, ADC1, USART2 và ngắt đã được đối chiếu với PDF
Lab 5 (trang 9–14). Đã kiểm tra UART loop-back theo Program 1.1–1.2; chương trình
hiện tại đọc ADC và gửi số đo theo Program 1.3. Hai FSM sẽ được làm ở bước sau.
Report chỉ được làm sau khi hoàn thành bài và có yêu cầu riêng.

## Phần 1 — UART loop-back

Bước thử này đã được thực hiện trước phần ADC, theo các khối USER CODE trong
`Core/Src/main.c` của Program 1.1–1.2:

- `temp` là biến 1 byte chứa ký tự vừa nhận.
- Sau khi khởi tạo UART, `HAL_UART_Receive_IT(&huart2, &temp, 1)` đăng ký nhận
  một byte bằng ngắt, không giữ CPU đứng chờ ký tự.
- Khi nhận đủ một byte, HAL gọi `HAL_UART_RxCpltCallback()`. Callback kiểm tra
  USART2, gửi lại byte đó rồi đăng ký nhận byte kế tiếp, đúng thứ tự trong PDF.
- Vòng lặp chính đảo PA5 rồi chờ 500 ms. LED có chu kỳ sáng/tắt đầy đủ 1 giây;
  ngắt UART vẫn được xử lý khi vòng lặp chính đang ở `HAL_Delay()`.

Kiểm tra trên Proteus:

1. Nạp `build/Debug/LAB_5.hex`, nối PA2 → RXD và PA3 ← TXD của Virtual Terminal.
2. Terminal đặt 9600 baud, 8 data bits, no parity, 1 stop bit.
3. Run: LED PA5 đổi trạng thái mỗi 500 ms; gõ `abc123` và quan sát STM32 gửi trả
   lại đúng các ký tự. Tắt local echo nếu đang bật để phân biệt ký tự terminal tự
   hiện với dữ liệu thực sự nhận về từ STM32.

Bước này trả lại từng byte bất kỳ, chưa phân tích lệnh `!RST#` hoặc `!OK#`.

## Phần 2 — Đọc ADC và gửi qua UART

Hiện tại `main.c` chạy bài thử ADC thay cho bài thử loop-back. Code
giữ cách đọc `HAL_ADC_GetValue()`, chuyển số bằng `sprintf()`, gửi bằng
`HAL_UART_Transmit()` và chờ 500 ms như Program 1.3.

- Sau khởi tạo ngoại vi, bắt đầu chuyển đổi bằng `HAL_ADC_Start()`. Continuous
  đã bật nên chỉ cần start một lần. Bản thử Proteus không gọi calibration trước
  vòng lặp: ở bản trước, lỗi calibration có thể đưa chương trình vào
  `Error_Handler()` khiến LED sáng liên tục và terminal không có số liệu.
- Mỗi vòng lặp đảo LED PA5, đợi kết quả ADC tối đa 10 ms bằng
  `HAL_ADC_PollForConversion()`, rồi đọc giá trị vào `ADC_value` khi thành công.
- `sprintf(str, "%lu\r\n", (unsigned long)ADC_value)` ghi số dưới dạng ký tự
  thập phân vào `str[16]`, kèm ký tự kết thúc dòng. Kết quả trả về là số byte cần gửi.
- `HAL_UART_Transmit()` gửi đúng số byte đó; `HAL_Delay(500)` tạo khoảng nghỉ
  nửa giây trước vòng lặp tiếp theo. Chu kỳ thực tế có cộng thêm thời gian xử lý
  và truyền UART.

Kiểm tra trên Proteus:

1. Stop mô phỏng, nạp lại `build/Debug/LAB_5.hex` của nhánh `main`, rồi Run.
2. Giữ terminal 9600–8N1; không cần gõ lệnh, số ADC tự xuất hiện khoảng mỗi nửa giây.
3. Xoay biến trở RV1 và quan sát voltmeter cùng số ADC. Với nguồn analog 3.3 V:

   | Điện áp PA0 | Số ADC dự kiến |
   |---|---|
   | 0 V | Gần 0 |
   | 1.65 V | Khoảng 2047–2048 |
   | 3.3 V | Gần 4095 |

4. Nếu số mới ghi đè trên cùng một dòng, bật Auto Line Feed trong menu chuột phải
   của Virtual Terminal để xuống dòng khi nhận ký tự carriage return (`\r`).

Nếu ADC không khởi động được, terminal báo `ADC start error`. Nếu không có kết
quả chuyển đổi trong thời gian chờ, terminal báo `ADC timeout` và vòng lặp vẫn
tiếp tục nhấp nháy LED rồi thử đọc lại. Nhờ vậy lỗi ADC không còn bị bỏ qua với
một terminal trống.

## Yêu cầu từ PDF

1. Kiểm tra UART loop-back: ký tự gửi từ Virtual Terminal được STM32 gửi trả lại.
2. Kiểm tra ADC trên PA0; phần thử nghiệm gửi giá trị ra terminal mỗi 500 ms.
3. Xây dựng giao thức:
   - Terminal gửi `!RST#` để yêu cầu đọc cảm biến.
   - STM32 trả về `!ADC=1234#`, thay `1234` bằng giá trị ADC đã đọc.
   - Terminal gửi `!OK#` để xác nhận và kết thúc lượt truyền.
   - Chưa nhận `!OK#` sau 3 giây: gửi lại cùng gói và cùng giá trị ADC đã chốt,
     không đọc giá trị mới cho lần gửi lại.
4. Thiết kế hai FSM trước khi lập trình và đặt trong hai module riêng:
   - `command_parser`: nhận diện khung lệnh và tạo sự kiện lệnh hợp lệ.
   - `uart_communication`: gửi ADC, chờ xác nhận và xử lý timeout/gửi lại.

PDF có chỗ ghi `RTS`, nhưng chuỗi yêu cầu được mô tả trong giao thức là `!RST#`.
Phần nhận UART bằng ngắt chỉ lưu byte vào buffer và bật cờ; xử lý lệnh/FSM ở
vòng lặp chính. Mẫu của tài liệu sử dụng buffer 30 byte.

## Cấu hình đã kiểm tra

| Thành phần | Cấu hình hiện tại | Đánh giá |
|---|---|---|
| MCU | STM32F103C6Tx, LQFP48 | Phù hợp MCU trong hình mô phỏng |
| Clock | HSI 8 MHz, không PLL, APB1/APB2 8 MHz | Đủ cho bài |
| ADC input | PA0, ADC1_IN0, GPIO analog | Đúng |
| ADC conversion | Continuous bật, scan tắt, 1 kênh, software trigger, right alignment | Đúng hình cấu hình |
| ADC clock | APB2 / 2 = 4 MHz | Dưới giới hạn 14 MHz |
| ADC sampling | 1.5 cycles | Giá trị hợp lệ; kiểm tra trở kháng nguồn nếu thay mạch đệm trong PDF |
| USART2 TX | PA2, alternate-function push-pull | Đúng |
| USART2 RX | PA3, input | Đúng |
| UART parameters | Asynchronous, 9600 baud, 8 data bits, no parity, 1 stop bit, TX/RX, no hardware flow control | Đúng |
| UART interrupt | USART2 NVIC bật; handler gọi `HAL_UART_IRQHandler(&huart2)` | Đúng |
| LED | PA5, nhãn `LED_YELLOW`, output push-pull | Đúng; tên nhãn không cần giống `LED_RED` trong code minh họa |

Các mục này được kiểm tra trong `LAB_5.ioc` và các file C đã generate, chưa xác
nhận dây nối của một mạch Proteus riêng. SYS Debug hiện là No Debug, phù hợp mô
phỏng; nếu dùng ST-Link để debug trên board thật thì chọn Serial Wire trong CubeMX.

ADC STM32F103 là **12 bit**, mã trả về **0–4095**, có 4096 mức; PDF nhầm thành
13 bit và dùng ví dụ 5 V. Với VDDA/VREF+ = 3.3 V như mạch mẫu, điện áp PA0 nằm
trong khoảng 0–3.3 V. Tham khảo
[datasheet STM32F103x4/x6 của ST, mục 5.3.18](https://www.st.com/resource/en/datasheet/stm32f103c6.pdf).

Ở bước loop-back, UART đăng ký nhận byte đầu và nhận lại trong callback. Ở bước
ADC hiện tại, khởi động ADC và chờ conversion hoàn tất trước khi lấy giá trị.
Các chân và cấu hình CubeMX được giữ như bộ khung ban đầu.

## Cấu trúc

```text
LAB_5.ioc                  Cấu hình CubeMX
Core/Inc/                  Header ứng dụng và cấu hình HAL
Core/Src/                  main.c, ngắt, MSP và module ứng dụng khi triển khai
Drivers/                   STM32 HAL và CMSIS
cmake/                     Cấu hình build và toolchain
build/Debug/LAB_5.hex       File nạp Proteus sau khi build
```

## Build

Từ thư mục gốc repo:

```powershell
cmake --preset Debug
cmake --build --preset Debug -j 4
```

Firmware luôn ở `build/Debug/LAB_5.hex`; file ELF ở cùng thư mục.
Trong Proteus: PA2 (TX) nối RXD của Virtual Terminal, PA3 (RX) nối TXD của
Virtual Terminal; terminal đặt 9600–8N1. Nguồn analog và biến trở dùng 3.3 V,
chung GND với MCU theo sơ đồ PDF.
