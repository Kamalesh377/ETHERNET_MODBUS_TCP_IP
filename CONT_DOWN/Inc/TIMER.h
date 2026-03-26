#include <stdint.h>
typedef struct {
	volatile uint32_t CR1;
	volatile uint32_t CR2;
	volatile uint32_t SMCR;
	volatile uint32_t DIER;
	volatile uint32_t SR;
	volatile uint32_t EGR;
	volatile uint32_t CCMR1;
	volatile uint32_t CCMR2;
	volatile uint32_t CCER;
	volatile uint32_t CNT;
	volatile uint32_t PSC;
	volatile uint32_t ARR;
	volatile uint32_t RESERVED1;
	volatile uint32_t CCR1;
	volatile uint32_t CCR2;
	volatile uint32_t CCR3;
	volatile uint32_t CCR4;
	volatile uint32_t RESERVED2;
	volatile uint32_t DCR;
	volatile uint32_t DMAR;
	volatile uint32_t OR2;
	volatile uint32_t OR5;
}TIM_2_5_CONFIG;

#define TIM_2_5_BASE			(0x40000000UL)
#define TIM2_OFFSET				(0x0000UL)
#define TIM3_OFFSET				(0x0400UL)
#define TIM4_OFFSET				(0x0800UL)
#define TIM5_OFFSET				(0x0C00UL)
#define TIM2_REG_ADR			(TIM_2_5_BASE + TIM2_OFFSET)
#define TIM3_REG_ADR			(TIM_2_5_BASE + TIM3_OFFSET)
#define TIM4_REG_ADR			(TIM_2_5_BASE + TIM4_OFFSET)
#define TIM5_REG_ADR			(TIM_2_5_BASE + TIM5_OFFSET)


#define TIM2				((TIM_2_5_CONFIG *) TIM2_REG_ADR)
#define TIM3_CONFIG				((TIM_2_5_CONFIG *) TIM3_REG_ADR)
#define TIM4_CONFIG				((TIM_2_5_CONFIG *) TIM4_REG_ADR)
#define TIM5_CONFIG				((TIM_2_5_CONFIG *) TIM5_REG_ADR)

#define TIM6_BASE   (0x40001000UL)

typedef struct
{
    volatile uint32_t CR1;    // 0x00 Control register 1
    volatile uint32_t CR2;    // 0x04 Control register 2
    volatile uint32_t SMCR;   // 0x08 Slave mode control (exists but limited)
    volatile uint32_t DIER;   // 0x0C DMA/interrupt enable
    volatile uint32_t SR;     // 0x10 Status register
    volatile uint32_t EGR;    // 0x14 Event generation
    volatile uint32_t CNT;    // 0x18 Counter
    volatile uint32_t PSC;    // 0x1C Prescaler
    volatile uint32_t ARR;    // 0x20 Auto-reload
} TIM6_CONFIG;

#define TIM6   ((TIM6_CONFIG *) TIM6_BASE)

void TIM5_PIN_ENABLE(void);
void TIM5_Config(void);
void TIM5_Start(void);
void TIM5_Set_Duty_cycle(uint32_t i );
