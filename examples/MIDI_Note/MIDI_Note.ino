#include <YMZ285.h>
YMZ285 psg;
// Offline MIDI-style event list. No external dependency/connection needed.
// timeMs is absolute relative to the start; velocity 0 = Note Off.
// A future PC converter can output this structure after allocating 3 voices.
struct Event {
  uint32_t timeMs;
  uint8_t voice, note, velocity;
};
const Event events[] = {
  {0,0,60,96}, {0,1,64,88}, {0,2,67,88},
  {1000,0,60,0}, {1000,1,64,0}, {1000,2,67,0},
  {1200,0,62,96}, {1200,1,65,88}, {1200,2,69,88},
  {2200,0,62,0}, {2200,1,65,0}, {2200,2,69,0}
};
size_t index = 0;
uint32_t start;
void setup() {
  if (!psg.begin()) while(true) delay(100);
  start = millis();
}
void loop() {
  uint32_t elapsed = millis()-start;
  while(index < sizeof(events)/sizeof(events[0]) &&
        elapsed >= events[index].timeMs) {
    const Event& e = events[index++];
    psg.noteOn(e.voice, e.note, e.velocity);
  }
  if(index == sizeof(events)/sizeof(events[0]) && elapsed >= 3500) {
    psg.allNotesOff();
    index=0;
    start=millis();
  }
}
