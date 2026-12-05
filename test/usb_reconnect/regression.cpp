#include "hal/UsbReconnect.h"
#include <cassert>
int main() {
 using A=UsbPowerGate::Action;
 UsbPowerGate p;
 assert(p.update(true,true,true,0)==A::None);
 assert(p.update(true,false,false,100)==A::None);
 assert(p.update(true,true,false,300)==A::None); // glitch
 assert(p.update(true,false,false,400)==A::None);
 assert(p.update(true,false,false,899)==A::None);
 assert(p.update(true,false,false,900)==A::Detach);
 assert(p.update(true,false,false,10000)==A::None); // stays off indefinitely
 assert(p.update(true,true,false,11000)==A::None);
 assert(p.update(false,false,false,11500)==A::None); // bad I2C cancels debounce
 assert(p.update(true,true,false,12000)==A::None);
 assert(p.update(true,true,false,12500)==A::Attach);
 assert(p.update(true,true,true,20000)==A::None);
 // A live host vetoes detachment even when charger evidence is absent.
 assert(p.update(true,false,false,21000)==A::None);
 assert(p.update(true,false,true,21500)==A::None);
 assert(p.update(true,false,false,22000)==A::None);
 assert(p.update(false,false,false,22500)==A::None);
 assert(p.update(true,false,false,23000)==A::None);
 assert(p.update(true,false,false,23500)==A::Detach);
 assert(p.update(true,true,false,24000)==A::None);
 assert(p.update(true,true,false,24500)==A::Attach);
 UsbPowerGate wrap;
 assert(wrap.update(true,false,false,0xffffff10u)==A::None);
 assert(wrap.update(true,false,false,0x103)==A::None);
 assert(wrap.update(true,false,false,0x104)==A::Detach);
 UsbPowerGate battery;
 assert(battery.update(false,false,false,0)==A::None);
 assert(battery.update(true,false,false,100)==A::None);
 assert(battery.update(true,false,false,600)==A::Detach); // battery boot
 assert(battery.update(true,false,false,60000)==A::None);
 assert(battery.update(true,true,false,60100)==A::None);
 assert(battery.update(true,true,false,60600)==A::Attach);
}
