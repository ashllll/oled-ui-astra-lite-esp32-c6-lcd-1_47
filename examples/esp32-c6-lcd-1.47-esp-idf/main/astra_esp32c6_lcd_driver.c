#include "astra_esp32c6_lcd_driver.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "astra_lcd";

enum {
  PIN_MISO = 5,
  PIN_MOSI = 6,
  PIN_SCLK = 7,
  PIN_LCD_CS = 14,
  PIN_LCD_DC = 15,
  PIN_LCD_RST = 21,
  PIN_BACKLIGHT = 22,
  SPI_FREQ_HZ = 40 * 1000 * 1000,
  LCD_X_OFFSET = 34,
  LCD_Y_OFFSET = 0,
  FONT_SCALE = 2,
  ASCII_DUMP_WIDTH = 86,
  ASCII_DUMP_HEIGHT = 40,
};

static const uint16_t COLOR_BG = 0x0000;
static const uint16_t COLOR_FG = 0xFFFF;

static spi_device_handle_t lcd_spi;
static uint8_t fb[OLED_HEIGHT][(OLED_WIDTH + 7) / 8];
static uint8_t draw_color = 1;
static uint16_t line_buffer[ASTRA_ESP32C6_LCD_WIDTH];

static const uint8_t font5x7[][5] = {
  {0x00,0x00,0x00,0x00,0x00},{0x00,0x00,0x5F,0x00,0x00},{0x00,0x07,0x00,0x07,0x00},
  {0x14,0x7F,0x14,0x7F,0x14},{0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,0x08,0x64,0x62},
  {0x36,0x49,0x55,0x22,0x50},{0x00,0x05,0x03,0x00,0x00},{0x00,0x1C,0x22,0x41,0x00},
  {0x00,0x41,0x22,0x1C,0x00},{0x14,0x08,0x3E,0x08,0x14},{0x08,0x08,0x3E,0x08,0x08},
  {0x00,0x50,0x30,0x00,0x00},{0x08,0x08,0x08,0x08,0x08},{0x00,0x60,0x60,0x00,0x00},
  {0x20,0x10,0x08,0x04,0x02},{0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},
  {0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},{0x18,0x14,0x12,0x7F,0x10},
  {0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},
  {0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E},{0x00,0x36,0x36,0x00,0x00},
  {0x00,0x56,0x36,0x00,0x00},{0x08,0x14,0x22,0x41,0x00},{0x14,0x14,0x14,0x14,0x14},
  {0x00,0x41,0x22,0x14,0x08},{0x02,0x01,0x51,0x09,0x06},{0x32,0x49,0x79,0x41,0x3E},
  {0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},
  {0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x09,0x01},
  {0x3E,0x41,0x49,0x49,0x7A},{0x7F,0x08,0x08,0x08,0x7F},{0x00,0x41,0x7F,0x41,0x00},
  {0x20,0x40,0x41,0x3F,0x01},{0x7F,0x08,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},
  {0x7F,0x02,0x0C,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
  {0x7F,0x09,0x09,0x09,0x06},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},
  {0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7F,0x01,0x01},{0x3F,0x40,0x40,0x40,0x3F},
  {0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,0x08,0x14,0x63},
  {0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43}
};

static esp_err_t lcd_tx(const uint8_t *data, size_t len)
{
  if (len == 0) return ESP_OK;
  spi_transaction_t tx = {
    .length = len * 8,
    .tx_buffer = data,
  };
  return spi_device_polling_transmit(lcd_spi, &tx);
}

static void lcd_cmd(uint8_t cmd)
{
  gpio_set_level(PIN_LCD_DC, 0);
  ESP_ERROR_CHECK(lcd_tx(&cmd, 1));
}

static void lcd_data(const uint8_t *data, size_t len)
{
  gpio_set_level(PIN_LCD_DC, 1);
  ESP_ERROR_CHECK(lcd_tx(data, len));
}

static void lcd_byte(uint8_t data)
{
  lcd_data(&data, 1);
}

static void lcd_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
  x0 += LCD_X_OFFSET;
  x1 += LCD_X_OFFSET;
  y0 += LCD_Y_OFFSET;
  y1 += LCD_Y_OFFSET;
  uint8_t col[] = {(uint8_t)(x0 >> 8), (uint8_t)x0, (uint8_t)(x1 >> 8), (uint8_t)x1};
  uint8_t row[] = {(uint8_t)(y0 >> 8), (uint8_t)y0, (uint8_t)(y1 >> 8), (uint8_t)y1};
  lcd_cmd(0x2A);
  lcd_data(col, sizeof(col));
  lcd_cmd(0x2B);
  lcd_data(row, sizeof(row));
  lcd_cmd(0x2C);
}

