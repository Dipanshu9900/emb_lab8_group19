#include <stdint.h>
#include "tm4c123gh6pm.h"

// LED pins
#define RED_LED   (1U<<1)   // PF1
#define BLUE_LED  (1U<<2)   // PF2
#define GREEN_LED (1U<<3)   // PF3

// Switch pins
#define SW2       (1U<<0)   // PF0
#define SW1       (1U<<4)   // PF4

// Function Prototypes
void PortF_Init(void);
void GPIOF_Handler(void);
void PWM_Init(void);

// ------------------------------------------------------------
// Initialize GPIO Port F
// ------------------------------------------------------------
void PortF_Init(void)
{
    volatile unsigned long delay;

    SYSCTL_RCGCGPIO_R |= 0x20;        // Enable clock for Port F
    delay = SYSCTL_RCGCGPIO_R;        // Allow time for clock to start

    // Unlock PF0 for SW2 (it is locked by default)
    GPIO_PORTF_LOCK_R = 0x4C4F434B;
    GPIO_PORTF_CR_R |= (SW1 | SW2);
    GPIO_PORTF_LOCK_R = 0;

    // Set direction: LEDs output, Switches input
    GPIO_PORTF_DIR_R |= (RED_LED | BLUE_LED | GREEN_LED);
    GPIO_PORTF_DIR_R &= ~(SW1 | SW2);

    // Enable digital function
    GPIO_PORTF_DEN_R |= (RED_LED | BLUE_LED | GREEN_LED | SW1 | SW2);

    // Enable pull-ups for switches
    GPIO_PORTF_PUR_R |= (SW1 | SW2);

    // Configure interrupts for switches
        GPIO_PORTF_IS_R &= ~(SW1 | SW2);   // Edge sensitive
        GPIO_PORTF_IBE_R &= ~(SW1 | SW2);  // Not both edges
        GPIO_PORTF_IEV_R |= (SW1 | SW2);  // Falling edge
        GPIO_PORTF_ICR_R |= (SW1 | SW2);   // Clear any prior interrupt
        GPIO_PORTF_IM_R  |= (SW1 | SW2);   // Unmask interrupt




    // Enable Port F interrupt in NVIC
    NVIC_PRI7_R = (NVIC_PRI7_R & 0xFF3FFFFF) | (3<<21); // priority 3
    NVIC_EN0_R |= (1<<30);    // Enable IRQ30 (Port F)
}

volatile int duty_cycle = 160;

//PWM Initialization//
void PWM_Init(void) {


    // 1. CLOCK GATING
    //----------------
    // Enable the clock for Timer 0 and GPIO Port B
    SYSCTL_RCGCTIMER_R |= SYSCTL_RCGCTIMER_R0;    // Enable clock for Timer 0
    SYSCTL_RCGCGPIO_R  |= SYSCTL_RCGCGPIO_R1;     // Enable clock for GPIO Port B

    // Wait for the peripherals to be ready
    while((SYSCTL_PRTIMER_R & SYSCTL_PRTIMER_R0) == 0){};
    while((SYSCTL_PRGPIO_R & SYSCTL_PRGPIO_R1) == 0){};

    // 2. GPIO CONFIGURATION (PB6)
    //---------------------------
    // Configure PB6 to be used as a timer output (T0CCP0)
    GPIO_PORTB_AFSEL_R |= (1 << 6);              // Enable alternate function for PB6
    GPIO_PORTB_PCTL_R = (GPIO_PORTB_PCTL_R & ~0x0F000000) | GPIO_PCTL_PB6_T0CCP0;
    GPIO_PORTB_DEN_R   |= (1 << 6);              // Enable digital functionality for PB6

    // 3. GPTM TIMER CONFIGURATION (Timer 0A)
    //--------------------------------------
    // Disable the timer before configuration
    TIMER0_CTL_R &= ~(0x00000001); //disable timer A

    // Configure the timer for 16-bit split mode
    TIMER0_CFG_R = 0x00000004;

    // Configure Timer A for PWM mode:
    // - TAAMS: Set for PWM mode
    // - TAMR: Set for Periodic mode
    TIMER0_TAMR_R = (TIMER_TAMR_TAAMS | TIMER_TAMR_TAMR_PERIOD);

    TIMER0_TAILR_R = 320 - 1;

    TIMER0_TAMATCHR_R = duty_cycle - 1;

    // Enable Timer A to start generating the PWM signal
    TIMER0_CTL_R |= 0x00000001;
}


void GPIOF_Handler(void) //we want to change duty cycle by 5%.
{
    if (GPIO_PORTF_MIS_R & SW1)   // SW1 pressed
    {
        if(duty_cycle + 16<=320)duty_cycle += 16;
        PWM_Init();
        GPIO_PORTF_ICR_R = SW1;         // Clear interrupt
    }
    if (GPIO_PORTF_MIS_R & SW2)   // SW2 pressed
    {
        if(duty_cycle - 16 > 0)duty_cycle -= 16;
        PWM_Init();
        GPIO_PORTF_ICR_R = SW2;         // Clear interrupt
    }
}

// ------------------------------------------------------------
// Main
// ------------------------------------------------------------
int main(void)
{
    PortF_Init();
    PWM_Init();

    while (1)
    {
        // CPU idle, waiting for interrupts
    }
}
