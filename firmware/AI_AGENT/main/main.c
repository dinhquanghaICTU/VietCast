#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "app.h"

void app_main(void)
{
    app_init();

    while (1) {
        app_process();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