static void lcd_fill(uint16_t color)
{
  for (uint16_t i = 0; i < ASTRA_ESP32C6_LCD_WIDTH; ++i) line_buffer[i] = color;
  lcd_set_window(0, 0, ASTRA_ESP32C6_LCD_WIDTH - 1, ASTRA_ESP32C6_LCD_HEIGHT - 1);
  for (uint16_t y = 0; y < ASTRA_ESP32C6_LCD_HEIGHT; ++y) {
    lcd_data((uint8_t *)line_buffer, sizeof(line_buffer));
  }
}

static bool fb_get(int16_t x, int16_t y)
{
  if (x < 0 || x >= OLED_WIDTH || y < 0 || y >= OLED_HEIGHT) return false;
  return (fb[y][x >> 3] & (0x80 >> (x & 7))) != 0;
}

static void fb_put(int16_t x, int16_t y, bool on)
{
  if (x < 0 || x >= OLED_WIDTH || y < 0 || y >= OLED_HEIGHT) return;
  uint8_t mask = 0x80 >> (x & 7);
  if (on) fb[y][x >> 3] |= mask;
  else fb[y][x >> 3] &= (uint8_t)~mask;
}

static bool active_pixel(void)
{
  return draw_color != 0;
}

static void draw_char(int16_t x, int16_t y, char ch)
{
  if (ch >= 'a' && ch <= 'z') ch -= 32;
  if (ch < 32 || ch > 90) ch = ' ';
  const uint8_t *glyph = font5x7[ch - 32];
  for (int8_t col = 0; col < 5; ++col) {
    for (int8_t row = 0; row < 7; ++row) {
      bool on = (glyph[col] & (1 << row)) != 0;
      if (!on && draw_color != 0) continue;
      for (int8_t sy = 0; sy < FONT_SCALE; ++sy) {
        for (int8_t sx = 0; sx < FONT_SCALE; ++sx) {
          fb_put(x + col * FONT_SCALE + sx, y + row * FONT_SCALE + sy, on ? active_pixel() : false);
        }
      }
    }
  }
}

uint32_t astra_hal_get_ticks(void)
{
  return (uint32_t)(esp_timer_get_time() / 1000ULL);
}

void astra_hal_delay(uint32_t ms)
{
  vTaskDelay(pdMS_TO_TICKS(ms));
}

void astra_oled_set_font(void *font) { (void)font; }
void astra_oled_set_font_mode(uint8_t mode) { (void)mode; }
void astra_oled_set_font_direction(uint8_t direction) { (void)direction; }
int16_t astra_oled_get_str_height(void) { return 8 * FONT_SCALE; }
int16_t astra_oled_get_str_width(const char *str) { return str == NULL ? 0 : (int16_t)(strlen(str) * 6 * FONT_SCALE); }
int16_t astra_oled_get_utf8_width(const char *str) { return astra_oled_get_str_width(str); }

void astra_oled_set_draw_color(uint8_t color)
{
  draw_color = color;
}

void astra_oled_draw_pixel(int16_t x, int16_t y)
{
  if (draw_color == 2) fb_put(x, y, !fb_get(x, y));
  else fb_put(x, y, active_pixel());
}

void astra_oled_draw_h_line(int16_t x, int16_t y, int16_t l)
{
  for (int16_t i = 0; i < l; ++i) astra_oled_draw_pixel(x + i, y);
}

void astra_oled_draw_v_line(int16_t x, int16_t y, int16_t h)
{
  for (int16_t i = 0; i < h; ++i) astra_oled_draw_pixel(x, y + i);
}

