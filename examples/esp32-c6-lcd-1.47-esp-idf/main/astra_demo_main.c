#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "astra_esp32c6_lcd_driver.h"
#include "astra_ui_core.h"
#include "astra_ui_item.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "astra_demo";

static bool wifi_enabled = true;
static bool sd_enabled = false;
static int16_t brightness = 35;

static void on_brightness_changed(void)
{
  astra_esp32c6_lcd_set_backlight((uint8_t)brightness);
}

static void show_about(void)
{
  astra_push_pop_up("ESP32-C6 LCD", 1600);
}

static void show_sd_status(void)
{
  astra_push_info_bar(sd_enabled ? "SD ON" : "SD OFF", 1400);
}

static void build_menu(void)
{
  astra_list_item_t *root = astra_get_root_list();
  astra_list_item_t *device = astra_new_list_item("Device", list_icon);
  astra_list_item_t *system = astra_new_list_item("System", list_icon);

  astra_push_item_to_list(root, device);
  astra_push_item_to_list(root, system);
  astra_push_item_to_list(root, astra_new_switch_item("WiFi", &wifi_enabled, NULL, NULL, switch_icon));
  astra_push_item_to_list(root, astra_new_slider_item("Bright", &brightness, 5, 5, 60, NULL, on_brightness_changed, slider_icon));

  astra_push_item_to_list(device, astra_new_button_item("About", show_about, flag_icon));
  astra_push_item_to_list(device, astra_new_switch_item("SD Slot", &sd_enabled, NULL, show_sd_status, switch_icon));
  astra_push_item_to_list(system, astra_new_button_item("Backlight", on_brightness_changed, power_icon));
}

static void handle_button(void)
{
  static int last_level = 1;
  static uint32_t pressed_at = 0;
  static uint32_t last_event_at = 0;

  int level = gpio_get_level(ASTRA_ESP32C6_LCD_BUTTON_BOOT);
  uint32_t now = astra_hal_get_ticks();
  if (level == last_level) return;
  if (now - last_event_at < 35) return;
  last_event_at = now;
  last_level = level;

  if (level == 0) {
    pressed_at = now;
    return;
  }

  uint32_t held = now - pressed_at;
  if (held > 1500) {
    astra_selector_exit_current_item();
  } else if (held > 550) {
    astra_selector_jump_to_selected_item();
  } else {
    astra_selector_go_next_item();
  }
}

void app_main(void)
{
  ESP_LOGI(TAG, "app start");
  astra_ui_driver_init();
  ESP_LOGI(TAG, "driver ready");
  build_menu();
  ESP_LOGI(TAG, "menu ready");
  astra_init_core();
  ESP_LOGI(TAG, "core ready");
  in_astra = true;
  astra_push_info_bar("Astra Lite", 1600);

  ESP_LOGI(TAG, "Astra UI Lite ESP32-C6-LCD-1.47 demo");
  ESP_LOGI(TAG, "BOOT: short=next, long=enter, very long=back");

  while (true) {
    handle_button();
    oled_clear_buffer();
    astra_ui_main_core();
    astra_ui_widget_core();
    oled_send_buffer();
    vTaskDelay(pdMS_TO_TICKS(16));
  }
}
