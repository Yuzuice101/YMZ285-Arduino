#include <YMZ285.h>
YMZ285 psg;
void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  if (!psg.begin()) while (true) delay(100);
}
void loop() {
  psg.setFrequency(YMZ285::A, 440);
  psg.setMixer(0b001, 0);
  psg.setVolume(YMZ285::A, 12);
  digitalWrite(LED_BUILTIN, HIGH);
  delay(4000);
  psg.muteAll();
  digitalWrite(LED_BUILTIN, LOW);
  delay(2000);
}
