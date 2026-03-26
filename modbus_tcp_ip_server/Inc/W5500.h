#ifndef W5500_H
#define W5500_H

#include <stdint.h>
#include "SPI.h"

// ════════════════════════════════════════════════════════════════════
//
//   W5500 IS NOT MEMORY-MAPPED ON THE STM32
//
//   Unlike your GPIO_CONFIG or CLOCK_CONFIG structs (which live in
//   the STM32's own address space), the W5500 is an EXTERNAL chip.
//   You cannot access it with a pointer. You must TALK to it over SPI.
//
//   So instead of:   GPIOA->MODER = x;     (direct memory write)
//   You do:          w5500_write8(REG_SIPR, BSB_COMMON, x);  (SPI transaction)
//
//   But the CONCEPT is the same:
//     → W5500 has an internal register map
//     → You give it an ADDRESS + BLOCK + R/W flag + DATA
//     → The 3-byte SPI header encodes all of that
//
// ════════════════════════════════════════════════════════════════════

// ════════════════════════════════════════════════════════════════════
//  BLOCK SELECT BITS  (BSB) — which internal memory block to address
//
//  W5500 has multiple memory blocks. You select them via BSB bits
//  in the control byte of every SPI transaction.
//
//  Block layout:
//    BSB=0x00 → Common Registers (MAC, IP, gateway, subnet)
//    BSB=0x01 → Socket 0 Registers
//    BSB=0x02 → Socket 0 TX Buffer
//    BSB=0x03 → Socket 0 RX Buffer
//    BSB=0x05 → Socket 1 Registers  (pattern: +4 per socket)
//    ...
//    BSB=0x1D → Socket 7 Registers
// ════════════════════════════════════════════════════════════════════
#define BSB_COMMON          0x00
#define BSB_SOCK_REG(n)     ((n) * 4 + 1)   // Socket n register block
#define BSB_SOCK_TX(n)      ((n) * 4 + 2)   // Socket n TX buffer
#define BSB_SOCK_RX(n)      ((n) * 4 + 3)   // Socket n RX buffer

// ════════════════════════════════════════════════════════════════════
//  CONTROL BYTE BUILDER
//
//  Every SPI transaction has a 3-byte header:
//    Byte 0: Address[15:8]
//    Byte 1: Address[7:0]
//    Byte 2: Control byte
//
//  Control byte bit layout:
//    Bits [7:3] = BSB  (Block Select Bits — which register block)
//    Bit  [2]   = RWB  (1=Write, 0=Read)
//    Bits [1:0] = OM   (Operation Mode: 00=VDM variable length — always use this)
//
//  Formula: control = (BSB << 3) | (RWB << 2) | (OM)
// ════════════════════════════════════════════════════════════════════
#define W5500_CTRL_WRITE(bsb)   (((bsb) << 3) | 0x04)   // RWB=1, OM=00
#define W5500_CTRL_READ(bsb)    (((bsb) << 3) | 0x00)   // RWB=0, OM=00

// ════════════════════════════════════════════════════════════════════
//  COMMON REGISTER ADDRESSES  (use with BSB_COMMON)
//  These configure the chip globally — MAC, IP, subnet, gateway
// ════════════════════════════════════════════════════════════════════
#define REG_MR              0x0000   // Mode Register              [1B] reset, ping block
#define REG_GAR             0x0001   // Gateway Address Register   [4B] e.g. 192.168.1.1
#define REG_SUBR            0x0005   // Subnet Mask Register       [4B] e.g. 255.255.255.0
#define REG_SHAR            0x0009   // Source Hardware (MAC) Addr [6B] e.g. DE:AD:BE:EF:FE:01
#define REG_SIPR            0x000F   // Source IP Address Register [4B] e.g. 192.168.1.100
#define REG_INTLEVEL        0x0013   // Interrupt Low Level Timer  [2B]
#define REG_IR              0x0015   // Interrupt Register         [1B]
#define REG_IMR             0x0016   // Interrupt Mask Register    [1B]
#define REG_SIR             0x0017   // Socket Interrupt Register  [1B] which socket fired
#define REG_SIMR            0x0018   // Socket Interrupt Mask Reg  [1B]
#define REG_RTR             0x0019   // Retry Time-value Register  [2B] unit=100μs, default=2000=200ms
#define REG_RCR             0x001B   // Retry Count Register       [1B] default=8
#define REG_PHYCFGR         0x002E   // PHY Config Register        [1B] link speed, duplex, cable detect
#define REG_VERSIONR        0x0039   // Chip Version Register      [1B] always reads 0x04

