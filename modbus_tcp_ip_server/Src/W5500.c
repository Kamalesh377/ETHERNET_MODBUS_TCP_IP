#include "W5500.h"
#include <string.h>
// ════════════════════════════════════════════════════════════════════
//
//   w5500_write() — The ONE function everything is built on
//
//   This is how every single SPI transaction to W5500 works:
//
//   CS LOW        ← start of transaction
//   Send byte 0   ← Address high byte  (bits [15:8])
//   Send byte 1   ← Address low byte   (bits [7:0])
//   Send byte 2   ← Control byte       (BSB | RWB | OM)
//   Send byte 3…N ← Your data
//   CS HIGH       ← end of transaction
//
//   CRITICAL RULE: CS must stay LOW for the ENTIRE transaction.
//   One CS pulse = one complete register access.
//
// ════════════════════════════════════════════════════════════════════

SPI_FRAME spi;
network_init network;

void w5500_write(uint16_t len)
{
    W5500_CS_LOW();                              // Begin transaction

    SPI1_TxRx(spi.addr_high);              // Address high byte
    SPI1_TxRx( spi.addr_low);              // Address low byte
    SPI1_TxRx(W5500_CTRL_WRITE(spi.bsb));           // Control: BSB + Write + VDM

    for (uint16_t i = 0; i < len; i++) {
        SPI1_TxRx(spi.tx_data[i]);                       // Send each data byte
    }

    W5500_CS_HIGH();                             // End transaction
}

// ════════════════════════════════════════════════════════════════════
//
//   w5500_read() — Identical structure, but we COLLECT the received bytes
//
//   Remember: SPI always sends and receives simultaneously.
//   During the header bytes, W5500 sends garbage (it doesn't know
//   what we want yet). Only AFTER the header does it start sending
//   real register data.
//   So we ignore return values for the 3 header bytes.
//
// ════════════════════════════════════════════════════════════════════
void w5500_read(uint16_t len)
{
    W5500_CS_LOW();

    SPI1_TxRx(spi.addr_high);              // Address high (discard RX)
    SPI1_TxRx(spi.addr_low);              // Address low  (discard RX)
    SPI1_TxRx(W5500_CTRL_READ(spi.bsb));            // Control byte (discard RX)

    for (uint16_t i = 0; i < len; i++) {
        spi.rx_data[i] = SPI1_TxRx(0x00);               // Send dummy 0x00, COLLECT the response
    }

    W5500_CS_HIGH();
}

// ════════════════════════════════════════════════════════════════════
//  TYPED HELPER WRAPPERS
//
//  ⚠ ENDIANNESS: W5500 is BIG-ENDIAN. STM32 is LITTLE-ENDIAN.
//  For 16-bit values, you MUST send MSB first.
//  Example: 0x01F4 (500 decimal) → send 0x01 first, then 0xF4
// ════════════════════════════════════════════════════════════════════

void w5500_write8(uint16_t addr, uint8_t bsb, uint8_t val)
{
    spi.addr_high 	= ((addr >> 8) & 0xFF);
    spi.addr_low 	= ((addr >> 0) & 0xFF);
    spi.bsb 		= bsb;
    spi.tx_data[0]		= val;
	w5500_write(1);
}


void w5500_write16(uint16_t addr, uint8_t bsb, uint16_t val)
{
	spi.addr_high 	= ((addr >> 8) & 0xFF);
	spi.addr_low 	= ((addr >> 0) & 0xFF);
	spi.bsb 		= bsb;

    spi.tx_data[0] = (val >> 8) & 0xFF;   // MSB first (big-endian for W5500)
    spi.tx_data[1] =  val       & 0xFF;   // LSB second
    w5500_write(2);
}

uint8_t w5500_read8(uint16_t addr, uint8_t bsb)
{
	spi.addr_high 	= ((addr >> 8) & 0xFF);
	spi.addr_low 	= ((addr >> 0) & 0xFF);
	spi.bsb 		= bsb;
    w5500_read(1);
    return spi.rx_data[0];
}

