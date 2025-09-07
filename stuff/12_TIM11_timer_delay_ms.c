#include "stm32l1xx.h"
#define HSI_VALUE    ((uint32_t)16000000)
#include "nucleo152start.h"
#include <stdio.h>
#include <string.h>

volatile uint32_t pulse_width = 0;
volatile uint8_t measurement_ready = 0;
float distance = 0;

void init_TIM3(void) {
    // Enable TIM3 clock
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;
    
    // Configure TIM3 for 1 second interval
    // 32MHz/32000 = 1000Hz
    TIM3->PSC = 31999;
    // 1000Hz/1000 = 1Hz (1 second)
    TIM3->ARR = 999;
    
    // Enable interrupt
    TIM3->DIER |= TIM_DIER_UIE;
    NVIC_EnableIRQ(TIM3_IRQn);
    
    // Start timer
    TIM3->CR1 |= TIM_CR1_CEN;
}

void init_TIM4(void) {
    // Enable TIM4 clock
    RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;
    
    // Configure TIM4 for 1µs resolution
    // 32MHz/32 = 1MHz = 1µs
    TIM4->PSC = 31;
    TIM4->ARR = 0xFFFF;  // Maximum value
}

void EXTI9_5_IRQHandler(void) {
    if (EXTI->PR & EXTI_PR_PR6) {  // EXTI6 interrupt
        if (GPIOB->IDR & GPIO_IDR_IDR_6) {  // Rising edge
            TIM4->CNT = 0;  // Reset counter
            TIM4->CR1 |= TIM_CR1_CEN;  // Start timer
        } else {  // Falling edge
            TIM4->CR1 &= ~TIM_CR1_CEN;  // Stop timer
            pulse_width = TIM4->CNT;  // Read counter value
            measurement_ready = 1;
        }
        EXTI->PR = EXTI_PR_PR6;  // Clear interrupt flag
    }
}

void TIM3_IRQHandler(void) {
    if (TIM3->SR & TIM_SR_UIF) {
        // Trigger measurement
        GPIOA->BSRR = GPIO_BSRR_BS_7;  // Set trigger pin high
        delay_us();  // 10µs delay using TIM6
        GPIOA->BSRR = GPIO_BSRR_BR_7;  // Set trigger pin low
        
        TIM3->SR &= ~TIM_SR_UIF;  // Clear interrupt flag
    }
}

int main(void) {
    char msg[50];
    
    // Configure system clock to 32 MHz
    SetSysClock();
    SystemCoreClockUpdate();
    
    // Initialize UART for terminal output
    USART2_Init();
    
    // Initialize peripherals

    RCC->AHBENR |= RCC_AHBENR_GPIOAEN | RCC_AHBENR_GPIOBEN; // Enable GPIOA and GPIOB clock
    
    GPIOB->MODER &= ~GPIO_MODER_MODER6; // Configure PB6 (D12) as input for Echo (EXTI6)
    
    GPIOA->MODER &= ~GPIO_MODER_MODER7; // Configure PA7 (D11) as output for Trigger
    GPIOA->MODER |= GPIO_MODER_MODER7_0;  // Output mode

    init_EXTI();
    init_TIM3();
    init_TIM4();
    
    // Initialize TIM6 for trigger pulse (using provided code)
    RCC->APB1ENR |= RCC_APB1ENR_TIM6EN;
    TIM6->PSC = 31;
    TIM6->ARR = 9;
    TIM6->CR1 = 1;
    
    while (1) {
        if (measurement_ready) {
            // Calculate distance (sound speed = 343m/s)
            // Distance = (pulse_width * 343 * 100) / (2 * 1000000) cm
            // Simplified: Distance = pulse_width * 0.01715 cm
            distance = pulse_width * 0.01715f;
            
            // Check if distance is within range (10-100 cm)
            if (distance >= 10.0f && distance <= 100.0f) {
                sprintf(msg, "Distance: %.1f cm\r\n", distance);
                USART2_Write(msg, strlen(msg));
            }
            
            measurement_ready = 0;
        }
    }
}