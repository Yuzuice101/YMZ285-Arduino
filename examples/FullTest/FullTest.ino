#include <YMZ285.h>
YMZ285 psg;
void stage(const char* name) {
  psg.muteAll();
  Serial.println(name);
  digitalWrite(LED_BUILTIN, HIGH);
}
void endStage() {
  psg.muteAll();
  digitalWrite(LED_BUILTIN, LOW);
  delay(2000);
}
void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  if (!psg.begin()) {
    Serial.println("Invalid configuration");
    while (true) delay(100);
  }
  delay(3000);
}
void loop() {
  psg.reset();
  const uint16_t tones[] = {440,660,880};
  for (uint8_t ch=0; ch<3; ++ch) {
    stage(ch==0 ? "1: A / 440" : ch==1 ? "2: B / 660" : "3: C / 880");
    psg.setFrequency(ch, tones[ch]);
    psg.setMixer(1u<<ch, 0);
    psg.setVolume(ch, 12);
    delay(4000);
    endStage();
  }
  stage("4: Frequency");
  psg.setFrequency(0, 220);
  psg.setMixer(1, 0);
  psg.setVolume(0,12);
  const uint16_t sweep[] = {220,440,880,1760};
  for (uint16_t freq : sweep) {
    psg.setFrequency(0,freq);
    delay(2000);
  }
  endStage();
  stage("5: Volume 0-15 (reduce interface gain first)");
  psg.setFrequency(0,440);
  psg.setMixer(1,0);
  for (uint8_t v=0; v<=15; ++v) {
    Serial.println(v);
    psg.setVolume(0,v);
    delay(600);
  }
  endStage();
  stage("6: Noise");
  psg.setMixer(0,1);
  psg.setNoise(1);
  psg.setVolume(0,12);
  const uint8_t periods[] = {1,4,8,16,31};
  for (uint8_t n : periods) {
    psg.setNoise(n);
    delay(2000);
  }
  endStage();
  stage("7: C major chord");
  psg.setFrequency(0,262);
  psg.setFrequency(1,330);
  psg.setFrequency(2,392);
  psg.setMixer(7,0);
  for (uint8_t ch=0;ch<3;++ch) psg.setVolume(ch,10);
  delay(5000);
  endStage();
  stage("8: Envelope / 65535 / 0x09");
  psg.setFrequency(0,440);
  psg.setMixer(1,0);
  psg.enableEnvelope(0);
  for (uint8_t i=0;i<3;++i) {
    psg.setEnvelope(65535,0x09);
    delay(10000);
  }
  endStage();
  stage("9: Scale");
  const uint16_t notes[] = {262,294,330,349,392,440,494,523,494,440,392,349,330,294,262};
  psg.setMixer(1,0);
  for (uint16_t freq: notes) {
    psg.setFrequency(0,freq);
    psg.setVolume(0,12);
    delay(400);
    psg.noteOff(0);
    delay(100);
  }
  endStage();
  Serial.println("10: Complete mute");
  psg.muteAll();
  delay(5000);
}
