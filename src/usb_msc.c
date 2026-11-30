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
#include <string.h>
#include "tusb.h"
#include "sd_spi.h"
#include "activity_led.h"

static bool ready;
static bool ejected;
static uint32_t sectors;
static uint8_t partial_sector[512];


void tud_umount_cb(void) {
    ejected = false;
}

bool msc_set_ready(bool enabled) {
    ready = false;
    ejected = false;
    sectors = 0;
    if (enabled && sd_spi_sector_count(&sectors) == SD_OK && sectors) {
        ready = true;
    }
    return ready;
}

void tud_msc_inquiry_cb(uint8_t lun, uint8_t vendor_id[8],
                        uint8_t product_id[16], uint8_t product_rev[4]) {
    (void)lun;
    memcpy(vendor_id, "PicoSD  ", 8);
    memcpy(product_id, "SD Card Reader  ", 16);
    memcpy(product_rev, "1.0 ", 4);
}

bool tud_msc_test_unit_ready_cb(uint8_t lun) {
    if (lun == 0 && ready && !ejected && sd_spi_status() == 0) return true;
    tud_msc_set_sense(lun, SCSI_SENSE_NOT_READY, 0x3a, 0x00);
    return false;
}

void tud_msc_capacity_cb(uint8_t lun, uint32_t *block_count, uint16_t *block_size) {
    (void)lun;
    *block_count = ready && !ejected && sd_spi_status() == 0 ? sectors : 0;
    *block_size = 512;
}

bool tud_msc_start_stop_cb(uint8_t lun, uint8_t power_condition,
                           bool start, bool load_eject) {
    (void)lun; (void)power_condition;
    if (load_eject) {
        if (!start && sd_spi_sync() != SD_OK) return false;
        ejected = !start;
    }
    return true;
}

bool tud_msc_is_writable_cb(uint8_t lun) {
    return lun == 0 && ready && !ejected && sd_spi_status() == 0;
}

static int32_t io_error(uint8_t lun, bool write) {
    msc_set_ready(false);
    sd_spi_reset();
    tud_msc_set_sense(lun, SCSI_SENSE_MEDIUM_ERROR,
                      write ? 0x0c : 0x11, 0x00);
    return -1;
}

int32_t tud_msc_read10_cb(uint8_t lun, uint32_t lba, uint32_t offset,
                          void *buffer, uint32_t size) {
    if (lun != 0 || !ready || ejected || lba >= sectors ||
        offset > 512 || size > 512 - offset) return -1;
    if (sd_spi_read(partial_sector, lba, 1) != SD_OK) return io_error(lun, false);
    activity_led_access();
    memcpy(buffer, partial_sector + offset, size);
    return (int32_t)size;
}

int32_t tud_msc_write10_cb(uint8_t lun, uint32_t lba, uint32_t offset,
                           uint8_t *buffer, uint32_t size) {
    if (lun != 0 || !ready || ejected || lba >= sectors ||
        offset > 512 || size > 512 - offset) return -1;
    if (offset == 0 && size == 512) {
        if (sd_spi_write(buffer, lba, 1) != SD_OK) return io_error(lun, true);
    } else {
        if (sd_spi_read(partial_sector, lba, 1) != SD_OK) return io_error(lun, true);
        memcpy(partial_sector + offset, buffer, size);
        if (sd_spi_write(partial_sector, lba, 1) != SD_OK) return io_error(lun, true);
    }
    activity_led_access();
    return (int32_t)size;
}

int32_t tud_msc_scsi_cb(uint8_t lun, const uint8_t command[16],
                        void *buffer, uint16_t size) {
    (void)buffer; (void)size;
    /* Writes already wait for the SD card, so VERIFY and CACHE SYNC need no data. */
    if (command[0] == 0x2f && !(command[1] & 0x02)) return 0;
    if (command[0] == 0x35 && sd_spi_sync() == SD_OK) return 0;
    tud_msc_set_sense(lun, SCSI_SENSE_ILLEGAL_REQUEST, 0x20, 0x00);
    return -1;
}
