
#include "TIMER.h"
#include "SPI.h"
#include "W5500.h"

// ════════════════════════════════════════════════════════════════════
//  NETWORK IDENTITY — change these to match your network
// ════════════════════════════════════════════════════════════════════
static uint8_t my_mac[6]     = {0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0x01};
static uint8_t my_ip[4]      = {192,  168,  1,   100};
static uint8_t my_gateway[4] = {192,  168,  1,   1  };
static uint8_t my_subnet[4]  = {255,  255,  255, 0  };

#define MODBUS_PORT         502    // Standard Modbus TCP port
#define MODBUS_SOCKET       0      // Use W5500 socket 0

// ════════════════════════════════════════════════════════════════════
//  MODBUS REGISTER MAP  — this is the "data" your Modbus server exposes
//  A Modbus master (PC, SCADA, PLC) reads/writes these arrays.
// ════════════════════════════════════════════════════════════════════
uint16_t holding_registers[125] = {0};   // FC03 read / FC06 FC16 write
uint16_t input_registers[125]   = {0};   // FC04 read only (sensor data)
uint8_t  coils[256]             = {0};   // FC01 read / FC05 FC15 write
uint8_t  discrete_inputs[256]   = {0};   // FC02 read only

// ════════════════════════════════════════════════════════════════════
//  DEBUG HOOK — replace with your UART printf if you have one
//  For now, we use a global flag array so you can watch in debugger
// ════════════════════════════════════════════════════════════════════
volatile uint8_t dbg_spi_ok     = 0;   // 1 = version register = 0x04
volatile uint8_t dbg_link_ok    = 0;   // 1 = Ethernet cable connected
volatile uint8_t dbg_listen_ok  = 0;   // 1 = socket is listening
volatile uint8_t dbg_connected  = 0;   // 1 = client is connected

// ════════════════════════════════════════════════════════════════════
//  MODBUS TCP FRAME STRUCTURE
//
//  Every Modbus TCP packet looks like this:
//
//  Byte 0-1:  Transaction ID  (echo back to client unchanged)
//  Byte 2-3:  Protocol ID     (always 0x0000 for Modbus)
//  Byte 4-5:  Length          (number of bytes that follow)
//  Byte 6:    Unit ID         (slave address, 0xFF for TCP)
//  Byte 7:    Function Code   (FC03, FC06, etc.)
//  Byte 8-N:  Data            (depends on function code)
//
//  Bytes 0-6 = MBAP Header (Modbus Application Protocol header)
// ════════════════════════════════════════════════════════════════════
#define MBAP_HEADER_LEN     6     // Transaction ID + Protocol ID + Length
#define MBAP_UNIT_ID_OFFSET 6     // byte index of unit id
#define MBAP_FC_OFFSET      7     // byte index of function code
#define MBAP_DATA_OFFSET    8     // byte index where PDU data starts

// Function codes we will handle
#define FC_READ_COILS               0x01
#define FC_READ_DISCRETE_INPUTS     0x02
#define FC_READ_HOLDING_REGISTERS   0x03
#define FC_READ_INPUT_REGISTERS     0x04
#define FC_WRITE_SINGLE_COIL        0x05
#define FC_WRITE_SINGLE_REGISTER    0x06
#define FC_WRITE_MULTIPLE_REGISTERS 0x10

// Exception codes (error responses)
#define MB_EX_ILLEGAL_FUNCTION      0x01
#define MB_EX_ILLEGAL_DATA_ADDRESS  0x02
#define MB_EX_ILLEGAL_DATA_VALUE    0x03

