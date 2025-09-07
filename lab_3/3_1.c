#include "stm32l1xx.h"
#define HSI_VALUE    ((uint32_t)16000000)
#include "nucleo152start.h"
#include <stdio.h>
#include <string.h>

/* Private function prototypes */
void delay_Ms(int delay);
void USART_write(char data);
void USART2_Init(void);
void DAC_Init(void);

int main(void)
{
    __disable_irq();            // Disable global interrupts
    USART2_Init();

    /* Configure the system clock to 32 MHz and update SystemCoreClock */
    SetSysClock();
    SystemCoreClockUpdate();

    /* Enable clocks for GPIOA and SYSCFG */
    RCC->AHBENR |= 1;          // GPIOA ABH bus clock ON
    RCC->APB2ENR |= 1;         // SYSCFGEN: System configuration controller clock enable

    /* Configure PA6 as input for encoder A (interrupt) */
    GPIOA->MODER &= ~0x00003000;  // Clear mode for PA6 (input mode)

    /* Configure PA7 as GPIO input for encoder B */
    GPIOA->MODER &= ~0x0000C000;  // Clear mode for PA7 (input mode)

    /* Configure PA4 as DAC output */
    DAC_Init();

    /* Configure PA5 (LD2) as output */
    GPIOA->MODER &= ~0x00000C00;  // Clear mode for PA5
    GPIOA->MODER |= 0x00000400;   // Set PA5 as output

    /* Configure EXTI for PA6 (rising edge) */
    SYSCFG->EXTICR[1] &= ~0x00F0;  // Clear port selection for EXTI6
    SYSCFG->EXTICR[1] |= 0x0000;   // Select port A for EXTI6

    EXTI->IMR |= 0x0040;          // Unmask EXTI6 (MR6)
    EXTI->RTSR |= 0x0040;         // Rising edge trigger for EXTI6

    NVIC_EnableIRQ(EXTI9_5_IRQn); // Enable IRQ for EXTI9_5

    __enable_irq();               // Enable global interrupts

    while (1)
    {
        // Main loop
    }

    return 0;
}

void EXTI9_5_IRQHandler(void)
{
    if ((EXTI->PR & 0x0040) != 0)  // Check if interrupt is for EXTI6
    {
        GPIOA->ODR |= 0x20;        // Turn on LD2 (PA5)
        delay_Ms(10);              // Simple delay
        GPIOA->ODR &= ~0x20;       // Turn off LD2 (PA5)

        // Clear the interrupt pending bit
        EXTI->PR = 0x0040;         // Writing '1' clears the pending bit
    }
}

void delay_Ms(int delay)
{
    int i = 0;
    for (; delay > 0; delay--)
        for (i = 0; i < 2460; i++); // Delay loop
}

void USART2_Init(void)
{
    RCC->APB1ENR |= 0x00020000;   // Enable USART2 clock
    RCC->AHBENR |= 0x00000001;    // Enable GPIOA clock
    GPIOA->AFR[0] = 0x00000700;   // Set PA2 to AF7 (USART2 TX)
    GPIOA->MODER |= 0x00000020;   // PA2 to alternate function mode

    USART2->BRR = 0x00000116;     // 115200 BAUD at 32 MHz
    USART2->CR1 = 0x00000008;     // Enable transmitter
    USART2->CR1 |= 0x00002000;    // Enable USART
}

void DAC_Init(void)
{
    RCC->APB1ENR |= (1 << 29);    // Enable DAC clock
    GPIOA->MODER |= 0x00000030;   // PA4 to analog mode
    DAC->CR |= 0x00000001;        // Enable DAC channel 1
}

void USART_write(char data)
{
    while (!(USART2->SR & 0x0080)) {}  // Wait until TX buffer is empty
    USART2->DR = data;                 // Transmit data
}
