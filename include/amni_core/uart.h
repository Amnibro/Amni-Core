#ifndef AMNI_CORE_UART_H
#define AMNI_CORE_UART_H
#include <stdint.h>
#define AMNI_UART_PORT_COM1 0x3F8u
#define AMNI_UART_PORT_COM2 0x2F8u
#define AMNI_UART_PORT_COM3 0x3E8u
#define AMNI_UART_PORT_COM4 0x2E8u
#define AMNI_UART_BASE_CLOCK 115200u
#define AMNI_UART_TX_RING 1024u
#define AMNI_UART_RX_RING 256u
#define AMNI_UART_PARITY_NONE 0u
#define AMNI_UART_PARITY_ODD  1u
#define AMNI_UART_PARITY_EVEN 2u
typedef struct{
    uint16_t port;
    uint32_t baud;
    uint8_t data_bits;
    uint8_t stop_bits;
    uint8_t parity;
    uint8_t initialized;
    uint8_t tx_ring[AMNI_UART_TX_RING];
    uint32_t tx_head;
    uint32_t tx_tail;
    uint8_t rx_ring[AMNI_UART_RX_RING];
    uint32_t rx_head;
    uint32_t rx_tail;
    uint64_t tx_bytes;
    uint64_t rx_bytes;
    uint64_t tx_dropped;
    uint64_t rx_dropped;
    uint64_t overruns;
}amni_uart_t;
void amni_uart_init(amni_uart_t* u, uint16_t port);
int amni_uart_set_baud(amni_uart_t* u, uint32_t baud);
int amni_uart_set_format(amni_uart_t* u, uint8_t data_bits, uint8_t stop_bits, uint8_t parity);
int amni_uart_tx_enqueue(amni_uart_t* u, uint8_t b);
uint32_t amni_uart_tx_write(amni_uart_t* u, const uint8_t* data, uint32_t n);
int amni_uart_rx_inject(amni_uart_t* u, uint8_t b);
int amni_uart_rx_dequeue(amni_uart_t* u, uint8_t* out);
uint32_t amni_uart_rx_read(amni_uart_t* u, uint8_t* out, uint32_t n);
uint32_t amni_uart_tx_drain(amni_uart_t* u, uint8_t* out, uint32_t max);
uint32_t amni_uart_tx_pending(const amni_uart_t* u);
uint32_t amni_uart_rx_pending(const amni_uart_t* u);
#endif