// ════════════════════════════════════════════════════════════════════
//  SOCKET REGISTER OFFSETS  (use with BSB_SOCK_REG(n))
//
//  Each socket (0-7) has its own register block.
//  You select the socket via BSB_SOCK_REG(n), then use these offsets.
//  Example: read Socket 0 status → w5500_read8(Sn_SR, BSB_SOCK_REG(0))
//           read Socket 3 status → w5500_read8(Sn_SR, BSB_SOCK_REG(3))
// ════════════════════════════════════════════════════════════════════
#define Sn_MR               0x0000   // Socket Mode Register       [1B] TCP/UDP/RAW
#define Sn_CR               0x0001   // Socket Command Register    [1B] OPEN/LISTEN/SEND/RECV...
#define Sn_IR               0x0002   // Socket Interrupt Register  [1B] CON/DISCON/RECV/TIMEOUT
#define Sn_SR               0x0003   // Socket Status Register     [1B] CLOSED/LISTEN/ESTABLISHED...
#define Sn_PORT             0x0004   // Source Port Number         [2B] local TCP/UDP port
#define Sn_DHAR             0x0006   // Dest Hardware (MAC) Addr   [6B] used in UDP/RAW
#define Sn_DIPR             0x000C   // Dest IP Address            [4B] for TCP client mode
#define Sn_DPORT            0x0010   // Dest Port Number           [2B] for TCP client mode
#define Sn_MSSR             0x0012   // Max Segment Size           [2B]
#define Sn_TOS              0x0015   // IP Type of Service         [1B]
#define Sn_TTL              0x0016   // IP Time to Live            [1B]
#define Sn_RXBUF_SIZE       0x001E   // RX Buffer Size             [1B] 1/2/4/8/16 KB
#define Sn_TXBUF_SIZE       0x001F   // TX Buffer Size             [1B] 1/2/4/8/16 KB
#define Sn_TX_FSR           0x0020   // TX Free Size               [2B] how many bytes free in TX buf
#define Sn_TX_RD            0x0022   // TX Read Pointer            [2B] W5500 reads from here
#define Sn_TX_WR            0x0024   // TX Write Pointer           [2B] you write here
#define Sn_RX_RSR           0x0026   // RX Received Size           [2B] bytes waiting to be read
#define Sn_RX_RD            0x0028   // RX Read Pointer            [2B] you advance this after reading
#define Sn_RX_WR            0x002A   // RX Write Pointer           [2B] W5500 writes here (read-only)
#define Sn_IMR              0x002C   // Socket Interrupt Mask      [1B]
#define Sn_FRAG             0x002D   // Fragment Offset in IP hdr  [2B]
#define Sn_KEEPALIVE        0x002F   // Keep Alive Timer           [1B]

// ════════════════════════════════════════════════════════════════════
//  Sn_MR  — Socket Mode Register values
// ════════════════════════════════════════════════════════════════════
#define Sn_MR_CLOSED        0x00   // No operation
#define Sn_MR_TCP           0x01   // TCP mode  ← this is what we want for Modbus TCP
#define Sn_MR_UDP           0x02   // UDP mode
#define Sn_MR_MACRAW        0x04   // Raw Ethernet
#define Sn_MR_ND            0x20   // No Delayed ACK — TCP sends ACK immediately (better for Modbus)
#define Sn_MR_MULTI         0x80   // Multicast (UDP only)

// ════════════════════════════════════════════════════════════════════
//  Sn_CR  — Socket Command Register values
//  This is the command register. You WRITE a command here.
//  W5500 executes it and clears the register back to 0x00 when done.
//  YOU MUST POLL FOR 0x00 AFTER EVERY WRITE.
// ════════════════════════════════════════════════════════════════════
#define Sn_CR_OPEN          0x01   // Open socket (transition: CLOSED → INIT for TCP)
#define Sn_CR_LISTEN        0x02   // TCP server: start listening (INIT → LISTEN)
#define Sn_CR_CONNECT       0x04   // TCP client: connect to remote host
#define Sn_CR_DISCON        0x08   // TCP: send FIN for graceful disconnect
#define Sn_CR_CLOSE         0x10   // Force close socket immediately
#define Sn_CR_SEND          0x20   // Transmit data written to TX buffer
#define Sn_CR_SEND_KEEP     0x22   // TCP: send keep-alive packet
#define Sn_CR_RECV          0x40   // Tell W5500: I read the RX data, advance pointer

