#ifndef __CONFIG_H__
#define __CONFIG_H__


#define LED_RGB_GPIO            48


#define BUTTON_GPIO             0       
#define BUTTON_ACTIVE_LEVEL     0
#define BUTTON_DEBOUNCE_MS      30
#define BUTTON_LONG_PRESS_MS    3000


#define INMP441_SAMPLE_RATE     16000
#define INMP441_SCK_PIN         4       
#define INMP441_WS_PIN          5       
#define INMP441_SD_PIN          6       


#define STM_UART_PORT           UART_NUM_1
#define STM_UART_TX             17      
#define STM_UART_RX             18      
#define STM_UART_BAUD           115200


#define LCD_SPI_SCK_PIN         12
#define LCD_SPI_MOSI_PIN        11
#define LCD_SPI_CS_PIN          10
#define LCD_DC_PIN              13
#define LCD_RST_PIN             14
#define LCD_BLK_PIN             15


#define MQTT_BROKER_URI         "mqtts://YOUR_BROKER_HOST:8883"
#define MQTT_USERNAME           "YOUR_MQTT_USERNAME"
#define MQTT_PASSWORD           "YOUR_MQTT_PASSWORD"
#define MQTT_CLIENT_ID          "esp32s3_karaoke_vietcast"

#define TOPIC_KARAOKE_COMMAND   "karaoke/family/command"
#define TOPIC_KARAOKE_STATUS    "karaoke/family/status"
#define TOPIC_KARAOKE_OTA       "karaoke/family/ota"

#define MQTT_LWT_PAYLOAD        "{\"is_online\":false,\"state\":\"OFFLINE\"}"

#endif 
