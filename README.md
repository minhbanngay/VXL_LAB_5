# STM32 Lab 5 — Flow and Error Control in Communication

Repo: https://github.com/minhbanngay/VXL_LAB_5

## Trạng thái

Nhánh `main` chứa bộ khung STM32CubeMX do người dùng generate. Cấu hình GPIO,
ADC1, USART2 và ngắt đã được đối chiếu với PDF Lab 5 (trang 9–14).
Chưa triển khai UART loop-back, đọc ADC hoặc hai FSM của bài.
Report chỉ được làm sau khi hoàn thành bài và có yêu cầu riêng.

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

Khi triển khai firmware cần khởi động nhận byte đầu bằng
`HAL_UART_Receive_IT()`, rồi đăng ký nhận lại trong callback. Đọc ADC cần khởi
động chuyển đổi; nên calibration trước và chờ conversion hoàn tất trước khi lấy
giá trị. Các lời gọi này hiện chưa có vì `main.c` vẫn là bộ khung CubeMX.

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
