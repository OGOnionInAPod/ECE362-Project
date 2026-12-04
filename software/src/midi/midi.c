#include <stdio.h>
#include "pico/stdlib.h"
#include <math.h>
#include "midi.h"
#include "fft/fft.h"
#include "tusb.h"

static uint32_t blink_interval_ms = BLINK_NOT_MOUNTED;

//--------------------------------------------------------------------+
// BLINKING TASK
//--------------------------------------------------------------------+
static inline uint32_t board_millis(void) {
  return to_ms_since_boot(get_absolute_time());
}

void led_blinking_task(void)
{
  static uint32_t start_ms = 0;
  static bool led_state = false;

  // Blink every interval ms
  if (board_millis() - start_ms < blink_interval_ms) return; // not enough time
  start_ms += blink_interval_ms;

  gpio_put(LED_PIN_1, led_state);
  led_state = 1 - led_state; // toggle
}
 
//--------------------------------------------------------------------+
// MIDI TASKS
//--------------------------------------------------------------------+

void midi_init(void) {
  gpio_init(LED_PIN_1);
  gpio_set_dir(LED_PIN_1, GPIO_OUT);

  // init device stack on configured roothub port
  tusb_rhport_init_t dev_init = {
    .role = TUSB_ROLE_DEVICE,
    .speed = TUSB_SPEED_AUTO
  };
  tusb_init(BOARD_TUD_RHPORT, &dev_init);
}

void midi_poll(void) {
    tud_task(); // tinyusb device task
    led_blinking_task();
}

/*------------- MAIN -------------*/
int def_not_main_yet(void) {
  stdio_init_all();
  midi_init();

  while (1) {
    midi_poll();
    // midi_task(); //  used to be used in midi poll, but after modification, it should be chanied after the FFT call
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



//--------------------------------------------------------------------+
// MIDI Task
//--------------------------------------------------------------------+

// Variable that holds the current position in the sequence.

// approx sample frequency from FFT calcs
float get_frequency(int position) {
  return (SAMPLE_FREQUENCY * BIN_EDGES[position]) / 256.0f;
}

int get_midi_key_from_frequency(float frequency) {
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

int get_midi_velocity_from_fft(int position, uint8_t * bars) { 
  if (bars[position] < VELOCITY_THRESHOLD) { // pass noise threshold to be a key thats "on"
    return -1;
  }
  return (bars[position] * 127) / 115; // bars is out of 115, but midi vel range is 0-127
}

void midi_task(uint8_t *bars)
{
  uint8_t const cable_num = 0; // MIDI jack associated with USB endpoint
  uint8_t const channel   = 0; // 0 for channel 1
  char note_states[128]; // midi keys are 0-128

  // The MIDI interface always creates input and output port/jack descriptors
  // regardless of these being used or not. Therefore incoming traffic should be read
  // (possibly just discarded) to avoid the sender blocking in IO
  while (tud_midi_available()) {
    uint8_t packet[4];
    tud_midi_packet_read(packet);
  }

  // loop over all the FFT output (visualized), and then for each one that
  // that has a value, send it out on the MIDI stream
  for (int i = 0; i < NUM_BARS; i++) {
    float curr_frequency = get_frequency(i);
    int curr_key = get_midi_key_from_frequency(curr_frequency);
    int curr_velocity = get_midi_velocity_from_fft(i, bars);

    if (curr_key == -1) continue;

    // Send Note On for current key on channel 1 with given velocity
    if (curr_velocity >= 0) {
      note_states[curr_key] = 1;
      uint8_t note_on[3] = {0x90 | channel, curr_key, curr_velocity};
      tud_midi_stream_write(cable_num, note_on, 3); // cable, buf, buffsize
    } else {
      // Send Note Off for other keys 
      if (note_states[curr_key]) {
        uint8_t note_off[3] = {0x80 | channel, curr_key, 0};
        tud_midi_stream_write(cable_num, note_off, 3);
        note_states[curr_key] = 0;
      }
    }
  }
}