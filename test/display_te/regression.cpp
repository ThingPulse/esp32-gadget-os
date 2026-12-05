#include "hal/ProDisplayTe.h"
#include <cassert>
int main(){
    lgfx::LGFX_Device lcd;
    ProDisplayTe sync;
    assert(sync.begin(lcd,5));
    assert(lcd.commands.back()==0x35&&lcd.data.back()==0);
    assert(sync.sample().valid_periods>=4);
    auto edge=sync.sample().edges;auto start=micros();
    assert(sync.wait());assert(sync.sample().edges>edge);
    assert(uint32_t(micros()-start)<=18000);
    // A pulse that has already occurred cannot satisfy the next frame's wait.
    edge=sync.sample().edges;assert(sync.wait());assert(sync.sample().edges>edge);
    fake::pulses=false;
    for(unsigned i=0;i<3;++i){start=micros();assert(!sync.wait());assert(uint32_t(micros()-start)<=50040);}
    assert(!sync.enabled()&&sync.timeouts()==3&&fake::callback==nullptr);
    start=micros();assert(!sync.wait()&&micros()==start);
    // A missing wire cannot hang initialization or subsequent rendering.
    ProDisplayTe absent;start=micros();assert(!absent.begin(lcd,5));
    assert(uint32_t(micros()-start)==300000);assert(!absent.wait());
    // Fast noise must not be mistaken for vertical blanking.
    fake::pulses=true;fake::period=100;
    ProDisplayTe noise;assert(!noise.begin(lcd,5));
    // Both startup qualification and waits survive the micros() rollover.
    fake::period=16667;fake::now=UINT32_MAX-50000;
    ProDisplayTe rollover;assert(rollover.begin(lcd,5));assert(rollover.wait());
    rollover.end(lcd);assert(!rollover.enabled()&&fake::callback==nullptr&&lcd.commands.back()==0x34);
    fake::period=50000;
    ProDisplayTe slow;assert(slow.begin(lcd,5));assert(slow.wait());
    slow.end(lcd);
}

