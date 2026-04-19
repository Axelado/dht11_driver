#ifndef DHT11_H
#define DHT11_H

/**
 * @file dht11.h
 * @brief DHT11 temperature and humidity sensor driver for ESP-IDF.
 *
 * Implements the DHT11 single-wire protocol via GPIO bit-banging.
 * Minimum 2 seconds must elapse between consecutive reads.
 */

#include <stdbool.h>
#include "driver/gpio.h"

/**
 * @brief Result of a DHT11 sensor read.
 *
 * @param humidity    Relative humidity in percent (0–100 %).
 * @param temperature Ambient temperature in degrees Celsius.
 * @param status      true if the read succeeded and data is valid, false otherwise.
 */
typedef struct
{
    float humidity;
    float temperature;
    bool status;
} dht_results_t;

/**
 * @brief Read temperature and humidity from a DHT11 sensor.
 *
 * Drives the one-wire protocol (start pulse, sensor response, 40-bit payload)
 * and validates the checksum. If called within 2 seconds of the previous
 * successful call, returns the cached result immediately.
 *
 * @param pin GPIO number the DHT11 data line is connected to.
 * @return dht_results_t  Sensor data. Check @c status before using the values.
 */
dht_results_t read_dht11(gpio_num_t pin);

#endif