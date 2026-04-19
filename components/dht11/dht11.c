/**
 * @file dht11.c
 * @brief DHT11 driver implementation — single-wire protocol via GPIO bit-banging.
 *
 * Protocol summary (from DHT11 datasheet):
 *  1. Host pulls data line low for ≥18 ms  (start signal).
 *  2. Host releases line; sensor pulls low for ~80 µs, then high for ~80 µs.
 *  3. Sensor transmits 40 bits: 8-bit humidity integer, 8-bit humidity decimal,
 *     8-bit temperature integer, 8-bit temperature decimal, 8-bit checksum.
 *  4. Each bit starts with a 50 µs low pulse. A following high pulse of ~26 µs
 *     encodes '0'; a high pulse of ~70 µs encodes '1'.
 *  5. Checksum = (byte0 + byte1 + byte2 + byte3) & 0xFF.
 */

#include <stdint.h>
#include "dht11.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_log.h"

static const char *TAG = "DHT11";

#define DHT_TIME 2000000 // 2 s minimum between consecutive reads

/**
 * @brief Busy-wait until a GPIO reaches @p level_waiting or the timeout expires.
 *
 * @param gpio_num      GPIO to monitor.
 * @param level_waiting Target logic level (0 or 1).
 * @param timeout_us    Maximum wait time in microseconds.
 * @return 1 if the target level was reached, 0 if timed out.
 */
static int wait_a_level_toggle_on_gpio(gpio_num_t gpio_num, int level_waiting, int timeout_us)
{

    int64_t timer_start = esp_timer_get_time();
    int status = 1;
    while (gpio_get_level(gpio_num) != level_waiting)
    {
        if ((esp_timer_get_time() - timer_start) > timeout_us)
        {
            status = 0;
            break;
        }
    }

    return status;
}

/* See dht11.h for the full API documentation of read_dht11(). */
dht_results_t read_dht11(gpio_num_t dht_pin)
{

    dht_results_t results = {
        .humidity = 0.0,
        .temperature = 0.0,
        .status = 0,
    };

    static int64_t last_call_time = 0;
    static dht_results_t last_results = {0};

    if (esp_timer_get_time() - last_call_time < DHT_TIME)
    {
        return last_results;
    }

    gpio_set_direction(dht_pin, GPIO_MODE_OUTPUT);
    gpio_set_level(dht_pin, 0);
    vTaskDelay(pdMS_TO_TICKS(18));
    gpio_set_direction(dht_pin, GPIO_MODE_INPUT);
    esp_rom_delay_us(20);

    int status = wait_a_level_toggle_on_gpio(dht_pin, 0, 30);

    if (!status)
    {
        ESP_LOGE(TAG, "No response from DHT11");

        return results;
    }

    status = wait_a_level_toggle_on_gpio(dht_pin, 1, 100);

    if (!status)
    {
        ESP_LOGE(TAG, "Incomplete response");

        return results;
    }

    status = wait_a_level_toggle_on_gpio(dht_pin, 0, 100);

    if (!status)
    {
        ESP_LOGE(TAG, "No start of message");
        return results;
    }

    // start of message reception
    uint8_t msg[5] = {0};
    for (int i = 0; i < 40; i++)
    {
        // ensure line is low before sampling the bit
        status = wait_a_level_toggle_on_gpio(dht_pin, 0, 50); // 40+50 > 70
        if (!status)
        {
            ESP_LOGE(TAG, "Unexpected end of message");
            return results;
        }

        status = wait_a_level_toggle_on_gpio(dht_pin, 1, 55);
        if (!status)
        {
            ESP_LOGE(TAG, "Timeout while receiving message bits");
            return results;
        }

        esp_rom_delay_us(40);
        int bit = gpio_get_level(dht_pin);

        msg[i / 8] = msg[i / 8] << 1;
        msg[i / 8] = msg[i / 8] | bit;
        
    }

    // checksum verification
    uint16_t msg_sum = (msg[0] + msg[1] + msg[2] + msg[3]);
    uint8_t trunc_msg_sum = msg_sum & 0xFF;
    if (trunc_msg_sum != msg[4])
    {
        
        ESP_LOGE(TAG, "Checksum verification failed:");
        ESP_LOGE(TAG, "msg: %d %d %d %d %d", msg[0], msg[1], msg[2], msg[3], msg[4]);
        ESP_LOGE(TAG, "msg_sum = %d; truncated_msg_sum = %d; received_checksum = %d;", msg_sum, trunc_msg_sum, msg[4]);


        return results;
    }

    results.humidity = msg[0] + (msg[1] / 10.0);
    results.temperature = msg[2] + (msg[3] / 10.0);
    results.status = 1;

    last_call_time = esp_timer_get_time();
    last_results = results;
    return results;
}
