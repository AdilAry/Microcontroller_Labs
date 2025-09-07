/*
basic DAC for PA4 (A2). DAC gives 0-3.3V and uses 12-bit mode.

Atollic: File/New/(C/C++ project)/C Manged build/Executable Embedded C project/
STM32L1 Boards NUCLEO-L152RE/next/next/next/finish
*/

/* Includes */

#include "stm32l1xx.h"
#define HSI_VALUE    ((uint32_t)16000000)
#include "nucleo152start.h"

/* Private typedef */
/* Private define  */
/* Private macro */
/* Private variables */
/* Private function prototypes */
/* Private functions */

void delay_Ms(int delay);
void USART2_Init(void);
void USART2_write(void);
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
  /* Configure the system clock to 32 MHz and update SystemCoreClock */
  SetSysClock();
  SystemCoreClockUpdate();
  
  	__disable_irq();			//global disable IRQs, M3_Generic_User_Guide p135.
	USART2_Init();

  /* TODO - Add your application code here */
    RCC->AHBENR|=1; //GPIOA ABH bus clock ON. p154
    
    // PA5 (LD2) as output
    GPIOA->MODER &= ~(0x3 << 10);  // Clear bits
    GPIOA->MODER |= (0x1 << 10);   // Set as output
    
    GPIOA->MODER |= 0x300;         // PA4 (DAC) as analog DAC1 output
  
    GPIOA->MODER &= ~(0x3 << 12);  // PA6 (Encoder A) as input with interrupt
    GPIOA->MODER &= ~(0x3 << 14);  // PA7 (Encoder B) as input
    
    RCC->APB1ENR |= (1 << 29);     // DAC clock enable
    DAC->CR |= 1;                  // DAC enable
    DAC->CR |= 2;                  // Disable DAC output buffer
    
    RCC->APB2ENR |= (1 << 0);      // SYSCFG clock enable
    SYSCFG->EXTICR[1] |= (0x0 << 8); // PA6 selected for EXTI6
    
    EXTI->RTSR |= (1 << 6);        // EXTI6 Rising trigger enabled
    EXTI->IMR |= (1 << 6);         // Unmask interrupt
    
    NVIC_EnableIRQ(EXTI9_5_IRQn); //enable IRQ M3_Generic_User_Guide p130
    
	__enable_irq();			//global enable IRQs, M3_Generic_User_Guide p135


  /* Infinite loop, everything is in the interrupt */ 
  while (1)
  {
  }
  return 0;
}

void delay_Ms(int delay)
{
	int i=0;
	for(; delay>0;delay--)
		for(i=0;i<2460;i++); //measured with oscilloscope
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

void EXTI9_5_IRQHandler(void)
{
    if(EXTI->PR & (1<<6)) // Check if interrupt is triggered on PA6
    {
        EXTI->PR |= (1<<6); // Clear pending interrupt
		
        if(GPIOA->IDR & (1<<7)) // Read PA7 (encoder B) to determine rotation direction
        {
            // Clockwise rotation
            encoder_position++;
            if(dac_output < 4095) // 4095 is amx for 12 bit DAC
                dac_output++;
        }
        else
        {
            encoder_position--; // Counterclockwise rotation
            if(dac_output > 0)
				dac_output--;
        }
        
        GPIOA->ODR ^= (1<<5); // Toggle LD2 (PA5) on rising edge
        DAC->DHR12R1 = dac_output; // Update DAC output
        
        // Send current DAC value and encoder position via USART2
        USART2_write("DAC: ");
        USART2_write(dac_output / 1000 + '0'); 
        USART2_write((dac_output / 100) % 10 + '0'); 
        USART2_write((dac_output / 10) % 10 + '0');
        USART2_write(dac_output % 10 + '0'); // Up to 4 digit places 
        USART2_write(" Encoder: ");
        USART2_write(encoder_position / 1000 + '0');
        USART2_write((encoder_position / 100) % 10 + '0');
        USART2_write((encoder_position / 10) % 10 + '0');
        USART2_write(encoder_position % 10 + '0'); // same as the DAC write
        USART2_write("\r\n");
    }
}