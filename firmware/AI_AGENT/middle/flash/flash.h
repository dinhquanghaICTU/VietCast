#ifndef __FLASH_H__
#define __FLASH_H__

#include <stdbool.h>
#include <stddef.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FLASH_NVS_NAMESPACE   "wifi_cfg"
#define FLASH_KEY_USERNAME    "username"
#define FLASH_KEY_PASSWORD    "password"


esp_err_t flash_init(void);


esp_err_t flash_save_wifi_credentials(const char *username, const char *password);


esp_err_t flash_load_wifi_credentials(char *username_out, size_t username_size,
                                      char *password_out, size_t password_size);


esp_err_t flash_erase_wifi_credentials(void);


bool flash_has_wifi_credentials(void);


esp_err_t flash_save_str(const char *ns, const char *key, const char *value);

esp_err_t flash_load_str(const char *ns, const char *key, char *out, size_t out_size);

#ifdef __cplusplus
}
#endif

#endif /* __FLASH_H__ */
