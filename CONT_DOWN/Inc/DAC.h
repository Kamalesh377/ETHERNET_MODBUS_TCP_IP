#include <stdint.h>

/* =========================
   DAC base address
   ========================= */

#define DAC_BASE   (0x40007400UL)

/* =========================
   DAC register map
   ========================= */

typedef struct
{
    volatile uint32_t CR;         // 0x00 DAC control register
    volatile uint32_t SWTRIGR;    // 0x04 DAC software trigger register
    volatile uint32_t DHR12R1;    // 0x08 DAC channel1 12-bit right-aligned data
    volatile uint32_t DHR12L1;    // 0x0C DAC channel1 12-bit left-aligned data
    volatile uint32_t DHR8R1;     // 0x10 DAC channel1 8-bit data
    volatile uint32_t DHR12R2;    // 0x14 DAC channel2 12-bit right-aligned data
    volatile uint32_t DHR12L2;    // 0x18 DAC channel2 12-bit left-aligned data
    volatile uint32_t DHR8R2;     // 0x1C DAC channel2 8-bit data
    volatile uint32_t DHR12RD;    // 0x20 Dual DAC 12-bit right-aligned data
    volatile uint32_t DHR12LD;    // 0x24 Dual DAC 12-bit left-aligned data
    volatile uint32_t DHR8RD;     // 0x28 Dual DAC 8-bit data
    volatile uint32_t DOR1;       // 0x2C DAC channel1 output register
    volatile uint32_t DOR2;       // 0x30 DAC channel2 output register
    volatile uint32_t SR;         // 0x34 DAC status register
} DAC_TypeDef;

/* =========================
   DAC instance
   ========================= */

#define DAC   ((DAC_TypeDef *) DAC_BASE)

/* =========================
   Useful bit definitions
   ========================= */

/* DAC_CR bits */
#define DAC_CR_EN1        (1U << 0)
#define DAC_CR_BOFF1     (1U << 1)
#define DAC_CR_TEN1      (1U << 2)
#define DAC_CR_DMAEN1    (1U << 12)

/* Trigger selection (TSEL1 bits [5:3]) */
#define DAC_CR_TSEL1_TIM6   (2U << 3)

/* =========================
   Simple helper macros
   ========================= */

#define DAC_WRITE_CH1(val)   (DAC->DHR12R1 = ((val) & 0x0FFF))
