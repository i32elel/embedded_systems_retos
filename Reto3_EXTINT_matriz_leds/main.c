// Reto 3: contador binario con el botón EINT0 de la MCB2300
//  - Corregido: cada pulsación incrementa el contador UNA sola vez
//  - LEDs en su propia librería (leds.c / leds.h)
//  - Bajo consumo: modo idle + apagado de periféricos sin usar
// licencia Apache2 Copyright 2026 Joaquín Cuéllar <p22cupaj@uco.es>

#include <stdint.h>
#include "lpc2378.h"
#include "uart.h"
#include "leds.h"

// Tiempo mínimo entre dos pulsaciones válidas (antirrebote)
#define ANTIRREBOTE_MS 200u

volatile uint8_t  flags;          // bit0 = hay que imprimir el contador
volatile uint8_t  counter;        // contador que se muestra en los LEDs
volatile uint32_t ultimaPulsacion;

// Convierte 0..255 a texto. Buffer de 4: 3 cifras + '\0'
// (antes era de 3 y con números >= 100 no había fin de cadena -> basura por la UART)
const char* uint8_tToString(uint8_t number)
{
    static char sNumber[4];
    uint8_t i = 0;
    if (number >= 100)
        sNumber[i++] = (char)('0' + number / 100);
    if (number >= 10)
        sNumber[i++] = (char)('0' + (number / 10) % 10);
    sNumber[i++] = (char)('0' + number % 10);
    sNumber[i] = '\0';
    return sNumber;
}

/* Required by startup.S */
void irq_handler_c(void)
{
    if (VICIRQStatus & (1u << 14))   // EINT0 (botón)
    {
        // T0TC cuenta milisegundos. Si la pulsación anterior fue hace menos
        // de ANTIRREBOTE_MS es un rebote del pulsador: se ignora.
        uint32_t ahora = T0TC;
        if ((ahora - ultimaPulsacion) >= ANTIRREBOTE_MS)
        {
            ultimaPulsacion = ahora;
            counter++;
            leds_write(counter);
            flags |= (1u << 0);
        }
        EXTINT = (1u << 0);          // limpiar flag de la interrupción
    }
}

/* Required by startup.S */
void fiq_handler_c(void)
{
    for (;;) {
    }
}

int main(void)
{
    // AHORRO DE ENERGÍA 1: sólo dejamos encendidos TIMER0 (bit1) y UART1 (bit4).
    // Se apagan TIMER1, UART0, PWM1, I2C0, SPI, RTC... que venían encendidos.
    PCONP = (1u << 1) | (1u << 4);

    leds_init();

    // P2.10 = EINT0 (botón), sin resistencia de pull-up interna (la tiene la placa)
    PINSEL4 = (PINSEL4 & ~(3u << 20)) | (1u << 20);
    PINMODE4 &= ~(3u << 20);

    lpc_uart myUart1;
    uart_init(1, 9600, &myUart1);
    if (myUart1.configured)
        uart_print(&myUart1, "Reto 3 - contador con EINT0\r\n");

    // TIMER0 libre: 1 tick = 1 ms (PCLK = 4 MHz -> prescaler 4000-1).
    // Sólo sirve como "reloj" para el antirrebote, no genera interrupciones.
    PCLKSEL0 &= ~(1u << 3);
    PCLKSEL0 |= (1u << 2);
    T0PR = 3999u;
    T0TCR = 2u;          // reset
    T0TCR = 1u;          // en marcha
    ultimaPulsacion = 0u - ANTIRREBOTE_MS;   // la primera pulsación siempre vale

    // CORRECCIÓN: EINT0 por FLANCO de bajada (antes era por NIVEL bajo:
    // mientras el botón seguía pulsado la interrupción saltaba sin parar)
    EXTMODE |= (1u << 0);      // 1 = flanco
    EXTPOLAR &= ~(1u << 0);    // 0 = bajada
    EXTINT = (1u << 0);
    VICIntSelect &= ~(1u << 14);

    flags = 0;
    counter = 0;
    VICIntEnable |= (1u << 14);

    while (1)
    {
        if (flags)
        {
            flags = 0;
            uart_print(&myUart1, "boton pulsado, contador = ");
            uart_print(&myUart1, uint8_tToString(counter));
            uart_print(&myUart1, "\r\n");
        }
        // AHORRO DE ENERGÍA 2: modo idle. La CPU se para (no gasta en un
        // bucle vacío) y despierta sola con la siguiente interrupción.
        PCON |= (1u << 0);
    }
    return 0;
}
