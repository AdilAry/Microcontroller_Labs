/*
Encoder-controlled DAC output for PA4 (A2).
The encoder changes the DAC output voltage from 0V to 10V.

Atollic: File/New/(C/C++ project)/C Managed build/Executable Embedded C project/
STM32L1 Boards NUCLEO-L152RE/next/next/next/finish
*/

/* Includes */

#include "stm32l1xx.h"
#define HSI_VALUE    ((uint32_t)16000000)
#include "nucleo152start.h"

/* Private function prototypes */
void delay_Ms(int delay);
void DAC_Init(void);
void EXTI9_5_IRQHandler(void);

/* Global variables */
volatile int encoder_count = 0; // Tracks encoder position

int main(void)
{
    /* Configure the system clock to 32 MHz and update SystemCoreClock */
    SetSysClock();
    SystemCoreClockUpdate();

    /* Enable GPIOA, GPIOC, and SYSCFG clocks */
    RCC->AHBENR |= 1; // GPIOA ABH bus clock ON
    RCC->APB2ENR |= 1; // SYSCFGEN: System configuration controller clock enable

    /* Configure PA4 as DAC output */
    DAC_Init();

    /* Configure PA6 and PA7 for encoder input */
    GPIOA->MODER &= ~0x0000F000; // PA6 and PA7 as input (reset state)
    
    /* Configure EXTI for PA6 (encoder A signal) */
    SYSCFG->EXTICR[1] &= ~0x00F0; // Clear port selection for EXTI6
    SYSCFG->EXTICR[1] |= 0x0000;  // Select port A for EXTI6
    EXTI->IMR |= 0x0040;          // Unmask EXTI6
    EXTI->RTSR |= 0x0040;         // Rising edge trigger for EXTI6

    NVIC_EnableIRQ(EXTI9_5_IRQn); // Enable IRQ for EXTI9_5

    __enable_irq();               // Enable global interrupts

    /* Main loop */
    while (1)
    {
        // Scale encoder count to DAC value (12-bit) for 0-10V output
        int dac_value = (encoder_count * 4095) / 100; // Scale to 0-4095 (12-bit)
        if (dac_value > 4095) dac_value = 4095;       // Limit max value
        if (dac_value < 0) dac_value = 0;            // Limit min value

        // Output to DAC
        DAC->DHR12R1 = dac_value;

        // Small delay for stability
        delay_Ms(10);
    }

    return 0;
}

void EXTI9_5_IRQHandler(void)
{
    if (EXTI->PR & 0x0040) // Check if interrupt is for EXTI6
    {
        // Read PA7 to determine encoder direction
        if (GPIOA->IDR & 0x0080) // PA7 high: clockwise
        {
            encoder_count++;
        }
        else // PA7 low: counterclockwise
        {
            encoder_count--;
        }

        // Clear the interrupt pending bit
        EXTI->PR = 0x0040; // Writing '1' clears the pending bit
    }
}

void DAC_Init(void)
{
    RCC->APB1ENR |= (1 << 29);    // Enable DAC clock
    GPIOA->MODER |= 0x00000300;   // PA4 to analog mode
    DAC->CR |= 1;                 // Enable DAC channel 1
    DAC->CR |= 2;                 // Disable output buffer
}

void delay_Ms(int delay)
{
    int i = 0;
    for (; delay > 0; delay--)
        for (i = 0; i < 2460; i++); // Measured with oscilloscope
}
