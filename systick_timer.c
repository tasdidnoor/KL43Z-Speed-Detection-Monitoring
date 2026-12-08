#include <stdio.h>
#include <stdbool.h>
#include "board.h"
#include "peripherals.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "MKL43Z4.h"
#include "fsl_debug_console.h"

#define START_PIN   3    // Port D
#define STOP_PIN    4    // Port A
#define GREEN_PIN   5    // Port D

#define SysTick_100MS 4799999

volatile uint32_t HundredCounter = 0;
volatile bool StartTimeFlag = false;

void InitClocks(void);   // prototypes for main to use
void InitLEDs(void);
void InitSensors(void);
void InitSysTick(void);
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
    InitSysTick();
    InitInterrupts();

    bool lastFlag = false;
    uint32_t lastCount = 0;

    while (1) {
        if (StartTimeFlag != lastFlag) {            // flag changed
            lastFlag = StartTimeFlag;
            PRINTF("StartTimerFlag = %d\r\n", lastFlag);
        }

        if (HundredCounter != lastCount) {           // counter changed
            lastCount = HundredCounter;
            PRINTF("HundredCounter = %u\r\n", (unsigned int)lastCount);
        }
    }
    return 0;
}

// Turn on the clock for Ports A, D

void InitClocks(void) {
    SIM->SCGC5 |= (1 << 9) | (1 << 12);   // turn on port clocks
}

// LEDs as GPIO outputs, starting OFF

void InitLEDs(void) {
    PORTD->PCR[GREEN_PIN] = 0x100;      // 0x100 = GPIO

    PTD->PDDR |= (1 << GREEN_PIN);      // output

    PTD->PSOR = (1 << GREEN_PIN);       // drive high = OFF

}

// Sensors as GPIO inputs, NO pull-up

void InitSensors(void) {
    // 0x100 = GPIO, 0xA0000 = IRQC 1010 (interrupt on falling edge) */
    PORTD->PCR[START_PIN] = 0x100 | 0xA0000;
    PORTA->PCR[STOP_PIN]  = 0x100 | 0xA0000;

    PTD->PDDR &= ~(1 << START_PIN);     // input
    PTA->PDDR &= ~(1 << STOP_PIN);
}

void InitSysTick(void) {

	SysTick->CTRL = 0;
	SysTick->LOAD = SysTick_100MS;
	SysTick->VAL = 0;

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
    if (PORTD->ISFR & (1 << START_PIN)) {
        PORTD->ISFR = (1 << START_PIN);     /* clear flag (write 1) */

        PTD->PTOR = (1 << GREEN_PIN);       /* show Start detected */

        SysTick->VAL  = 0;                  /* restart count cleanly */
        SysTick->CTRL = (1 << 0) | (1 << 1) | (1 << 2);

        StartTimeFlag = true;
    }
}

void PORTA_IRQHandler(void) {
    if (PORTA->ISFR & (1 << STOP_PIN)) {
        PORTA->ISFR = (1 << STOP_PIN);      /* clear flag */

        PTD->PSOR = (1 << GREEN_PIN);

        SysTick->CTRL = 0;                  /* timer off */
        HundredCounter = 0;
        StartTimeFlag = false;
    }
}

void SysTick_Handler(void) {
    HundredCounter++;
    PTD->PTOR = (1 << GREEN_PIN);           /* toggle green */
}