uint16_t w5500_read16(uint16_t addr, uint8_t bsb)
{
	spi.addr_high 	= ((addr >> 8) & 0xFF);
	spi.addr_low 	= ((addr >> 0) & 0xFF);
	spi.bsb 		= bsb;
    w5500_read(2);
    // Reassemble: W5500 sent MSB first, reconstruct as host 16-bit
    return ((uint16_t)spi.rx_data[0] << 8) | (uint16_t)spi.rx_data[1];
}

// ════════════════════════════════════════════════════════════════════
//  CHIP CONTROL
// ════════════════════════════════════════════════════════════════════

void w5500_hw_reset(void)
{
    // W5500 RST pin is active LOW, minimum pulse = 500μs
    // After release, chip needs ~150ms for internal PLL to lock

    W5500_RST_LOW();
    SPI1_delay_us(600);        // Hold reset low for 600μs (> 500μs minimum)
    W5500_RST_HIGH();
    W5500_DELAY_MS(200);       // Wait 200ms for chip to fully initialise
    // If your SPI is still not working after this, increase to 300ms
}

void w5500_soft_reset(void)
{
    // Writing MR_RST (bit7) to Mode Register triggers internal reset
    // W5500 self-clears this bit when reset is complete
    w5500_write8(REG_MR, BSB_COMMON, MR_RST);

    // Poll MR until RST bit clears — typically < 1ms
    uint32_t timeout = 10000;
    while ((w5500_read8(REG_MR, BSB_COMMON) & MR_RST) && (timeout-- > 0));
}

uint8_t w5500_get_version(void)
{
    // VERSIONR register always returns 0x04 for W5500.
    // If you get anything else, your SPI wiring or timing is wrong.
    // This is your first sanity check — call it right after hw_reset.
    return w5500_read8(REG_VERSIONR, BSB_COMMON);
}

uint8_t w5500_link_up(void)
{
    // PHYCFGR bit0 = LNK: 1 = link established (cable connected + partner found)
    // Always check this before transmitting — if no link, packets go nowhere
    uint8_t phycfgr = w5500_read8(REG_PHYCFGR, BSB_COMMON);
    return (phycfgr & PHYCFGR_LNK) ? 1 : 0;
}

// ════════════════════════════════════════════════════════════════════
//  NETWORK CONFIGURATION
//  Write into W5500 Common Registers.
//  Order matters: set gateway FIRST, then subnet, then MAC, then IP.
// ════════════════════════════════════════════════════════════════════
void config_network(void)
{

    memcpy(network.mac,        (uint8_t[]){0xDE,0xAD,0xBE,0xEF,0xFE,0x01}, 6);
    memcpy(network.ip_addr,    (uint8_t[]){192, 168, 1, 100},               4);
    memcpy(network.gateway_ip, (uint8_t[]){192, 168, 1, 1  },               4);
    memcpy(network.subnet,     (uint8_t[]){255, 255, 255, 0},               4);
}

void w5500_set_mac()
{
    // mac = pointer to 6-byte array e.g. {0xDE,0xAD,0xBE,0xEF,0xFE,0x01}
    // Pick a MAC that starts with DE:AD or 02:xx to avoid conflicts with real NICs
	spi.addr_high 	= (REG_SHAR >> 8);
	spi.addr_low 	= (REG_SHAR >> 0);;
	spi.bsb = BSB_COMMON;
	for (uint8_t i = 0; i < 6; i++) spi.tx_data[i]  = network.mac[i];

    w5500_write(6);
}

void w5500_set_ip( )
{
	spi.addr_high 	= (REG_SIPR >> 8);
	spi.addr_low 	= (REG_SIPR >> 0);;
	spi.bsb = BSB_COMMON;
	for (uint8_t i = 0; i < 6; i++) spi.tx_data[i]  = network.ip_addr[i];
    w5500_write(4);
}

void w5500_set_gateway()
{
	spi.addr_high 	= (REG_GAR >> 8);
	spi.addr_low 	= (REG_GAR >> 0);;
	spi.bsb = BSB_COMMON;
	for (uint8_t i = 0; i < 6; i++) spi.tx_data[i]  = network.gateway_ip[i];
    w5500_write(4);
}

