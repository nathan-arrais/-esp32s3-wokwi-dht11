#include "dht.h"

#include "esp_check.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define DHT11_START_SIGNAL_MS 20
#define DHT22_START_SIGNAL_MS 2
#define DHT_RELEASE_US 40
#define DHT_RESPONSE_TIMEOUT_US 120
#define DHT_BIT_TIMEOUT_US 120
#define DHT_ONE_THRESHOLD_US 40

static const char *TAG = "dht";

static esp_err_t dht_validate_sensor(const dht_sensor_t *sensor)
{
    if (sensor == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (sensor->type != DHT_TYPE_DHT11 && sensor->type != DHT_TYPE_DHT22) {
        return ESP_ERR_NOT_SUPPORTED;
    }

    if (!GPIO_IS_VALID_GPIO(sensor->gpio_num)) {
        return ESP_ERR_INVALID_ARG;
    }

    return ESP_OK;
}

static esp_err_t dht_wait_for_level(gpio_num_t gpio_num, int expected_level, uint32_t timeout_us)
{
    int64_t deadline = esp_timer_get_time() + timeout_us;
    while (gpio_get_level(gpio_num) != expected_level) {
        if (esp_timer_get_time() >= deadline) {
            return ESP_ERR_TIMEOUT;
        }
    }

    return ESP_OK;
}

static esp_err_t dht_prepare_line(gpio_num_t gpio_num)
{
    ESP_RETURN_ON_ERROR(gpio_reset_pin(gpio_num), TAG, "gpio_reset_pin failed");
    ESP_RETURN_ON_ERROR(gpio_set_pull_mode(gpio_num, GPIO_PULLUP_ONLY), TAG, "gpio_set_pull_mode failed");
    ESP_RETURN_ON_ERROR(gpio_set_direction(gpio_num, GPIO_MODE_INPUT_OUTPUT_OD), TAG, "gpio_set_direction failed");
    ESP_RETURN_ON_ERROR(gpio_set_level(gpio_num, 1), TAG, "gpio_set_level failed");

    return ESP_OK;
}

esp_err_t dht_init(const dht_sensor_t *sensor)
{
    esp_err_t err = dht_validate_sensor(sensor);
    if (err != ESP_OK) {
        return err;
    }

    return dht_prepare_line(sensor->gpio_num);
}

esp_err_t dht_read(const dht_sensor_t *sensor, float *temperature_c, float *humidity_percent)
{
    uint8_t data[5] = {0};
    esp_err_t err = dht_validate_sensor(sensor);
    if (err != ESP_OK || temperature_c == NULL || humidity_percent == NULL) {
        return err == ESP_OK ? ESP_ERR_INVALID_ARG : err;
    }
    const TickType_t start_signal_ticks =
        pdMS_TO_TICKS(sensor->type == DHT_TYPE_DHT11 ? DHT11_START_SIGNAL_MS : DHT22_START_SIGNAL_MS);

    ESP_RETURN_ON_ERROR(dht_prepare_line(sensor->gpio_num), TAG, "line preparation failed");

    gpio_set_level(sensor->gpio_num, 0);
    vTaskDelay(start_signal_ticks);
    gpio_set_level(sensor->gpio_num, 1);
    esp_rom_delay_us(DHT_RELEASE_US);
    ESP_RETURN_ON_ERROR(gpio_set_direction(sensor->gpio_num, GPIO_MODE_INPUT), TAG, "gpio_set_direction input failed");
    ESP_RETURN_ON_ERROR(gpio_set_pull_mode(sensor->gpio_num, GPIO_PULLUP_ONLY), TAG, "gpio_set_pull_mode input failed");

    ESP_RETURN_ON_ERROR(dht_wait_for_level(sensor->gpio_num, 0, DHT_RESPONSE_TIMEOUT_US), TAG, "sensor response low timeout");
    ESP_RETURN_ON_ERROR(dht_wait_for_level(sensor->gpio_num, 1, DHT_RESPONSE_TIMEOUT_US), TAG, "sensor response high timeout");
    ESP_RETURN_ON_ERROR(dht_wait_for_level(sensor->gpio_num, 0, DHT_RESPONSE_TIMEOUT_US), TAG, "sensor handshake timeout");

    for (int i = 0; i < 40; ++i) {
        int64_t pulse_start = 0;
        int64_t pulse_width = 0;

        ESP_RETURN_ON_ERROR(dht_wait_for_level(sensor->gpio_num, 1, DHT_BIT_TIMEOUT_US), TAG, "bit %d start timeout", i);
        pulse_start = esp_timer_get_time();
        ESP_RETURN_ON_ERROR(dht_wait_for_level(sensor->gpio_num, 0, DHT_BIT_TIMEOUT_US), TAG, "bit %d end timeout", i);
        pulse_width = esp_timer_get_time() - pulse_start;

        data[i / 8] <<= 1;
        if (pulse_width > DHT_ONE_THRESHOLD_US) {
            data[i / 8] |= 1;
        }
    }

    if (((uint8_t) (data[0] + data[1] + data[2] + data[3])) != data[4]) {
        return ESP_ERR_INVALID_CRC;
    }

    if (sensor->type == DHT_TYPE_DHT11) {
        *humidity_percent = data[0] + (data[1] / 10.0f);
        *temperature_c = data[2] + (data[3] / 10.0f);
        return ESP_OK;
    }

    uint16_t raw_humidity = ((uint16_t) data[0] << 8) | data[1];
    uint16_t raw_temperature = ((uint16_t) data[2] << 8) | data[3];

    *humidity_percent = raw_humidity / 10.0f;
    *temperature_c = (raw_temperature & 0x7FFF) / 10.0f;
    if ((raw_temperature & 0x8000) != 0) {
        *temperature_c = -*temperature_c;
    }

    return ESP_OK;
}
