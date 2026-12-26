#pragma once
#include <stdint.h>
#include <stddef.h>
#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define LED_BUILTIN 13
#define PIN_A0 14u
#define NUM_DIGITAL_PINS 22
void digitalWrite(uint8_t,uint8_t);
void pinMode(uint8_t,uint8_t);
void delay(unsigned long);
void delayMicroseconds(unsigned int);
uint32_t millis();
struct SerialMock {
  void begin(int) {}
  template <typename T> void println(T) {}
};
extern SerialMock Serial;