void w5500_set_subnet()
{
	spi.addr_high 	= (REG_SUBR >> 8);
	spi.addr_low 	= (REG_SUBR >> 0);;
	spi.bsb = BSB_COMMON;
	for (uint8_t i = 0; i < 6; i++) spi.tx_data[i]  = network.subnet[i];
    w5500_write(4);
}

void w5500_net_init()
{

    w5500_set_gateway();     // Gateway first
    w5500_set_subnet();    // Subnet second
    w5500_set_mac();        // MAC third
    w5500_set_ip();          // IP last

    // Retry time: 200ms (default 2000 × 100μs = 200ms)
    w5500_write16(REG_RTR, BSB_COMMON, 2000);

    // Retry count: 8 attempts before timeout
    w5500_write8(REG_RCR, BSB_COMMON, 8);
}

// ════════════════════════════════════════════════════════════════════
//  SOCKET COMMAND ENGINE
//
//  CRITICAL CONCEPT: The command register is not a config register.
//  It is an ACTION trigger. You write a command, W5500 EXECUTES it,
//  then W5500 clears the register back to 0x00 to signal "done".
//  You MUST wait for 0x00 before issuing the next command.
// ════════════════════════════════════════════════════════════════════

void w5500_socket_cmd(uint8_t sock, uint8_t cmd)
{
    // Write the command
    w5500_write8(Sn_CR, BSB_SOCK_REG(sock), cmd);

    // Spin until W5500 clears Sn_CR to 0x00 (command accepted)
    // This usually takes < 100μs. If it never clears, something is wrong.
    uint32_t timeout = 100000;
    while (w5500_read8(Sn_CR, BSB_SOCK_REG(sock)) != 0x00) {
        if (--timeout == 0) break;   // Safety: don't hang forever
    }
}

uint8_t w5500_socket_status(uint8_t sock)
{
    return w5500_read8(Sn_SR, BSB_SOCK_REG(sock));
}

void w5500_socket_clear_ir(uint8_t sock)
{
    // Writing 0xFF clears all interrupt bits (W1C — write 1 to clear)
    w5500_write8(Sn_IR, BSB_SOCK_REG(sock), 0xFF);
}

// ════════════════════════════════════════════════════════════════════
//  TCP SERVER OPERATIONS
//
//  Full state machine:
//
//  w5500_tcp_open()    → CLOSED  ──OPEN──►  SOCK_INIT
//  w5500_tcp_listen()  → INIT    ──LISTEN──► SOCK_LISTEN
//  (client connects)  → LISTEN  ──[auto]──► SOCK_ESTABLISHED
//  w5500_tcp_send/recv → ESTABLISHED (you read/write data here)
//  w5500_tcp_close()   → any     ──CLOSE──► SOCK_CLOSED
// ════════════════════════════════════════════════════════════════════

uint8_t w5500_tcp_open(uint8_t sock, uint16_t port)
{
    // ── 1. Force close if socket is not already closed ────────────────
    if (w5500_socket_status(sock) != SOCK_CLOSED) {
        w5500_socket_cmd(sock, Sn_CR_CLOSE);
        W5500_DELAY_MS(2);
    }

    // ── 2. Clear any pending interrupt flags ─────────────────────────
    w5500_socket_clear_ir(sock);

    // ── 3. Set socket mode = TCP + No Delayed ACK ─────────────────────
    // Sn_MR_ND = No Delayed ACK: W5500 ACKs immediately instead of
    // waiting 200ms. MUCH better for Modbus request/response timing.
    w5500_write8(Sn_MR, BSB_SOCK_REG(sock), Sn_MR_TCP | Sn_MR_ND);

    // ── 4. Set local TCP port ─────────────────────────────────────────
    // Modbus TCP standard port = 502
    w5500_write16(Sn_PORT, BSB_SOCK_REG(sock), port);

    // ── 5. Set TX/RX buffer sizes = 2KB each ─────────────────────────
    // Valid values: 1, 2, 4, 8, 16 (KB)
    // All 8 sockets share 16KB TX + 16KB RX total, so 2KB×8 = 16KB fits exactly
    w5500_write8(Sn_TXBUF_SIZE, BSB_SOCK_REG(sock), 2);   // 2KB TX
    w5500_write8(Sn_RXBUF_SIZE, BSB_SOCK_REG(sock), 2);   // 2KB RX

    // ── 6. Issue OPEN command ─────────────────────────────────────────
    w5500_socket_cmd(sock, Sn_CR_OPEN);

    // ── 7. Wait for SOCK_INIT status ─────────────────────────────────
    uint32_t timeout = 100000;
    while (w5500_socket_status(sock) != SOCK_INIT) {
        if (--timeout == 0) return 0;   // 0 = failed
    }

    return 1;   // 1 = success, socket is OPEN and ready to LISTEN
}