// ════════════════════════════════════════════════════════════════════
//  modbus_process()
//
//  Takes a raw received buffer, parses the Modbus TCP frame,
//  executes the request against our register map,
//  builds a response, and returns the response length.
// ════════════════════════════════════════════════════════════════════
static uint16_t modbus_process(uint16_t req_len)
{
    // ── Sanity check: must have at least MBAP header + FC ────────────
    if (req_len < 8) return 0;

    // ── Extract MBAP fields ──────────────────────────────────────────
    uint16_t transaction_id = ((uint16_t)spi.rx_data[0] << 8) | spi.rx_data[1];
    // protocol_id spi.rx_data[2:3] should be 0x0000
    // length      spi.rx_data[4:5] = number of bytes following
    uint8_t  unit_id        = spi.rx_data[6];
    uint8_t  function_code  = spi.rx_data[7];

    // ── PDU data starts at byte 8 ────────────────────────────────────
    uint16_t start_addr  = ((uint16_t)spi.rx_data[8]  << 8) | spi.rx_data[9];
    uint16_t quantity    = ((uint16_t)spi.rx_data[10] << 8) | spi.rx_data[11];

    // ── Build response MBAP header (same transaction ID, echoed back) ─
    spi.tx_data[0] = (transaction_id >> 8) & 0xFF;   // Transaction ID high
    spi.tx_data[1] =  transaction_id       & 0xFF;   // Transaction ID low
    spi.tx_data[2] = 0x00;                            // Protocol ID high (always 0)
    spi.tx_data[3] = 0x00;                            // Protocol ID low  (always 0)
    // spi.tx_data[4:5] = length (fill after we know response size)
    spi.tx_data[6] = unit_id;                         // Unit ID echoed back
    spi.tx_data[7] = function_code;                   // Function code echoed back

    uint16_t resp_pdu_len = 0;   // PDU length (everything after unit ID)

    switch (function_code)
    {
        // ────────────────────────────────────────────────────────────
        //  FC03: Read Holding Registers
        //  Request:  start_addr[2] + quantity[2]
        //  Response: byte_count[1] + register_values[quantity*2]
        // ────────────────────────────────────────────────────────────
        case FC_READ_HOLDING_REGISTERS:
        {
            if (quantity < 1 || quantity > 125) {
                // Exception: Illegal data value
                spi.tx_data[7] = function_code | 0x80;
                spi.tx_data[8] = MB_EX_ILLEGAL_DATA_VALUE;
                resp_pdu_len = 3;   // unit_id + error_fc + exception_code
                break;
            }
            if ((start_addr + quantity) > 125) {
                // Exception: Address out of range
                spi.tx_data[7] = function_code | 0x80;
                spi.tx_data[8] = MB_EX_ILLEGAL_DATA_ADDRESS;
                resp_pdu_len = 3;
                break;
            }

            uint8_t byte_count = quantity * 2;
            spi.tx_data[8] = byte_count;   // Number of data bytes to follow

            for (uint16_t i = 0; i < quantity; i++) {
                uint16_t val = holding_registers[start_addr + i];
                spi.tx_data[9  + i*2] = (val >> 8) & 0xFF;   // High byte first (big-endian)
                spi.tx_data[10 + i*2] =  val        & 0xFF;   // Low byte
            }
            resp_pdu_len = 2 + 1 + byte_count;   // FC + byte_count + data
            break;
        }

        // ────────────────────────────────────────────────────────────
        //  FC04: Read Input Registers (sensor data, read-only)
        //  Same format as FC03 but reads input_registers[]
        // ────────────────────────────────────────────────────────────
        case FC_READ_INPUT_REGISTERS:
        {
            if (quantity < 1 || quantity > 125 || (start_addr + quantity) > 125) {
                spi.tx_data[7] = function_code | 0x80;
                spi.tx_data[8] = MB_EX_ILLEGAL_DATA_ADDRESS;
                resp_pdu_len = 3;
                break;
            }

            uint8_t byte_count = quantity * 2;
            spi.tx_data[8] = byte_count;

            for (uint16_t i = 0; i < quantity; i++) {
                uint16_t val = input_registers[start_addr + i];
                spi.tx_data[9  + i*2] = (val >> 8) & 0xFF;
                spi.tx_data[10 + i*2] =  val        & 0xFF;
            }
            resp_pdu_len = 2 + 1 + byte_count;
            break;
        }

        // ────────────────────────────────────────────────────────────
        //  FC06: Write Single Register
        //  Request:  register_addr[2] + register_value[2]
        //  Response: echo back the exact same request
        // ────────────────────────────────────────────────────────────
        case FC_WRITE_SINGLE_REGISTER:
        {
            if (start_addr >= 125) {
                spi.tx_data[7] = function_code | 0x80;
                spi.tx_data[8] = MB_EX_ILLEGAL_DATA_ADDRESS;
                resp_pdu_len = 3;
                break;
            }

            uint16_t write_val = ((uint16_t)spi.rx_data[10] << 8) | spi.rx_data[11];
            holding_registers[start_addr] = write_val;

            // Echo back: addr[2] + value[2]
            spi.tx_data[8]  = spi.rx_data[8];
            spi.tx_data[9]  = spi.rx_data[9];
            spi.tx_data[10] = spi.rx_data[10];
            spi.tx_data[11] = spi.rx_data[11];
            resp_pdu_len = 2 + 4;   // FC + addr + value
            break;
        }

        // ────────────────────────────────────────────────────────────
        //  FC16: Write Multiple Registers
        //  Request:  start_addr[2] + quantity[2] + byte_count[1] + values[N*2]
        //  Response: start_addr[2] + quantity[2]
        // ────────────────────────────────────────────────────────────
        case FC_WRITE_MULTIPLE_REGISTERS:
        {
            uint8_t byte_count_req = spi.rx_data[12];

            if (quantity < 1 || quantity > 123 || (start_addr + quantity) > 125) {
                spi.tx_data[7] = function_code | 0x80;
                spi.tx_data[8] = MB_EX_ILLEGAL_DATA_ADDRESS;
                resp_pdu_len = 3;
                break;
            }

            for (uint16_t i = 0; i < quantity; i++) {
                holding_registers[start_addr + i] =
                    ((uint16_t)spi.rx_data[13 + i*2] << 8) | spi.rx_data[14 + i*2];
            }

            // Response: echo start_addr and quantity
            spi.tx_data[8]  = spi.rx_data[8];
            spi.tx_data[9]  = spi.rx_data[9];
            spi.tx_data[10] = spi.rx_data[10];
            spi.tx_data[11] = spi.rx_data[11];
            resp_pdu_len = 2 + 4;
            break;
        }

        // ────────────────────────────────────────────────────────────
        //  Unknown function code
        // ────────────────────────────────────────────────────────────
        default:
        {
            spi.tx_data[7] = function_code | 0x80;   // Set error bit (bit 7)
            spi.tx_data[8] = MB_EX_ILLEGAL_FUNCTION;
            resp_pdu_len = 3;
            break;
        }
    }

    // ── Fill in the Length field in MBAP header ──────────────────────
    // Length = bytes from Unit ID to end of PDU
    uint16_t mbap_length = resp_pdu_len;
    spi.tx_data[4] = (mbap_length >> 8) & 0xFF;
    spi.tx_data[5] =  mbap_length       & 0xFF;

    // Total response = 6 (MBAP) + PDU
    return 6 + resp_pdu_len;
}

