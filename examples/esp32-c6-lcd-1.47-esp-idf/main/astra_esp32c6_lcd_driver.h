#pragma once

#include <stdint.h>

#define ASTRA_ESP32C6_LCD_WIDTH 172
#define ASTRA_ESP32C6_LCD_HEIGHT 320
#define ASTRA_ESP32C6_LCD_BUTTON_BOOT 9
#define ASTRA_ESP32C6_LCD_MAX_BACKLIGHT 40

#define OLED_WIDTH ASTRA_ESP32C6_LCD_WIDTH
#define OLED_HEIGHT ASTRA_ESP32C6_LCD_HEIGHT

#define u8g2_font_my_chinese ((void *)0)

#define get_ticks() astra_hal_get_ticks()
#define delay(ms) astra_hal_delay(ms)
#define oled_set_font(font) astra_oled_set_font(font)
#define oled_draw_str(x, y, str) astra_oled_draw_str((x), (y), (str))
#define oled_draw_UTF8(x, y, str) astra_oled_draw_utf8((x), (y), (str))
#define oled_get_str_width(str) astra_oled_get_str_width(str)
#define oled_get_UTF8_width(str) astra_oled_get_utf8_width(str)
#define oled_get_str_height() astra_oled_get_str_height()
#define oled_draw_pixel(x, y) astra_oled_draw_pixel((x), (y))
#define oled_draw_circle(x, y, r) astra_oled_draw_circle((x), (y), (r))
#define oled_draw_R_box(x, y, w, h, r) astra_oled_draw_r_box((x), (y), (w), (h), (r))
#define oled_draw_box(x, y, w, h) astra_oled_draw_box((x), (y), (w), (h))
#define oled_draw_frame(x, y, w, h) astra_oled_draw_frame((x), (y), (w), (h))
#define oled_draw_R_frame(x, y, w, h, r) astra_oled_draw_r_frame((x), (y), (w), (h), (r))
#define oled_draw_H_line(x, y, l) astra_oled_draw_h_line((x), (y), (l))
#define oled_draw_V_line(x, y, h) astra_oled_draw_v_line((x), (y), (h))
#define oled_draw_line(x1, y1, x2, y2) astra_oled_draw_line((x1), (y1), (x2), (y2))
#define oled_draw_H_dotted_line(x, y, l) astra_oled_draw_h_dotted_line((x), (y), (l))
#define oled_draw_V_dotted_line(x, y, h) astra_oled_draw_v_dotted_line((x), (y), (h))
#define oled_draw_bMP(x, y, w, h, bitMap) astra_oled_draw_bitmap((x), (y), (w), (h), (bitMap))
#define oled_set_draw_color(color) astra_oled_set_draw_color(color)
#define oled_set_font_mode(mode) astra_oled_set_font_mode(mode)
#define oled_set_font_direction(dir) astra_oled_set_font_direction(dir)
#define oled_clear_buffer() astra_oled_clear_buffer()
#define oled_send_buffer() astra_oled_send_buffer()
#define oled_send_area_buffer(x, y, w, h) astra_oled_send_area_buffer((x), (y), (w), (h))

uint32_t astra_hal_get_ticks(void);
void astra_hal_delay(uint32_t ms);
void astra_oled_set_font(void *font);
void astra_oled_draw_str(int16_t x, int16_t y, const char *str);
void astra_oled_draw_utf8(int16_t x, int16_t y, const char *str);
int16_t astra_oled_get_str_width(const char *str);
int16_t astra_oled_get_utf8_width(const char *str);
int16_t astra_oled_get_str_height(void);
void astra_oled_draw_pixel(int16_t x, int16_t y);
void astra_oled_draw_circle(int16_t x, int16_t y, int16_t r);
void astra_oled_draw_r_box(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r);
void astra_oled_draw_box(int16_t x, int16_t y, int16_t w, int16_t h);
void astra_oled_draw_frame(int16_t x, int16_t y, int16_t w, int16_t h);
void astra_oled_draw_r_frame(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r);
void astra_oled_draw_h_line(int16_t x, int16_t y, int16_t l);
void astra_oled_draw_v_line(int16_t x, int16_t y, int16_t h);
void astra_oled_draw_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1);
void astra_oled_draw_h_dotted_line(int16_t x, int16_t y, int16_t l);
void astra_oled_draw_v_dotted_line(int16_t x, int16_t y, int16_t h);
void astra_oled_draw_bitmap(int16_t x, int16_t y, int16_t w, int16_t h, const uint8_t *bitmap);
void astra_oled_set_draw_color(uint8_t color);
void astra_oled_set_font_mode(uint8_t mode);
void astra_oled_set_font_direction(uint8_t direction);
void astra_oled_clear_buffer(void);
void astra_oled_send_buffer(void);
void astra_oled_send_area_buffer(int16_t x, int16_t y, int16_t w, int16_t h);
void astra_ui_driver_init(void);
void astra_esp32c6_lcd_set_backlight(uint8_t percent);
void astra_oled_dump_ascii(void);
