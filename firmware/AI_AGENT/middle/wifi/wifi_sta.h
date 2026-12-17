#ifndef __WIFI_STA_H__
#define __WIFI_STA_H__

#include <stdbool.h>
#include "esp_err.h"

#define WIFI_STA_MAX_RETRY      5
#define WIFI_STA_SSID_MAX_LEN   32
#define WIFI_STA_PASS_MAX_LEN   64
#define WIFI_STA_IP_MAX_LEN     16

typedef void (*wifi_sta_got_ip_cb_t)(const char *ip_str);
typedef void (*wifi_sta_disconnect_cb_t)(int reason);

/**
 * @brief Initialize Wi-Fi stack in Station (STA) mode.
 *        Automatically reconnects if valid credentials were previously saved in NVS.
 */
esp_err_t wifi_station_init(void);

/**
 * @brief Connect to a Wi-Fi AP in Station mode and persist credentials to NVS.
 */
esp_err_t wifi_station_connect(const char *ssid, const char *password);

/**
 * @brief Disconnect from the current Wi-Fi AP (disables auto-retry until next connect).
 */
esp_err_t wifi_station_disconnect(void);

/**
 * @brief Returns true if STA currently has an IP address.
 */
bool wifi_station_is_connected(void);

/**
 * @brief Returns cached IPv4 string (e.g. "192.168.1.100"), or "" if disconnected.
 */
const char *wifi_station_get_ip(void);

void wifi_station_register_got_ip_cb(wifi_sta_got_ip_cb_t cb);
void wifi_station_register_disconnect_cb(wifi_sta_disconnect_cb_t cb);

#endif /* __WIFI_STA_H__ */
