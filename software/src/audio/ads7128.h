#ifndef ADS7128_H
#define ADS7128_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define ADS7128_BLOCK_SIZE_POWER 8
#define ADS7128_BLOCK_SIZE (1u << ADS7128_BLOCK_SIZE_POWER)
#define ADS7128_BLOCK_SIZE_BYTES (2 * ADS7128_BLOCK_SIZE)

#define ADS7128_BLOCK_COUNT_POWER 2
#define ADS7128_BLOCK_COUNT (1u << ADS7128_BLOCK_COUNT_POWER)

#define ADS7128_RAW_BUFFER_SIZE_POWER (ADS7128_BLOCK_SIZE_POWER + ADS7128_BLOCK_COUNT_POWER + 1)
#define ADS7128_RAW_BUFFER_SIZE (1u << ADS7128_RAW_BUFFER_SIZE_POWER)

extern uint8_t ads7128_sample_buffer[ADS7128_RAW_BUFFER_SIZE];

bool ads7128_init(void);

//ADC register operations
bool ads7128_write_register(uint8_t reg, uint8_t value);
bool ads7128_read_register(uint8_t reg, uint8_t *value);

bool ads7128_read_sample(uint16_t *sample, uint8_t *channel);
bool ads7128_read_samples(uint16_t *samples, uint8_t *channels, size_t count); //Experiment: see if we can read multiple samples at once w/ autonomous mode

volatile uint32_t ads7128_get_block_counter();
bool ads7128_start_sampling();

#endif