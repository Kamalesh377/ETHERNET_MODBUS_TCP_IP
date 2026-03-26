#include "SPI.h"
#include "TIMER.h"

// ════════════════════════════════════════════════════════════════════
//
//   SPI1_GPIO_Init()
//
//   PURPOSE: Configure all GPIO pins needed for W5500 SPI communication
//
//   WHAT WE DO TO EACH PIN:
//   ┌──────┬──────┬───────────┬───────────┬──────────┬──────────────┐
//   │ Pin  │ Port │ MODER     │ OTYPER    │ OSPEEDR  │ AFR          │
//   ├──────┼──────┼───────────┼───────────┼──────────┼──────────────┤
//   │ PA5  │ GPIOA│ alt (10)  │ push-pull │ high(11) │ AF5 (SPI1) sck  │
//   │ PA6  │ GPIOA│ alt (10)  │ push-pull │ high(11) │ AF5 (SPI1) miso  │
//   │ PA7  │ GPIOA│ alt (10)  │ push-pull │ high(11) │ AF5 (SPI1)  mosi │
//   │ PA9  │ GPIOA│ out (01)  │ push-pull │ high(11) │ none (RST)   │
//   │ PB6  │ GPIOB│ out (01)  │ push-pull │ high(11) │ none (CS)    │
//   │ PC7  │ GPIOC│ in  (00)  │ -         │ -        │ none (INT)   │
//   └──────┴──────┴───────────┴───────────┴──────────┴──────────────┘
//
// ════════════════════════════════════════════════════════════════════
void SPI1_GPIO_Init(void)
{
    // ── Step 1: Enable GPIO clocks ───────────────────────────────────
    // You MUST enable the clock before touching any GPIO register
    // Same as your existing code pattern: RCC->AHB1ENR |= ...
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;   // GPIOA: SCK, MISO, MOSI, RST
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;   // GPIOB: CS
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;   // GPIOC: INT

    // ── Step 2: PA5 = SPI1_SCK  (Alternate Function 5) ──────────────
    // MODER: bits [11:10] for PA5 → set to 10 (alt)
    GPIOA->MODER &= ~(0x3U << (5 * 2));     // clear PA5 mode bits
    GPIOA->MODER |=  (0x2U << (5 * 2));     // set to alt (10)
    // OSPEEDR: bits [11:10] → 11 = high speed (needed for SPI clock)
    GPIOA->OSPEEDR |= (0x3U << (5 * 2));
    // OTYPER: bit 5 → 0 = push-pull (default, but be explicit)
    GPIOA->OTYPER  &= ~(1U << 5);
    // AFR[0] (AFRL) covers pins 0-7 — PA5 uses bits [23:20]
    // Each pin gets 4 bits, PA5 = bits [23:20] in AFR[0]
    GPIOA->AFR[0] &= ~(0xFU << (5 * 4));    // clear PA5 AF bits
    GPIOA->AFR[0] |=  (5  << (5 * 4));    // set AF5 = SPI1

    // ── Step 3: PA6 = SPI1_MISO  (Alternate Function 5) ─────────────
    // MISO is an INPUT from W5500's perspective, but we set it as AF
    // so the SPI peripheral drives the sampling — not us
    GPIOA->MODER &= ~(0x3U << (6 * 2));
    GPIOA->MODER |=  (0x2U << (6 * 2));     // alt (10)
    GPIOA->OSPEEDR |= (0x3U << (6 * 2));
    GPIOA->OTYPER  &= ~(1U << 6);
    GPIOA->AFR[0] &= ~(0xFU << (6 * 4));
    GPIOA->AFR[0] |=  (5  << (6 * 4));    // AF5 = SPI1

    // ── Step 4: PA7 = SPI1_MOSI  (Alternate Function 5) ─────────────
    GPIOA->MODER &= ~(0x3U << (7 * 2));
    GPIOA->MODER |=  (0x2U << (7 * 2));     // alt (10)
    GPIOA->OSPEEDR |= (0x3U << (7 * 2));
    GPIOA->OTYPER  &= ~(1U << 7);
    GPIOA->AFR[0] &= ~(0xFU << (7 * 4));
    GPIOA->AFR[0] |=  (5  << (7 * 4));    // AF5 = SPI1

    // ── Step 5: PA9 = W5500 RST  (GPIO Output, push-pull) ───────────
    // PA9 uses AFR[1] (AFRH) but we don't need AF — just GPIO output
    GPIOA->MODER &= ~(0x3U << (9 * 2));
    GPIOA->MODER |=  (0x1U << (9 * 2));     // output (01)
    GPIOA->OSPEEDR |= (0x3U << (9 * 2));
    GPIOA->OTYPER  &= ~(1U << 9);           // push-pull
    // Drive RST high by default (active LOW means idle=HIGH)
    GPIOA->ODR |= (1U << 9);

    // ── Step 6: PB6 = W5500 CS  (GPIO Output, push-pull) ────────────
    GPIOB->MODER &= ~(0x3U << (6 * 2));
    GPIOB->MODER |=  (0x1U << (6 * 2));     // output (01)
    GPIOB->OSPEEDR |= (0x3U << (6 * 2));
    GPIOB->OTYPER  &= ~(1U << 6);           // push-pull
    // Drive CS HIGH by default — W5500 ignores SPI when CS=HIGH
    GPIOB->ODR |= (1U << 6);

    // ── Step 7: PC7 = W5500 INT  (GPIO Input, pull-up) ───────────────
    // W5500 INT pin is active LOW, so pull-up prevents floating
    GPIOC->MODER &= ~(0x3U << (7 * 2));     // input (00) — already default but explicit
    // PUPDR bits [15:14] for PC7 → 01 = pull-up
    GPIOC->PUPDR &= ~(0x3U << (7 * 2));
    GPIOC->PUPDR |=  (0x1U << (7 * 2));     // pull-up
}

