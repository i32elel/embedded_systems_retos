// Librería de la matriz (barra) de 8 LEDs de la MCB2300: P2.0 .. P2.7
// Reto 3: se saca el manejo de las GPIO del main a su propia API.

#ifndef _LEDS_H_
#define _LEDS_H_

#include <stdint.h>

#define LEDS_NUM 8

void leds_init(void);              // pines P2.0..P2.7 como GPIO de salida, todos apagados
void leds_write(uint8_t valor);    // muestra 'valor' en binario (bit0 = LED0)
void leds_on(uint8_t n);           // enciende el LED n (0..7)
void leds_off(uint8_t n);          // apaga el LED n (0..7)
void leds_clear(void);             // apaga todos

#endif
