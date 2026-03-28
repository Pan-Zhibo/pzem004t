#include <stdio.h>
#include "pzem004t.h"

void app_main(void)
{
    pzem_t pzem;
    pzem_data_t data;

    pzem_init(&pzem, UART_NUM_1, 17, 16);

    while (1) {
        if (pzem_read_data(&pzem, &data)) {
            printf("Voltage: %.2f V\n", data.voltage);
            printf("Current: %.2f A\n", data.current);
            printf("Power: %.2f W\n", data.power);
            printf("Energy: %.2f Wh\n", data.energy);
        } else {
            printf("Failed to read PZEM data\n");
        }
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}


