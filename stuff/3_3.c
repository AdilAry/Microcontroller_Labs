/*
Accurate ms delay function and led blink (with timer TIM11)
Atollic: File/New/(C/C++ project)/C Manged build/Executable Embedded C project/
STM32L1 Boards NUCLEO-L152RE/next/next/next/finish

TIM10 and TIM11 are based on a 16-bit auto-reload upcounter.
TIM9 is based on a 16-bit auto-reload up/down counter.
They include a 16-bit prescaler.
TIM10 and TIM11 feature one independent channel,
whereas TIM9 has two independent channels for
input capture/output compare, PWM or one-pulse mode output.
They can be synchronized with the TIM2, TIM3, TIM4,
TIM5 full-featured general-purpose timers.
They can also be used as simple time bases
and be clocked by the LSE clock source (32.768 kHz)
to provide time bases independent from the main CPU clock.
STM32L151xE datasheet page 28

The general-purpose timers consist of a 16-bit or
32-bit auto-reload counter driven by a programmable prescaler.
They may be used for a variety of purposes,
including measuring the pulse lengths of input
signals (input capture) or generating output waveforms
(output compare and PWM).
Pulse lengths and waveform periods can be modulated
from a few microseconds to several milliseconds using
the timer prescaler and the RCC clock controller prescalers.
p. 383

*/

/* Includes */

#include "stm32l1xx.h"
#define HSI_VALUE    ((uint32_t)16000000)
#include "nucleo152start.h"
#include <stdio.h>
#include <string.h>

/* Private typedef */
/* Private define  */
/* Private macro */
/* Private variables */
/* Private function prototypes */
/* Private functions */

void delay_ms(unsigned long delay);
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

  /* TODO - Add your application code here */

 // GPIOA 
    RCC->AHBENR |= RCC_AHBENR_GPIOAEN | RCC_AHBENR_GPIOBEN; // Enable GPIOA and GPIOB clock
    GPIOB->MODER &= ~GPIO_MODER_MODER6; // Configure PB6 (D12) as input for Echo (EXTI6)
    GPIOA->MODER &= ~GPIO_MODER_MODER7; // Configure PA7 (D11) as output for Trigger
    GPIOA->MODER |= GPIO_MODER_MODER7_0;  // Output mode

    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN; // Enable SYSCFG clock
    SYSCFG->EXTICR[1] |= SYSCFG_EXTICR2_EXTI6_PB;   // Connect EXTI6 to PB6
    
// EXTI6	
    EXTI->IMR |= EXTI_IMR_MR6;    // Enable EXTI6 interrupt
    EXTI->RTSR |= EXTI_RTSR_TR6;  // Rising edge
    EXTI->FTSR |= EXTI_FTSR_TR6;  // Falling edge
    
// Enable EXTI9_5 interrupt
    NVIC_EnableIRQ(EXTI9_5_IRQn);
    NVIC_SetPriority(EXTI9_5_IRQn, 0);






  RCC->APB1ENR |= 0x10;  // TIM6 enable

    /* Infinite loop */
while (1)
  {
        GPIOA->ODR ^= 0x20; // toggle LD2
		delay_us();	// Since the counter already scales to 10us.
  }
  return 0;
}

/*
void delay_us(void)
{
	TIM6->PSC = 31; // Prescaler 32, 32Mhz system clock/32 = 1 Mhz
	TIM6->ARR = 9;  // Auto reload 10, 1Mhz/10 = 10us period, "half period" technically, the period exactly is 20us(1/50KHz)
	TIM6->CR1 = 1; // Counter enabled
	
    TIM6->CNT = 0;          // Reset counter
    while(!(TIM6->SR & 1)); // Wait for flag
    TIM6->SR &= 0xFFFE;     // Clear flag
}
*/