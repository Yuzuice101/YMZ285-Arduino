#include "YMZ285.h"
#include <math.h>

YMZ285::YMZ285() : config_() {}
YMZ285::YMZ285(const Config& config) : config_(config) {}

bool YMZ285::validConfig() const {
  if (!config_.clockHz || !config_.busWaitUs) return false;
  uint8_t pins[11] = {config_.resetPin, config_.wePin, config_.addressPin};
  for (uint8_t i=0; i<8; ++i) pins[i+3] = config_.dataPins[i];
  for (uint8_t i=0; i<11; ++i) {
#ifdef NUM_DIGITAL_PINS
    if (pins[i] >= NUM_DIGITAL_PINS) return false;
#endif
    for (uint8_t j=0; j<i; ++j) if (pins[i] == pins[j]) return false;
  }
  return true;
}

bool YMZ285::begin() {
  if (!validConfig()) return false;
  digitalWrite(config_.resetPin, LOW);
  pinMode(config_.resetPin, OUTPUT);
  digitalWrite(config_.wePin, LOW);
  pinMode(config_.wePin, OUTPUT);
  digitalWrite(config_.addressPin, LOW);
  pinMode(config_.addressPin, OUTPUT);
  for (uint8_t i=0; i<8; ++i) {
    digitalWrite(config_.dataPins[i], LOW);
    pinMode(config_.dataPins[i], OUTPUT);
  }
  ready_ = true;
  reset();
  return true;
}

void YMZ285::setBus(uint8_t data) {
  for (uint8_t i=0; i<8; ++i)
    digitalWrite(config_.dataPins[i], (data >> i) & 1);
}

void YMZ285::writePulse() {
  digitalWrite(config_.wePin, LOW);
  delayMicroseconds(config_.busWaitUs);
  digitalWrite(config_.wePin, HIGH);
  delayMicroseconds(config_.busWaitUs);
  digitalWrite(config_.wePin, LOW);
  delayMicroseconds(config_.busWaitUs);
}

// Preserve the proven YMZ285 test-mode sequence.
void YMZ285::busWrite(uint8_t reg, uint8_t value) {
  digitalWrite(config_.wePin, LOW);
  digitalWrite(config_.addressPin, LOW);
  setBus(reg);
  delayMicroseconds(config_.busWaitUs);
  digitalWrite(config_.addressPin, HIGH);
  delayMicroseconds(config_.busWaitUs);
  writePulse();
  digitalWrite(config_.addressPin, LOW);
  delayMicroseconds(config_.busWaitUs);
  setBus(value);
  delayMicroseconds(config_.busWaitUs);
  writePulse();
}

void YMZ285::reset() {
  if (!ready_) return;
  digitalWrite(config_.wePin, LOW);
  digitalWrite(config_.addressPin, LOW);
  setBus(0);
  digitalWrite(config_.resetPin, LOW);
  delay(100);
  digitalWrite(config_.resetPin, HIGH);
  delay(100);
  writeRegister(7, 0x3F);
  for (uint8_t r=0; r<=13; ++r)
    if (r != 7) writeRegister(r, 0);
  writeRegister(7, 0x3F);
}

bool YMZ285::writeRegister(uint8_t reg, uint8_t value) {
  if (!ready_ || reg >= sizeof(regs_)) return false;
  static const uint8_t masks[14] = {
    0xFF,0x0F,0xFF,0x0F,0xFF,0x0F,0x1F,0x3F,
    0x1F,0x1F,0x1F,0xFF,0xFF,0x0F
  };
  value &= masks[reg];
  busWrite(reg, value);
  regs_[reg] = value;
  return true;
}

bool YMZ285::cachedRegister(uint8_t reg, uint8_t& value) const {
  if (!ready_ || reg >= sizeof(regs_)) return false;
  value = regs_[reg];
  return true;
}

bool YMZ285::setPeriod(uint8_t ch, uint16_t period) {
  if (!ready_ || ch>2 || period<1 || period>4095) return false;
  return writeRegister(ch*2, period & 0xFF) &&
         writeRegister(ch*2+1, (period>>8) & 0x0F);
}

bool YMZ285::frequencyToPeriod(float hz, uint16_t& period) const {
  if (!(hz > 0.0f) || !isfinite(hz) || !config_.clockHz) return false;
  const float p = config_.clockHz / (16.0f * hz);
  // Reject out-of-range pitches rather than silently playing a wrong note.
  if (!(p >= 0.5f && p < 4095.5f)) return false;
  period = static_cast<uint16_t>(p + 0.5f);
  return true;
}

bool YMZ285::setFrequency(uint8_t ch, float hz) {
  uint16_t period;
  return frequencyToPeriod(hz, period) && setPeriod(ch, period);
}

bool YMZ285::setVolume(uint8_t ch, uint8_t volume) {
  return ch<3 && volume<=15 && writeRegister(8+ch, volume);
}

bool YMZ285::setMixer(uint8_t toneMask, uint8_t noiseMask) {
  if (toneMask>7 || noiseMask>7) return false;
  return writeRegister(7, ((~toneMask)&7) | (((~noiseMask)&7)<<3));
}

bool YMZ285::setNoise(uint8_t period) {
  return period<=31 && writeRegister(6, period);
}

bool YMZ285::setEnvelope(uint16_t period, uint8_t shape) {
  if (!ready_ || !period || shape>15) return false;
  return writeRegister(11, period&0xFF) &&
         writeRegister(12, period>>8) && triggerEnvelope(shape);
}

bool YMZ285::triggerEnvelope(uint8_t shape) {
  return shape<=15 && writeRegister(13, shape);
}

bool YMZ285::enableEnvelope(uint8_t ch) {
  return ch<3 && writeRegister(8+ch, 0x10);
}

float YMZ285::midiFrequency(uint8_t note) {
  if (note>127) return 0.0f;
  return 440.0f * powf(2.0f, (static_cast<int>(note)-69)/12.0f);
}

uint8_t YMZ285::velocityToVolume(uint8_t velocity) {
  if (!velocity || velocity>127) return 0;
  // Monotonic mapping to DAC steps, not a linear-amplitude conversion.
  return 1 + (static_cast<uint16_t>(velocity-1)*14 + 63)/126;
}

bool YMZ285::noteOn(uint8_t ch, uint8_t note, uint8_t velocity) {
  if (!ready_ || ch>2 || note>127 || velocity>127) return false;
  if (!velocity) return noteOff(ch);
  uint16_t period;
  if (!frequencyToPeriod(midiFrequency(note), period)) return false;
  setVolume(ch, 0);
  setPeriod(ch, period);
  // Enable this tone, disable only its noise; preserve other voices.
  uint8_t mixer = (regs_[7] & ~(1u<<ch)) | (1u<<(ch+3));
  writeRegister(7, mixer);
  return setVolume(ch, velocityToVolume(velocity));
}

bool YMZ285::noteOff(uint8_t ch) {
  return setVolume(ch, 0);
}

void YMZ285::allNotesOff() {
  for (uint8_t ch=0; ch<3; ++ch) setVolume(ch, 0);
}
void YMZ285::muteAll() {
  allNotesOff();
  setMixer(0, 0);
}
