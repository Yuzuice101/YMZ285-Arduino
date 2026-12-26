#include <YMZ285.h>
YMZ285 psg;
// Original short demonstration using two independent voices.
const uint8_t lead[] = {60,64,67,69,67,64,62,67,65,64,62,60};
const uint8_t bass[] = {48,48,48,48,45,45,45,45,43,43,48,48};
void setup() {
  if (!psg.begin()) while (true) delay(100);
}
void loop() {
  for (uint8_t i=0; i<sizeof(lead); ++i) {
    psg.noteOn(0,lead[i],92);
    if (i%2==0) psg.noteOn(1,bass[i],75);
    delay(260);
    psg.noteOff(0);
    if (i%2==1) psg.noteOff(1);
    delay(40);
  }
  psg.allNotesOff();
  delay(1500);
}