void astra_oled_draw_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
  int16_t dx = abs(x1 - x0);
  int16_t sx = x0 < x1 ? 1 : -1;
  int16_t dy = -abs(y1 - y0);
  int16_t sy = y0 < y1 ? 1 : -1;
  int16_t err = dx + dy;
  while (true) {
    astra_oled_draw_pixel(x0, y0);
    if (x0 == x1 && y0 == y1) break;
    int16_t e2 = 2 * err;
    if (e2 >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}

void astra_oled_draw_box(int16_t x, int16_t y, int16_t w, int16_t h)
{
  for (int16_t yy = 0; yy < h; ++yy) astra_oled_draw_h_line(x, y + yy, w);
}

void astra_oled_draw_frame(int16_t x, int16_t y, int16_t w, int16_t h)
{
  astra_oled_draw_h_line(x, y, w);
  astra_oled_draw_h_line(x, y + h - 1, w);
  astra_oled_draw_v_line(x, y, h);
  astra_oled_draw_v_line(x + w - 1, y, h);
}

void astra_oled_draw_circle(int16_t x0, int16_t y0, int16_t r)
{
  int16_t x = -r;
  int16_t y = 0;
  int16_t err = 2 - 2 * r;
  do {
    astra_oled_draw_pixel(x0 - x, y0 + y);
    astra_oled_draw_pixel(x0 - y, y0 - x);
    astra_oled_draw_pixel(x0 + x, y0 - y);
    astra_oled_draw_pixel(x0 + y, y0 + x);
    int16_t e2 = err;
    if (e2 <= y) err += ++y * 2 + 1;
    if (e2 > x || err > y) err += ++x * 2 + 1;
  } while (x < 0);
}

void astra_oled_draw_r_box(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r)
{
  (void)r;
  astra_oled_draw_box(x, y, w, h);
}

void astra_oled_draw_r_frame(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r)
{
  (void)r;
  astra_oled_draw_frame(x, y, w, h);
}

void astra_oled_draw_h_dotted_line(int16_t x, int16_t y, int16_t l)
{
  for (int16_t i = 0; i < l; i += 2) astra_oled_draw_pixel(x + i, y);
}

void astra_oled_draw_v_dotted_line(int16_t x, int16_t y, int16_t h)
{
  for (int16_t i = 0; i < h; i += 2) astra_oled_draw_pixel(x, y + i);
}

void astra_oled_draw_bitmap(int16_t x, int16_t y, int16_t w, int16_t h, const uint8_t *bitmap)
{
  if (bitmap == NULL) return;
  for (int16_t yy = 0; yy < h; ++yy) {
    for (int16_t xx = 0; xx < w; ++xx) {
      uint16_t index = yy * w + xx;
      if (bitmap[index >> 3] & (0x80 >> (index & 7))) astra_oled_draw_pixel(x + xx, y + yy);
    }
  }
}

void astra_oled_draw_str(int16_t x, int16_t y, const char *str)
{
  if (str == NULL) return;
  int16_t cursor = x;
  int16_t baseline_y = y - 7 * FONT_SCALE;
  while (*str != '\0') {
    draw_char(cursor, baseline_y, *str++);
    cursor += 6 * FONT_SCALE;
  }
}

void astra_oled_draw_utf8(int16_t x, int16_t y, const char *str)
{
  astra_oled_draw_str(x, y, str);
}

void astra_oled_clear_buffer(void)
{
  memset(fb, 0, sizeof(fb));
}

void astra_oled_send_buffer(void)
{
  for (int16_t y = 0; y < ASTRA_ESP32C6_LCD_HEIGHT; ++y) {
    for (int16_t x = 0; x < ASTRA_ESP32C6_LCD_WIDTH; ++x) line_buffer[x] = COLOR_BG;

    for (int16_t x = 0; x < ASTRA_ESP32C6_LCD_WIDTH; ++x) {
      line_buffer[x] = fb_get(x, y) ? COLOR_FG : COLOR_BG;
    }

    lcd_set_window(0, y, ASTRA_ESP32C6_LCD_WIDTH - 1, y);
    lcd_data((uint8_t *)line_buffer, sizeof(line_buffer));
  }
}

void astra_oled_send_area_buffer(int16_t x, int16_t y, int16_t w, int16_t h)
{
  (void)x;
  (void)y;
  (void)w;
  (void)h;
  astra_oled_send_buffer();
}

void astra_oled_dump_ascii(void)
{
  puts("ASTRA_SCREEN_BEGIN 86x40");
  for (int16_t row = 0; row < ASCII_DUMP_HEIGHT; ++row) {
    int16_t y0 = row * OLED_HEIGHT / ASCII_DUMP_HEIGHT;
    int16_t y1 = (row + 1) * OLED_HEIGHT / ASCII_DUMP_HEIGHT;
    for (int16_t col = 0; col < ASCII_DUMP_WIDTH; ++col) {
      int16_t x0 = col * OLED_WIDTH / ASCII_DUMP_WIDTH;
      int16_t x1 = (col + 1) * OLED_WIDTH / ASCII_DUMP_WIDTH;
      bool on = false;
      for (int16_t y = y0; y < y1 && !on; ++y) {
        for (int16_t x = x0; x < x1; ++x) {
          if (fb_get(x, y)) {
            on = true;
            break;
          }
        }
      }
      putchar(on ? '#' : '.');
    }
    putchar('\n');
  }
  puts("ASTRA_SCREEN_END");
}

void astra_esp32c6_lcd_set_backlight(uint8_t percent)
{
  if (percent > ASTRA_ESP32C6_LCD_MAX_BACKLIGHT) percent = ASTRA_ESP32C6_LCD_MAX_BACKLIGHT;
  ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, (uint32_t)percent * 1023 / 100));
  ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0));
}

