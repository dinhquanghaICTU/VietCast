#include "app_mqtt.h"

#include <string.h>
#include "esp_crt_bundle.h"
#include "esp_log.h"
#include "freertos/event_groups.h"
#include "mqtt_client.h"

static const char *TAG = "MIDDLE_MQTT";

#define MQTT_CONNECTED_BIT BIT0

static esp_mqtt_client_handle_t s_mqtt_client = NULL;
static EventGroupHandle_t s_mqtt_event_group = NULL;
static app_mqtt_state_t s_mqtt_state = MQTT_STATE_DISCONNECTED;

static app_mqtt_data_cb_t s_data_cb = NULL;
static void *s_data_cb_arg = NULL;

static app_mqtt_state_cb_t s_state_cb = NULL;
static void *s_state_cb_arg = NULL;

static void set_mqtt_state(app_mqtt_state_t state)
{
    s_mqtt_state = state;
    if (s_state_cb) {
        s_state_cb(state, s_state_cb_arg);
    }
}

static void mqtt_event_handler(void *handler_args, esp_event_base_t base,
                               int32_t event_id, void *event_data)
{
    (void)handler_args;
    (void)base;
    esp_mqtt_event_handle_t event = (esp_mqtt_event_handle_t)event_data;

    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT Connected to Broker!");
        set_mqtt_state(MQTT_STATE_CONNECTED);
        xEventGroupSetBits(s_mqtt_event_group, MQTT_CONNECTED_BIT);

        /* Tu dong subscribe / re-subscribe khi ket noi (hoac mat mang ket noi lai) */
        esp_mqtt_client_subscribe(s_mqtt_client, TOPIC_KARAOKE_COMMAND, 1);
        esp_mqtt_client_subscribe(s_mqtt_client, TOPIC_KARAOKE_OTA, 1);
        break;

    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGW(TAG, "MQTT Disconnected from Broker!");
        set_mqtt_state(MQTT_STATE_DISCONNECTED);
        xEventGroupClearBits(s_mqtt_event_group, MQTT_CONNECTED_BIT);
        break;

    case MQTT_EVENT_SUBSCRIBED:
        ESP_LOGI(TAG, "MQTT Subscribed, msg_id=%d", event->msg_id);
        break;

    case MQTT_EVENT_DATA:
        ESP_LOGI(TAG, "RX [%.*s]: %.*s",
                 event->topic_len, event->topic,
                 event->data_len, event->data);
        if (s_data_cb) {
            s_data_cb(event->topic, event->topic_len,
                      event->data, event->data_len,
                      s_data_cb_arg);
        }
        break;

    case MQTT_EVENT_ERROR:
        ESP_LOGE(TAG, "MQTT_EVENT_ERROR (type=%d)",
                 event->error_handle ? event->error_handle->error_type : -1);
        set_mqtt_state(MQTT_STATE_ERROR);
        break;

    default:
        break;
    }
}

esp_err_t app_mqtt_init(const app_mqtt_config_t *cfg)
{
    if (s_mqtt_client != NULL) {
        ESP_LOGW(TAG, "MQTT client already initialized");
        return ESP_OK;
    }

    if (s_mqtt_event_group == NULL) {
        s_mqtt_event_group = xEventGroupCreate();
        if (s_mqtt_event_group == NULL) {
            return ESP_ERR_NO_MEM;
        }
    }

    const char *uri       = (cfg && cfg->uri)       ? cfg->uri       : MQTT_BROKER_URI;
    const char *username  = (cfg && cfg->username)  ? cfg->username  : MQTT_USERNAME;
    const char *password  = (cfg && cfg->password)  ? cfg->password  : MQTT_PASSWORD;
    const char *client_id = (cfg && cfg->client_id) ? cfg->client_id : MQTT_CLIENT_ID;

    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = uri,
        .credentials = {
            .username = username,
            .authentication.password = password,
            .client_id = client_id,
        },
        .session = {
            .keepalive = 15,
            .last_will = {
                .topic = TOPIC_KARAOKE_STATUS,
                .msg = MQTT_LWT_PAYLOAD,
                .msg_len = (int)strlen(MQTT_LWT_PAYLOAD),
                .qos = 1,
                .retain = 0,
            },
        },
    };

    /* Tu dong bat TLS cert bundle neu URI la mqtts:// hoac wss:// */
    if (strncmp(uri, "mqtts://", 8) == 0 || strncmp(uri, "wss://", 6) == 0) {
        mqtt_cfg.broker.verification.crt_bundle_attach = esp_crt_bundle_attach;
    }

    s_mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    if (s_mqtt_client == NULL) {
        ESP_LOGE(TAG, "Failed to init MQTT client");
        return ESP_FAIL;
    }

    esp_err_t err = esp_mqtt_client_register_event(
        s_mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to register MQTT event handler: %s", esp_err_to_name(err));
        return err;
    }

    ESP_LOGI(TAG, "MQTT initialized (uri=%s, client_id=%s)", uri, client_id);
    return ESP_OK;
}

esp_err_t app_mqtt_start(void)
{
    if (s_mqtt_client == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    set_mqtt_state(MQTT_STATE_CONNECTING);
    return esp_mqtt_client_start(s_mqtt_client);
}

esp_err_t app_mqtt_stop(void)
{
    if (s_mqtt_client == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    xEventGroupClearBits(s_mqtt_event_group, MQTT_CONNECTED_BIT);
    set_mqtt_state(MQTT_STATE_DISCONNECTED);
    return esp_mqtt_client_stop(s_mqtt_client);
}

int app_mqtt_publish(const char *topic, const char *payload, int qos, int retain)
{
    if (s_mqtt_client == NULL || !app_mqtt_is_connected() || !topic || !payload) {
        return -1;
    }
    return esp_mqtt_client_publish(s_mqtt_client, topic, payload, 0, qos, retain);
}

int app_mqtt_subscribe(const char *topic, int qos)
{
    if (s_mqtt_client == NULL || !app_mqtt_is_connected() || !topic) {
        return -1;
    }
    return esp_mqtt_client_subscribe(s_mqtt_client, topic, qos);
}

void app_mqtt_register_data_cb(app_mqtt_data_cb_t cb, void *arg)
{
    s_data_cb = cb;
    s_data_cb_arg = arg;
}

void app_mqtt_register_state_cb(app_mqtt_state_cb_t cb, void *arg)
{
    s_state_cb = cb;
    s_state_cb_arg = arg;
}

bool app_mqtt_is_connected(void)
{
    return (s_mqtt_state == MQTT_STATE_CONNECTED);
}

bool app_mqtt_wait_for_connected(TickType_t timeout_ticks)
{
    if (s_mqtt_event_group == NULL) {
        return false;
    }
    EventBits_t bits = xEventGroupWaitBits(
        s_mqtt_event_group, MQTT_CONNECTED_BIT, pdFALSE, pdTRUE, timeout_ticks);
    return (bits & MQTT_CONNECTED_BIT) != 0;
}