// ════════════════════════════════════════════════════════════════════
//  MAIN
// ════════════════════════════════════════════════════════════════════
int main(void)
{
    // ── PHASE 1: Init SPI hardware ───────────────────────────────────
    SPI1_GPIO_Init();   // Configure PA5/PA6/PA7 as AF5, PB6/PA9 as output
    SPI1_Init();        // Configure SPI1: Master, Mode0, 8-bit, ~2.8MHz

    // ── PHASE 2: Reset W5500 ─────────────────────────────────────────
    w5500_hw_reset();   // Pull RST low 600μs, release, wait 200ms

    // ── PHASE 3: Verify SPI is working ───────────────────────────────
    // THIS IS YOUR FIRST DEBUG CHECKPOINT
    // If version != 0x04: check CS, SCK, MOSI, MISO wiring
    // Check SPI mode (CPOL/CPHA), check 3.3V power on W5500
    uint8_t version = w5500_get_version();
    if (version != 0x04) {
        // SPI not working — hang here, set breakpoint to debug
        dbg_spi_ok = 0;
        while (1);
    }
    dbg_spi_ok = 1;

    // ── PHASE 4: Configure network ───────────────────────────────────
    config_network();
    w5500_net_init(my_mac, my_ip, my_gateway, my_subnet);

    // ── PHASE 5: Wait for Ethernet link ──────────────────────────────
    // THIS IS YOUR SECOND DEBUG CHECKPOINT
    // If stuck here: check RJ45 cable, check Sn switch/router port
    while (!w5500_link_up()) {
        W5500_DELAY_MS(100);
    }
    dbg_link_ok = 1;

    // Now try: ping 192.168.1.100 from your PC
    // W5500 handles ARP + ICMP echo internally — you don't need to code it

    // ── PHASE 6: Open TCP server on port 502 ─────────────────────────
    w5500_tcp_open(MODBUS_SOCKET, MODBUS_PORT);
    w5500_tcp_listen(MODBUS_SOCKET);
    dbg_listen_ok = 1;

    // Now try: connect with Modbus Poll or  nc 192.168.1.100 502

    // ── PHASE 7: Main server loop ─────────────────────────────────────


    while (1)
    {
        // ── Simulate sensor data (replace with real ADC reads) ────────
        input_registers[0] = 2500;   // e.g. temperature × 10 = 25.00°C
        input_registers[1] = 600;    // e.g. humidity × 10 = 60.0%

        uint8_t status = w5500_socket_status(MODBUS_SOCKET);

        // ── Client connected — handle it ─────────────────────────────
        if (status == SOCK_ESTABLISHED)
        {
            dbg_connected = 1;

            uint16_t avail = w5500_tcp_available(MODBUS_SOCKET);
            if (avail > 0)
            {
                // Receive the Modbus TCP request
                uint16_t rx_len = w5500_tcp_recv(MODBUS_SOCKET , 100);

                // Process request and build response
                uint16_t tx_len = modbus_process(rx_len);

                // Send the response back
                if (tx_len > 0) {
                    w5500_tcp_send(MODBUS_SOCKET, tx_len);
                }
            }
        }

        // ── Client disconnected — restart listener ────────────────────
        else if (status == SOCK_CLOSE_WAIT || status == SOCK_CLOSED)
        {
            dbg_connected = 0;
            w5500_tcp_close(MODBUS_SOCKET);
            W5500_DELAY_MS(10);
            w5500_tcp_open(MODBUS_SOCKET, MODBUS_PORT);
            w5500_tcp_listen(MODBUS_SOCKET);
        }

        // ── Small yield ───────────────────────────────────────────────
        W5500_DELAY_MS(1);
    }
}
