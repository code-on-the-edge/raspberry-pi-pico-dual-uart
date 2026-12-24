# Raspberry Pi Pico Dual UART

Run UART0 and UART1 on a single Raspberry Pi Pico or Pico 2. Two jumper wires connect each transmitter to the other UART’s receiver. The firmware sends one byte in each direction about once a second, handles incoming bytes with interrupts, and prints both receive counts over USB.

To see how the signals travel, open [Dual-UART.html](Dual-UART.html) in a browser after cloning the repository. You can pause and replay the animation without connecting a board.

## Wire the Pico

You’ll need a Pico or Pico 2 with headers, a breadboard, two jumper wires, and a USB data cable. Disconnect USB while wiring. With the USB connector at the top and the components facing you, physical pin 1 is at the top left.

| Jumper | From | To |
| --- | --- | --- |
| 1 | UART0 TX · GP0 (pin 1) | UART1 RX · GP5 (pin 7) |
| 2 | UART1 TX · GP4 (pin 6) | UART0 RX · GP1 (pin 2) |

Both UARTs share the same board ground. USB carries the debug output, so you don’t need a USB-to-UART adapter.

## Build the firmware

Install Git, CMake 3.13 or newer, a build tool such as Make, the Arm GNU embedded toolchain, and the [Raspberry Pi Pico C/C++ SDK](https://github.com/raspberrypi/pico-sdk) with its submodules. Use SDK 2.0 or newer for Pico 2.

In a macOS or Linux terminal, set `PICO_SDK_PATH` to your SDK directory. The example assumes you installed it in `~/pico/pico-sdk`.

```sh
export PICO_SDK_PATH="$HOME/pico/pico-sdk"
git clone https://github.com/code-on-the-edge/raspberry-pi-pico-dual-uart.git
cd raspberry-pi-pico-dual-uart
```

Choose board in CMakeLists.txt. Separate build directories keep CMake’s cached board settings independent.

**Pico 2 (RP2350, default)**

CMakeLists.txt
```sh
# Select target board
# Options:
#   pico   -> RP2040 (original Pico)
#   pico2  -> RP2350 (Pico 2)
# NOTE: Must be set BEFORE pico_sdk_import.cmake
set(PICO_BOARD pico2 CACHE STRING "Board type")
```

**Original Pico (RP2040)**

CMakeLists.txt
```sh
# Select target board
# Options:
#   pico   -> RP2040 (original Pico)
#   pico2  -> RP2350 (Pico 2)
# NOTE: Must be set BEFORE pico_sdk_import.cmake
set(PICO_BOARD pico CACHE STRING "Board type")
```
## Build

```sh
cd raspberry-pi-pico-dual-uart
mkdir build
cmake ..
make
```
## Flash and verify

1. Hold **BOOTSEL** while connecting the Pico to your computer over USB. Release it when the drive appears.
2. Copy `build-pico2/main.uf2` or `build-pico/main.uf2` to the drive. The filename comes from the `main` target in [CMakeLists.txt](CMakeLists.txt).
3. Once the board restarts, open its USB serial port in a serial monitor. Select 115200 baud if prompted. On macOS look for `/dev/cu.usbmodem*`, or on Linux look for `/dev/ttyACM*`.

With both jumpers connected, the first cycle should look like this.

```text
Dual UART Interrupt Test
Transmitting data: UART0: 0x1 | UART1: 0x1
UART0 RX: 0x1 | Count: 1
UART1 RX: 0x1 | Count: 1
UART0 TX incremented to: 0x2 | UART1 TX incremented to: 0x2
-------------------------
```

**Check that both counts increase every cycle.** If you open the monitor after startup, you may see higher counts. Both bytes start at the same value, so matching hex values alone can’t confirm that either receiver got new data.

## How it works

[The firmware](src/main.cpp) configures both UARTs for **115200 baud, 8 data bits, no parity, and 1 stop bit (8N1)**. It enables both FIFOs and registers a separate receive interrupt handler for each UART.

The main loop writes the two bytes back to back. Each interrupt handler reads its incoming bytes, updates the corresponding data variable, and increments its counter. After 10 ms, the loop prints the results and increments both data variables for the next transmission. Each byte wraps from `0xff` to `0x00`.

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| UART0 count stays at zero | Check GP4 → GP1, physical pins 6 → 2. |
| UART1 count stays at zero | Check GP0 → GP5, physical pins 1 → 7. |
| No USB serial port appears | Use a data cable, confirm you flashed the correct board build, and reconnect without holding BOOTSEL. |
| CMake cannot find the SDK | Check that `$PICO_SDK_PATH/external/pico_sdk_import.cmake` exists and that you exported the variable in the current terminal. |
