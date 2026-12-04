#include "ads7128.h"

#include <stddef.h>
#include <pico/stdlib.h>

#include "hardware/i2c.h"
#include "hardware/dma.h"

#include "codec.h"

//deafult address value from datasheet 8.3.5, but could be different. Check and "scan" for address to find actual value when testing
#define ADS7128_ADDR 0x10

//ADS7128 command opcodes, got from datasheet 8.5/8.6
#define ADS7128_WRITE_OPCODE 0x08
#define ADS7128_READ_OPCODE  0x10
#define ADS7128_REG_CHANNEL_SEL 0x11

#define ADS7128_REG_SEQUENCE_CFG 0x10 //sequence configuration register (SEQUENCE_CFG)
#define ADS7128_REG_PIN_CFG 0x05 //pin configuration reg address (PIN_CFG)
#define ADS7128_REG_AUTO_SEQ_CH_SEL 0x12 //channel selection reg address 
#define ADS7128_REG_DATA_CFG 0x02 //data configuration reg address
#define ADS7128_APPEND_CHANNEL_ID 0x10

static int sample_pacing_timer;
static int sample_pacing_channel;
static int sample_transfer_channel;

static const uint32_t I2C_READ_COMMAND = (1u << 8);

static volatile uint32_t block_counter = 0;

uint8_t ads7128_sample_buffer[ADS7128_RAW_BUFFER_SIZE] __attribute__((aligned(ADS7128_RAW_BUFFER_SIZE)));

bool ads7128_write_register(uint8_t reg, uint8_t value) {

    uint8_t data[3] = {ADS7128_WRITE_OPCODE, reg, value};

    int result = i2c_write_blocking(codec_get_i2c_inst(), ADS7128_ADDR, data, 3, false);

    return result == 3; 
}

bool ads7128_read_register(uint8_t reg, uint8_t *value) {
    if (value == NULL) {
        return false;
    }

    uint8_t command[2] = {ADS7128_READ_OPCODE, reg};

    int result = i2c_write_blocking(codec_get_i2c_inst(), ADS7128_ADDR, command, 2, true); //write reg address first

    if (result != 2) {
        return false;
    }

    result = i2c_read_blocking(codec_get_i2c_inst(), ADS7128_ADDR, value, 1, false); //now read then STOP

    return result == 1;
}

bool ads7128_init(void) {
    uint8_t value = 0;
    
    //Configure all pins as analog inputs
    //Only AIN1 will be selected for conversion
    if (!ads7128_write_register(ADS7128_REG_PIN_CFG, 0x00)) { 
        return false;
    }

    //read back the register to verify configuration
    if (!ads7128_read_register(ADS7128_REG_PIN_CFG, &value)) { //we do &value bc we want to store value there too
        return false;
    }

    if (value != 0x00) {
        return false;
    }

    //Disable automatic sequencing (manual mode)
    if (!ads7128_write_register(ADS7128_REG_SEQUENCE_CFG, 0x00)) {
        return false;
    }

    //Select AIN1 as the only ADC input
    if (!ads7128_write_register(ADS7128_REG_CHANNEL_SEL, 0x01)) {
        return false;
    }

    //Verify AIN1 is selected
    if (!ads7128_read_register(ADS7128_REG_CHANNEL_SEL, &value)) {
        return false;
    }

    if ((value & 0x0F) != 0x01) {
        return false;
    }

    //append channel ID to ADC conversion data (lower 4-bits)
    if (!ads7128_write_register(ADS7128_REG_DATA_CFG, ADS7128_APPEND_CHANNEL_ID)) {
        return false;
    }

    //verify channel ID configuration
    if (!ads7128_read_register(ADS7128_REG_DATA_CFG, &value)) {
        return false;
    }

    if (value != ADS7128_APPEND_CHANNEL_ID) {
        return false;
    }

    return true;
}

volatile uint32_t ads7128_get_block_counter() {
    return block_counter;
}

