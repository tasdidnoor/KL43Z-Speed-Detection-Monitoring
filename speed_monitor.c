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
#define RED_PIN       31    // PTE31
#define ADC_CHANNEL   8     // PTB0

#define SYSTICK_LOAD    4799999u       // 100 ms at 48 MHz (unsigned)
#define TICKS_PER_100MS 4800000u       // Ticks per 100 ms (unsigned)

volatile uint32_t HundredCounter = 0;     // how many 100 ms have passed
volatile bool StartTimerFlag = false;     // flag for my reference
volatile uint32_t vehicleId = 0;          // initiate vehicleId as 0

void InitClocks(void);                    // { prototypes
void InitLEDs(void);
void InitSensors(void);
void InitSysTick(void);
void InitADC(void);
void InitInterrupts(void);               // }

int main(void) {
    BOARD_InitBootPins();                 // { IDE setup
    BOARD_InitBootClocks();
    BOARD_InitBootPeripherals();
#ifndef BOARD_INIT_DEBUG_CONSOLE_PERIPHERAL
    BOARD_InitDebugConsole();
#endif                                   // }

    InitClocks();                       // { initiate functions (reason behind declaring prototypes
    InitLEDs();
    InitSensors();
    InitSysTick();
    InitADC();
    InitInterrupts();                  // }

    uint32_t adcValue;                 // declare variable to store adc values

    while (1) {
            __asm volatile ("nop");   // main waits and does nothing
        }
        return 0;
}

void InitClocks(void) {
    SIM->SCGC5 |= (1 << 9) | (1 << 10) | (1 << 12) | (1 << 13);   // Ports A, B, D, E
    SIM->SCGC6 |= (1 << 27);                                      // ADC0
}

void InitLEDs(void) {
    PORTD->PCR[GREEN_PIN] = 0x100;                    // make green led gpio
    PORTE->PCR[RED_PIN] = 0X100;                      // make red led gpio

    PTD->PDDR |= (1 << GREEN_PIN);                    // make green led output
    PTE->PDDR |= (1 << RED_PIN);                      // make red led output

    PTD->PSOR  = (1 << GREEN_PIN);                    // green LED off
    PTE->PSOR  = (1 << RED_PIN);                      // red LED off
}

void InitSensors(void) {
    PORTD->PCR[START_PIN] = 0x100 | 0xA0000;          // { GPIO, falling edge
    PORTA->PCR[STOP_PIN]  = 0x100 | 0xA0000;          // }

    PTD->PDDR &= ~(1 << START_PIN);                   // { make sensors input
    PTA->PDDR &= ~(1 << STOP_PIN);                    // }
}

void InitSysTick(void) {
    SysTick->CTRL = 0;                               // start control as 0 (later changed in interrupts)
    SysTick->LOAD = SYSTICK_LOAD;                    // Load = timer (where to count down from)
    SysTick->VAL  = 0;                               // start val as 0
}

void InitADC(void) {
    PORTB->PCR[0] = 0;                                // analog
    ADC0->CFG1 = (1 << 5) | (1 << 2);                 // 12-bit, clock / 2
    ADC0->SC2  = 1;                                   // alternate reference
    ADC0->SC3  = (1 << 3);                            // continuous
    ADC0->SC1[0] = ADC_CHANNEL;                       // start conversion
}

void InitInterrupts(void) {
    __disable_irq();                                 // disable interrupt register

    NVIC_ClearPendingIRQ(PORTC_PORTD_IRQn);          // clear port c/d interrupts
    NVIC_ClearPendingIRQ(PORTA_IRQn);                // clear portt a interrupt
    NVIC_EnableIRQ(PORTC_PORTD_IRQn);                // enable port c/d interrupts
    NVIC_EnableIRQ(PORTA_IRQn);                      // enable port a intterupt

    __enable_irq();                                 // enable interrupt register back again
}

void PORTC_PORTD_IRQHandler(void) {
    if (PORTD->ISFR & (1 << START_PIN)) {           // If flag register and start sensor is ON
        PORTD->ISFR = (1 << START_PIN);             // clear flag register

        PTD->PTOR = (1 << GREEN_PIN);              // turn LED on

        HundredCounter = 0;                        // reset hundred counter

        SysTick->VAL  = 0;
        SysTick->CTRL = (1 << 0) | (1 << 1) | (1 << 2); // systick controls
        StartTimerFlag = true;                   // reference flag = true
    }
}

void PORTA_IRQHandler(void) {
    if (PORTA->ISFR & (1 << STOP_PIN)) {
        PORTA->ISFR = (1 << STOP_PIN);

        if (StartTimerFlag) {
            uint32_t val = SysTick->VAL;     // read before stopping
            SysTick->CTRL = 0;
            StartTimerFlag = false;

            // timer counts down, so time into current interval = LOAD - val
            uint32_t ticks = HundredCounter * TICKS_PER_100MS + (SYSTICK_LOAD - val);
            HundredCounter = 0;

            if (ticks > 0) {
                // speed (km/h) = 10 m * 3.6 / (ticks / 48e6) = 1,728,000,000 / ticks
                uint32_t speed = (1728000000u + ticks / 2) / ticks;

                // limit = (100 - 20) / (4095 - 372) * ADC + 12
                uint32_t adc = ADC0->R[0];
                uint32_t limit = (80u * adc + 1861u) / 3723u + 12u;

                vehicleId++;

                if (speed > limit) {
                    PTE->PCOR = (1 << RED_PIN);    // red on
                } else {
                    PTE->PSOR = (1 << RED_PIN);    // red off
                }

                PRINTF("%u:%u:%u\r\n",
                       (unsigned int)vehicleId,
                       (unsigned int)speed,
                       (unsigned int)limit);
            }
        }
    }
}

void SysTick_Handler(void) {                 // Systick interrupt
    HundredCounter++;                        // increment hundred counter every 100 ms
    PTD->PTOR = (1 << GREEN_PIN);            // Turn green LED off (which the blinking effect)
}
