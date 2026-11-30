#ifndef SD_SPI_H
#define SD_SPI_H

#include <stdint.h>

#define SD_STATUS_UNINITIALIZED 1u
#define SD_STATUS_NO_CARD 2u

typedef enum {
    SD_OK = 0,
    SD_ERROR,
    SD_NOT_READY,
    SD_INVALID_ARGUMENT
} sd_result_t;

void sd_spi_reset(void);
uint8_t sd_spi_status(void);
uint8_t sd_spi_initialize(void);
sd_result_t sd_spi_read(uint8_t *buffer, uint32_t sector, unsigned count);
sd_result_t sd_spi_write(const uint8_t *buffer, uint32_t sector, unsigned count);
sd_result_t sd_spi_sync(void);
sd_result_t sd_spi_sector_count(uint32_t *count);

#endif
