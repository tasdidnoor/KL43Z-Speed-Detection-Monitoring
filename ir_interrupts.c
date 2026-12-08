#include <stdio.h>
#include "board.h"
#include "peripherals.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "MKL43Z4.h"
#include "fsl_debug_console.h"



#define START_PIN   3    // Port D
#define STOP_PIN    4    // Port A
#define GREEN_PIN   5    // Port D
#define RED_PIN     31   // Port E

void InitClocks(void);   // prototypes for main to use
void InitLEDs(void);
void InitSensors(void);
void InitInterrupts(void);

int main(void) {
    BOARD_InitBootPins();       // IDE initialization
    BOARD_InitBootClocks();
    BOARD_InitBootPeripherals();

#ifndef BOARD_INIT_DEBUG_CONSOLE_PERIPHERAL
    BOARD_InitDebugConsole();
#endif

    InitClocks();               // call the functions
    InitLEDs();
    InitSensors();
    InitInterrupts();

    while (1) {
        __asm volatile ("nop"); // main waits and does nothing
    }
    return 0;
}

// Turn on the clock for Ports A, D, E

void InitClocks(void) {
    SIM->SCGC5 |= (1 << 9) | (1 << 12) | (1 << 13);   // turn on port clocks
}

// LEDs as GPIO outputs, starting OFF

void InitLEDs(void) {
    PORTD->PCR[GREEN_PIN] = 0x100;      // 0x100 = GPIO
    PORTE->PCR[RED_PIN]   = 0x100;

    PTD->PDDR |= (1 << GREEN_PIN);      // output
    PTE->PDDR |= (1 << RED_PIN);

    PTD->PSOR = (1 << GREEN_PIN);       // drive high = OFF
    PTE->PSOR = (1 << RED_PIN);
}

// Sensors as GPIO inputs, NO pull-up

void InitSensors(void) {
    // 0x100 = GPIO, 0xA0000 = IRQC 1010 (interrupt on falling edge) */
    PORTD->PCR[START_PIN] = 0x100 | 0xA0000;
    PORTA->PCR[STOP_PIN]  = 0x100 | 0xA0000;

    PTD->PDDR &= ~(1 << START_PIN);     // input
    PTA->PDDR &= ~(1 << STOP_PIN);
}

// Enable the two NVIC lines

void InitInterrupts(void) {
    __disable_irq();

    NVIC_ClearPendingIRQ(PORTC_PORTD_IRQn); // clear any old pending interrupts
    NVIC_ClearPendingIRQ(PORTA_IRQn);

    NVIC_EnableIRQ(PORTC_PORTD_IRQn);      // enable interrupts
    NVIC_EnableIRQ(PORTA_IRQn);

    __enable_irq();
}

void PORTC_PORTD_IRQHandler(void) {
    if (PORTD->ISFR & (1 << START_PIN)) {   // did PTD3 cause it
        PORTD->ISFR = (1 << START_PIN);     // write 1
        PTD->PTOR   = (1 << GREEN_PIN);     // toggle green
    }
}

void PORTA_IRQHandler(void) {
    if (PORTA->ISFR & (1 << STOP_PIN)) {    // did PTA4 cause it
        PORTA->ISFR = (1 << STOP_PIN);      // write 1
        PTE->PTOR   = (1 << RED_PIN);       // toggle red
    }
}
