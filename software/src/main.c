#include <stdio.h>

#include "pico/stdlib.h"
#include "hardware/i2c.h"

#include "uart/uart.h"

#include "audio/ads7128_dma.h"

#include "audio/codec.h"
#include "audio/pcm5122.h"
#include "audio/ads7128.h"

#include "display/display.h"
#include "midi/midi.h"

#define I2C_SDA_PIN 10
#define I2C_SCL_PIN 11

#define I2C_INST i2c1

static const uint8_t wave[30] = {
     60,  71,  82,  92, 101, 108, 112, 115, 115, 112,
    108, 101,  92,  82,  71,  60,  49,  38,  28,  19,
     12,   8,   5,   5,   8,  12,  19,  28,  38,  49
};

int main() {

    init_uart();
    init_uart_irq();
    setbuf(stdout, NULL);
    midi_init();

    if (codec_init()) {
        printf("Audio hardware successfully initialized!\n");
    } else {
        printf("Error initializing audio hardware!\n");
        return 1; //we don't want to test dma just get out
    }

    //Initialize DMA for ADC
    if (!ads7128_dma_init()) {
        printf("ADC DMA initialization failed\n");
        return 1;
    }

    start_display();

    // TODO add midi_task after FFT is ready, and midi_poll in the usual polling loop

    /* DISPLAY TEST
    start_display();

    int offset = 0;


    //initialize I2C communication
    codec_i2c_init();

    //configure the ADS7128 ADC
    bool adc_ready = ads7128_init();

    if (adc_ready) {
        printf("ADC initialized successfully!\n");
    } else {
        printf("ADC initialization failed!\n");
    }


    while(1) {
        // Existing display functionality
        display_set_amplitudes(wave, offset, 30 - offset);
        display_set_amplitudes(wave + (30 - offset), 0, offset);
        offset = (offset + 1) % 30;

        //adc sample acquisition
        if (adc_ready) {
            uint16_t sample;
            uint8_t channel;

            if (ads7128_read_sample(&sample, &channel)) {
                printf("Channel %u: %u\n",
                    (unsigned)channel,
                    (unsigned)sample);
            } else {
                printf("ADC sample read failed\n");
            }
        }

        sleep_ms(50);
    }
    */


    // while(1) {
    //     uint8_t channel;
    //     uint16_t samples[30];
    //     uint8_t normalized[30];
    //     for (int i = 0; i < display_get_bin_count(); i++) {
    //         ads7128_read_sample(&samples[i], &channel);
    //         if (channel != 1) {
    //             i--;
    //         } else {
    //             normalized[i] = (uint8_t)(samples[i] * (119.0f/4095.0f));
    //         }
    //         pcm5122_set_output(
    //             samples[i] << 19,
    //             samples[i] << 19
    //         );
    //     }
    //     display_set_amplitudes(normalized, 0, display_get_bin_count());
    // }
    // return 0;

    /*
    
    uint16_t samples[ADS7128_DMA_SAMPLES];
    uint8_t channels[ADS7128_DMA_SAMPLES];

    while (1) {

        //Start collecting ADC samples using DMA
        if (!ads7128_dma_start()) {
            printf("DMA start failed\n");
            break;
        }

        //Wait for DMA to finish
        int status;
        do {
            status = ads7128_dma_poll();
        } while (status == 1);

        //Check for successful transfer
        if (status != 2) {
            printf("DMA transfer failed\n");
            break;
        }

        //Retrieve samples from DMA buffer
        if (!ads7128_dma_get_samples(samples, channels)) {
            printf("Failed to retrieve samples\n");
            break;
        }

        for (int i = 0; i < ADS7128_DMA_SAMPLES; i++) {
            if (channels[i] != 1) {
                printf("Unexpected channel: %u\n",
                    (unsigned)channels[i]);
            } else {
                printf("AIN1: %u\n", (unsigned)samples[i]);
            }
        }
    }
    */

    return 0;
}
