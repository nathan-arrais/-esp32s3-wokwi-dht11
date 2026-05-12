#pragma once

#include "driver/gpio.h"
#include "esp_err.h"

typedef enum {
    DHT_TYPE_DHT11 = 0,
    DHT_TYPE_DHT22,
} dht_sensor_type_t;

typedef struct {
    gpio_num_t gpio_num;
    dht_sensor_type_t type;
} dht_sensor_t;

esp_err_t dht_init(const dht_sensor_t *sensor);
esp_err_t dht_read(const dht_sensor_t *sensor, float *temperature_c, float *humidity_percent);
