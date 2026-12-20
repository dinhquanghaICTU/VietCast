#include "flash.h"

#include <string.h>
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"

static const char *TAG = "MIDDLE_FLASH";

esp_err_t flash_init(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS partition truncated/new version -> erasing...");
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "nvs_flash_init failed: %s", esp_err_to_name(ret));
    }
    return ret;
}

esp_err_t flash_save_wifi_credentials(const char *username, const char *password)
{
    if (!username || username[0] == '\0') {
        return ESP_ERR_INVALID_ARG;
    }

    nvs_handle_t nvs;
    esp_err_t err = nvs_open(FLASH_NVS_NAMESPACE, NVS_READWRITE, &nvs);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "nvs_open failed: %s", esp_err_to_name(err));
        return err;
    }

    err = nvs_set_str(nvs, FLASH_KEY_USERNAME, username);
    if (err == ESP_OK) {
        err = nvs_set_str(nvs, FLASH_KEY_PASSWORD, password ? password : "");
    }
    if (err == ESP_OK) {
        err = nvs_commit(nvs);
    }

    nvs_close(nvs);

    if (err == ESP_OK) {
        ESP_LOGI(TAG, "Saved Wi-Fi credentials to Flash (username=%s)", username);
    } else {
        ESP_LOGE(TAG, "Failed to save Wi-Fi credentials: %s", esp_err_to_name(err));
    }
    return err;
}

esp_err_t flash_load_wifi_credentials(char *username_out, size_t username_size,
                                      char *password_out, size_t password_size)
{
    if (!username_out || username_size == 0 || !password_out || password_size == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    username_out[0] = '\0';
    password_out[0] = '\0';

    nvs_handle_t nvs;
    esp_err_t err = nvs_open(FLASH_NVS_NAMESPACE, NVS_READONLY, &nvs);
    if (err != ESP_OK) {
        return err;
    }

    size_t u_len = username_size;
    err = nvs_get_str(nvs, FLASH_KEY_USERNAME, username_out, &u_len);
    if (err == ESP_OK) {
        size_t p_len = password_size;
        esp_err_t p_err = nvs_get_str(nvs, FLASH_KEY_PASSWORD, password_out, &p_len);
        if (p_err == ESP_ERR_NVS_NOT_FOUND) {
            password_out[0] = '\0';
        } else if (p_err != ESP_OK) {
            err = p_err;
        }
    }

    nvs_close(nvs);
    return err;
}

esp_err_t flash_erase_wifi_credentials(void)
{
    nvs_handle_t nvs;
    esp_err_t err = nvs_open(FLASH_NVS_NAMESPACE, NVS_READWRITE, &nvs);
    if (err != ESP_OK) {
        return err;
    }

    nvs_erase_key(nvs, FLASH_KEY_USERNAME);
    nvs_erase_key(nvs, FLASH_KEY_PASSWORD);
    err = nvs_commit(nvs);
    nvs_close(nvs);

    ESP_LOGW(TAG, "Erased Wi-Fi credentials from Flash");
    return err;
}

bool flash_has_wifi_credentials(void)
{
    nvs_handle_t nvs;
    if (nvs_open(FLASH_NVS_NAMESPACE, NVS_READONLY, &nvs) != ESP_OK) {
        return false;
    }

    size_t len = 0;
    esp_err_t err = nvs_get_str(nvs, FLASH_KEY_USERNAME, NULL, &len);
    nvs_close(nvs);

    return (err == ESP_OK && len > 1);
}

esp_err_t flash_save_str(const char *ns, const char *key, const char *value)
{
    if (!ns || !key || !value) {
        return ESP_ERR_INVALID_ARG;
    }

    nvs_handle_t nvs;
    esp_err_t err = nvs_open(ns, NVS_READWRITE, &nvs);
    if (err != ESP_OK) {
        return err;
    }

    err = nvs_set_str(nvs, key, value);
    if (err == ESP_OK) {
        err = nvs_commit(nvs);
    }
    nvs_close(nvs);
    return err;
}

esp_err_t flash_load_str(const char *ns, const char *key, char *out, size_t out_size)
{
    if (!ns || !key || !out || out_size == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    out[0] = '\0';
    nvs_handle_t nvs;
    esp_err_t err = nvs_open(ns, NVS_READONLY, &nvs);
    if (err != ESP_OK) {
        return err;
    }

    size_t len = out_size;
    err = nvs_get_str(nvs, key, out, &len);
    nvs_close(nvs);
    return err;
}
