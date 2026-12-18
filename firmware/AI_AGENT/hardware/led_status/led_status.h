#ifndef __LED_STATUS__
#define __LED_STATUS__

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    LED_STATUS_ONLINE,
    LED_STATUS_MQTT_ERR,
    LED_STATUS_BLE_DIS,
    LED_STATUS_WIFI_CONNETING,
    LED_STATUS_OFF

}m_led_t;

void led_status_init(void);
void led_status_set(uint8_t r, uint8_t g, uint8_t b);

void led_set_status_state(m_led_t state);
m_led_t led_get_status_state(void);



#endif /* __LED_STATUS__ */
