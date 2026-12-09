// Reto 2: UART corregida y ampliada (UART0..3, 6 velocidades)
// licencia Apache2 Copyright 2026 Joaquín Cuéllar <p22cupaj@uco.es>
//
// Prueba: se envía lo mismo por UART0 (COM0) y UART1 (COM1) de la MCB2300.
// La velocidad se elige al compilar:   make clean flash BAUDIOS=115200
// y en el PC:                          minicom -D /dev/ttyUSB0 -b 115200

#include <stdint.h>
#include "lpc2378.h"
#include "uart.h"

#ifndef BAUDIOS
#define BAUDIOS 9600
#endif

volatile uint8_t flags;   // bit0 = botón pulsado, bit1 = tiempo expirado

// CCLK = 12 MHz del cristal de la placa (en vez del RC interno de 4 MHz).
// Con 4 MHz no se puede generar 115200 baudios con un error aceptable
// (el manual exige DL >= 3 cuando se usa el divisor fraccional).
static void reloj_init_12MHz(void)
{
    SCS |= (1u << 5);                 // OSCEN: encender el oscilador principal
    while ((SCS & (1u << 6)) == 0u)   // OSCSTAT: esperar a que sea estable
    {
    }
    CLKSRCSEL = 1u;                   // 01 -> el reloj viene del cristal (PLL apagado)
}

// Envía el mismo texto por las dos UART que tienen conector en la placa
static lpc_uart uart0, uart1;
static void print2(const char* s)
{
    uart_print(&uart0, s);
    uart_print(&uart1, s);
}
static void printNumber2(uint32_t n)
{
    uart_printNumber(&uart0, n);
    uart_printNumber(&uart1, n);
}

/* Required by startup.S */
void irq_handler_c(void)
{
    if (VICIRQStatus & (1u << 14))        // EINT0 (botón)
    {
        flags |= (1u << 0);
        T0TC = 0;                         // reinicia la cuenta de 5 s
        EXTINT = (1u << 0);               // limpiar flag de la interrupción
    }
    else if (VICIRQStatus & (1u << 4))    // TIMER0
    {
        if (T0IR & (1u << 0))
        {
            flags |= (1u << 1);
            T0IR = (1u << 0);
        }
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
    reloj_init_12MHz();

    // P2.0..P2.7 = LEDs (GPIO, salida); P2.10 = EINT0 (botón)
    PINSEL4 &= ~(0b1100001111111111111111);
    PINSEL4 |= (1u << 20);
    FIO2DIR0 |= 255u;
    FIO2DIR1 &= ~(1 << 2);
    PINMODE4 &= ~(3u << 20);
    FIO2CLR0 = 0xFFu;

    // Las LEDs indican el resultado de uart_init:
    // LED0 = UART0 OK, LED1 = UART1 OK, LED7 = algún error
    uint8_t err0 = uart_init(0, BAUDIOS, &uart0);
    uint8_t err1 = uart_init(1, BAUDIOS, &uart1);
    if (err0 == ERR_UART_OK) FIO2SET0 = (1u << 0);
    if (err1 == ERR_UART_OK) FIO2SET0 = (1u << 1);
    if (err0 != ERR_UART_OK || err1 != ERR_UART_OK) FIO2SET0 = (1u << 7);

    print2("\r\nReto 2 - UART a ");
    printNumber2(BAUDIOS);
    print2(" baudios\r\n");

    // EINT0 por flanco de bajada
    EXTMODE |= (1u << 0);
    EXTPOLAR &= ~(1u << 0);
    EXTINT = (1u << 0);
    VICIntSelect &= ~(1u << 14);

    // TIMER0: 1 tick = 1 ms con PCLK = 12 MHz -> prescaler 12000-1
    PCLKSEL0 &= ~(1u << 3);
    PCLKSEL0 |= (1u << 2);
    T0PR  = 11999u;
    T0MR0 = 5000u;         // interrupción cada 5 s
    T0MCR = 3u;            // interrumpe y reinicia al llegar a MR0
    T0IR  = 0xFFu;
    VICIntSelect &= ~(1u << 4);

    flags = 0;
    uint8_t counter = 0;
    VICIntEnable |= (1u << 14);   // EINT0
    VICIntEnable |= (1u << 4);    // TIMER0
    T0TCR = 1u;

    while (1)
    {
        print2("me voy a dormir!\r\n");
        PCON |= (1u << 0);        // modo idle hasta la siguiente interrupción

        if (flags & (1u << 0))
            print2("boton pulsado!\r\n");
        else
            print2("tiempo expirado!\r\n");
        flags = 0;

        counter++;
        FIO2CLR0 = ~counter;
        FIO2SET0 = counter;
        print2("contador: ");
        printNumber2(counter);
        print2("\r\n");
    }
    return 0;
}
