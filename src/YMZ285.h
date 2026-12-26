#pragma once
#include <Arduino.h>

class YMZ285 {
public:
  struct Config {
    uint8_t resetPin = 12;
    uint8_t wePin = 11;
    uint8_t addressPin = 10;
    uint8_t dataPins[8] = {9,8,7,6,5,4,3,2}; // D0 ... D7
    uint32_t clockHz = 4194300UL;
    uint16_t busWaitUs = 20;
  };
  enum Channel : uint8_t { A=0, B=1, C=2 };
  YMZ285();
  explicit YMZ285(const Config& config);
  // begin: validate configuration, configure pins and reset/initialize.
  bool begin();
  void reset();
  // Write only SSG registers 0x00..0x0D; reserved bits are masked.
  bool writeRegister(uint8_t reg, uint8_t value);
  // Cached last-written value, NOT physical register readback.
  bool cachedRegister(uint8_t reg, uint8_t& value) const;
  bool setPeriod(uint8_t ch, uint16_t period);
  bool setFrequency(uint8_t ch, float hz);
  bool setVolume(uint8_t ch, uint8_t volume);
  // 1 = enable (A=bit0, B=bit1, C=bit2)
  bool setMixer(uint8_t toneMask, uint8_t noiseMask);
  bool setNoise(uint8_t period);
  // Envelope period 1..65535, shape 0..15, shared by all channels.
  bool setEnvelope(uint16_t period, uint8_t shape);
  bool triggerEnvelope(uint8_t shape);
  bool enableEnvelope(uint8_t ch);
  // Explicit physical channel (0..2), MIDI note and velocity 0..127.
  bool noteOn(uint8_t ch, uint8_t note, uint8_t velocity=100);
  bool noteOff(uint8_t ch);
  void allNotesOff();
  void muteAll(); // also disable mixer
  uint32_t clockHz() const { return config_.clockHz; }
  static float midiFrequency(uint8_t note);
  static uint8_t velocityToVolume(uint8_t velocity);
  bool frequencyToPeriod(float hz, uint16_t& period) const;
private:
  Config config_;
  bool ready_ = false;
  uint8_t regs_[14] = {};
  bool validConfig() const;
  void setBus(uint8_t data);
  void writePulse();
  void busWrite(uint8_t reg, uint8_t value);
};
