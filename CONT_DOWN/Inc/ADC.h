
#include <stdint.h>

typedef struct {
	volatile uint32_t SR;
	volatile uint32_t CR1;
	volatile uint32_t CR2;
	volatile uint32_t SMPR1;
	volatile uint32_t SMPR2;
	volatile uint32_t JOFR1;
	volatile uint32_t JOFR2;
	volatile uint32_t JOFR3;
	volatile uint32_t JOFR4;
	volatile uint32_t HTR;
	volatile uint32_t LTR;
	volatile uint32_t SQR1;
	volatile uint32_t SQR2;
	volatile uint32_t SQR3;
	volatile uint32_t JSQR;
	volatile uint32_t JDR1;
	volatile uint32_t JDR2;
	volatile uint32_t JDR3;
	volatile uint32_t JDR4;
	volatile uint32_t DR;

}ADC_CONFIG;

typedef struct {
	volatile uint32_t CSR;
	volatile uint32_t CCR;
	volatile uint32_t CDR;
}ADC_COM_CONFIG;


#define ADC_BASE		0x40012000UL
#define ADC1_OFFSET     0x000UL
#define ADC2_OFFSET		0x100UL
#define ADC3_OFFSET		0x200UL
#define ADC_COM_OFFSET	0x300UL

#define ADC1 	((ADC_CONFIG *) (ADC_BASE + ADC1_OFFSET))
#define ADC2 	((ADC_CONFIG *) (ADC_BASE + ADC2_OFFSET))
#define ADC3 	((ADC_CONFIG *) (ADC_BASE + ADC3_OFFSET))
#define ADC_COM	((ADC_COM_CONFIG *) (ADC_BASE + ADC_COM_OFFSET))


void ADC1_clock_enable(void);
void ADC_Pin_Config(int n);
void ADC1_CONFIG(void);
uint16_t Read_ADC1_DATA(void);



