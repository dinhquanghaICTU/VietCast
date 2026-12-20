#ifndef __BUTTON_H__
#define __BUTTON_H__

#include <stdbool.h>
#include "driver/gpio.h"
#include "esp_err.h"
#include "config.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BUTTON_EVENT_NONE = 0,
    BUTTON_EVENT_SHORT_PRESS,   
    BUTTON_EVENT_LONG_PRESS,    
} button_event_t;

typedef void (*button_event_cb_t)(button_event_t event, void *arg);


esp_err_t button_init(void);


void button_register_cb(button_event_cb_t cb, void *arg);


bool button_is_pressed(void);


void button_poll(void);

esp_err_t button_start_task(void);

#ifdef __cplusplus
}
#endif

#endif 
