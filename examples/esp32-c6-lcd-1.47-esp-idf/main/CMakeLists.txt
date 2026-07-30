set(ASTRA_ROOT ../../../Source_code)

idf_component_register(
    SRCS
        astra_demo_main.c
        astra_esp32c6_lcd_driver.c
        ${ASTRA_ROOT}/astra_ui_core.c
        ${ASTRA_ROOT}/astra_ui_draw_driver.c
        ${ASTRA_ROOT}/astra_ui_drawer.c
        ${ASTRA_ROOT}/astra_ui_item.c
    INCLUDE_DIRS
        .
        ${ASTRA_ROOT}
    REQUIRES
        driver
        esp_timer
        nvs_flash
)

target_compile_definitions(${COMPONENT_LIB} PRIVATE ASTRA_UI_ESP32C6_LCD_147)
