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

int main()
{

    init_uart();
    init_uart_irq();
    setbuf(stdout, NULL);

    start_display();

    if (codec_init())
    {
        printf("Audio hardware successfully initialized!\n");
    }
    else
    {
        printf("Error initializing audio hardware!\n");
        return 1; // we don't want to test dma just get out
    }

    pcm5122_stream_start();
    pcm5122_reprime();

    // Initialize DMA for ADC
    if (!ads7128_start_sampling())
    {
        printf("ADC DMA initialization failed\n");
        return 1;
    }

    static uint16_t samples[FFT_SIZE];

    uint32_t blocks_seen = ads7128_get_block_counter();

    while (1)
    {
        uint32_t done = ads7128_get_block_counter();
        if (done == blocks_seen)
        {
            tight_loop_contents();
            continue;
        }

        // Fell too far behind: the oldest unread data is gone. Resync and re-prime.
        if (done - blocks_seen >= ADS7128_BLOCK_COUNT)
        {
            blocks_seen = done - 1;
            pcm5122_reprime();
        }

        // Pass through EVERY pending block, so audio never skips even if the FFT was slow.
        while (blocks_seen != done)
        {
            const uint8_t *raw = &ads7128_sample_buffer[(blocks_seen % ADS7128_BLOCK_COUNT) * ADS7128_BLOCK_SIZE_BYTES];
            for (size_t i = 0; i < ADS7128_BLOCK_SIZE; i++)
            {
                uint16_t r = ((uint16_t)raw[2 * i] << 8) | raw[2 * i + 1];
                uint16_t s = r >> 4;
                samples[i] = s; // last block ends up here for the FFT
                uint32_t v = (uint32_t)(((int32_t)s - 2048) * (1 << 19));
                pcm5122_sample_buffer[2 * dac_wr] = v;
                pcm5122_sample_buffer[2 * dac_wr + 1] = v;
                dac_wr = (dac_wr + 1) & PCM5122_RING_MASK;
            }
            blocks_seen++;
        }

        // Safety: if the write pointer drifted out of a sane window, re-prime (causes a click)
        uint32_t lead = (dac_wr - pcm5122_rd_frame()) & PCM5122_RING_MASK;
        if (lead < 256 || lead > PCM5122_RING_FRAMES - 256)
            pcm5122_reprime();

        // FFT/display last. Blocks that arrive meanwhile get passed through next iteration.
        uint8_t bars[NUM_BARS];
        fft_compute_bars(samples, bars);
        display_set_amplitudes(bars, 0, NUM_BARS);
    }

    return 0;
}
