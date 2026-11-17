// Low-level SPI transport: GPIO + peripheral setup and byte transfer. Knows
// nothing about any specific sensor/device -- that's imu.c's job.
#pragma once
#include <stdint.h>

typedef enum {
    SPI_BUS_1, // PA4(CS)/PA5(SCK)/PA6(MISO)/PA7(MOSI), APB2
    SPI_BUS_2, // PB12(CS)/PB13(SCK)/PB14(MISO)/PB15(MOSI), APB1
} spi_bus_t;

typedef struct {
    uint32_t baud_hz;
    uint8_t  cpol;      // clock polarity: 0 = idle low, 1 = idle high
    uint8_t  cpha;      // clock phase: 0 = sample on first edge, 1 = sample on second edge
    uint8_t  lsb_first; // 0 = MSB first, 1 = LSB first
} spi_config_t;

void spi_init(spi_bus_t bus, const spi_config_t *cfg);
void spi_transfer(spi_bus_t bus, const uint8_t *tx, uint8_t *rx, uint32_t len); // blocking, full-duplex, CS held low for the whole call; tx or rx may be NULL
void spi_write(spi_bus_t bus, const uint8_t *tx, uint32_t len);
void spi_read(spi_bus_t bus, uint8_t *rx, uint32_t len);

// SPI1 only (DMA2 Stream2/Stream3 are wired to SPI1_RX/SPI1_TX, not SPI2) --
// full-duplex, CS held low for the whole call, same as spi_transfer(), but
// blocks the calling task on a semaphore instead of busy-polling SPI->SR,
// freeing the core for other tasks while the bytes are clocked across the
// wire. Unlike spi_transfer(), tx and rx must both be non-NULL (len bytes
// each) -- there's no NULL dummy-fill path, since this exists only to
// serve imu.c's per-sample read. spi_init(SPI_BUS_1, ...) must already
// have run.
void spi1_transfer_dma(const uint8_t *tx, uint8_t *rx, uint32_t len);

// Cycles the calling task spent blocked inside spi1_transfer_dma()'s
// os_sem_take() on the most recent call -- the window freed up for other
// tasks instead of spin-polling. Set each call, so only meaningful read
// right after a spi1_transfer_dma() (direct or via platform_read()).
extern volatile uint32_t g_spi1_dma_wait_cycles;

// For bring-up: with MOSI jumpered straight to MISO, whatever this sends
// must come back unchanged. Call from GDB (e.g. `call spi_loopback_byte(0, 0xA5)`)
// -- bus must already be spi_init()'d.
uint8_t spi_loopback_byte(spi_bus_t bus, uint8_t tx);
