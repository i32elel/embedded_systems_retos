// Cabecera de la librería UART (API pública)
// licencia Apache2 Copyright 2026 Joaquín Cuéllar <p22cupaj@uco.es>
// Reto 2: ampliada a las 4 UART y 6 velocidades.
//
// IMPORTANTE: la librería supone que PCLK de las UART = 12 MHz
// (CCLK = 12 MHz del cristal de la placa y PCLKSEL = 01 -> PCLK = CCLK).
// Ver reloj_init_12MHz() en main.c.

#ifndef _UART_H_
#define _UART_H_

#include <stdint.h>

// Códigos de error que devuelve uart_init
enum {
    ERR_UART_OK = 0,
    ERR_UART_INVALID_UART,
    ERR_UART_INVALID_BAUDS,
    ERR_UNKNOWN
};

// "Objeto" UART: lo rellena uart_init
typedef struct lpcUart
{
    uint8_t  uart_id;     // 0, 1, 2 o 3
    uint8_t  configured;  // 1 si uart_init fue bien
    uint32_t bauds;       // velocidad configurada
} lpc_uart;

// Configura la UART uartId (0..3) a 'bauds' baudios, formato 8N1.
// Velocidades válidas: 4800, 9600, 19200, 38400, 57600, 115200
uint8_t uart_init(uint8_t uartId, uint32_t bauds, lpc_uart* myUart);

// Envía un carácter (espera a que el transmisor esté libre)
void uart_putChar(lpc_uart* myUart, char c);

// Envía una cadena terminada en '\0'
void uart_print(lpc_uart* myUart, const char* myString);

// Envía un número sin signo en decimal (0 .. 4294967295)
void uart_printNumber(lpc_uart* myUart, uint32_t number);

#endif
