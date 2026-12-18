#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "uart_control.h"
#include "ble.h"
#include "INMP441.h"
#include "led_status.h"

static const char *TAG = "VIETCAST_AI";

void app_main(void)
{
    led_status_init();

    while (1) {
        // led_set_status_state(LED_STATUS_ONLINE);
        // vTaskDelay(1000);
        // led_set_status_state(LED_STATUS_OFF);
        // vTaskDelay(1000);
    }
}
