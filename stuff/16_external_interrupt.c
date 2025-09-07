/*
Push-button B1 (PC13) creates risign and falling edge interrupt.
This software prints (UART, 115200 BAUD) text when interrupt detected.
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
void delay_Ms(int delay);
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
	__disable_irq();			//global disable IRQs, M3_Generic_User_Guide p135.

  /* Configure the system clock to 32 MHz and update SystemCoreClock */
  SetSysClock();
  SystemCoreClockUpdate();

  /* TODO - Add your application code here */

RCC->AHBENR|=1; 				//GPIOA ABH bus clock ON. p154
RCC->AHBENR|=4;					//GPIOC ABH bus clock ON. p154
RCC->APB2ENR |=1;				//Bit 0 SYSCFGEN: System configuration controller clock enable. p157

GPIOA->MODER&=~0x3000;		//clear (input reset state for PA6). p184
GPIOA->MODER&=~0xC000;		//clear (input reset state for PA7). p184
GPIOA->MODER |= 0x00000300; //PA4 analog
GPIOA->MODER|=0x00000400; 		//GPIOA pin 5 (PA5) to output. p184
GPIOC->MODER &= ~0x0C000000;	//clear (input state for PC13). p184


SYSCFG->EXTICR[1] &= ~0xf00;	//clear port selection for EXTI13. p223

EXTI->IMR |= 0x40;			//unmask EXTI6 (MR6), p242
//EXTI->FTSR |= 0x40;			//select falling edge trigger, p243
EXTI->RTSR |= 0x40;			//select risign edge trigger, p243

NVIC_EnableIRQ(EXTI9_5_IRQn); //enable IRQ M3_Generic_User_Guide p130

//some info about interrupt system for stm32f4
//https://stm32f4-discovery.net/2014/08/stm32f4-external-interrupts-tutorial/

__enable_irq();			//global enable IRQs, M3_Generic_User_Guide p135

  /* Infinite loop */
   while (1)
  {
	   GPIOA->ODR&=~0x20; //0000 0000 clear bit 5. p186
	   	  delay_Ms(1000);


  }
  return 0;
}

void delay_Ms(int delay)
{
	int i=0;
	for(; delay>0;delay--)
		for(i=0;i<2460;i++); 	//measured with oscilloscope
}

void EXTI9_5_IRQHandler(void)
{

	  GPIOA->ODR|=0x20; //0010 0000 set bit 5. p186
	  delay_Ms(1000);

	  EXTI->PR=0x40;		//Pending, This bit is cleared by writing a ‘1’ to the bit. p245

}

