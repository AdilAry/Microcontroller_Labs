/*
basic DAC for PA4 (A2). DAC gives 0-3.3V and uses 12-bit mode.

Atollic: File/New/(C/C++ project)/C Manged build/Executable Embedded C project/
STM32L1 Boards NUCLEO-L152RE/next/next/next/finish
*/

/* Includes */

#include "stm32l1xx.h"
#define HSI_VALUE    ((uint32_t)16000000)
#include "nucleo152start.h"

/* Private function prototypes */
void delay_Ms(int delay);

/**
**===========================================================================
**
**  Abstract: main program
**
**===========================================================================
*/
int main(void)
{
    /* Configure the system clock to 32 MHz and update SystemCoreClock */
    SetSysClock();
    SystemCoreClockUpdate();

    /* Enable GPIOA and DAC clocks */
    RCC->AHBENR |= 1;           // GPIOA ABH bus clock ON
    GPIOA->MODER |= 0x00000300; // PA4 to analog mode
    RCC->APB1ENR |= (1 << 29);  // Enable DAC clock

    /* Configure DAC */
    DAC->CR |= 1; // Enable DAC channel 1
    DAC->CR |= 2; // Disable output buffer

    /* Set DAC output to maximum */
    DAC->DHR12R1 = 0xFFF; // Full-scale value (12-bit maximum: 4095)

    /* Infinite loop */
    while (1)
    {
        // Maintain maximum output on DAC
    }

    return 0;
}

void delay_Ms(int delay)
{
    int i = 0;
    for (; delay > 0; delay--)
        for (i = 0; i < 2460; i++); // Measured with oscilloscope
}
