# Astra UI Lite for Waveshare ESP32-C6-LCD-1.47

ESP-IDF example for the Waveshare ESP32-C6-LCD-1.47 board. Arduino is not used.

## Hardware

- MCU: ESP32-C6FH8 on the validated board
- LCD: ST7789-compatible 1.47 inch IPS, 172x320, RGB565
- SPI: SCLK GPIO7, MOSI GPIO6, MISO GPIO5
- LCD control: CS GPIO14, DC GPIO15, RST GPIO21, BL GPIO22
- Button: BOOT GPIO9
- SD card CS: GPIO4, shared SPI bus, not used by this demo
- Backlight: PWM on GPIO22, capped at 40% by the board adapter
- Demo state: brightness, WiFi switch, and SD switch are persisted in NVS

## Controls

- BOOT short press: next item
- BOOT long press: enter/confirm
- BOOT very long press: back

The checked board reports 8 MB embedded flash over esptool. `sdkconfig.defaults` sets the image header to 8 MB.

## Build

```sh
cd examples/esp32-c6-lcd-1.47-esp-idf
source ../../tools/use-esp-idf-5.5.3.sh
idf.py set-target esp32c6
idf.py -B build-pio-idf55-toolchain build
```

## Flash

```sh
cd examples/esp32-c6-lcd-1.47-esp-idf
source ../../tools/use-esp-idf-5.5.3.sh
idf.py -B build-pio-idf55-toolchain -p /dev/cu.usbmodem11411201 flash monitor
```

The Astra UI Lite core still renders its native 128x64 monochrome UI. The board adapter scales that framebuffer 2x and centers it on the 172x320 ST7789 panel.

For remote checks without a camera, the firmware prints a status line and a 64x32 ASCII framebuffer mirror every 5 seconds on the serial monitor. The screen dump is wrapped by `ASTRA_SCREEN_BEGIN` and `ASTRA_SCREEN_END`.
