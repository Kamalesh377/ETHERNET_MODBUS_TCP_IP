#include <stdint.h>

#define PERIPH_BASE            (0x40000000UL)
#define APB1_PERIPH_BASE       (PERIPH_BASE)
#define APB2_PERIPH_BASE       (PERIPH_BASE + 0x00010000UL)
#define AHB1_PERIPH_BASE       (PERIPH_BASE + 0x00020000UL)
#define AHB2_PERIPH_BASE       (PERIPH_BASE + 0x10000000UL)

#define GPIOA_BASE             (AHB1_PERIPH_BASE + 0x0000UL)
#define GPIOB_BASE             (AHB1_PERIPH_BASE + 0x0400UL)
#define GPIOC_BASE             (AHB1_PERIPH_BASE + 0x0800UL)
#define GPIOD_BASE             (AHB1_PERIPH_BASE + 0x0C00UL)
#define GPIOE_BASE             (AHB1_PERIPH_BASE + 0x1000UL)
#define GPIOF_BASE             (AHB1_PERIPH_BASE + 0x1400UL)
#define GPIOG_BASE             (AHB1_PERIPH_BASE + 0x1800UL)
#define GPIOH_BASE             (AHB1_PERIPH_BASE + 0x1C00UL)
#define GPIOI_BASE             (AHB1_PERIPH_BASE + 0x2000UL)







typedef struct {
	volatile uint32_t MODER;   // input,output,alternate,analog
	volatile uint32_t OTYPER;  // push , pull or open drain
	volatile uint32_t OSPEEDR; // allows fast , medium , low ,
	volatile uint32_t PUPDR;   // allows pull up or pull down or none
	volatile uint32_t IDR;     // stores data for reading from output from other nodes
	volatile uint32_t ODR;	   // to write valus to that gpio pin
	volatile uint32_t BSRR;	   // if this bit is high used to either set or reset a pin using odr
	volatile uint32_t LCKR;	   // allows user to lock the pin so value doesnt change
	volatile uint32_t AFR[2];  // to choose which afr u want to use
}GPIO_CONFIG;



#define GPIOA 	((GPIO_CONFIG *) GPIOA_BASE)
#define GPIOB 	((GPIO_CONFIG *) GPIOB_BASE)
#define GPIOC 	((GPIO_CONFIG *) GPIOC_BASE)
#define GPIOD 	((GPIO_CONFIG *) GPIOD_BASE)
#define GPIOE 	((GPIO_CONFIG *) GPIOE_BASE)
#define GPIOF 	((GPIO_CONFIG *) GPIOF_BASE)
#define GPIOG 	((GPIO_CONFIG *) GPIOG_BASE)
#define GPIOH 	((GPIO_CONFIG *) GPIOH_BASE)
#define GPIOI 	((GPIO_CONFIG *) GPIOI_BASE)
