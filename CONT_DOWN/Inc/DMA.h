#ifndef __DMA_H
#define __DMA_H

#include <stdint.h>

/* =========================
   DMA base addresses
   ========================= */

#define DMA1_BASE        (0x40026000UL)
#define DMA2_BASE        (0x40026400UL)

/* =========================
   DMA stream register map
   ========================= */

typedef struct
{
    volatile uint32_t CR;     // 0x00 Stream configuration register
    volatile uint32_t NDTR;   // 0x04 Number of data register
    volatile uint32_t PAR;    // 0x08 Peripheral address register
    volatile uint32_t M0AR;   // 0x0C Memory 0 address register
    volatile uint32_t M1AR;   // 0x10 Memory 1 address register
    volatile uint32_t FCR;    // 0x14 FIFO control register
} DMA_Stream_TypeDef;

/* =========================
   DMA controller register map
   ========================= */

typedef struct
{
    volatile uint32_t LISR;   // 0x00 Low interrupt status register
    volatile uint32_t HISR;   // 0x04 High interrupt status register
    volatile uint32_t LIFCR;  // 0x08 Low interrupt flag clear register
    volatile uint32_t HIFCR;  // 0x0C High interrupt flag clear register
    DMA_Stream_TypeDef STREAM[8];
} DMA_TypeDef;

/* =========================
   DMA instances
   ========================= */

#define DMA1   ((DMA_TypeDef *) DMA1_BASE)
#define DMA2   ((DMA_TypeDef *) DMA2_BASE)

/* =========================
   Useful bit definitions
   ========================= */

/* DMA_SxCR bits */
#define DMA_SxCR_EN        (1U << 0)
#define DMA_SxCR_DIR_MEM2PER (1U << 6)
#define DMA_SxCR_CIRC      (1U << 8)
#define DMA_SxCR_MINC      (1U << 10)

#define DMA_SxCR_PSIZE_16  (1U << 11)
#define DMA_SxCR_MSIZE_16  (1U << 13)

/* Channel selection (bits [27:25]) */
#define DMA_SxCR_CHSEL(ch) ((ch) << 25)

/* =========================
   Helper macros
   ========================= */

#define DMA_DISABLE(stream)        \
    do {                            \
        (stream)->CR &= ~DMA_SxCR_EN; \
        while ((stream)->CR & DMA_SxCR_EN); \
    } while (0)

#endif /* __DMA_H */
