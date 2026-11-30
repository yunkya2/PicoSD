#include <stdbool.h>
#include <stdint.h>
#include "pico/stdlib.h"
#include "activity_led.h"

#if defined(CYW43_WL_GPIO_LED_PIN)
#include "pico/cyw43_arch.h"
#endif

#define LED_INTERVAL_MS 50u
#define ACTIVITY_TIMEOUT_MS 150u

static bool led_available;
static bool led_on;
static bool activity_seen;
static uint32_t last_access_ms;
static uint32_t last_change_ms;

static uint32_t now_ms(void) {
    return to_ms_since_boot(get_absolute_time());
}

static void set_led(bool on) {
#if defined(CYW43_WL_GPIO_LED_PIN)
    cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, on);
#elif defined(PICO_DEFAULT_LED_PIN)
    gpio_put(PICO_DEFAULT_LED_PIN, on);
#endif
    led_on = on;
    last_change_ms = now_ms();
}

void activity_led_init(void) {
#if defined(CYW43_WL_GPIO_LED_PIN)
    led_available = cyw43_arch_init() == 0;
#elif defined(PICO_DEFAULT_LED_PIN)
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
    led_available = true;
#endif
    if (led_available) set_led(false);
}

void activity_led_access(void) {
    if (!led_available) return;
    last_access_ms = now_ms();
    if (!activity_seen) {
        activity_seen = true;
        set_led(true);
        return;
    }
    if (!led_on &&
        (uint32_t)(last_access_ms - last_change_ms) >= LED_INTERVAL_MS) {
        set_led(true);
    }
}

void activity_led_task(void) {
    if (!activity_seen) return;
    uint32_t now = now_ms();
    if ((uint32_t)(now - last_access_ms) >= ACTIVITY_TIMEOUT_MS) {
        activity_seen = false;
        if (led_on) set_led(false);
    } else if (led_on &&
               (uint32_t)(now - last_change_ms) >= LED_INTERVAL_MS) {
        set_led(false);
    }
}