uint8_t w5500_tcp_listen(uint8_t sock)
{
    // Socket must be in SOCK_INIT state before LISTEN will work
    if (w5500_socket_status(sock) != SOCK_INIT) return 0;

    w5500_socket_cmd(sock, Sn_CR_LISTEN);

    uint32_t timeout = 100000;
    while (w5500_socket_status(sock) != SOCK_LISTEN) {
        if (--timeout == 0) return 0;
    }

    return 1;   // Now waiting for a client to connect on our port
}

uint8_t w5500_tcp_connected(uint8_t sock)
{
    // Call this in your main loop to check if a client has connected
    return (w5500_socket_status(sock) == SOCK_ESTABLISHED) ? 1 : 0;
}

void w5500_tcp_close(uint8_t sock)
{
    uint8_t status = w5500_socket_status(sock);

    if (status == SOCK_ESTABLISHED || status == SOCK_CLOSE_WAIT) {
        // Try graceful disconnect first (sends TCP FIN)
        w5500_socket_cmd(sock, Sn_CR_DISCON);

        // Wait up to 2 seconds for clean close
        uint32_t timeout = 200000;
        while (w5500_socket_status(sock) != SOCK_CLOSED) {
            if (--timeout == 0) break;
        }
    }

    // Force close regardless (safe to call on already-closed socket)
    w5500_socket_cmd(sock, Sn_CR_CLOSE);

    // Clear interrupt flags
    w5500_socket_clear_ir(sock);
}

// ════════════════════════════════════════════════════════════════════
//  DATA TRANSFER — THE CIRCULAR BUFFER MECHANISM
//
//  W5500 TX and RX buffers are CIRCULAR (ring buffers).
//  Two 16-bit pointers track position: RD (read) and WR (write).
//  These pointers NEVER wrap back to 0 — they keep incrementing.
//  You mask them with (BUF_SIZE - 1) to get the physical byte address.
//
//  TX Buffer:
//    Sn_TX_WR  = you advance this after writing data (your pointer)
//    Sn_TX_RD  = W5500 advances this after transmitting (chip pointer)
//    Sn_TX_FSR = free space = TX_WR - TX_RD (chip calculates this)
//
//  RX Buffer:
//    Sn_RX_WR  = W5500 advances this after receiving (chip pointer)
//    Sn_RX_RD  = you advance this after reading (your pointer)
//    Sn_RX_RSR = bytes available = RX_WR - RX_RD (chip calculates)
//
// ════════════════════════════════════════════════════════════════════

uint16_t w5500_tcp_available(uint8_t sock)
{
    // Read how many bytes have arrived and are waiting in RX buffer
    return w5500_read16(Sn_RX_RSR, BSB_SOCK_REG(sock));
}
void w5500_read_tcp_ovrflw (uint16_t addr, uint8_t bsb,uint16_t len_1st_chnk,uint16_t len_2nd_chnk)
{
	int j = 0;
    W5500_CS_LOW();

    SPI1_TxRx((addr >> 8 ) & 0xFF);              // Address high (discard RX)
    SPI1_TxRx((addr >> 0 ) & 0xFF);             // Address low  (discard RX)
    SPI1_TxRx(W5500_CTRL_READ(bsb));           // Control byte (discard RX)

    for (uint16_t i = 0; i < len_1st_chnk; i++) {
        spi.rx_data[j] = SPI1_TxRx(0x00);			// Send dummy 0x00, COLLECT the response
        j++;
    }

    W5500_CS_HIGH();

    W5500_CS_LOW();

    SPI1_TxRx(0);              					  // Address high (discard RX)
    SPI1_TxRx(0);              					 // Address low  (discard RX)
    SPI1_TxRx(W5500_CTRL_READ(bsb));            // Control byte (discard RX)

    for (uint16_t i = 0; i < len_2nd_chnk; i++) {
        spi.rx_data[j] = SPI1_TxRx(0x00);
        j++;					// Send dummy 0x00, COLLECT the response
    }

    W5500_CS_HIGH();

}

