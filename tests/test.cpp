#include <YMZ285.h>
#include <cassert>
#include <vector>
#include <utility>
#include <cmath>
#include <iostream>
SerialMock Serial;
static uint8_t pins[32];
static unsigned long us=0;
static bool record=false;
static std::vector<std::pair<int,int>> captures;
static std::vector<unsigned> waits;
void digitalWrite(uint8_t pin,uint8_t value){
  if (record && pin==11 && value && !pins[11]) {
    int data=0;
    for(int i=0;i<8;++i) data|=pins[9-i]<<i;
    captures.push_back({pins[10],data});
  }
  pins[pin]=value;
}
void pinMode(uint8_t,uint8_t){}
void delay(unsigned long m){us+=m*1000;}
void delayMicroseconds(unsigned int u){us+=u; if(record) waits.push_back(u);}
uint32_t millis(){return us/1000;}
int main(){
  YMZ285 p;
  assert(!p.setVolume(0,12));
  assert(p.begin());
  uint8_t value;
  assert(p.cachedRegister(7,value) && value==63);
  record=true;
  assert(p.writeRegister(8,12));
  assert(captures.size()==2 && captures[0]==std::make_pair(1,8) && captures[1]==std::make_pair(0,12));
  assert(waits.size()==10);
  for(unsigned w:waits) assert(w==20);
  assert(!pins[11] && !pins[10]);
  assert(p.setFrequency(0,440));
  assert(p.cachedRegister(0,value) && value==84);
  assert(p.cachedRegister(1,value) && value==2);
  assert(p.noteOn(0,60,100));
  assert(p.noteOn(1,64,100));
  assert(p.noteOn(2,67,100));
  assert(p.cachedRegister(7,value) && value==0x38);
  assert(p.noteOn(1,64,0));
  assert(p.cachedRegister(9,value) && value==0);
  assert(p.cachedRegister(8,value) && value>0);
  assert(!p.noteOn(0,0,100));
  assert(!p.noteOn(0,128,100));
  assert(!p.noteOn(3,60,100));
  assert(!p.setFrequency(0,0));
  assert(!p.setFrequency(0,NAN));
  assert(!p.setFrequency(0,INFINITY));
  assert(!p.setPeriod(0,4096));
  assert(!p.writeRegister(14,0));
  assert(p.setMixer(1,2));
  assert(p.cachedRegister(7,value) && value==46);
  assert(p.setEnvelope(65535,9));
  assert(p.cachedRegister(11,value) && value==255);
  assert(p.cachedRegister(12,value) && value==255);
  assert(p.enableEnvelope(2));
  assert(p.cachedRegister(10,value) && value==16);
  p.muteAll();
  assert(p.cachedRegister(7,value) && value==63);
  for(int i=8;i<=10;++i) assert(p.cachedRegister(i,value) && value==0);
  YMZ285::Config c;
  c.resetPin=11;
  YMZ285 invalid(c);
  assert(!invalid.begin());
  c.resetPin=12;
  c.clockHz=4096000;
  c.busWaitUs=30;
  YMZ285 custom(c);
  assert(custom.begin());
  waits.clear();
  assert(custom.writeRegister(8,12));
  for(unsigned w:waits) assert(w==30);
  uint16_t period;
  assert(custom.frequencyToPeriod(1000,period) && period==256);
  std::cout<<"Mock tests passed\n";
}
