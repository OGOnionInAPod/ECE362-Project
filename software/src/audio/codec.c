#include "codec.h"

#include "hardware/i2c.h"
#include "hardware/gpio.h"

#include "ads7128.h"
#include "pcm5122.h"

// I2C Bus
#define I2C_SCL_PIN 11
#define I2C_SDA_PIN 10
#define CODEC_I2C_INST i2c1

/*
 * Manually unstuck the bus for dire situations.
 * Basically since the transfer is continuous, no stop is issued, so
 * the bus is left in a chopped state if there's a reset. So we issue
 * a stop manually at startup just to unf*ck it
 */
static void i2c_bus_recover() {
    gpio_init(I2C_SDA_PIN); gpio_init(I2C_SCL_PIN);
    gpio_put(I2C_SDA_PIN, 0); gpio_put(I2C_SCL_PIN, 0);
    gpio_set_dir(I2C_SDA_PIN, GPIO_IN); gpio_set_dir(I2C_SCL_PIN, GPIO_IN);
    sleep_us(10);

    for (int i = 0; i < 9 && !gpio_get(I2C_SDA_PIN); i++) {
        gpio_set_dir(I2C_SCL_PIN, GPIO_OUT); sleep_us(5);
        gpio_set_dir(I2C_SCL_PIN, GPIO_IN);  sleep_us(5);
    }

    // Generate a STOP: I2C_SDA_PIN low -> I2C_SCL_PIN high -> I2C_SDA_PIN high
    gpio_set_dir(I2C_SDA_PIN, GPIO_OUT); sleep_us(5);
    gpio_set_dir(I2C_SCL_PIN, GPIO_IN);  sleep_us(5);
    gpio_set_dir(I2C_SDA_PIN, GPIO_IN);  sleep_us(5);
}

//initialize rp2350 hardware so it can communicate w/ the ADC and DAC
bool codec_init(void) {

    i2c_bus_recover();

    //Initialize I2C1 at 400 kHz for DAC
    i2c_init(CODEC_I2C_INST, 400000);

    gpio_set_function(I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL_PIN, GPIO_FUNC_I2C);

    //Initialize the DAC first at 400 kHz
    if (!pcm5122_init()) {
        return false;
    }

    //Increase I2C speed to 1 MHz for ADC
    i2c_set_baudrate(CODEC_I2C_INST, 1000000);

    //Initialize the ADC
    if (!ads7128_init()) {
        return false;
    }

    return true;
}

i2c_inst_t *codec_get_i2c_inst() {
    return CODEC_I2C_INST;
}