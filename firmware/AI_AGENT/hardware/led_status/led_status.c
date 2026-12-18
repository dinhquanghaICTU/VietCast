
#include "stdbool.h"

#include "led_status.h"
#include "led_strip.h"


#define LED_RGB_GPIO  48  

void led_status_init();


static led_strip_handle_t led_strip;

void led_status_init(void)
{
    led_strip_config_t strip_cfg = {
        .strip_gpio_num = LED_RGB_GPIO,
        .max_leds = 1,
    };
    led_strip_rmt_config_t rmt_cfg = {
        .resolution_hz = 10 * 1000 * 1000, 
    };
    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_cfg, &rmt_cfg, &led_strip));
    led_strip_clear(led_strip);
}

void led_status_set(uint8_t r, uint8_t g, uint8_t b)
{
    led_strip_set_pixel(led_strip, 0, r, g, b);
    led_strip_refresh(led_strip);
}

static m_led_t s_led_state = LED_STATUS_BLE_DIS;

void led_set_status_state(m_led_t state)
{
    
    switch (state)
    {
    case LED_STATUS_ONLINE:
        led_status_set(0, 0, 30);   
        break;
    case LED_STATUS_MQTT_ERR:
        led_status_set(30, 25, 0);  
        break;
    case LED_STATUS_BLE_DIS:
        led_status_set(30, 0, 0);   
        break;
    case LED_STATUS_WIFI_CONNETING:
        led_status_set(0, 30, 0);   
        break;
    case LED_STATUS_OFF:
        led_status_set(0, 0, 0);    
        break;
    default :
        led_status_set(0, 0, 0);    
        break;
    }
}

m_led_t led_get_status_state(void)
{
    return s_led_state;
}