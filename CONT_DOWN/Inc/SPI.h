#ifndef SPI_H
#define SPI_H

#include <stdint.h>
#include "GPIO.h"
#include "RCC.h"

// ════════════════════════════════════════════════════════════════════
//  SPI PERIPHERAL BASE ADDRESSES  (APB2 bus — same bus as GPIOA etc.)
//  STM32F446RE Reference Manual: RM0390, Section 4.4.18
// ════════════════════════════════════════════════════════════════════
#define SPI1_BASE    (APB2_PERIPH_BASE + 0x3000UL)   // 0x40013000
#define SPI2_BASE    (APB1_PERIPH_BASE + 0x3800UL)   // 0x40003800
#define SPI3_BASE    (APB1_PERIPH_BASE + 0x3C00UL)   // 0x40003C00
#define SPI4_BASE    (APB2_PERIPH_BASE + 0x3400UL)   // 0x40013400

// ════════════════════════════════════════════════════════════════════
//  SPI REGISTER STRUCT
//  Every SPI peripheral maps to this exact memory layout
//  Same pattern as your GPIO_CONFIG / CLOCK_CONFIG structs
// ════════════════════════════════════════════════════════════════════
typedef struct {
    volatile uint32_t CR1;      // 0x00 Control register 1   – baud rate, CPOL, CPHA, master/slave
    volatile uint32_t CR2;      // 0x04 Control register 2   – DMA enable, interrupt enable, frame format
    volatile uint32_t SR;       // 0x08 Status register       – TXE, RXNE, BSY flags
    volatile uint32_t DR;       // 0x0C Data register         – write to send, read to receive
    volatile uint32_t CRCPR;    // 0x10 CRC polynomial register
    volatile uint32_t RXCRCR;   // 0x14 RX CRC register
    volatile uint32_t TXCRCR;   // 0x18 TX CRC register
    volatile uint32_t I2SCFGR;  // 0x1C I2S config register  – not used here
    volatile uint32_t I2SPR;    // 0x20 I2S prescaler register
} SPI_CONFIG;

// ════════════════════════════════════════════════════════════════════
//  SPI PERIPHERAL POINTERS  — same pattern as your GPIOA, GPIOB etc.
// ════════════════════════════════════════════════════════════════════
#define SPI1    ((SPI_CONFIG *) SPI1_BASE)
#define SPI2    ((SPI_CONFIG *) SPI2_BASE)
#define SPI3    ((SPI_CONFIG *) SPI3_BASE)
#define SPI4    ((SPI_CONFIG *) SPI4_BASE)

// ════════════════════════════════════════════════════════════════════
//  CR1 REGISTER BITS  (Control Register 1)
//  Reference: RM0390 Section 28.5.1
// ════════════════════════════════════════════════════════════════════
#define SPI_CR1_CPHA        (1U << 0)   // Clock phase:    0=capture on 1st edge, 1=capture on 2nd
#define SPI_CR1_CPOL        (1U << 1)   // Clock polarity: 0=idle low,            1=idle high
#define SPI_CR1_MSTR        (1U << 2)   // Master mode:    1=master, 0=slave
//      Baud rate control: bits [5:3] = BR[2:0]
//      BR = 000 → fPCLK/2     (fastest)
//      BR = 001 → fPCLK/4
//      BR = 010 → fPCLK/8
//      BR = 011 → fPCLK/16    ← safe start for W5500 debug
//      BR = 100 → fPCLK/32
//      BR = 101 → fPCLK/64
//      BR = 110 → fPCLK/128
//      BR = 111 → fPCLK/256   (slowest)
#define SPI_CR1_BR_DIV2     (0U << 3)
#define SPI_CR1_BR_DIV4     (1U << 3)
#define SPI_CR1_BR_DIV8     (2U << 3)
#define SPI_CR1_BR_DIV16    (3U << 3)   // ← Use this first — safe at 45MHz/16 = ~2.8MHz
#define SPI_CR1_BR_DIV32    (4U << 3)
#define SPI_CR1_BR_DIV64    (5U << 3)
#define SPI_CR1_BR_DIV128   (6U << 3)
#define SPI_CR1_BR_DIV256   (7U << 3)
#define SPI_CR1_SPE         (1U << 6)   // SPI enable:     1=enabled
#define SPI_CR1_LSBFIRST    (1U << 7)   // Frame format:   0=MSB first ← W5500 needs MSB first
#define SPI_CR1_SSI         (1U << 8)   // Internal slave select (when SSM=1, this bit = NSS pin value)
#define SPI_CR1_SSM         (1U << 9)   // Software slave management: 1=NSS controlled by SSI bit
#define SPI_CR1_RXONLY      (1U << 10)  // Receive only mode
#define SPI_CR1_DFF         (1U << 11)  // Data frame format: 0=8bit ← W5500 uses 8-bit
#define SPI_CR1_BIDIOE      (1U << 14)  // Bidirectional output enable
#define SPI_CR1_BIDIMODE    (1U << 15)  // Bidirectional mode

