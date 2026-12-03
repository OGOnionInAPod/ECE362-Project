#include <stdio.h>
#include "pico/stdlib.h"
#include <math.h>
#include "tusb.h"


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
uint32_t note_pos = 0;
// Store example melody as an array of note values
// const uint8_t note_sequence[] = {
//   74,78,81,86,90,93,98,102,57,61,66,69,73,78,81,85,88,92,97,100,97,92,88,85,81,78,
//   74,69,66,62,57,62,66,69,74,78,81,86,90,93,97,102,97,93,90,85,81,78,73,68,64,61,
//   56,61,64,68,74,78,81,86,90,93,98,102
// };

const float freq_sequence[] = { // the note sequence but with a slight random addition 
174.91, 145.04, 125.56, 88.47, 71.47, 64.32, 51.52, 38.18, 473.89, 377.14, 283.34, 240.57,
186.62, 141.46, 126.28, 98.59, 85.65, 68.69, 50.72, 42.69, 48.01, 63.58, 82.74, 93.51,
120.65, 139.29, 183.29, 235.11, 280.88, 359.22, 475.63, 356.98, 281.83, 234.81, 182.17,
147.72, 125.27, 90.25, 76.76, 63.38, 54.83, 35.02, 50.31, 61.68, 70.79, 96.61, 125.42, 145.36,
189.02, 255.56, 312.36, 372.82, 497.82, 371.86, 315.78, 256.86, 180.79, 143.33, 118.82, 88.87,
76.09, 62.09, 52.96, 38.64};

int prev_key = 0;

// temp stub tbf with stuff from the ADC
float get_frequency() {
  return freq_sequence[note_pos];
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

void midi_task(void)
{
  static uint32_t start_ms = 0;

  uint8_t const cable_num = 0; // MIDI jack associated with USB endpoint
  uint8_t const channel   = 0; // 0 for channel 1

  // The MIDI interface always creates input and output port/jack descriptors
  // regardless of these being used or not. Therefore incoming traffic should be read
  // (possibly just discarded) to avoid the sender blocking in IO
  while (tud_midi_available()) {
    uint8_t packet[4];
    tud_midi_packet_read(packet);
  }

  // send note periodically
  if (board_millis() - start_ms < 286) {
    return; // not enough time
  }
  start_ms += 286;

  // Previous positions in the note sequence.
  int previous = (int) (note_pos - 1);

  // If we currently are at position 0, set the
  // previous position to the last note in the sequence.
  if (previous < 0) {
    previous = 64 - 1;
  }

  float curr_frequency = get_frequency();
  int curr_key = get_midi_key_from_frequency(curr_frequency);

  // Send Note Off for previous note.
  if (prev_key != -1) {
    uint8_t note_off[3] = {0x80 | channel, prev_key, 0};
    tud_midi_stream_write(cable_num, note_off, 3);
  }

  // Send Note On for current key at full velocity (127) on channel 1.
  if (curr_key != -1) {
    uint8_t note_on[3] = {0x90 | channel, curr_key, 127};
    tud_midi_stream_write(cable_num, note_on, 3); // cable, buf, buffsize 
  }

  prev_key = curr_key; 

  // Increment position
  note_pos++;

  // If we are at the end of the sequence, start over.
  if (note_pos >= 64) {
    note_pos = 0;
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
