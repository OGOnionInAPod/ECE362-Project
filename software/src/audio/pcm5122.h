#ifndef PCM5122_H
#define PCM5122_H

#include "pico/stdlib.h"

#define PCM5122_REG_PLLREF 13
#define PCM5122_REG_DACREF 14
#define PCM5122_REG_IGRFLG 37
#define PCM5122_REG_I2SFMT 40
#define PCM5122_REG_PWRSTT 118

#define PCM5122_RING_FRAMES 2048
#define PCM5122_RING_BYTES  (PCM5122_RING_FRAMES * 8)
#define PCM5122_RING_MASK   (PCM5122_RING_FRAMES - 1)
#define PCM5122_LEAD        1024

int dac_ch;
uint32_t dac_wr;
extern int32_t pcm5122_sample_buffer[2*PCM5122_RING_FRAMES];

bool pcm5122_init(void);

bool pcm5122_write_register(uint8_t reg, uint8_t value);
bool pcm5122_read_register(uint8_t reg, uint8_t *value);

void pcm5122_queue_sample(int32_t left, int32_t right);
void pcm5122_set_output(int32_t left, int32_t right);

void pcm5122_stream_start(void);
uint32_t pcm5122_rd_frame(void);
void pcm5122_reprime(void);

#endif