// ════════════════════════════════════════════════════════════════════
//  Sn_SR  — Socket Status Register values
//  READ ONLY. These are the states W5500 transitions through.
//
//  TCP Server state machine:
//    CLOSED
//      ↓  OPEN command
//    SOCK_INIT
//      ↓  LISTEN command
//    SOCK_LISTEN
//      ↓  client sends SYN (automatic, W5500 handles handshake)
//    SOCK_ESTABLISHED  ← YOU ARE HERE, send/receive data
//      ↓  client disconnects OR you send DISCON
//    SOCK_CLOSE_WAIT
//      ↓  CLOSE command
//    SOCK_CLOSED
// ════════════════════════════════════════════════════════════════════
#define SOCK_CLOSED         0x00   // Idle — no socket open
#define SOCK_INIT           0x13   // OPEN accepted, not yet listening
#define SOCK_LISTEN         0x14   // Listening for incoming TCP connection
#define SOCK_SYNSENT        0x15   // SYN packet sent (client mode)
#define SOCK_SYNRECV        0x16   // SYN received, sending SYN-ACK
#define SOCK_ESTABLISHED    0x17   // ✅ TCP connection live — you can send/receive
#define SOCK_FIN_WAIT       0x18   // Sent FIN, waiting for ACK
#define SOCK_CLOSING        0x1A   // Both sides sent FIN
#define SOCK_TIME_WAIT      0x1B   // TCP TIME_WAIT before socket can reopen
#define SOCK_CLOSE_WAIT     0x1C   // Remote sent FIN, we haven't closed yet
#define SOCK_LAST_ACK       0x1D   // Waiting for final ACK

// ════════════════════════════════════════════════════════════════════
//  Sn_IR  — Socket Interrupt Register bits
//  These bits tell you WHAT happened on this socket.
//  Write 1 to clear (W1C behavior).
// ════════════════════════════════════════════════════════════════════
#define Sn_IR_CON           (1U << 0)   // Connection established (client connected to us)
#define Sn_IR_DISCON        (1U << 1)   // Disconnection request received
#define Sn_IR_RECV          (1U << 2)   // Data received (RX buffer has data)
#define Sn_IR_TIMEOUT       (1U << 3)   // Timeout occurred (ARP or TCP timeout)
#define Sn_IR_SENDOK        (1U << 4)   // SEND command completed successfully

// ════════════════════════════════════════════════════════════════════
//  REG_MR  — Mode Register bits
// ════════════════════════════════════════════════════════════════════
#define MR_RST              (1U << 7)   // Software reset — self-clears after ~1ms
#define MR_WOL              (1U << 5)   // Wake on LAN enable
#define MR_PB               (1U << 4)   // Ping Block — block ICMP echo responses
#define MR_PPPOE            (1U << 3)   // PPPoE mode
#define MR_FARP             (1U << 1)   // Force ARP

// ════════════════════════════════════════════════════════════════════
//  REG_PHYCFGR  — PHY Configuration Register bits
//  Use this to check if an Ethernet cable is plugged in!
// ════════════════════════════════════════════════════════════════════
#define PHYCFGR_RST         (0U << 7)   // PHY reset (active when bit=0)
#define PHYCFGR_OPMD        (1U << 6)   // Configure PHY via software (must set this)
#define PHYCFGR_OPMDC_AUTO  (0x07U)     // Auto-negotiate (100F/100H/10F/10H) ← use this
#define PHYCFGR_DPX         (1U << 2)   // Duplex status: 1=full duplex (read only)
#define PHYCFGR_SPD         (1U << 1)   // Speed status:  1=100Mbps (read only)
#define PHYCFGR_LNK         (1U << 0)   // Link status:   1=link up ← check this for cable!

// ════════════════════════════════════════════════════════════════════
//  TX / RX BUFFER SIZES  (per socket, default 2KB each)
//  Total chip memory = 16KB TX + 16KB RX = split across 8 sockets
//  Default: 2KB per socket × 8 sockets = 16KB total (matches chip capacity)
// ════════════════════════════════════════════════════════════════════
#define W5500_TX_BUF_SIZE   2048
#define W5500_RX_BUF_SIZE   2048
#define W5500_TX_BUF_MASK   (W5500_TX_BUF_SIZE - 1)   // 0x07FF — for circular buffer wrap
#define W5500_RX_BUF_MASK   (W5500_RX_BUF_SIZE - 1)   // 0x07FF

