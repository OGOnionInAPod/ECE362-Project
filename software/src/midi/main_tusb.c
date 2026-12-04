#include <stdio.h>
#include "pico/stdlib.h"
#include <math.h>
#include "tusb.h"
#include "fft/fft.h"

//--------------------------------------------------------------------+
// MACRO CONSTANT TYPEDEF PROTYPES
//--------------------------------------------------------------------+

/* Blink pattern
 * - 250 ms  : device not mounted
 * - 1000 ms : device mounted
 * - 2500 ms : device is suspended
 */
enum  {
  BLINK_NOT_MOUNTED = 250,
  BLINK_MOUNTED = 1000,
  BLINK_SUSPENDED = 2500,
};

static uint32_t blink_interval_ms = BLINK_NOT_MOUNTED;

void led_blinking_task(void);
void midi_task(void);

#define SAMPLE_FREQUENCY 48000 

/*------------- MAIN -------------*/
int def_not_main_yet(void) {
  stdio_init_all();

#define PICO_DEFAULT_LED_PIN 22 

#ifdef PICO_DEFAULT_LED_PIN
  gpio_init(PICO_DEFAULT_LED_PIN);
  gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
#endif

  // init device stack on configured roothub port
  tusb_rhport_init_t dev_init = {
    .role = TUSB_ROLE_DEVICE,
    .speed = TUSB_SPEED_AUTO
  };
  tusb_init(BOARD_TUD_RHPORT, &dev_init);

  while (1) {
    tud_task(); // tinyusb device task
    led_blinking_task();
    midi_task();
  }
}


//--------------------------------------------------------------------+
// Device callbacks
//--------------------------------------------------------------------+

// Invoked when device is mounted
void tud_mount_cb(void) {
  blink_interval_ms = BLINK_MOUNTED;
}

// Invoked when device is unmounted
void tud_umount_cb(void) {
  blink_interval_ms = BLINK_NOT_MOUNTED;
}

// Invoked when usb bus is suspended
// remote_wakeup_en : if host allow us  to perform remote wakeup
// Within 7ms, device must draw an average of current less than 2.5 mA from bus
void tud_suspend_cb(bool remote_wakeup_en) {
  (void) remote_wakeup_en;
  blink_interval_ms = BLINK_SUSPENDED;
}

// Invoked when usb bus is resumed
void tud_resume_cb(void) {
  blink_interval_ms = tud_mounted() ? BLINK_MOUNTED : BLINK_NOT_MOUNTED;
}


static inline uint32_t board_millis(void) {
  return to_ms_since_boot(get_absolute_time());
}
//--------------------------------------------------------------------+
// MIDI Task
//--------------------------------------------------------------------+

// Variable that holds the current position in the sequence.

float get_frequency(int position) {
  return SAMPLE_FREQUENCY * BIN_EDGES[position];
}

int get_midi_key_from_frequency(int position, float frequency) {
  // check if the key is above noise threshold
  if (bars[position] < 3) {
    return -1;
  }

  // Valid MIDI note range: C-1 (8.18 Hz) to G9 (12543.85 Hz)
  if (frequency < 8.0f || frequency > 12543.85f) {
    return -1;
  }

  int key = (int)lroundf(69.0f + 12.0f * log2f(frequency / 440.0f));

  if (key < 0 || key > 127) {
    return -1;
  }
  return key;
}

void midi_task(void)
{
  uint8_t const cable_num = 0; // MIDI jack associated with USB endpoint
  uint8_t const channel   = 0; // 0 for channel 1

  // The MIDI interface always creates input and output port/jack descriptors
  // regardless of these being used or not. Therefore incoming traffic should be read
  // (possibly just discarded) to avoid the sender blocking in IO
  while (tud_midi_available()) {
    uint8_t packet[4];
    tud_midi_packet_read(packet);
  }

  for (int i = 0; i < FFT_SIZE; i++) {
    float curr_frequency = get_frequency(i);
    int curr_key = get_midi_key_from_frequency(i, curr_frequency);

    // Send Note On for current key at full velocity (127) on channel 1.
    if (curr_key != -1) {
      uint8_t note_on[3] = {0x90 | channel, curr_key, 127};
      tud_midi_stream_write(cable_num, note_on, 3); // cable, buf, buffsize
    } else {
    // Send Note Off for previous note.
      uint8_t note_off[3] = {0x80 | channel, curr_key, 0};
      tud_midi_stream_write(cable_num, note_off, 3);
    }
  }
}

//--------------------------------------------------------------------+
// BLINKING TASK
//--------------------------------------------------------------------+
void led_blinking_task(void)
{
  static uint32_t start_ms = 0;
  static bool led_state = false;

  // Blink every interval ms
  if (board_millis() - start_ms < blink_interval_ms) return; // not enough time
  start_ms += blink_interval_ms;

#ifdef PICO_DEFAULT_LED_PIN
  gpio_put(PICO_DEFAULT_LED_PIN, led_state);
#endif
  led_state = 1 - led_state; // toggle
}
