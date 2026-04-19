# DHT11 Communication — ESP-IDF

ESP-IDF project that reads temperature and humidity from a DHT11 sensor and logs the results over UART.

## Hardware

| DHT11 pin | ESP32 pin |
|-----------|-----------|
| VCC       | 3.3 V     |
| DATA      | GPIO 17   |
| GND       | GND       |

A 10 kΩ pull-up resistor between VCC and DATA is recommended.

## Project structure

```
dht11_communication/
├── main/
│   └── main.c               # App entry point — reads sensor every 2 s
└── components/
    └── dht11/
        ├── dht11.h          # Public API
        └── dht11.c          # Single-wire protocol implementation
```

## How it works

`main.c` calls `read_dht11()` in a loop with a 2-second delay. On success it logs humidity and temperature; on failure it logs an error.

The driver implements the DHT11 single-wire protocol via GPIO bit-banging:

1. Host pulls DATA low for 18 ms (start signal).
2. Sensor responds: ~80 µs low, then ~80 µs high.
3. Sensor transmits 40 bits — each bit begins with a 50 µs low pulse, followed by a high pulse whose duration encodes the bit value (~26 µs = `0`, ~70 µs = `1`).
4. The 40 bits are split into five bytes: humidity integer, humidity decimal, temperature integer, temperature decimal, checksum.
5. Checksum is verified: `(byte0 + byte1 + byte2 + byte3) & 0xFF == byte4`.

Reads are rate-limited to one every 2 seconds (hardware requirement). If called sooner, the cached result from the last successful read is returned.

## API

```c
#include "dht11.h"

dht_results_t result = read_dht11(GPIO_NUM_17);
if (result.status) {
    // result.humidity     — relative humidity in % (0–100)
    // result.temperature  — temperature in °C
}
```

### `dht_results_t`

| Field         | Type    | Description                              |
|---------------|---------|------------------------------------------|
| `humidity`    | `float` | Relative humidity in percent (0–100 %)   |
| `temperature` | `float` | Temperature in degrees Celsius           |
| `status`      | `bool`  | `true` if the read succeeded             |

## Build & flash

Requires ESP-IDF v5.x.

```bash
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```
