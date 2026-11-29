#ifndef FFT_H
#define FFT_H

#include <stdint.h>

#define FFT_SIZE 256
#define NUM_BARS 30
#define PI 3.14159265f

void fft_compute_bars(const uint16_t *adc_samples, uint8_t *bars);
void fft_radix2(float *real, float *imag, int len);

#endif
