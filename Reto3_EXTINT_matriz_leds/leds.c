// Librería de la barra de 8 LEDs de la MCB2300 (P2.0 .. P2.7)

#include <stdint.h>
#include "lpc2378.h"
#include "leds.h"

void leds_init(void)
{
    PINSEL4  &= ~0xFFFFu;   // P2.0..P2.7 -> función 00 = GPIO (2 bits por pin)
    FIO2DIR0  = 0xFFu;      // los 8 pines como salida
    FIO2CLR0  = 0xFFu;      // todos apagados
}

void leds_write(uint8_t valor)
{
    FIO2CLR0 = (uint8_t)~valor;   // apaga los que están a 0
    FIO2SET0 = valor;             // enciende los que están a 1
}

void leds_on(uint8_t n)
{
    if (n < LEDS_NUM)
        FIO2SET0 = (uint8_t)(1u << n);
}

void leds_off(uint8_t n)
{
    if (n < LEDS_NUM)
        FIO2CLR0 = (uint8_t)(1u << n);
}

void leds_clear(void)
{
    FIO2CLR0 = 0xFFu;
}
