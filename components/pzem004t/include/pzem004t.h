#ifndef __PZEM004T_H__
#define __PZEM004T_H__

#include "driver/uart.h"
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uart_port_t uart_num;
    uint8_t addr;
} pzem_t;

typedef struct {
    float voltage;
    float current;
    float power;
    float energy;
} pzem_data_t;

void pzem_init(pzem_t *dev, uart_port_t uart_num, int tx_pin, int rx_pin);
bool pzem_read_data(pzem_t *dev, pzem_data_t *data);

#endif