#include "dht.h"

#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define DHT_GPIO GPIO_NUM_4
#define DHT_READ_INTERVAL_MS 2000

static const char *TAG = "dht11_app";

void app_main(void)
{
    const dht_sensor_t sensor = {
        .gpio_num = DHT_GPIO,
        .type = DHT_TYPE_DHT11,
    };

    ESP_ERROR_CHECK(dht_init(&sensor));
    ESP_LOGI(TAG, "DHT11 initialized on GPIO %d", DHT_GPIO);

    while (true) {
        float temperature_c = 0.0f;
        float humidity_percent = 0.0f;

        esp_err_t err = dht_read(&sensor, &temperature_c, &humidity_percent);
        if (err == ESP_OK) {
            ESP_LOGI(TAG, "Temperature: %.1f C | Humidity: %.1f %%", temperature_c, humidity_percent);
        } else {
            ESP_LOGW(TAG, "Failed to read DHT11: %s", esp_err_to_name(err));
        }

        vTaskDelay(pdMS_TO_TICKS(DHT_READ_INTERVAL_MS));
    }
}
