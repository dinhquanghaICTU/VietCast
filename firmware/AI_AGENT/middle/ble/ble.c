#include "ble.h"

#include <string.h>
#include "esp_log.h"
#include "nvs_flash.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

static const char *TAG = "BLE_PROV";

static uint8_t s_own_addr_type;
static char s_username[BLE_CRED_MAX_LEN] = {0};
static char s_password[BLE_CRED_MAX_LEN] = {0};
static ble_cred_cb_t s_cred_cb = NULL;

static void ble_advertise(void);

/* Callback xử lý ghi dữ liệu vào 2 characteristic (username & password) */
static int gatt_cred_access_cb(uint16_t conn_handle, uint16_t attr_handle,
                               struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    (void)conn_handle;
    (void)attr_handle;
    (void)arg;

    if (ctxt->op != BLE_GATT_ACCESS_OP_WRITE_CHR) {
        return BLE_ATT_ERR_UNLIKELY;
    }

    uint16_t uuid = ble_uuid_u16(ctxt->chr->uuid);
    uint16_t len = OS_MBUF_PKTLEN(ctxt->om);
    if (len >= BLE_CRED_MAX_LEN) {
        len = BLE_CRED_MAX_LEN - 1;
    }

    char buf[BLE_CRED_MAX_LEN] = {0};
    uint16_t copied = 0;
    int rc = ble_hs_mbuf_to_flat(ctxt->om, buf, len, &copied);
    if (rc != 0) {
        return BLE_ATT_ERR_UNLIKELY;
    }
    buf[copied] = '\0';

    if (uuid == BLE_CHR_USERNAME_UUID) {
        strncpy(s_username, buf, sizeof(s_username) - 1);
        s_username[sizeof(s_username) - 1] = '\0';
        ESP_LOGI(TAG, "Received USERNAME: %s", s_username);
    } else if (uuid == BLE_CHR_PASSWORD_UUID) {
        strncpy(s_password, buf, sizeof(s_password) - 1);
        s_password[sizeof(s_password) - 1] = '\0';
        ESP_LOGI(TAG, "Received PASSWORD: %s", s_password);
    } else {
        return BLE_ATT_ERR_UNLIKELY;
    }

    if (s_cred_cb && s_username[0] != '\0' && s_password[0] != '\0') {
        s_cred_cb(s_username, s_password);
    }
    return 0;
}

/* 1 Service (0xFF00) gồm 2 Characteristic có quyền WRITE: username (0xFF01) & password (0xFF02) */
static const struct ble_gatt_svc_def s_gatt_svcs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(BLE_SVC_PROV_UUID),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                /* Characteristic 1: Username */
                .uuid = BLE_UUID16_DECLARE(BLE_CHR_USERNAME_UUID),
                .access_cb = gatt_cred_access_cb,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP,
            },
            {
                /* Characteristic 2: Password */
                .uuid = BLE_UUID16_DECLARE(BLE_CHR_PASSWORD_UUID),
                .access_cb = gatt_cred_access_cb,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP,
            },
            { 0 },
        },
    },
    { 0 },
};

static int ble_gap_event_cb(struct ble_gap_event *event, void *arg)
{
    (void)arg;
    switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (event->connect.status == 0) {
            ESP_LOGI(TAG, "BLE client connected (handle=%d)", event->connect.conn_handle);
        } else {
            ESP_LOGW(TAG, "BLE connect failed (status=%d), re-advertising", event->connect.status);
            ble_advertise();
        }
        return 0;

    case BLE_GAP_EVENT_DISCONNECT:
        ESP_LOGI(TAG, "BLE client disconnected (reason=%d), re-advertising", event->disconnect.reason);
        ble_advertise();
        return 0;

    case BLE_GAP_EVENT_ADV_COMPLETE:
        ble_advertise();
        return 0;

    default:
        return 0;
    }
}

static void ble_advertise(void)
{
    struct ble_hs_adv_fields fields;
    memset(&fields, 0, sizeof(fields));

    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    fields.name = (uint8_t *)BLE_DEVICE_NAME;
    fields.name_len = strlen(BLE_DEVICE_NAME);
    fields.name_is_complete = 1;

    static const ble_uuid16_t svc_uuids[] = { BLE_UUID16_INIT(BLE_SVC_PROV_UUID) };
    fields.uuids16 = svc_uuids;
    fields.num_uuids16 = 1;
    fields.uuids16_is_complete = 1;

    int rc = ble_gap_adv_set_fields(&fields);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_gap_adv_set_fields failed: rc=%d", rc);
        return;
    }

    struct ble_gap_adv_params adv_params;
    memset(&adv_params, 0, sizeof(adv_params));
    adv_params.conn_mode = BLE_GAP_CONN_MODE_UND;
    adv_params.disc_mode = BLE_GAP_DISC_MODE_GEN;

    rc = ble_gap_adv_start(s_own_addr_type, NULL, BLE_HS_FOREVER,
                           &adv_params, ble_gap_event_cb, NULL);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_gap_adv_start failed: rc=%d", rc);
    } else {
        ESP_LOGI(TAG, "Advertising as '%s' (Svc 0x%04X: User=0x%04X, Pass=0x%04X)",
                 BLE_DEVICE_NAME, BLE_SVC_PROV_UUID, BLE_CHR_USERNAME_UUID, BLE_CHR_PASSWORD_UUID);
    }
}

static void ble_on_sync(void)
{
    int rc = ble_hs_util_ensure_addr(0);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_hs_util_ensure_addr failed: rc=%d", rc);
        return;
    }
    rc = ble_hs_id_infer_auto(0, &s_own_addr_type);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_hs_id_infer_auto failed: rc=%d", rc);
        return;
    }
    ble_advertise();
}

static void ble_on_reset(int reason)
{
    ESP_LOGW(TAG, "NimBLE reset (reason=%d)", reason);
}

static void ble_host_task(void *param)
{
    (void)param;
    nimble_port_run();
    nimble_port_freertos_deinit();
}

void ble_register_cred_cb(ble_cred_cb_t cb)
{
    s_cred_cb = cb;
}

const char *ble_get_username(void)
{
    return s_username;
}

const char *ble_get_password(void)
{
    return s_password;
}

esp_err_t ble_init(void)
{
    /* NVS bat buoc cho BLE */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    if (ret != ESP_OK) {
        return ret;
    }

    ret = nimble_port_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "nimble_port_init failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ble_hs_cfg.sync_cb = ble_on_sync;
    ble_hs_cfg.reset_cb = ble_on_reset;

    ble_svc_gap_init();
    ble_svc_gatt_init();

    int rc = ble_gatts_count_cfg(s_gatt_svcs);
    if (rc != 0) return ESP_FAIL;

    rc = ble_gatts_add_svcs(s_gatt_svcs);
    if (rc != 0) return ESP_FAIL;

    ble_svc_gap_device_name_set(BLE_DEVICE_NAME);
    nimble_port_freertos_init(ble_host_task);

    return ESP_OK;
}
