#ifndef __CONFIG_H__
#define __CONFIG_H__

/* ============================================================================
 *  TEMPLATE CAU HINH - Copy file nay thanh "main/config.h" va dien thong tin that
 * ============================================================================ */

/* ==================== 1. LED RGB TRANG THAI (WS2812B) ==================== */
#define LED_RGB_GPIO            48

/* ==================== 2. NUT NHAN CUNG (BUTTON) ========================== */
#define BUTTON_GPIO             0       /* Nut BOOT co san tren board (active-LOW) */
#define BUTTON_ACTIVE_LEVEL     0
#define BUTTON_DEBOUNCE_MS      30
#define BUTTON_LONG_PRESS_MS    3000

/* ==================== 3. MICRO I2S INMP441 =============================== */
#define INMP441_SAMPLE_RATE     16000
#define INMP441_SCK_PIN         4       /* BCLK */
#define INMP441_WS_PIN          5       /* LRCK */
#define INMP441_SD_PIN          6       /* DOUT -> ESP32 DIN (L/R noi GND) */

/* ==================== 4. UART GIAO TIEP STM32F411 ======================== */
#define STM_UART_PORT           UART_NUM_1
#define STM_UART_TX             17      /* ESP32 TX -> STM32 RX */
#define STM_UART_RX             18      /* ESP32 RX <- STM32 TX */
#define STM_UART_BAUD           115200

/* ==================== 5. MAN HINH LCD IPS ST7789 (DU PHONG SPI) ========== */
#define LCD_SPI_SCK_PIN         12
#define LCD_SPI_MOSI_PIN        11
#define LCD_SPI_CS_PIN          10
#define LCD_DC_PIN              13
#define LCD_RST_PIN             14
#define LCD_BLK_PIN             15

/* ==================== 6. MQTT BROKER (HIVEMQ CLOUD) ====================== */
#define MQTT_BROKER_URI         "mqtts://YOUR_BROKER_HOST:8883"
#define MQTT_USERNAME           "YOUR_MQTT_USERNAME"
#define MQTT_PASSWORD           "YOUR_MQTT_PASSWORD"
#define MQTT_CLIENT_ID          "esp32s3_karaoke_vietcast"

#define TOPIC_KARAOKE_COMMAND   "karaoke/family/command"
#define TOPIC_KARAOKE_STATUS    "karaoke/family/status"
#define TOPIC_KARAOKE_OTA       "karaoke/family/ota"

#define MQTT_LWT_PAYLOAD        "{\"is_online\":false,\"state\":\"OFFLINE\"}"

#endif /* __CONFIG_H__ */
