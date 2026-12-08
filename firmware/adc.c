#include <stdio.h>
#include <stdbool.h>
#include "board.h"
#include "peripherals.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "MKL43Z4.h"
#include "fsl_debug_console.h"

#define START_PIN     3     // PTD3
#define STOP_PIN      4     // PTA4
#define GREEN_PIN     5     // PTD5
#define ADC_CHANNEL   8     // PTB0
#define SYSTICK_100MS 4799999

volatile uint32_t HundredCounter = 0;
volatile bool StartTimerFlag = false;

void InitClocks(void);
void InitLEDs(void);
void InitSensors(void);
void InitSysTick(void);
void InitADC(void);
void InitInterrupts(void);

int main(void) {
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitBootPeripherals();
#ifndef BOARD_INIT_DEBUG_CONSOLE_PERIPHERAL
    BOARD_InitDebugConsole();
#endif

    InitClocks();
    InitLEDs();
    InitSensors();
    InitSysTick();
    InitADC();
    InitInterrupts();

    uint32_t adcValue;

    while (1) {
        while (!(ADC0->SC1[0] & (1 << 7))) { }   // wait for COCO
        adcValue = ADC0->R[0];
        PRINTF("ADC = %u\r\n", (unsigned int)adcValue);
    }
    return 0;
}

void InitClocks(void) {
    SIM->SCGC5 |= (1 << 9) | (1 << 10) | (1 << 12);   // Ports A, B, D
    SIM->SCGC6 |= (1 << 27);                          // ADC0
}

void InitLEDs(void) {
    PORTD->PCR[GREEN_PIN] = 0x100;
    PTD->PDDR |= (1 << GREEN_PIN);
    PTD->PSOR  = (1 << GREEN_PIN);                    // LED off
}

void InitSensors(void) {
    PORTD->PCR[START_PIN] = 0x100 | 0xA0000;          // GPIO, falling edge
    PORTA->PCR[STOP_PIN]  = 0x100 | 0xA0000;

    PTD->PDDR &= ~(1 << START_PIN);
    PTA->PDDR &= ~(1 << STOP_PIN);
}

void InitSysTick(void) {
    SysTick->CTRL = 0;
    SysTick->LOAD = SYSTICK_100MS;
    SysTick->VAL  = 0;
}

void InitADC(void) {
    PORTB->PCR[0] = 0;                                // analog
    ADC0->CFG1 = (1 << 5) | (1 << 2);                 // 12-bit, clock / 2
    ADC0->SC2  = 1;                                   // alternate reference
    ADC0->SC3  = (1 << 3);                            // continuous
    ADC0->SC1[0] = ADC_CHANNEL;                       // start conversion
}

void InitInterrupts(void) {
    __disable_irq();

    NVIC_ClearPendingIRQ(PORTC_PORTD_IRQn);
    NVIC_ClearPendingIRQ(PORTA_IRQn);
    NVIC_EnableIRQ(PORTC_PORTD_IRQn);
    NVIC_EnableIRQ(PORTA_IRQn);

    __enable_irq();
}

void PORTC_PORTD_IRQHandler(void) {
    if (PORTD->ISFR & (1 << START_PIN)) {
        PORTD->ISFR = (1 << START_PIN);

        PTD->PTOR = (1 << GREEN_PIN);

        SysTick->VAL  = 0;
        SysTick->CTRL = (1 << 0) | (1 << 1) | (1 << 2);
        StartTimerFlag = true;
    }
}

void PORTA_IRQHandler(void) {
    if (PORTA->ISFR & (1 << STOP_PIN)) {
        PORTA->ISFR = (1 << STOP_PIN);      /* clear flag */

        PTD->PSOR = (1 << GREEN_PIN);

        SysTick->CTRL = 0;                  /* timer off */
        HundredCounter = 0;
    }
}

void SysTick_Handler(void) {
    HundredCounter++;
    PTD->PTOR = (1 << GREEN_PIN);
}