// ════════════════════════════════════════════════════════════════════
//
//   SPI1_Init()
//
//   PURPOSE: Configure SPI1 peripheral registers for W5500 communication
//
//   W5500 SPI requirements (from W5500 datasheet Section 2.1):
//     • Mode 0 (CPOL=0, CPHA=0) OR Mode 3 (CPOL=1, CPHA=1) — we use Mode 0
//     • 8-bit data frame
//     • MSB first
//     • Max 80MHz — we start at ~2.8MHz (fPCLK/16) for reliability
//     • CS manually controlled (we use SSM+SSI bits, not hardware NSS)
//
// ════════════════════════════════════════════════════════════════════
void SPI1_Init(void)
{
    // ── Step 1: Enable SPI1 clock on APB2 bus ────────────────────────
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;

    // ── Step 2: Make sure SPI is disabled before configuring ─────────
    // You MUST NOT write CR1 while SPE=1 (SPI enabled)
    SPI1->CR1 &= ~SPI_CR1_SPE;

    // ── Step 3: Configure CR1 ────────────────────────────────────────
    // Build the full register value cleanly:
    //   BIDIMODE = 0 → 2-line unidirectional (full duplex)
    //   DFF      = 0 → 8-bit data frame
    //   SSM      = 1 → Software slave management (we control CS with ODR)
    //   SSI      = 1 → Internal NSS = high (prevents MODF error in master mode)
    //   LSBFIRST = 0 → MSB first (W5500 requirement)
    //   BR       = 011 → fPCLK/16 (~2.8MHz at 45MHz APB2 clock) — safe start
    //   MSTR     = 1 → Master mode
    //   CPOL     = 0 → Clock idle LOW  (Mode 0)
    //   CPHA     = 0 → Capture on rising edge (Mode 0)

    SPI1->CR1 = SPI_CR1_SSM      |   // Software CS management
                SPI_CR1_SSI      |   // NSS pin = high internally
                SPI_CR1_MSTR     |   // We are the master
                SPI_CR1_BR_DIV8 ;   // Baud = APB2/16 (~2 MHz) — safe
                                     // CPOL=0, CPHA=0 already 0 (Mode 0)
                                     // LSBFIRST=0 (MSB first) already 0
                                     // DFF=0 (8-bit) already 0

    // ── Step 4: Configure CR2 ────────────────────────────────────────
    // No DMA, no interrupts for now — pure polling mode
    // SSOE = 0 → We manage NSS ourselves through ODR
    SPI1->CR2 = 0x00;

    // ── Step 5: Enable SPI1 ──────────────────────────────────────────
    SPI1->CR1 |= SPI_CR1_SPE;

    // SPI1 is now active. CS pin is HIGH (idle). Ready to talk to W5500.
}

