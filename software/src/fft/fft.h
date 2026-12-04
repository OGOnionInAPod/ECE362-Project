#ifndef FFT_H
#define FFT_H

#include <stdint.h>

#define FFT_SIZE 256
#define NUM_BARS 30
#define PI 3.14159265f


// map bins 1 through 95 (187.5 Hz to 18 kHz at a 48 kHz sampling frequency) logarithmically into 30 bars
extern const uint8_t BIN_EDGES[NUM_BARS + 1];

void fft_compute_bars(const uint16_t *adc_samples, uint8_t *bars);
void fft_radix2(float *real, float *imag, int len);

#endif
