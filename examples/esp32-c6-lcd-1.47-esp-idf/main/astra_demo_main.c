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
#include "nvs.h"
#include "nvs_flash.h"

static const char *TAG = "astra_demo";
static const char *NVS_NAMESPACE = "astra_state";

static bool wifi_enabled = true;
static bool sd_enabled = false;
static int16_t brightness = 35;

static void clamp_state(void)
{
  if (brightness < 5) brightness = 5;
  if (brightness > ASTRA_ESP32C6_LCD_MAX_BACKLIGHT) brightness = ASTRA_ESP32C6_LCD_MAX_BACKLIGHT;
}

static void save_state(void)
{
  nvs_handle_t handle;
  esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
  if (err != ESP_OK) {
    ESP_LOGW(TAG, "nvs open for save failed: %s", esp_err_to_name(err));
    return;
  }

  clamp_state();
  ESP_ERROR_CHECK_WITHOUT_ABORT(nvs_set_u8(handle, "wifi", wifi_enabled ? 1 : 0));
  ESP_ERROR_CHECK_WITHOUT_ABORT(nvs_set_u8(handle, "sd", sd_enabled ? 1 : 0));
  ESP_ERROR_CHECK_WITHOUT_ABORT(nvs_set_i16(handle, "bright", brightness));
  ESP_ERROR_CHECK_WITHOUT_ABORT(nvs_commit(handle));
  nvs_close(handle);
}

static void load_state(void)
{
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    err = nvs_flash_init();
  }
  ESP_ERROR_CHECK(err);

  nvs_handle_t handle;
  err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);
  if (err == ESP_ERR_NVS_NOT_FOUND) {
    clamp_state();
    save_state();
    return;
  }
  if (err != ESP_OK) {
    ESP_LOGW(TAG, "nvs open for load failed: %s", esp_err_to_name(err));
    clamp_state();
    return;
  }

  uint8_t stored_bool = 0;
  if (nvs_get_u8(handle, "wifi", &stored_bool) == ESP_OK) wifi_enabled = stored_bool != 0;
  if (nvs_get_u8(handle, "sd", &stored_bool) == ESP_OK) sd_enabled = stored_bool != 0;
  (void)nvs_get_i16(handle, "bright", &brightness);
  nvs_close(handle);

  clamp_state();
}

static const char *item_type_name(astra_list_item_type_t type)
{
  switch (type) {
    case list_item: return "list";
    case switch_item: return "switch";
    case slider_item: return "slider";
    case user_item: return "user";
    case button_item: return "button";
    default: return "unknown";
  }
}

static void log_remote_status(void)
{
  astra_selector_t *selector = astra_get_selector();
  astra_list_item_t *item = selector->selected_item;
  const char *label = item && item->content ? item->content : "<none>";
  const char *parent = item && item->parent && item->parent->content ? item->parent->content : "<none>";
  uint8_t child_count = item && item->parent ? item->parent->child_num : 0;

  ESP_LOGI(TAG,
           "status uptime_ms=%lu selected=\"%s\" type=%s index=%u/%u parent=\"%s\" layer=%u brightness=%d max_brightness=%d wifi=%d sd=%d in_astra=%d",
           (unsigned long)astra_hal_get_ticks(),
           label,
           item ? item_type_name(item->type) : "none",
           selector->selected_index,
           child_count,
           parent,
           item ? item->layer : 0,
           brightness,
           ASTRA_ESP32C6_LCD_MAX_BACKLIGHT,
           wifi_enabled,
           sd_enabled,
           in_astra);
}

static void on_brightness_changed(void)
{
  clamp_state();
  astra_esp32c6_lcd_set_backlight((uint8_t)brightness);
  save_state();
}

static void show_about(void)
{
  astra_push_pop_up("ESP32-C6 LCD", 1600);
}

static void show_sd_status(void)
{
  save_state();
  astra_push_info_bar(sd_enabled ? "SD ON" : "SD OFF", 1400);
}

static void on_wifi_changed(void)
{
  save_state();
}

static void build_menu(void)
{
  astra_list_item_t *root = astra_get_root_list();
  astra_list_item_t *device = astra_new_list_item("Device", list_icon);
  astra_list_item_t *system = astra_new_list_item("System", list_icon);

  astra_push_item_to_list(root, device);
  astra_push_item_to_list(root, system);
  astra_push_item_to_list(root, astra_new_switch_item("WiFi", &wifi_enabled, NULL, on_wifi_changed, switch_icon));
  astra_push_item_to_list(root, astra_new_slider_item("Bright", &brightness, 5, 5, ASTRA_ESP32C6_LCD_MAX_BACKLIGHT, NULL, on_brightness_changed, slider_icon));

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
  load_state();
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

  uint32_t last_remote_dump_at = 0;
  while (true) {
    handle_button();
    oled_clear_buffer();
    astra_ui_main_core();
    astra_ui_widget_core();
    oled_send_buffer();

    uint32_t now = astra_hal_get_ticks();
    if (now - last_remote_dump_at >= 5000) {
      last_remote_dump_at = now;
      log_remote_status();
      astra_oled_dump_ascii();
    }

    vTaskDelay(pdMS_TO_TICKS(16));
  }
}
