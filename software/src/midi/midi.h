#ifndef MIDI_H
#define MIDI_H 

#define SAMPLE_FREQUENCY 48000 
#define LED_PIN_1 22 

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

void midi_init(void);
void midi_task(uint8_t * bars);
void midi_poll(void);


#endif

