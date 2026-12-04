#ifndef FFT_H
#define FFT_H

#include <stdint.h>

#define FFT_SIZE 256
#define NUM_BARS 30
#define PI 3.14159265f

static uint8_t bars[FFT_SIZE];

// map bins 1 through 95 (187.5 Hz to 18 kHz at a 48 kHz sampling frequency) logarithmically into 30 bars
static const uint8_t BIN_EDGES[NUM_BARS + 1] = {
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
    11, 12, 13, 14, 15, 16, 17, 18, 19, 21,
    24, 28, 32, 37, 43, 50, 57, 66, 76, 88, 96};

void fft_compute_bars(const uint16_t *adc_samples);
void fft_radix2(float *real, float *imag, int len);

#endif
