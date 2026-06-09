#include <string.h>
#include "amni_core/uart.h"
static uint32_t tx_count(const amni_uart_t* u){return (u->tx_head-u->tx_tail)&(AMNI_UART_TX_RING-1u);}
static uint32_t rx_count(const amni_uart_t* u){return (u->rx_head-u->rx_tail)&(AMNI_UART_RX_RING-1u);}
void amni_uart_init(amni_uart_t* u, uint16_t port){
    if(!u)return;
    memset(u,0,sizeof(*u));
    u->port=port;
    u->baud=115200u;
    u->data_bits=8u;
    u->stop_bits=1u;
    u->parity=AMNI_UART_PARITY_NONE;
    u->initialized=1u;
}
int amni_uart_set_baud(amni_uart_t* u, uint32_t baud){
    if(!u||!u->initialized||baud==0u||baud>AMNI_UART_BASE_CLOCK)return 0;
    if((AMNI_UART_BASE_CLOCK%baud)!=0u&&baud!=110u&&baud!=300u&&baud!=600u&&baud!=1200u&&baud!=2400u&&baud!=4800u&&baud!=9600u&&baud!=19200u&&baud!=38400u&&baud!=57600u&&baud!=115200u)return 0;
    u->baud=baud;
    return 1;
}
int amni_uart_set_format(amni_uart_t* u, uint8_t data_bits, uint8_t stop_bits, uint8_t parity){
    if(!u||!u->initialized)return 0;
    if(data_bits<5u||data_bits>8u)return 0;
    if(stop_bits<1u||stop_bits>2u)return 0;
    if(parity>AMNI_UART_PARITY_EVEN)return 0;
    u->data_bits=data_bits;
    u->stop_bits=stop_bits;
    u->parity=parity;
    return 1;
}
int amni_uart_tx_enqueue(amni_uart_t* u, uint8_t b){
    if(!u||!u->initialized)return 0;
    uint32_t next=(u->tx_head+1u)&(AMNI_UART_TX_RING-1u);
    if(next==u->tx_tail){u->tx_dropped++;return 0;}
    u->tx_ring[u->tx_head]=b;
    u->tx_head=next;
    return 1;
}
uint32_t amni_uart_tx_write(amni_uart_t* u, const uint8_t* data, uint32_t n){
    if(!u||!data)return 0u;
    uint32_t w=0u;
    for(;w<n;w++)if(!amni_uart_tx_enqueue(u,data[w]))break;
    return w;
}
int amni_uart_rx_inject(amni_uart_t* u, uint8_t b){
    if(!u||!u->initialized)return 0;
    uint32_t next=(u->rx_head+1u)&(AMNI_UART_RX_RING-1u);
    if(next==u->rx_tail){u->rx_dropped++;u->overruns++;return 0;}
    u->rx_ring[u->rx_head]=b;
    u->rx_head=next;
    return 1;
}
int amni_uart_rx_dequeue(amni_uart_t* u, uint8_t* out){
    if(!u||!out||u->rx_head==u->rx_tail)return 0;
    *out=u->rx_ring[u->rx_tail];
    u->rx_tail=(u->rx_tail+1u)&(AMNI_UART_RX_RING-1u);
    u->rx_bytes++;
    return 1;
}
uint32_t amni_uart_rx_read(amni_uart_t* u, uint8_t* out, uint32_t n){
    if(!u||!out)return 0u;
    uint32_t r=0u;
    for(;r<n;r++)if(!amni_uart_rx_dequeue(u,&out[r]))break;
    return r;
}
uint32_t amni_uart_tx_drain(amni_uart_t* u, uint8_t* out, uint32_t max){
    if(!u)return 0u;
    uint32_t d=0u;
    while(d<max&&u->tx_head!=u->tx_tail){
        if(out)out[d]=u->tx_ring[u->tx_tail];
        u->tx_tail=(u->tx_tail+1u)&(AMNI_UART_TX_RING-1u);
        u->tx_bytes++;
        d++;
    }
    return d;
}
uint32_t amni_uart_tx_pending(const amni_uart_t* u){return u?tx_count(u):0u;}
uint32_t amni_uart_rx_pending(const amni_uart_t* u){return u?rx_count(u):0u;}
