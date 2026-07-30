# oled-ui-astra-lite

Fork target: Waveshare ESP32-C6-LCD-1.47 adaptation.

## ESP32-C6-LCD-1.47 ESP-IDF example

This fork adds a board-specific example at:

```text
examples/esp32-c6-lcd-1.47-esp-idf
```

It keeps the upstream Astra UI Lite core as a 128x64 monochrome renderer and provides an ESP-IDF ESP32-C6/ST7789 adapter for the Waveshare 1.47 inch 172x320 LCD. Arduino is not used.

Build:

```sh
source tools/use-esp-idf-5.5.3.sh
cd examples/esp32-c6-lcd-1.47-esp-idf
idf.py set-target esp32c6
idf.py -B build-pio-idf55-toolchain build
```

Upload:

```sh
source tools/use-esp-idf-5.5.3.sh
cd examples/esp32-c6-lcd-1.47-esp-idf
idf.py -B build-pio-idf55-toolchain -p /dev/cu.usbmodem11411201 flash monitor
```
