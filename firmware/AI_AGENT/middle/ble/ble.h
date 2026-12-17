#ifndef __BLE_H__
#define __BLE_H__

#include <stddef.h>
#include "esp_err.h"

#define BLE_DEVICE_NAME         "VietCast_AI"
#define BLE_SVC_PROV_UUID       0xFF00
#define BLE_CHR_USERNAME_UUID   0xFF01
#define BLE_CHR_PASSWORD_UUID   0xFF02
#define BLE_CRED_MAX_LEN        64

typedef void (*ble_cred_cb_t)(const char *username, const char *password);

esp_err_t ble_init(void);
void ble_register_cred_cb(ble_cred_cb_t cb);
const char *ble_get_username(void);
const char *ble_get_password(void);

#endif /* __BLE_H__ */