void astra_ui_driver_init(void)
{
  ESP_LOGI(TAG, "configure gpio");
  gpio_config_t output = {
    .pin_bit_mask = (1ULL << PIN_LCD_DC) | (1ULL << PIN_LCD_RST),
    .mode = GPIO_MODE_OUTPUT,
  };
  ESP_ERROR_CHECK(gpio_config(&output));

  gpio_config_t button = {
    .pin_bit_mask = (1ULL << ASTRA_ESP32C6_LCD_BUTTON_BOOT),
    .mode = GPIO_MODE_INPUT,
    .pull_up_en = GPIO_PULLUP_ENABLE,
  };
  ESP_ERROR_CHECK(gpio_config(&button));

  ESP_LOGI(TAG, "configure backlight pwm");
  ledc_timer_config_t timer = {
    .speed_mode = LEDC_LOW_SPEED_MODE,
    .duty_resolution = LEDC_TIMER_10_BIT,
    .timer_num = LEDC_TIMER_0,
    .freq_hz = 5000,
    .clk_cfg = LEDC_AUTO_CLK,
  };
  ESP_ERROR_CHECK(ledc_timer_config(&timer));

  ledc_channel_config_t channel = {
    .gpio_num = PIN_BACKLIGHT,
    .speed_mode = LEDC_LOW_SPEED_MODE,
    .channel = LEDC_CHANNEL_0,
    .timer_sel = LEDC_TIMER_0,
    .duty = 0,
  };
  ESP_ERROR_CHECK(ledc_channel_config(&channel));

  gpio_set_level(PIN_LCD_RST, 1);
  astra_hal_delay(10);
  gpio_set_level(PIN_LCD_RST, 0);
  astra_hal_delay(20);
  gpio_set_level(PIN_LCD_RST, 1);
  astra_hal_delay(120);

  ESP_LOGI(TAG, "configure spi");
  spi_bus_config_t bus = {
    .mosi_io_num = PIN_MOSI,
    .miso_io_num = PIN_MISO,
    .sclk_io_num = PIN_SCLK,
    .quadwp_io_num = -1,
    .quadhd_io_num = -1,
    .max_transfer_sz = ASTRA_ESP32C6_LCD_WIDTH * sizeof(uint16_t),
  };
  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));

  spi_device_interface_config_t dev = {
    .clock_speed_hz = SPI_FREQ_HZ,
    .mode = 0,
    .spics_io_num = PIN_LCD_CS,
    .queue_size = 4,
  };
  ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &dev, &lcd_spi));

  astra_esp32c6_lcd_set_backlight(35);

  ESP_LOGI(TAG, "init st7789");
  lcd_cmd(0x11);
  astra_hal_delay(120);
  lcd_cmd(0x36);
  lcd_byte(0x00);
  lcd_cmd(0x3A);
  lcd_byte(0x55);
  lcd_cmd(0xB0);
  lcd_byte(0x00);
  lcd_byte(0xE8);
  lcd_cmd(0xB2);
  uint8_t b2[] = {0x0C, 0x0C, 0x00, 0x33, 0x33};
  lcd_data(b2, sizeof(b2));
  lcd_cmd(0xB7);
  lcd_byte(0x35);
  lcd_cmd(0xBB);
  lcd_byte(0x35);
  lcd_cmd(0xC0);
  lcd_byte(0x2C);
  lcd_cmd(0xC2);
  lcd_byte(0x01);
  lcd_cmd(0xC3);
  lcd_byte(0x13);
  lcd_cmd(0xC4);
  lcd_byte(0x20);
  lcd_cmd(0xC6);
  lcd_byte(0x0F);
  lcd_cmd(0xD0);
  lcd_byte(0xA4);
  lcd_byte(0xA1);
  lcd_cmd(0xD6);
  lcd_byte(0xA1);
  lcd_cmd(0x21);
  lcd_cmd(0x29);
  astra_hal_delay(20);
  ESP_LOGI(TAG, "clear lcd");
  lcd_fill(COLOR_BG);
  ESP_LOGI(TAG, "lcd ready");
}
