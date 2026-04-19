/**
 * @file main.c
 * @brief Application entry point — reads DHT11 sensor every 2 seconds and logs results.
 *
 * Wiring: DHT11 data pin → GPIO 17.
 */

#include "dht11.h"
#include <stdio.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define dht_pin GPIO_NUM_17
static const char *TAG = "MAIN";

void app_main()
{

    while (1)
    {
        dht_results_t dht_results = read_dht11(dht_pin);
        if (dht_results.status)
        {
            ESP_LOGI(TAG, "Humidity : %f%%", dht_results.humidity);
            ESP_LOGI(TAG, "Temperature : %f°C", dht_results.temperature);
        }
        else
        {
            ESP_LOGI(TAG, "Read failed!");
        }
        vTaskDelay(pdMS_TO_TICKS(2000));
    }

    return;
}