// ════════════════════════════════════════════════════════════════════
//  CR2 REGISTER BITS  (Control Register 2)
// ════════════════════════════════════════════════════════════════════
#define SPI_CR2_RXDMAEN     (1U << 0)   // RX DMA enable
#define SPI_CR2_TXDMAEN     (1U << 1)   // TX DMA enable
#define SPI_CR2_SSOE        (1U << 2)   // SS output enable (hardware NSS)
#define SPI_CR2_ERRIE       (1U << 5)   // Error interrupt enable
#define SPI_CR2_RXNEIE      (1U << 6)   // RX buffer not empty interrupt enable
#define SPI_CR2_TXEIE       (1U << 7)   // TX buffer empty interrupt enable

// ════════════════════════════════════════════════════════════════════
//  SR REGISTER BITS  (Status Register) — what you poll to know when to send/receive
// ════════════════════════════════════════════════════════════════════
#define SPI_SR_RXNE         (1U << 0)   // RX buffer NOT empty  → 1 means data waiting to be read
#define SPI_SR_TXE          (1U << 1)   // TX buffer empty      → 1 means ready to write new data
#define SPI_SR_CHSIDE       (1U << 2)   // I2S channel (ignore)
#define SPI_SR_UDR          (1U << 3)   // Underrun flag (I2S)
#define SPI_SR_CRCERR       (1U << 4)   // CRC error
#define SPI_SR_MODF         (1U << 5)   // Mode fault
#define SPI_SR_OVR          (1U << 6)   // Overrun flag
#define SPI_SR_BSY          (1U << 7)   // Busy flag → 1=SPI is transmitting/receiving, DO NOT read DR yet

// ════════════════════════════════════════════════════════════════════
//  RCC BIT POSITIONS FOR SPI CLOCK ENABLE
//  You write these into RCC->APB2ENR (SPI1/SPI4) or RCC->APB1ENR (SPI2/SPI3)
// ════════════════════════════════════════════════════════════════════
#define RCC_APB2ENR_SPI1EN  (1U << 12)  // SPI1 clock enable in APB2ENR
#define RCC_APB2ENR_SPI4EN  (1U << 13)  // SPI4 clock enable in APB2ENR
#define RCC_APB1ENR_SPI2EN  (1U << 14)  // SPI2 clock enable in APB1ENR
#define RCC_APB1ENR_SPI3EN  (1U << 15)  // SPI3 clock enable in APB1ENR

// RCC AHB1ENR GPIO clock bits (you likely already have these but keeping consistent)
#define RCC_AHB1ENR_GPIOAEN (1U << 0)
#define RCC_AHB1ENR_GPIOBEN (1U << 1)
#define RCC_AHB1ENR_GPIOCEN (1U << 2)

// ════════════════════════════════════════════════════════════════════
//  W5500 GPIO PIN ASSIGNMENTS  (SPI1 on STM32F446RE Nucleo)
//  You can change these if you wired differently
// ════════════════════════════════════════════════════════════════════
//  SPI1 uses AF5 on these pins:
//    PA5  → SPI1_SCK   (AF5)
//    PA6  → SPI1_MISO  (AF5)
//    PA7  → SPI1_MOSI  (AF5)
//    PB6  → W5500 CS   (GPIO Output, manual control)
//    PA9  → W5500 RST  (GPIO Output)
//    PC7  → W5500 INT  (GPIO Input,  optional)

#define W5500_SCK_PORT      GPIOA
#define W5500_SCK_PIN       5

#define W5500_MISO_PORT     GPIOA
#define W5500_MISO_PIN      6

#define W5500_MOSI_PORT     GPIOA
#define W5500_MOSI_PIN      7

#define W5500_CS_PORT       GPIOB
#define W5500_CS_PIN        6

#define W5500_RST_PORT      GPIOA
#define W5500_RST_PIN       9

#define W5500_INT_PORT      GPIOC
#define W5500_INT_PIN       7


// ════════════════════════════════════════════════════════════════════
//  CS PIN CONTROL MACROS
//  CS is active LOW — pull low before transaction, high after
// ════════════════════════════════════════════════════════════════════
#define W5500_CS_LOW()   (W5500_CS_PORT->ODR  &= ~(1U << W5500_CS_PIN))
#define W5500_CS_HIGH()  (W5500_CS_PORT->ODR  |=  (1U << W5500_CS_PIN))
#define W5500_RST_LOW()  (W5500_RST_PORT->ODR &= ~(1U << W5500_RST_PIN))
#define W5500_RST_HIGH() (W5500_RST_PORT->ODR |=  (1U << W5500_RST_PIN))

// ════════════════════════════════════════════════════════════════════
//  FUNCTION DECLARATIONS
// ════════════════════════════════════════════════════════════════════
void    SPI1_GPIO_Init  (void);   // Configure PA5/PA6/PA7 as AF5, PB6/PA9 as outputs
void    SPI1_Init       (void);   // Configure SPI1 registers: Master, 8-bit, Mode0, MSB first
uint8_t SPI1_TxRx       (uint8_t data);  // Send 1 byte and receive 1 byte simultaneously
void    SPI1_delay_us   (uint32_t us);   // Microsecond delay using TIM6 (no SysTick dependency)

#endif // SPI_H
