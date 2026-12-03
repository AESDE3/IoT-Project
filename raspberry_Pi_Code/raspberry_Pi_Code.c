#include "FreeRTOS.h"
#include "task.h"
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"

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
    xTaskCreate(blink_task, "blink", 512, NULL, 1, NULL);
    vTaskStartScheduler();
    while (true) {}
}