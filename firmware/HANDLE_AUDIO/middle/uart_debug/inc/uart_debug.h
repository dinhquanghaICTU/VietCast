#ifndef __UART_DEBUG_H__
#define __UART_DEBUG_H__

void uart_debug_init();

void uart_debug_sendchar(char c);

void uart_debug_sendstring(const char *str);

#endif //__UART_DEBUG_H__
