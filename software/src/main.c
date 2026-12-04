#include <stdio.h>

#include "pico/stdlib.h"
#include "hardware/i2c.h"

#include "uart/uart.h"

#include "audio/codec.h"
#include "audio/pcm5122.h"
#include "audio/ads7128.h"

#include "fft/fft.h"

#include "display/display.h"

#define I2C_SDA_PIN 10
#define I2C_SCL_PIN 11

#define I2C_INST i2c1

int main() {

    init_uart();
    init_uart_irq();
    setbuf(stdout, NULL);

    start_display();

    sleep_ms(1000);

    if (codec_init()) {
        printf("Audio hardware successfully initialized!\n");
    } else {
        printf("Error initializing audio hardware!\n");
        return 1; //we don't want to test dma just get out
    }

    //Initialize DMA for ADC
    if (!ads7128_start_sampling()) {
        printf("ADC DMA initialization failed\n");
        return 1;
    }

    static uint16_t samples[FFT_SIZE];          // whatever fft_compute_bars expects

    uint32_t blocks_seen = 0;

    while (1)
    {
        uint32_t done;
        while ((done = ads7128_get_block_counter()) == blocks_seen)
        {
            tight_loop_contents();
        }

        // Display/FFT only needs the newest data. Skip anything older.
        blocks_seen = done;
        uint32_t newest = done - 1; // last fully written block

        const uint8_t *raw = &ads7128_sample_buffer[(newest % ADS7128_BLOCK_COUNT) * ADS7128_BLOCK_SIZE_BYTES];
        for (size_t i = 0; i < ADS7128_BLOCK_SIZE; i++)
        {
            uint16_t r = ((uint16_t)raw[2 * i] << 8) | raw[2 * i + 1];
            samples[i] = r >> 4; // 12-bit value, 0..4095, channel ID stripped
        }

        // The DMA may have lapped us while we copied
        if (ads7128_get_block_counter() - newest >= ADS7128_BLOCK_COUNT)
        {
            continue; // copy was clobbered, discard it
        }

        uint8_t bars[NUM_BARS];
        fft_compute_bars(samples, bars);
        display_set_amplitudes(bars, 0, NUM_BARS);
    }

    return 0;
}
