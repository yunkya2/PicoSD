/*
 * Copyright (c) 2026 Yuichi Nakamura (@yunkya2)
 *
 * The MIT License (MIT)
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "pico/stdlib.h"
#include "tusb.h"
#include "sd_spi.h"
#include "activity_led.h"

#define CARD_DETECT_PIN 27
#define DEBOUNCE_MS 25
#define RETRY_MS 2000

bool msc_set_ready(bool enabled);

static bool card_inserted(void) {
    return gpio_get(CARD_DETECT_PIN) == 0;
}

static void refresh_usb(void) {
    if (!tud_mounted()) return;
    tud_disconnect();
    sleep_ms(250);
    tud_connect();
}

static bool start_card(void) {
    if (sd_spi_initialize() != 0) {
        printf("SD initialization failed\r\n");
        return false;
    }
    if (!msc_set_ready(true)) {
        sd_spi_reset();
        printf("SD capacity unavailable\r\n");
        return false;
    }
    printf("SD ready; USB MSC enabled\r\n");
    return true;
}

int main(void) {
    stdio_init_all();
    activity_led_init();
    gpio_init(CARD_DETECT_PIN);
    gpio_set_dir(CARD_DETECT_PIN, GPIO_IN);
    gpio_pull_up(CARD_DETECT_PIN);

    bool stable_inserted = card_inserted();
    bool candidate = stable_inserted;
    uint32_t changed_ms = to_ms_since_boot(get_absolute_time());
    uint32_t next_retry_ms = 0;
    bool medium_ready = false;

    /* Prepare the card before USB enumeration when it is already inserted. */
    if (stable_inserted) {
        medium_ready = start_card();
        if (!medium_ready) next_retry_ms = to_ms_since_boot(get_absolute_time()) + RETRY_MS;
    } else {
        printf("SD card absent\r\n");
    }
    tusb_init(0, NULL);

    while (true) {
        tud_task();
        activity_led_task();
        uint32_t now_ms = to_ms_since_boot(get_absolute_time());
        bool sample = card_inserted();
        if (sample != candidate) {
            candidate = sample;
            changed_ms = now_ms;
        }
        if (candidate != stable_inserted && now_ms - changed_ms >= DEBOUNCE_MS) {
            stable_inserted = candidate;
            if (stable_inserted) {
                printf("SD card inserted\r\n");
                next_retry_ms = 0;
            } else {
                msc_set_ready(false);
                sd_spi_reset();
                medium_ready = false;
                printf("SD card removed\r\n");
                refresh_usb();
            }
        }

        if (medium_ready && sd_spi_status() != 0) {
            msc_set_ready(false);
            sd_spi_reset();
            medium_ready = false;
        }
        if (stable_inserted && !medium_ready &&
            (int32_t)(now_ms - next_retry_ms) >= 0) {
            medium_ready = start_card();
            if (medium_ready) {
                refresh_usb();
            } else {
                next_retry_ms = to_ms_since_boot(get_absolute_time()) + RETRY_MS;
            }
        }
        tight_loop_contents();
    }
}
