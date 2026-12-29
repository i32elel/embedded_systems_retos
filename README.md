# Embedded Systems Challenges – NXP LPC2378 (ARM7)

Bare-metal C on the Keil MCB2300 board (NXP LPC2378, ARM7TDMI). Everything is done at register level, without an operating system or vendor libraries.

Team coursework for Embedded Systems (Sistemas Empotrados), 4th year of Computer Engineering, University of Córdoba.

## Projects

### 1. UART driver – `Reto2_UART`

The starting code no longer communicated and sometimes printed corrupted characters. We fixed it and extended the driver:

- Support for all four UARTs (UART0 to UART3) through one small API. UART0 and UART1 have a connector on the board.
- Six baud rates from 4800 to 115200, using the fractional divider. The calculated error is 0.16 %.
- Clock switched to the 12 MHz crystal, because 115200 baud cannot be generated accurately from the 4 MHz internal oscillator.

### 2. External interrupts and LED counter – `Reto3_EXTINT_matriz_leds`

A binary counter driven by a push button. The original program counted several times per press:

- EINT0 changed from level-triggered to edge-triggered, with 200 ms debouncing based on TIMER0.
- LED handling moved from `main.c` into its own library (`leds.c`, `leds.h`).
- Lower power use: unused peripherals are switched off and the CPU stays in idle mode between interrupts.

## Topics covered

GPIO, UART, timers, external interrupts, vectored interrupt controller (VIC), clock configuration, low-power modes, Makefile, OpenOCD.

## Build and flash

Requires `arm-none-eabi-gcc`, `make` and `openocd`.

```
cd Reto2_UART
make clean flash BAUDIOS=115200
```

## Authors

Mohamed Ibrahim Al Zein, Víctor Ruiz Sánchez and Khalid El Khiraoui.

The starting code and the assignments are by Joaquín Cuéllar (University of Córdoba), under the Apache 2.0 licence. Each folder includes a full explanation in Spanish (PDF).
