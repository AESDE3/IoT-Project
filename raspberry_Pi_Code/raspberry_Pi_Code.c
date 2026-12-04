#include "FreeRTOS.h"
#include "task.h"
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"


// Define Trig and Echo pin:
#define ECHO_PIN 2
#define TRIG_PIN 3

// Define variables:

static int64_t measure_us(void) {
    absolute_time_t t0 = get_absolute_time();
    while (!gpio_get(ECHO_PIN)) {
        if (absolute_time_diff_us(t0, get_absolute_time()) > 30000) return -1; // never went high
    }
    absolute_time_t start = get_absolute_time();
    while (gpio_get(ECHO_PIN)) {
        if (absolute_time_diff_us(start, get_absolute_time()) > 30000) return -2; // never went low
    }
    return absolute_time_diff_us(start, get_absolute_time());
}


void ultrasonic_task(void *params) {
    sleep_ms(50);   // give the sensor time to start up
    gpio_init(TRIG_PIN);
    gpio_set_dir(TRIG_PIN, GPIO_OUT);

    gpio_init(ECHO_PIN);
    gpio_set_dir(ECHO_PIN, GPIO_IN);

    while(1){
  // Clear the trigPin by setting it LOW:
        gpio_put(TRIG_PIN, 0);
        sleep_us(2);
        gpio_put(TRIG_PIN, 1);
        sleep_us(10);
        gpio_put(TRIG_PIN, 0);

        // Measure how long Echo stays high
        int64_t duration = measure_us();
        if (duration < 0) {
            printf("Error %d (no valid echo)\n", (int)duration);
        } else {
            printf("Pulse: %lld us, distance: %.1f cm\n", duration, duration / 58.0);
        }
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}


static void blink_task(void *params) {
    if (cyw43_arch_init()) {
        vTaskDelete(NULL);
    }
    while (true) {
        cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(500));
        cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 0);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

int main(void) {
    stdio_init_all();
    TaskHandle_t blinkHandle, distanceHandle;
    xTaskCreate(blink_task, "blink", 512, NULL, 1, &blinkHandle);
    xTaskCreate(ultrasonic_task, "distance", 512, NULL, 1, &distanceHandle);
    vTaskCoreAffinitySet(blinkHandle, 1 << 0);      // core 0 only
    vTaskCoreAffinitySet(distanceHandle, 1 << 1);   // core 1 only
    vTaskStartScheduler();
    while (true) {}
}