#ifndef __APP_H__
#define __APP_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    IDELL,
    BLE_CONFIG,
    BLE_RECONNECT,
    WIFI_CONNECTING,
    WIFI_CONNECTED,
    MQTT_CONNECT,
    ERROR
} a_state;

typedef struct {
    a_state state;
    a_state next_state;

    bool ble_started;
    bool mqtt_started;
    bool has_new_cred;
    bool need_save_cred;
    bool wifi_failed;

    char ssid[33];
    char password[65];

    int64_t state_enter_ms;
    int64_t last_heartbeat_ms;
} a_app;

void app_init(void);
void app_process(void);
void app_set_state(a_state next);
a_state app_get_state(void);
void app_reset_wifi(void);

#ifdef __cplusplus
}
#endif

#endif /* __APP_H__ */
