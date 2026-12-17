#include "wifi_sta.h"

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

static const char *TAG = "WIFI_STA";

#define WIFI_CONNECTED_BIT  BIT0
#define WIFI_FAIL_BIT       BIT1

static EventGroupHandle_t s_wifi_event_group = NULL;
static esp_netif_t *s_sta_netif = NULL;
static bool s_initialized = false;
static bool s_started = false;
static bool s_connected = false;
static bool s_auto_retry = true;
static int s_retry_num = 0;
static char s_ip_str[WIFI_STA_IP_MAX_LEN] = {0};

static wifi_sta_got_ip_cb_t s_got_ip_cb = NULL;
static wifi_sta_disconnect_cb_t s_disconnect_cb = NULL;

static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        ESP_LOGI(TAG, "STA started -> connecting...");
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi_event_sta_disconnected_t *disc = (wifi_event_sta_disconnected_t *)event_data;
        int reason = disc ? disc->reason : -1;

        s_connected = false;
        s_ip_str[0] = '\0';
        if (s_wifi_event_group) {
            xEventGroupClearBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
        }

        if (s_auto_retry && s_retry_num < WIFI_STA_MAX_RETRY) {
            s_retry_num++;
            ESP_LOGW(TAG, "Disconnected (reason=%d), retrying (%d/%d)...",
                     reason, s_retry_num, WIFI_STA_MAX_RETRY);
            esp_wifi_connect();
        } else {
            ESP_LOGE(TAG, "Disconnected (reason=%d), stopped retrying", reason);
            if (s_wifi_event_group) {
                xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
            }
            if (s_disconnect_cb) {
                s_disconnect_cb(reason);
            }
        }
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        snprintf(s_ip_str, sizeof(s_ip_str), IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        s_connected = true;

        ESP_LOGI(TAG, "Connected! Got IP: %s", s_ip_str);
        if (s_wifi_event_group) {
            xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
            xEventGroupClearBits(s_wifi_event_group, WIFI_FAIL_BIT);
        }
        if (s_got_ip_cb) {
            s_got_ip_cb(s_ip_str);
        }
    }
}

esp_err_t wifi_station_init(void)
{
    if (s_initialized) {
        return ESP_OK;
    }

    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    if (ret != ESP_OK) {
        return ret;
    }

    ret = esp_netif_init();
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
        return ret;
    }

    ret = esp_event_loop_create_default();
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
        return ret;
    }

    s_wifi_event_group = xEventGroupCreate();
    if (!s_wifi_event_group) {
        return ESP_ERR_NO_MEM;
    }

    s_sta_netif = esp_netif_create_default_wifi_sta();
    if (!s_sta_netif) {
        return ESP_FAIL;
    }

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ret = esp_wifi_init(&cfg);
    if (ret != ESP_OK) {
        return ret;
    }

    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL, NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL, NULL));

    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_FLASH));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    s_initialized = true;

    wifi_config_t saved_cfg = {0};
    if (esp_wifi_get_config(WIFI_IF_STA, &saved_cfg) == ESP_OK && saved_cfg.sta.ssid[0] != '\0') {
        ESP_LOGI(TAG, "Found saved SSID='%s' in NVS -> auto-connecting", (char *)saved_cfg.sta.ssid);
        s_auto_retry = true;
        s_retry_num = 0;
        ESP_ERROR_CHECK(esp_wifi_start());
        s_started = true;
    } else {
        ESP_LOGI(TAG, "Wi-Fi STA initialized (no saved SSID yet, waiting for credentials)");
    }

    return ESP_OK;
}

esp_err_t wifi_station_connect(const char *ssid, const char *password)
{
    if (!s_initialized) {
        esp_err_t err = wifi_station_init();
        if (err != ESP_OK) {
            return err;
        }
    }

    if (!ssid || ssid[0] == '\0') {
        ESP_LOGE(TAG, "SSID cannot be empty");
        return ESP_ERR_INVALID_ARG;
    }

    wifi_config_t wifi_config = {0};
    strncpy((char *)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid) - 1);
    if (password && password[0] != '\0') {
        strncpy((char *)wifi_config.sta.password, password, sizeof(wifi_config.sta.password) - 1);
        wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    } else {
        wifi_config.sta.threshold.authmode = WIFI_AUTH_OPEN;
    }
    wifi_config.sta.pmf_cfg.capable = true;
    wifi_config.sta.pmf_cfg.required = false;

    if (s_started) {
        s_auto_retry = false;
        esp_wifi_disconnect();
    }

    s_retry_num = 0;
    s_auto_retry = true;
    s_connected = false;
    s_ip_str[0] = '\0';
    if (s_wifi_event_group) {
        xEventGroupClearBits(s_wifi_event_group, WIFI_CONNECTED_BIT | WIFI_FAIL_BIT);
    }

    esp_err_t ret = esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "esp_wifi_set_config failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG, "Connecting to SSID='%s'...", ssid);
    if (!s_started) {
        ret = esp_wifi_start();
        if (ret == ESP_OK) {
            s_started = true;
        }
        return ret;
    }

    return esp_wifi_connect();
}

esp_err_t wifi_station_disconnect(void)
{
    if (!s_initialized || !s_started) {
        return ESP_OK;
    }
    s_auto_retry = false;
    s_connected = false;
    s_ip_str[0] = '\0';
    return esp_wifi_disconnect();
}

bool wifi_station_is_connected(void)
{
    return s_connected;
}

const char *wifi_station_get_ip(void)
{
    return s_ip_str;
}

void wifi_station_register_got_ip_cb(wifi_sta_got_ip_cb_t cb)
{
    s_got_ip_cb = cb;
}

void wifi_station_register_disconnect_cb(wifi_sta_disconnect_cb_t cb)
{
    s_disconnect_cb = cb;
}