void ads7128_block_complete_isr() {
    dma_irqn_acknowledge_channel(1, sample_transfer_channel);
    block_counter++;
}

bool ads7128_start_sampling() {
    if ((sample_pacing_timer = dma_claim_unused_timer(false)) == -1) {
        return false;
    }
    if ((sample_pacing_channel = dma_claim_unused_channel(false)) == -1) {
        dma_timer_unclaim(sample_pacing_timer);
        return false;
    }
    if ((sample_transfer_channel = dma_claim_unused_channel(false)) == -1) {
        dma_timer_unclaim(sample_pacing_timer);
        dma_channel_unclaim(sample_pacing_channel);
        return false;
    }

    i2c_hw_t * i2c_inst = i2c_get_hw(codec_get_i2c_inst());
    i2c_inst->enable = 0; // Disable to configure

    i2c_inst->tar = ADS7128_ADDR; // Set target address
    i2c_inst->dma_cr = I2C_IC_DMA_CR_RDMAE_BITS | I2C_IC_DMA_CR_TDMAE_BITS; // Enables DMA for reception and transmission
    i2c_inst->dma_tdlr = 4;  // Max number of queued transactions before no more is requested. Just a small value lets it queue a lil
    i2c_inst->dma_rdlr = 0;  // Max number of queued transactions allowed to accumulate in the fifo

    i2c_inst->enable = 1; // Re-enable

    // This timer will pace the start of each transfer. 150MHz / 48kHz = 3125
    // Ie performing a transfer every 3125 cycles gives us a 48kHz sampling rate.
    // By clocking at twice this rate, we perform the two transfers required to
    // get a sample every 48kHz, giving us the desired sampling rate.
    dma_timer_set_fraction(sample_pacing_timer, 2, 3125);

    // This channel uses the timer above to issue a read command at the appropriate rate to achieve
    // a 48kHz sampling rate
    dma_channel_config_t sample_pacing_config = dma_channel_get_default_config(sample_pacing_channel);
    channel_config_set_transfer_data_size(&sample_pacing_config, DMA_SIZE_32);
    channel_config_set_write_increment(&sample_pacing_config, false);
    channel_config_set_read_increment(&sample_pacing_config, false);
    channel_config_set_dreq(&sample_pacing_config, dma_get_timer_dreq(sample_pacing_timer));
    dma_channel_configure(sample_pacing_channel, &sample_pacing_config,
        &(codec_get_i2c_inst()->hw->data_cmd),
        &I2C_READ_COMMAND,
        dma_encode_endless_transfer_count(),
        false
    );

    // This channel moves data out of the I2C fifo and into memory (ie it reads the sample).
    // This one is paced at the speed of the peripheral rather than a timer, so the dreq
    // is different
    dma_channel_config_t sample_transfer_config = dma_channel_get_default_config(sample_transfer_channel);
    channel_config_set_transfer_data_size(&sample_transfer_config, DMA_SIZE_8);
    channel_config_set_read_increment(&sample_transfer_config, false);
    channel_config_set_write_increment(&sample_transfer_config, true);
    channel_config_set_ring(&sample_transfer_config, true, ADS7128_RAW_BUFFER_SIZE_POWER);
    channel_config_set_dreq(&sample_transfer_config, i2c_get_dreq(codec_get_i2c_inst(), false));
    dma_channel_configure(sample_transfer_channel, &sample_transfer_config,
        &ads7128_sample_buffer,
        &(codec_get_i2c_inst()->hw->data_cmd),
        dma_encode_transfer_count_with_self_trigger(ADS7128_BLOCK_SIZE_BYTES),
        false
    );

    irq_set_exclusive_handler(DMA_IRQ_1, ads7128_block_complete_isr);
    dma_channel_set_irq1_enabled(sample_transfer_channel, true);
    irq_set_enabled(DMA_IRQ_1, true);

    dma_channel_start(sample_transfer_channel);
    dma_channel_start(sample_pacing_channel);

    return true;
}