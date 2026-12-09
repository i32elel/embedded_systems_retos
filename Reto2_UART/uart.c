// Librería UART para el LPC2378 (UART0, UART1, UART2 y UART3)
// licencia Apache2 Copyright 2026 Joaquín Cuéllar <p22cupaj@uco.es>
// Reto 2: corregida y ampliada.

#include <stdint.h>
#include "lpc2378.h"
#include "uart.h"

// ---------------------------------------------------------------------
// Las 4 UART tienen los MISMOS registros en los MISMOS desplazamientos;
// sólo cambia la dirección base (manual, cap. 16 y 17):
//   UART0 0xE000C000   UART1 0xE0010000   UART2 0xE0078000   UART3 0xE007C000
// ---------------------------------------------------------------------
static const uint32_t uartBase[4] = {
    0xE000C000u, 0xE0010000u, 0xE0078000u, 0xE007C000u
};

#define UART_THR(id) (*(volatile uint8_t  *)(uartBase[id] + 0x00u)) // transmisión (DLAB=0)
#define UART_DLL(id) (*(volatile uint8_t  *)(uartBase[id] + 0x00u)) // divisor LSB  (DLAB=1)
#define UART_DLM(id) (*(volatile uint8_t  *)(uartBase[id] + 0x04u)) // divisor MSB  (DLAB=1)
#define UART_LCR(id) (*(volatile uint8_t  *)(uartBase[id] + 0x0Cu)) // control de línea
#define UART_LSR(id) (*(volatile uint8_t  *)(uartBase[id] + 0x14u)) // estado de línea
#define UART_FDR(id) (*(volatile uint32_t *)(uartBase[id] + 0x28u)) // divisor fraccional

// ---------------------------------------------------------------------
// Tabla de velocidades para PCLK = 12 MHz.
//   baudios = PCLK / (16 * DL * (1 + DIVADDVAL/MULVAL))
//   FDR = (MULVAL << 4) | DIVADDVAL ;  FDR = 0x10 -> sin fracción
//   Con fracción el manual exige DL >= 3.
// ---------------------------------------------------------------------
typedef struct {
    uint32_t bauds;
    uint16_t dl;   // DLM:DLL
    uint8_t  fdr;  // divisor fraccional
} baudConfig;

static const baudConfig baudTable[] = {
    //  baudios   DL   FDR       real      error
    {   4800u,  156u, 0x10u },  //   4807.7   0.16 %
    {   9600u,   78u, 0x10u },  //   9615.4   0.16 %
    {  19200u,   39u, 0x10u },  //  19230.8   0.16 %
    {  38400u,   18u, 0xC1u },  //  38461.5   0.16 %  (MUL=12, DIVADD=1)
    {  57600u,   13u, 0x10u },  //  57692.3   0.16 %
    { 115200u,    6u, 0xC1u },  // 115384.6   0.16 %  (MUL=12, DIVADD=1)
};
#define BAUD_TABLE_SIZE (sizeof(baudTable) / sizeof(baudTable[0]))

// Busca la velocidad en la tabla. Devuelve NULL si no está.
static const baudConfig* findBauds(uint32_t bauds)
{
    for (uint8_t i = 0; i < BAUD_TABLE_SIZE; i++)
    {
        if (baudTable[i].bauds == bauds)
            return &baudTable[i];
    }
    return 0;
}

// Paso 1 y 2 del manual: alimentación (PCONP) y reloj (PCLKSEL = 01 -> PCLK = CCLK)
// Paso 3: pines (PINSEL) para que TXD/RXD salgan por las patas.
static void powerClockAndPins(uint8_t id)
{
    switch (id)
    {
    case 0: // TXD0 = P0.2, RXD0 = P0.3  (función 01)
        PCONP    |= (1u << 3);
        PCLKSEL0  = (PCLKSEL0 & ~(3u << 6)) | (1u << 6);
        PINSEL0   = (PINSEL0 & ~(0xFu << 4)) | (0x5u << 4);
        break;
    case 1: // TXD1 = P0.15 (PINSEL0 31:30), RXD1 = P0.16 (PINSEL1 1:0)  (función 01)
        PCONP    |= (1u << 4);
        PCLKSEL0  = (PCLKSEL0 & ~(3u << 8)) | (1u << 8);
        PINSEL0   = (PINSEL0 & ~(3u << 30)) | (1u << 30);
        PINSEL1   = (PINSEL1 & ~(3u << 0))  | (1u << 0);
        break;
    case 2: // TXD2 = P0.10, RXD2 = P0.11  (función 01)
        PCONP    |= (1u << 24);
        PCLKSEL1  = (PCLKSEL1 & ~(3u << 16)) | (1u << 16);
        PINSEL0   = (PINSEL0 & ~(0xFu << 20)) | (0x5u << 20);
        break;
    case 3: // TXD3 = P0.0, RXD3 = P0.1  (función 10)
        PCONP    |= (1u << 25);
        PCLKSEL1  = (PCLKSEL1 & ~(3u << 18)) | (1u << 18);
        PINSEL0   = (PINSEL0 & ~(0xFu << 0)) | (0xAu << 0);
        break;
    }
}

uint8_t uart_init(uint8_t uartId, uint32_t bauds, lpc_uart* myUart)
{
    myUart->configured = 0;
    myUart->uart_id    = uartId;
    myUart->bauds      = bauds;

    if (uartId > 3)
        return ERR_UART_INVALID_UART;

    const baudConfig* cfg = findBauds(bauds);
    if (cfg == 0)
        return ERR_UART_INVALID_BAUDS;   // no tocamos nada si hay error

    powerClockAndPins(uartId);

    // Paso 4: velocidad. DLAB = 1 para acceder a DLL/DLM, 8 bits, 1 stop, sin paridad
    UART_LCR(uartId) = (3u << 0) | (1u << 7);
    UART_DLM(uartId) = (uint8_t)(cfg->dl >> 8);
    UART_DLL(uartId) = (uint8_t)(cfg->dl & 0xFFu);
    UART_FDR(uartId) = cfg->fdr;
    UART_LCR(uartId) = (3u << 0);        // DLAB = 0 -> ya podemos transmitir

    myUart->configured = 1;
    return ERR_UART_OK;
}

void uart_putChar(lpc_uart* myUart, char c)
{
    if (!myUart->configured)
        return;
    // LSR bit 5 (THRE) = 1 -> el registro de transmisión está vacío
    while ((UART_LSR(myUart->uart_id) & (1u << 5)) == 0u) {}
    UART_THR(myUart->uart_id) = (uint8_t)c;
}

void uart_print(lpc_uart* myUart, const char* myString)
{
    while (*myString)
        uart_putChar(myUart, *myString++);
}

void uart_printNumber(lpc_uart* myUart, uint32_t number)
{
    char buffer[11];            // 10 cifras máximo + '\0'
    uint8_t i = 10;
    buffer[i] = '\0';
    do {
        buffer[--i] = (char)('0' + (number % 10u));
        number /= 10u;
    } while (number != 0u);
    uart_print(myUart, &buffer[i]);
}