// ════════════════════════════════════════════════════════════════════
//  SIMPLE MILLISECOND DELAY — uses SysTick (adjust if you have your own)
//  On bare-metal you'll need to implement SysTick or use TIM6
// ════════════════════════════════════════════════════════════════════
#define W5500_DELAY_MS(ms)   do { \
    for (volatile uint32_t _d = 0; _d < ((ms) * 8000); _d++); \
} while(0)
// NOTE: The loop count 8000 per ms is approximate for 180MHz.
// Replace this with your own SysTick-based delay if you have one.


// ||||||||||||||||||||||||||||||||||||||||||||||||
// SPI FRAME FORMAT

typedef struct {
	uint8_t addr_low;
	uint8_t addr_high;
	uint8_t bsb;	//  (7:3 - bsb || 2 - R/W  || 1:0 - SPI mode )
	uint8_t tx_data[100];
	uint8_t rx_data[100];
}SPI_FRAME;

extern SPI_FRAME spi;
// |||||||||||||||||||||||||||||||||||||||||||||||||

typedef struct {
	uint8_t ip_addr[4];
	uint8_t gateway_ip[4];
	uint8_t subnet[4];
	uint8_t mac[6];
}network_init;

extern network_init network;

// ════════════════════════════════════════════════════════════════════
//  FUNCTION DECLARATIONS
// ════════════════════════════════════════════════════════════════════

// ── Raw SPI primitives — the absolute foundation ─────────────────
void     w5500_write    ( uint16_t len);
void     w5500_read     ( uint16_t len);

// ── Typed helpers — make code readable ───────────────────────────
void     w5500_write8   (uint16_t addr, uint8_t bsb, uint8_t val);
void     w5500_write16  (uint16_t addr, uint8_t bsb, uint16_t val);
uint8_t  w5500_read8    (uint16_t addr, uint8_t bsb);
uint16_t w5500_read16   (uint16_t addr, uint8_t bsb);

// ── Chip control ─────────────────────────────────────────────────
void     w5500_hw_reset     (void);      // Hardware reset via RST pin
void     w5500_soft_reset   (void);      // Software reset via MR register
uint8_t  w5500_get_version  (void);      // Read version register (must = 0x04)
uint8_t  w5500_link_up      (void);      // Check if Ethernet cable is connected

// ── Network configuration ────────────────────────────────────────
void     w5500_set_mac      ();    // [6 bytes]
void     w5500_set_ip       ();     // [4 bytes]
void     w5500_set_gateway  ();     // [4 bytes]
void     w5500_set_subnet   ();   // [4 bytes]
void     w5500_net_init     ();
void 	 config_network     ();
// ── Socket command engine ────────────────────────────────────────
void     w5500_socket_cmd       (uint8_t sock, uint8_t cmd);
uint8_t  w5500_socket_status    (uint8_t sock);
void     w5500_socket_clear_ir  (uint8_t sock);

// ── TCP server operations ────────────────────────────────────────
uint8_t  w5500_tcp_open     (uint8_t sock, uint16_t port);
uint8_t  w5500_tcp_listen   (uint8_t sock);
uint8_t  w5500_tcp_connected (uint8_t sock);
void     w5500_tcp_close    (uint8_t sock);

// ── Data transfer ────────────────────────────────────────────────
uint16_t w5500_tcp_available 	(uint8_t sock);
void w5500_read_tcp_ovrflw	 	(uint16_t addr, uint8_t bsb,uint16_t len_1st_chnk,uint16_t len_2nd_chnk);
void w5500_read_tcp 			(uint16_t addr, uint8_t bsb,uint16_t len);
uint16_t w5500_tcp_recv      	(uint8_t sock, uint16_t max_len);
uint16_t w5500_tcp_send      	(uint8_t sock, uint16_t len);
void w5500_write_tcp 			(uint16_t addr, uint8_t bsb,uint16_t len);
void w5500_write_tcp_ovrflw 	(uint16_t addr, uint8_t bsb,uint16_t len_1st_chnk,uint16_t len_2nd_chnk);
#endif // W5500_H
