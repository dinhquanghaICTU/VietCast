#include "app.h"

#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "app_mqtt.h"
#include "ble.h"
#include "flash.h"
#include "led_status.h"
#include "wifi_sta.h"

static const char *TAG = "APP_SM";

#define MQTT_CONNECT_TIMEOUT_MS   10000
#define ERROR_RETRY_DELAY_MS      3000
#define HEARTBEAT_INTERVAL_MS     10000

static a_app g_app = {
    .state = IDELL,
    .next_state = IDELL,
};

static int64_t now_ms(void)
{
    return esp_timer_get_time() / 1000;
}



static void on_ble_cred_received(const char *username, const char *password)
{
    if (!username || username[0] == '\0') {
        return;
    }

    strncpy(g_app.ssid, username, sizeof(g_app.ssid) - 1);
    g_app.ssid[sizeof(g_app.ssid) - 1] = '\0';

    if (password) {
        strncpy(g_app.password, password, sizeof(g_app.password) - 1);
        g_app.password[sizeof(g_app.password) - 1] = '\0';
    } else {
        g_app.password[0] = '\0';
    }

    g_app.has_new_cred = true;
    g_app.need_save_cred = true;
    g_app.wifi_failed = false;
    ESP_LOGI(TAG, "[BLE] Received Wi-Fi credentials -> SSID: %s", g_app.ssid);
}

static void on_wifi_got_ip(const char *ip_str)
{
    ESP_LOGI(TAG, "[WIFI] Got IP: %s", ip_str ? ip_str : "");
    g_app.wifi_failed = false;
    app_set_state(WIFI_CONNECTED);
}

static void on_wifi_disconnected(int reason)
{
    ESP_LOGW(TAG, "[WIFI] Disconnected permanently (reason=%d)", reason);
    g_app.wifi_failed = true;
}

static void on_mqtt_data_received(const char *topic, int topic_len,
                                  const char *data, int data_len,
                                  void *arg)
{
    (void)arg;
    ESP_LOGI(TAG, "[MQTT] RX [%.*s] -> %.*s", topic_len, topic, data_len, data);

    if (strncmp(topic, TOPIC_KARAOKE_COMMAND, topic_len) == 0) {
        
    } else if (strncmp(topic, TOPIC_KARAOKE_OTA, topic_len) == 0) {
        
    }
}

static void on_mqtt_state_changed(app_mqtt_state_t state, void *arg)
{
    (void)arg;
    if (state == MQTT_STATE_CONNECTED) {
        ESP_LOGI(TAG, "[MQTT] Connected!");
    } else if (state == MQTT_STATE_DISCONNECTED) {
        ESP_LOGW(TAG, "[MQTT] Disconnected!");
    } else if (state == MQTT_STATE_ERROR) {
        ESP_LOGE(TAG, "[MQTT] Error!");
    }
}


void app_set_state(a_state next)
{
    if (g_app.next_state != next) {
        g_app.next_state = next;
    }
}

a_state app_get_state(void)
{
    return g_app.state;
}

static void ensure_ble_started(void)
{
    if (!g_app.ble_started) {
        if (ble_init() == ESP_OK) {
            g_app.ble_started = true;
            ESP_LOGI(TAG, "[BLE] Advertising as '%s'", BLE_DEVICE_NAME);
        } else {
            ESP_LOGE(TAG, "[BLE] Init failed");
        }
    }
}


void app_init(void)
{
    memset(&g_app, 0, sizeof(g_app));

    led_status_init();
    ESP_ERROR_CHECK(flash_init());
    led_set_status_state(LED_STATUS_WIFI_CONNETING);

    
    ble_register_cred_cb(on_ble_cred_received);

    
    wifi_station_register_got_ip_cb(on_wifi_got_ip);
    wifi_station_register_disconnect_cb(on_wifi_disconnected);
    ESP_ERROR_CHECK(wifi_station_init());

    
    app_mqtt_register_data_cb(on_mqtt_data_received, NULL);
    app_mqtt_register_state_cb(on_mqtt_state_changed, NULL);
    ESP_ERROR_CHECK(app_mqtt_init(NULL));

    
    if (flash_load_wifi_credentials(g_app.ssid, sizeof(g_app.ssid),
                                    g_app.password, sizeof(g_app.password)) == ESP_OK &&
        g_app.ssid[0] != '\0') {
        ESP_LOGI(TAG, "Found saved Wi-Fi in Flash '%s' -> WIFI_CONNECTING", g_app.ssid);
        wifi_station_connect(g_app.ssid, g_app.password);
        g_app.state = WIFI_CONNECTING;
        g_app.next_state = WIFI_CONNECTING;
    } else {
        ESP_LOGW(TAG, "No saved Wi-Fi in Flash -> BLE_CONFIG");
        g_app.state = BLE_CONFIG;
        g_app.next_state = BLE_CONFIG;
    }

    g_app.state_enter_ms = now_ms();
}