void w5500_read_tcp (uint16_t addr, uint8_t bsb,uint16_t len)
{

    W5500_CS_LOW();

    SPI1_TxRx((addr >> 8 ) & 0xFF);              // Address high (discard RX)
    SPI1_TxRx((addr >> 0 ) & 0xFF);             // Address low  (discard RX)
    SPI1_TxRx(W5500_CTRL_READ(bsb));           // Control byte (discard RX)

    for (uint16_t i = 0; i < len; i++) {
        spi.rx_data[i] = SPI1_TxRx(0x00);			// Send dummy 0x00, COLLECT the response

    }
    W5500_CS_HIGH();
}
uint16_t w5500_tcp_recv(uint8_t sock, uint16_t max_len)
{
    // ── Step 1: How many bytes are waiting? ──────────────────────────
    uint16_t rx_size = w5500_read16(Sn_RX_RSR, BSB_SOCK_REG(sock));
    if (rx_size == 0) return 0;

    // Clamp to what the caller's buffer can hold
    uint16_t len = (rx_size > max_len) ? max_len : rx_size;

    // ── Step 2: Read the RX read pointer ─────────────────────────────
    // This tells us WHERE in the circular buffer to read from
    uint16_t rx_rd = w5500_read16(Sn_RX_RD, BSB_SOCK_REG(sock));

    // ── Step 3: Calculate physical address inside RX buffer ──────────
    // The pointer is a free-running 16-bit counter.
    // Mask with (BUF_SIZE-1) to get the actual byte offset in 2KB window.
    uint16_t offset = rx_rd & W5500_RX_BUF_MASK;   // e.g. 0x07FF mask for 2KB

    // ── Step 4: Read data from RX buffer (handle circular wrap) ──────
    if (offset + len > W5500_RX_BUF_SIZE) {
        // Data WRAPS around the end of the buffer — two reads needed
        //
        //  Buffer: [........AAABBB]  ← A is at end, B is at start
        //  We need to read A from offset→end, then B from 0→remaining
        //
        uint16_t first_chunk  = W5500_RX_BUF_SIZE - offset;   // bytes from offset to end
        uint16_t second_chunk = len - first_chunk;             // bytes from start of buffer

        //w5500_read(offset, BSB_SOCK_RX(sock), buf,               first_chunk);
        // modified this part to make it work without pointers

        w5500_read_tcp_ovrflw(offset,BSB_SOCK_RX(sock), first_chunk, second_chunk);


        //w5500_read(0,      BSB_SOCK_RX(sock), buf + first_chunk, second_chunk);

    } else {
        // No wrap — single contiguous read
        w5500_read_tcp(offset, BSB_SOCK_RX(sock), len);
    }

    // ── Step 5: Advance the RX read pointer ──────────────────────────
    // We consumed 'len' bytes. Tell W5500 by advancing the pointer.
    // W5500 uses this to know that buffer space is now free again.
    rx_rd += len;
    w5500_write16(Sn_RX_RD, BSB_SOCK_REG(sock), rx_rd);

    // ── Step 6: Issue RECV command ────────────────────────────────────
    // THIS IS THE STEP MOST PEOPLE FORGET.
    // Without RECV, W5500 does NOT update its internal state.
    // The pointer write above is not enough — you must send the command.
    w5500_socket_cmd(sock, Sn_CR_RECV);

    return len;
}