// ════════════════════════════════════════════════════════════════════
//
//   SPI1_TxRx()  — The atomic SPI byte exchange
//
//   HOW SPI WORKS (important — understand this deeply):
//
//   SPI is a SHIFT REGISTER. When you clock out 1 bit from STM32,
//   you clock IN 1 bit from W5500 at the same time. Always both.
//
//   To WRITE to W5500:  call SPI1_TxRx(your_byte),  ignore return value
//   To READ from W5500: call SPI1_TxRx(0x00),        use return value
//
//   The sequence every byte goes through:
//   1. Wait for TXE=1  (TX buffer empty — safe to load new data)
//   2. Write to DR     (loads byte into shift register, starts clocking)
//   3. Wait for RXNE=1 (RX buffer not empty — received byte is ready)
//   4. Read from DR    (clears RXNE, returns the byte W5500 sent us)
//   5. Wait for BSY=0  (shift register idle — safe before CS goes HIGH)
//
// ════════════════════════════════════════════════════════════════════
uint8_t SPI1_TxRx(uint8_t data)
{
    // Step 1: Wait until TX buffer is empty — peripheral is ready for new data
    while (!(SPI1->SR & SPI_SR_TXE));

    // Step 2: Load byte into data register — SPI hardware starts clocking immediately
    // Cast to uint8_t* prevents accidental 16-bit write (important when DFF=0)
    SPI1->DR= data;

    // Step 3: Wait until RX buffer has the received byte
    while (!(SPI1->SR & SPI_SR_RXNE));

    // Step 4: Read received byte from DR — this also clears RXNE flag
    uint8_t received = SPI1->DR;

    // Step 5: Wait for BSY=0 — ensures shift register is idle
    // Critical before raising CS after last byte of a transaction
    while (SPI1->SR & SPI_SR_BSY);

    return received;
}

// ════════════════════════════════════════════════════════════════════
//
//   SPI1_delay_us()  — Microsecond delay using TIM6
//
//   WHY NOT SysTick? SysTick resolution is 1ms. We need μs-level
//   timing for W5500 reset pulse (minimum 500μs hold).
//
//   TIM6 is a basic timer on APB1 — perfect for delays.
//   At 45MHz APB1 clock: prescaler=44 → timer ticks at 1MHz → 1 tick = 1μs
//
// ════════════════════════════════════════════════════════════════════
void SPI1_delay_us(uint32_t us)
{
    // Enable TIM6 clock if not already enabled
    RCC->APB1ENR |= (1U << 4);   // TIM6EN bit 4 in APB1ENR

    TIM6->CR1  = 0;               // Stop timer, clear config
    TIM6->PSC  = 15;              // Prescaler: 45MHz / (44+1) = 1MHz → 1 tick = 1μs
    TIM6->ARR  = (us - 1);        // Auto-reload: count up to (us-1), overflow at us ticks
    TIM6->EGR  = (1U << 0);       // UG bit: force update event to load PSC and ARR immediately
    TIM6->SR   = 0;               // Clear update flag (UIF) before we start watching it
    TIM6->CR1 |= (1U << 0);       // CEN bit: start counting

    // Wait for update event (overflow) — means us microseconds have elapsed
    while (!(TIM6->SR & (1U << 0)));

    TIM6->CR1 &= ~(1U << 0);      // Stop timer — done
}
