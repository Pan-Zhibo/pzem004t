#include "pzem004t.h"
#include "driver/uart.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "PZEM";

// CRC16
static uint16_t crc16(uint8_t *data, uint16_t len) {
    uint16_t crc = 0xFFFF;
    for (int i = 0; i < len; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 1) {
                crc >>= 1;
                crc ^= 0xA001;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

void pzem_init(pzem_t *dev, uart_port_t uart_num, int tx_pin, int rx_pin) {
    dev->uart_num = uart_num;
    dev->addr = 0x01;

    uart_config_t uart_config = {
        .baud_rate = 9600,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE
    };

    uart_param_config(uart_num, &uart_config);
    uart_set_pin(uart_num, tx_pin, rx_pin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    uart_driver_install(uart_num, 256, 256, 0, NULL, 0);
}

// 读寄存器
static bool pzem_read_reg(pzem_t *dev, uint16_t reg, uint16_t num, uint8_t *resp) {
    uint8_t frame[8];

    frame[0] = dev->addr;
    frame[1] = 0x04;
    frame[2] = reg >> 8;
    frame[3] = reg & 0xFF;
    frame[4] = num >> 8;
    frame[5] = num & 0xFF;

    uint16_t crc = crc16(frame, 6);
    frame[6] = crc & 0xFF;
    frame[7] = crc >> 8;

    uart_flush(dev->uart_num);
    uart_write_bytes(dev->uart_num, (const char *)frame, 8);

    int len = uart_read_bytes(dev->uart_num, resp, 25, pdMS_TO_TICKS(200));

    if (len < 7) {
        ESP_LOGE(TAG, "Read timeout");
        return false;
    }

    // CRC校验
    uint16_t crc_calc = crc16(resp, len - 2);
    uint16_t crc_recv = resp[len - 2] | (resp[len - 1] << 8);

    if (crc_calc != crc_recv) {
        ESP_LOGE(TAG, "CRC error");
        return false;
    }

    return true;
}

bool pzem_read_data(pzem_t *dev, pzem_data_t *data) {
    uint8_t resp[25];

    // 电压
    if (!pzem_read_reg(dev, 0x0000, 1, resp)) return false;
    data->voltage = ((resp[3] << 8) | resp[4]) / 10.0;

    // 电流
    if (!pzem_read_reg(dev, 0x0001, 2, resp)) return false;
    uint32_t current_raw = ((uint32_t)resp[5] << 24) |
                           ((uint32_t)resp[6] << 16) |
                           ((uint32_t)resp[3] << 8) |
                           resp[4];
    data->current = current_raw / 1000.0;

    // 功率
    if (!pzem_read_reg(dev, 0x0003, 2, resp)) return false;
    uint32_t power_raw = ((uint32_t)resp[5] << 24) |
                         ((uint32_t)resp[6] << 16) |
                         ((uint32_t)resp[3] << 8) |
                         resp[4];
    data->power = power_raw / 10.0;

    // 电能
    if (!pzem_read_reg(dev, 0x0005, 2, resp)) return false;
    uint32_t energy_raw = ((uint32_t)resp[5] << 24) |
                          ((uint32_t)resp[6] << 16) |
                          ((uint32_t)resp[3] << 8) |
                          resp[4];
    data->energy = energy_raw;

    return true;
}