void w5500_write_tcp_ovrflw (uint16_t addr, uint8_t bsb,uint16_t len_1st_chnk,uint16_t len_2nd_chnk)
{
	int j = 0;
    W5500_CS_LOW();

    SPI1_TxRx((addr >> 8 ) & 0xFF);              // Address high (discard RX)
    SPI1_TxRx((addr >> 0 ) & 0xFF);             // Address low  (discard RX)
    SPI1_TxRx(W5500_CTRL_WRITE(bsb));           // Control byte (discard RX)

    for (uint16_t i = 0; i < len_1st_chnk; i++) {
        SPI1_TxRx(spi.tx_data[j]);			// Send dummy 0x00, COLLECT the response
        j++;
    }

    W5500_CS_HIGH();

    for (uint16_t i = 0; i < 1000; i++);

    W5500_CS_LOW();

    SPI1_TxRx(0);              					  // Address high (discard RX)
    SPI1_TxRx(0);              					 // Address low  (discard RX)
    SPI1_TxRx(W5500_CTRL_WRITE(bsb));            // Control byte (discard RX)

    for (uint16_t i = 0; i < len_2nd_chnk; i++) {
         SPI1_TxRx(spi.tx_data[j]);
        j++;					// Send dummy 0x00, COLLECT the response
    }

    W5500_CS_HIGH();

}

void w5500_write_tcp (uint16_t addr, uint8_t bsb,uint16_t len)
{

    W5500_CS_LOW();

    SPI1_TxRx((addr >> 8 ) & 0xFF);              // Address high (discard RX)
    SPI1_TxRx((addr >> 0 ) & 0xFF);             // Address low  (discard RX)
    SPI1_TxRx(W5500_CTRL_WRITE(bsb));           // Control byte (discard RX)

    for (uint16_t i = 0; i < len; i++) {
         SPI1_TxRx(spi.tx_data[i]);			// Send dummy 0x00, COLLECT the response

    }
    W5500_CS_HIGH();
}

uint16_t w5500_tcp_send(uint8_t sock, uint16_t len)
{
    // ── Step 1: Wait for TX buffer to have enough free space ──────────
	uint8_t temp[2] = {0};
	temp[0] = spi.tx_data[0];
	temp[1] = spi.tx_data[1];
    uint32_t timeout = 200000;
    uint16_t free_size = 0;
    do {
        free_size = w5500_read16(Sn_TX_FSR, BSB_SOCK_REG(sock));
        if (--timeout == 0) return 0;   // TX buffer never freed — connection stalled
    } while (free_size < len);

    // ── Step 2: Read the TX write pointer ────────────────────────────
    uint16_t tx_wr = w5500_read16(Sn_TX_WR, BSB_SOCK_REG(sock));

    // ── Step 3: Calculate physical address in TX buffer ──────────────
    uint16_t offset = tx_wr & W5500_TX_BUF_MASK;

    // ── Step 4: Write data to TX buffer (handle circular wrap) ───────
    if (offset + len > W5500_TX_BUF_SIZE) {
        // Data wraps around — split write
        uint16_t first_chunk  = W5500_TX_BUF_SIZE - offset;
        uint16_t second_chunk = len - first_chunk;

      //  w5500_write(offset, BSB_SOCK_TX(sock), buf,               first_chunk);
      //  w5500_write(0,      BSB_SOCK_TX(sock), buf + first_chunk, second_chunk);

        w5500_write_tcp_ovrflw(offset,BSB_SOCK_TX(sock), first_chunk, second_chunk);

    } else {
        // No wrap — single write
        w5500_write_tcp(offset, BSB_SOCK_TX(sock), len);
    }

    // ── Step 5: Advance the TX write pointer ─────────────────────────
    tx_wr += len;
    spi.tx_data[0] = temp[0];
    spi.tx_data[1] = temp[1];
    w5500_write16(Sn_TX_WR, BSB_SOCK_REG(sock), tx_wr);

    // ── Step 6: Issue SEND command ────────────────────────────────────
    // THIS triggers W5500 to actually take the data from TX buffer
    // and transmit it as a TCP segment over Ethernet.
    // Without this command, the data sits in the buffer doing nothing.
    w5500_socket_cmd(sock, Sn_CR_SEND);

    return len;
}
