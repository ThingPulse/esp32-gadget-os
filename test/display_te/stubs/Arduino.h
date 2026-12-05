#pragma once
#include <cstdint>
#define ARDUINO_ISR_ATTR
#define INPUT_PULLDOWN 1
#define RISING 1
#define portMUX_INITIALIZER_UNLOCKED 0
using portMUX_TYPE = int;
#define portENTER_CRITICAL(x) ((void)(x))
#define portEXIT_CRITICAL(x) ((void)(x))
#define portENTER_CRITICAL_ISR(x) ((void)(x))
#define portEXIT_CRITICAL_ISR(x) ((void)(x))
namespace fake {
inline uint32_t now=0, period=16667, next=16667;
inline bool pulses=true;
inline void (*callback)(void*)=nullptr;
inline void *argument=nullptr;
inline void advance(uint32_t amount) {
    uint32_t target=now+amount;
    while(pulses && callback && int32_t(target-next)>=0) {
        now=next;next+=period;callback(argument);
    }
    now=target;
}
}
inline uint32_t micros(){return fake::now;}
inline void delay(unsigned ms){fake::advance(ms*1000);}
inline void delayMicroseconds(unsigned us){fake::advance(us);}
inline void pinMode(int,int){}
inline void attachInterruptArg(int,void(*cb)(void*),void*arg,int){fake::callback=cb;fake::argument=arg;fake::next=fake::now+fake::period;}
inline void detachInterrupt(int){fake::callback=nullptr;}
struct SerialStub {template<class... A> void printf(const char*,A...){} void println(const char*){}};
inline SerialStub Serial;