void app_process(void)
{
    
    if (g_app.state != g_app.next_state) {
        ESP_LOGI(TAG, "State: %d -> %d", g_app.state, g_app.next_state);
        g_app.state = g_app.next_state;
        g_app.state_enter_ms = now_ms();
    }

    
    if (g_app.has_new_cred) {
        g_app.has_new_cred = false;
        ESP_LOGI(TAG, "Applying new Wi-Fi from BLE: %s", g_app.ssid);
        wifi_station_connect(g_app.ssid, g_app.password);
        app_set_state(WIFI_CONNECTING);
        return;
    }

    switch (g_app.state) {
    case BLE_CONFIG:
        led_set_status_state(LED_STATUS_BLE_DIS);
        ensure_ble_started();
        break;

    case BLE_RECONNECT:
        led_set_status_state(LED_STATUS_BLE_DIS);
        ensure_ble_started();
        break;

    case WIFI_CONNECTING:
        led_set_status_state(LED_STATUS_WIFI_CONNETING);
        if (wifi_station_is_connected()) {
            app_set_state(WIFI_CONNECTED);
        } else if (g_app.wifi_failed) {
            g_app.wifi_failed = false;
            ESP_LOGW(TAG, "Wi-Fi connect failed -> BLE_RECONNECT");
            app_set_state(BLE_RECONNECT);
        }
        break;

    case WIFI_CONNECTED:
        ESP_LOGI(TAG, "Wi-Fi Ready (IP=%s) -> MQTT_CONNECT", wifi_station_get_ip());
        if (g_app.need_save_cred && g_app.ssid[0] != '\0') {
            flash_save_wifi_credentials(g_app.ssid, g_app.password);
            g_app.need_save_cred = false;
        }
        app_set_state(MQTT_CONNECT);
        break;

    case MQTT_CONNECT:
        if (!wifi_station_is_connected()) {
            app_set_state(WIFI_CONNECTING);
            break;
        }

        if (!g_app.mqtt_started) {
            if (app_mqtt_start() == ESP_OK) {
                g_app.mqtt_started = true;
            } else {
                app_set_state(ERROR);
                break;
            }
        }

        if (app_mqtt_is_connected()) {
            led_set_status_state(LED_STATUS_ONLINE);
            app_mqtt_publish(
                TOPIC_KARAOKE_STATUS,
                "{\"is_online\":true,\"state\":\"READY\",\"version\":\"1.0.0\"}",
                1, 0);
            g_app.last_heartbeat_ms = now_ms();
            app_set_state(IDELL);
        } else if (now_ms() - g_app.state_enter_ms > MQTT_CONNECT_TIMEOUT_MS) {
            ESP_LOGE(TAG, "MQTT connect timeout -> ERROR");
            app_set_state(ERROR);
        }
        break;

    case IDELL:
        
        if (!wifi_station_is_connected()) {
            led_set_status_state(LED_STATUS_WIFI_CONNETING);
            app_set_state(WIFI_CONNECTING);
            break;
        }

        if (!app_mqtt_is_connected()) {
            led_set_status_state(LED_STATUS_MQTT_ERR);
            app_set_state(MQTT_CONNECT);
            break;
        }

        led_set_status_state(LED_STATUS_ONLINE);

        
        if (now_ms() - g_app.last_heartbeat_ms >= HEARTBEAT_INTERVAL_MS) {
            g_app.last_heartbeat_ms = now_ms();
            app_mqtt_publish(
                TOPIC_KARAOKE_STATUS,
                "{\"is_online\":true,\"state\":\"READY\",\"version\":\"1.0.0\"}",
                1, 0);
        }
        break;

    case ERROR:
        led_set_status_state(LED_STATUS_MQTT_ERR);
        if (now_ms() - g_app.state_enter_ms >= ERROR_RETRY_DELAY_MS) {
            if (wifi_station_is_connected()) {
                app_set_state(MQTT_CONNECT);
            } else {
                app_set_state(BLE_RECONNECT);
            }
        }
        break;

    default:
        app_set_state(ERROR);
        break;
    }
}

void app_reset_wifi(void)
{
    ESP_LOGW(TAG, "Resetting Wi-Fi credentials -> BLE_CONFIG");
    flash_erase_wifi_credentials();
    wifi_station_disconnect();
    memset(g_app.ssid, 0, sizeof(g_app.ssid));
    memset(g_app.password, 0, sizeof(g_app.password));
    g_app.has_new_cred = false;
    g_app.need_save_cred = false;
    g_app.wifi_failed = false;
    app_set_state(BLE_CONFIG);
}
