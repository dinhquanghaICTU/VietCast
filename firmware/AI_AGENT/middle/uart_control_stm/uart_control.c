#include "driver/uart.h"

#include "driver/gpio.h"
#include <string.h>

#define STM_UART_PORT   UART_NUM_1
#define STM_UART_TX     GPIO_NUM_17
#define STM_UART_RX     GPIO_NUM_18


void uart_control_init(){
    uart_config_t cfg ={
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS, 
        .parity = UART_PARITY_DISABLE, 
        .stop_bits = UART_STOP_BITS_1,
        .source_clk = UART_SCLK_DEFAULT,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
    };

    uart_driver_install(STM_UART_PORT, 1024, 0, 0, NULL, 0);
    uart_param_config(STM_UART_PORT, &cfg);
     uart_set_pin(STM_UART_PORT, STM_UART_TX, STM_UART_RX,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    
}

void uart_control_send_comamd(char *txt)
{
    if (txt) {
        uart_write_bytes(STM_UART_PORT, txt, strlen(txt));
    }
}