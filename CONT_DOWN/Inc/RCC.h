#include <stdint.h>

typedef struct {
	volatile uint32_t CR;            // 0x00: Clock control register – controls HSI, HSE, PLL on/off, ready flags
	volatile uint32_t PLL_CFGR;      // 0x04: PLL configuration register – configures PLL multipliers/dividers and clock source
	volatile uint32_t CFGR;          // 0x08: Clock configuration register – selects system clock, prescalers for AHB, APB1, APB2
	volatile uint32_t CIR;           // 0x0C: Clock interrupt register – enables and flags RCC interrupts
	volatile uint32_t AHB1RSTR;      // 0x10: AHB1 peripheral reset register – resets peripherals on AHB1 bus
	volatile uint32_t AHB2RSTR;      // 0x14: AHB2 peripheral reset register – resets peripherals on AHB2 bus
	volatile uint32_t AHB3RSTR;      // 0x18: AHB3 peripheral reset register – resets peripherals on AHB3 bus
	volatile uint32_t RESERVED1;     // 0x1C: Reserved
	volatile uint32_t APB1RSTR;      // 0x20: APB1 peripheral reset register – resets peripherals on APB1 bus
	volatile uint32_t APB2RSTR;      // 0x24: APB2 peripheral reset register – resets peripherals on APB2 bus
	volatile uint32_t RESERVED2;     // 0x28: Reserved
	volatile uint32_t RESERVED3;     // 0x2C: Reserved
	volatile uint32_t AHB1ENR;       // 0x30: AHB1 peripheral clock enable register – enables clock to AHB1 peripherals
	volatile uint32_t AHB2ENR;       // 0x34: AHB2 peripheral clock enable register – enables clock to AHB2 peripherals
	volatile uint32_t AHB3ENR;       // 0x38: AHB3 peripheral clock enable register – enables clock to AHB3 peripherals
	volatile uint32_t RESERVED4;     // 0x3C: Reserved
	volatile uint32_t APB1ENR;       // 0x40: APB1 peripheral clock enable register – enables clock to APB1 peripherals
	volatile uint32_t APB2ENR;       // 0x44: APB2 peripheral clock enable register – enables clock to APB2 peripherals
	volatile uint32_t RESERVED5;     // 0x48: Reserved
	volatile uint32_t RESERVED6;     // 0x4C: Reserved
	volatile uint32_t AHB1LPENR;     // 0x50: AHB1 peripheral clock enable in low power mode register
	volatile uint32_t AHB2LPENR;     // 0x54: AHB2 peripheral clock enable in low power mode register
	volatile uint32_t AHB3LPENR;     // 0x58: AHB3 peripheral clock enable in low power mode register
	volatile uint32_t RESERVED7;     // 0x5C: Reserved
	volatile uint32_t APB1LPENR;     // 0x60: APB1 peripheral clock enable in low power mode register
	volatile uint32_t APB2LPENR;     // 0x64: APB2 peripheral clock enable in low power mode register
	volatile uint32_t RESERVED8;     // 0x68: Reserved
	volatile uint32_t RESERVED9;     // 0x6C: Reserved
	volatile uint32_t BDCR;          // 0x70: Backup domain control register – controls RTC clock source, backup domain reset
	volatile uint32_t CSR;           // 0x74: Clock control & status register – flags for reset sources, LSION/LSEON bits
	volatile uint32_t RESERVED10;    // 0x78: Reserved
	volatile uint32_t RESERVED11;    // 0x7C: Reserved
	volatile uint32_t SSCGR;         // 0x80: Spread spectrum clock generation register – reduces EMI by modulating system clock
	volatile uint32_t PLLI2SCFGR;    // 0x84: PLLI2S configuration register – configures secondary PLL (audio, I2S, etc.)
	volatile uint32_t PLLSAICFGR;    // 0x88: PLLSAI configuration register – configures SAI PLL for audio applications
	volatile uint32_t DCKCFGR;       // 0x8C: Dedicated clock configuration register – configures dedicated peripheral clock sources
	volatile uint32_t CKGATENR;      // 0x90: Clocks gated enable register – enables/disables automatic clock gating
	volatile uint32_t DCKCFGR2;      // 0x94: Dedicated clock configuration register 2 – configures additional peripheral clocks

}CLOCK_CONFIG;

#define RCC_BASE              0x40023800UL
#define RCC 	((CLOCK_CONFIG *) RCC_BASE)


#define FLASH_REG_ADR   0x40023C00UL

/* FLASH register structure */
typedef struct
{
    volatile uint32_t ACR;      // 0x00 Flash access control register
    volatile uint32_t KEYR;     // 0x04 Flash key register
    volatile uint32_t OPTKEYR;  // 0x08 Flash option key register
    volatile uint32_t SR;       // 0x0C Flash status register
    volatile uint32_t CR;       // 0x10 Flash control register
    volatile uint32_t OPTCR;    // 0x14 Flash option control register
} FLASH_CONFIG;

/* FLASH configuration macro */
#define FLASH_CONFIG_REG   ((FLASH_CONFIG *) FLASH_REG_ADR)
