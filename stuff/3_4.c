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
#define TRIGGER_PIN 0x00002000  // D11
#define ECHO_PIN 0x00000300     // D12
#define UART_BUFFER_SIZE 100


volatile uint32_t echo_start = 0;
volatile uint32_t echo_end = 0;
volatile uint32_t echo_received = 0;


void GPIOA_Init(void);
void USART2_Init(void);
void USART2_write(char data);
void EXTI_Init(void);

void TIM6_Init(void);
void TIM3_Init(void);
void TIM4_Init(void);
void delay_us(void);

void TIM3_IRQHandler(void);
void EXTI9_5_IRQHandler(void);





/**
**===========================================================================
**
**  Abstract: main program
**
**===========================================================================
*/



int main(void)
{

	__disable_irq(); //global disable IRQs, M3_Generic_User_Guide p135.

	/* Configure the system clock to 32 MHz and update SystemCoreClock */
	SetSysClock();
	SystemCoreClockUpdate();

	GPIOA_Init();
	EXTI_Init();
	USART2_Init();

	TIM6_Init();
	TIM3_Init();
	TIM4_Init();

	__enable_irq();	//global enable IRQs, M3_Generic_User_Guide p135


	/* Infinite loop */
    while (1)
    {
        if (echo_received)
        {
            uint32_t distance = (echo_end - echo_start) / 58; // cm conversion from the HC-SR04 pdf
            if (distance >= 10 && distance <= 100)
            {
                char buffer[UART_BUFFER_SIZE];
                snprintf(buffer, UART_BUFFER_SIZE, "Distance: %lu cm\r\n", distance);
                USART2_write(buffer);
            }
        echo_received = 0;
		}
    }

}


void GPIOA_Init(void)
{
	RCC->AHBENR|=1; //GPIOA ABH bus clock ON. p154
	RCC->AHBENR|=3; //GPIOB
	RCC->AHBENR|=4;	//GPIOC ABH bus clock ON. p154
    RCC->APB2ENR |=1; //Bit 0 SYSCFGEN: System configuration controller clock enable. p157

    GPIOA->MODER &= ~(0x3 << 22);  // Clear bits
    GPIOA->MODER |= 0x00002000;   // PA7 as output

	GPIOA->MODER &= ~0x00000300;  // Clear bits to set PA6 as input
    GPIOA->PUPDR |= 0x0000200;   // Set pull-down for PA6

	RCC->APB1ENR |= 0x00000008 | 0x00000004 | 0x00000010; // Enable TIM3, TIM4, TIM6 clocks
}


void EXTI_Init(void)
{
	RCC->APB2ENR |= 0x1; // SYSCFG clock enable

    SYSCFG->EXTICR[1] &= ~0x0F00;  // Clear EXTI6 bits
    SYSCFG->EXTICR[1] |= 0x0000; // Map to PA6

    EXTI->IMR |= 0x40;     // Enable interrupt
    EXTI->RTSR |= 0x40;    // Rising edge
    EXTI->FTSR |= 0x40;    // Falling edge

    NVIC->ISER[0] |= 0x800000;  // EXTI9_5 interrupt enable
}

void USART2_Init(void)
{
	RCC->APB1ENR|=0x00020000; 	//set bit 17 (USART2 EN)
	RCC->AHBENR|=0x00000001; 	//enable GPIOA port clock bit 0 (GPIOA EN)
	GPIOA->AFR[0]=0x00000700;	//GPIOx_AFRL p.188,AF7 p.177
	GPIOA->AFR[0]|=0x00007000;	//GPIOx_AFRL p.188,AF7 p.177
	GPIOA->MODER|=0x00000020; 	//MODER2=PA2(TX) to mode 10=alternate function mode. p184
	GPIOA->MODER|=0x00000080; 	//MODER2=PA3(RX) to mode 10=alternate function mode. p184

	USART2->BRR = 0x00000D05;	//9600 BAUD and crystal 32MHz. p710, D05
	USART2->CR1 = 0x00000008;	//TE bit. p739-740. Enable transmit
	USART2->CR1 |= 0x00000004;	//RE bit. p739-740. Enable receiver
	USART2->CR1 |= 0x00002000;	//UE bit. p739-740. Uart enable
}

void USART2_write(char data)
{
	//wait while TX buffer is empty
	while(!(USART2->SR&0x0080)){} 	//6. p736-737
		USART2->DR=(data);		//p739
}


// 10 µs TIm6
void TIM6_Init(void)
{
	TIM6->PSC = 31;  // 32 MHz / 32 = 1 MHz
    TIM6->ARR = 9;   // 1 MHz / 10 = 100 kHz trigger
    TIM6->CR1 = 1;  // Enable counter
}

// 1 second TIM3
void TIM3_Init(void)
{
    TIM3->PSC = 31999; // Prescaler: 32Mhz / 32000 = 1kHz
    TIM3->ARR = 1000; // Auto reload: 1Hz (1-second interval)
    TIM3->DIER |= 1; // Enable update interrupt
    TIM3->CR1 |= 1;   // Enable counter
    NVIC_EnableIRQ(TIM3_IRQn);  // Enable TIM3 interrupt
}


void TIM3_IRQHandler(void)
{
    if (TIM3->SR & TIM_SR_UIF) // Check update interrupt flag
    {
        TIM3->SR &= ~TIM_SR_UIF; // Clear flag

        // Generate a trigger pulse on D11
        GPIOA->ODR |= TRIGGER_PIN; // Set trigger pin high
        delay_us();                // Wait for 10 µs
        GPIOA->ODR &= ~TRIGGER_PIN; // Set trigger pin low
    }
}


// 1 µs TIM$
void TIM4_Init(void)
{
	TIM4->PSC = 31; // Prescaler (32 MHz / 32 = 1 MHz)
    TIM4->ARR = 0xFFFF; // Max count
	TIM4->CR1 |= 1;   // Enable counter
}


void EXTI9_5_IRQHandler(void)
{
    if (EXTI->PR & ECHO_PIN) // Check if interrupt is for echo pin
    {
        EXTI->PR |= ECHO_PIN; // Clear pending bit

        if (GPIOA->IDR & ECHO_PIN) // Rising edge detected
        {
            TIM4->CNT = 0;   // Reset TIM4 counter
            TIM4->CR1 |= 1;  // Start TIM4
			echo_start = TIM4->CNT;   // Get TIM4 counter value
        }
        else // Falling edge detected
        {
            TIM4->CR1 &= ~1;        // Stop TIM4
            echo_received = 1;      // Mark echo received
        }
    }
}


void delay_us(void)
{
    TIM6->CNT = 0;          // Reset counter
    while (!(TIM6->SR & 1)); // Wait for flag
    TIM6->SR &= ~1;         // Clear flag
}
