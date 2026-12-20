#include "button.h"

#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "HW_BUTTON";

static button_event_cb_t s_cb = NULL;
static void *s_cb_arg = NULL;
static TaskHandle_t s_btn_task = NULL;

static bool s_last_raw = false;
static bool s_stable_pressed = false;
static bool s_long_fired = false;
static int64_t s_last_change_ms = 0;
static int64_t s_press_start_ms = 0;

static int64_t now_ms(void)
{
    return esp_timer_get_time() / 1000;
}

esp_err_t button_init(void)
{
    gpio_config_t io_cfg = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = (BUTTON_ACTIVE_LEVEL == 0) ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE,
        .pull_down_en = (BUTTON_ACTIVE_LEVEL == 1) ? GPIO_PULLDOWN_ENABLE : GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };

    esp_err_t err = gpio_config(&io_cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "gpio_config failed: %s", esp_err_to_name(err));
        return err;
    }

    s_last_raw = button_is_pressed();
    s_stable_pressed = s_last_raw;
    s_long_fired = false;
    s_last_change_ms = now_ms();

    ESP_LOGI(TAG, "Button initialized on GPIO%d (active=%d)",
             (int)BUTTON_GPIO, BUTTON_ACTIVE_LEVEL);
    return ESP_OK;
}

void button_register_cb(button_event_cb_t cb, void *arg)
{
    s_cb = cb;
    s_cb_arg = arg;
}

bool button_is_pressed(void)
{
    return (gpio_get_level(BUTTON_GPIO) == BUTTON_ACTIVE_LEVEL);
}

void button_poll(void)
{
    int64_t t = now_ms();
    bool raw = button_is_pressed();

    if (raw != s_last_raw) {
        s_last_raw = raw;
        s_last_change_ms = t;
    }

    
    if ((t - s_last_change_ms) >= BUTTON_DEBOUNCE_MS) {
        if (raw != s_stable_pressed) {
            s_stable_pressed = raw;
            if (s_stable_pressed) {
                
                s_press_start_ms = t;
                s_long_fired = false;
            } else {
                
                if (!s_long_fired) {
                    ESP_LOGI(TAG, "Button SHORT_PRESS");
                    if (s_cb) {
                        s_cb(BUTTON_EVENT_SHORT_PRESS, s_cb_arg);
                    }
                }
            }
        }
    }

    
    if (s_stable_pressed && !s_long_fired &&
        (t - s_press_start_ms) >= BUTTON_LONG_PRESS_MS) {
        s_long_fired = true;
        ESP_LOGW(TAG, "Button LONG_PRESS (%d ms)", BUTTON_LONG_PRESS_MS);
        if (s_cb) {
            s_cb(BUTTON_EVENT_LONG_PRESS, s_cb_arg);
        }
    }
}

static void button_task_loop(void *arg)
{
    (void)arg;
    while (1) {
        button_poll();
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

esp_err_t button_start_task(void)
{
    if (s_btn_task != NULL) {
        return ESP_OK;
    }
    BaseType_t ok = xTaskCreate(button_task_loop, "button_task", 2048, NULL, 4, &s_btn_task);
    return (ok == pdPASS) ? ESP_OK : ESP_ERR_NO_MEM;
}
