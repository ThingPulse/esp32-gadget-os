#if defined(GADGET_OS_DISPLAY_TE_BENCHMARK) && GADGET_OS_DISPLAY_TE_BENCHMARK
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <algorithm>
#include <cstring>
#include <cstdarg>
#include <cstdio>
#include <ColorKitPro.h>
#include "hal/ProDisplayTe.h"
#include "hal/ProDisplayTransfer.h"

namespace {
ColorKitPro lcd; // Same 40 MHz configured bus as the normal v3 build.
ProDisplayTe te;
constexpr int Width=320, Height=480, Rows=32, Samples=120;
uint16_t *strip;
bool synchronized=GADGET_OS_TE_BENCHMARK_INITIAL;
unsigned phase_delay_us=0;
bool automatic=false;
bool checkerboard=false;
uint32_t dropped_reports=0, previous_frame_start=0, max_interval_us=0;
void report(const char *format, ...) {
  char line[640];
  va_list args;va_start(args,format);
  const int length=vsnprintf(line,sizeof(line),format,args);va_end(args);
  if(length<=0)return;
  if(static_cast<size_t>(length)>=sizeof(line) || Serial.availableForWrite()<length){++dropped_reports;return;}
  if(Serial.write(reinterpret_cast<const uint8_t*>(line),length)!=static_cast<size_t>(length))++dropped_reports;
}
uint32_t mode_started=0;
uint16_t pattern[2][Width];
unsigned sample_count=0;
uint32_t times[Samples], transfer_total=0, wait_total=0, timeout_start=0;
void mode(unsigned selection) {
  synchronized=selection!=0;
  phase_delay_us=selection==2 ? te.sample().period_us/2 : 0;
  mode_started=millis();
  lcd.fillRect(0,0,Width,Rows,TFT_BLACK);
  lcd.setTextColor(TFT_WHITE,TFT_BLACK);lcd.setTextSize(2);lcd.setCursor(4,7);
  lcd.print(selection==0 ? "0: TE OFF" : selection==1 ? "1: TE ON" : "2: TE HALF-PHASE");
  sample_count=transfer_total=wait_total=0;timeout_start=te.timeouts();
  report("TE_MODE,requested=%u,signal_usable=%u,phase_us=%u\n",synchronized,te.enabled(),phase_delay_us);
}
void frame() {
  const uint32_t start=micros();
  if(previous_frame_start)max_interval_us=std::max(max_interval_us,uint32_t(start-previous_frame_start));
  previous_frame_start=start;
  uint32_t wait=0,transfer=0;
  // Build two alternating checkerboard rows before waiting. All later strips
  // are memcpy only, so drawing no longer pauses the panel transfer for ~28 ms.
  unsigned phase=(millis()/4)%640;int bar=phase<320?phase:640-phase;
  for(int parity=0;parity<2;++parity)for(int x=0;x<Width;++x) {
    uint16_t color=checkerboard && ((x/32+parity)&1) ? 0x2104 : 0;
    if(x>=bar-12&&x<bar+12)color=0xffff;
    pattern[parity][x]=color;
  }
  for(int y=Rows;y<Height;y+=Rows) {
    const int rows=std::min(Rows,Height-y);
    for(int row=0;row<rows;++row)
      memcpy(strip+row*Width,pattern[((y+row)/32)&1],Width*2);
    if(y==Rows&&synchronized){
      uint32_t t=micros();
      if(te.wait() && phase_delay_us)delayMicroseconds(phase_delay_us);
      wait=micros()-t;
    }
    lv_area_t area={0,y,Width-1,y+rows-1};uint32_t t=micros();
    pro_display_write(lcd,area,reinterpret_cast<uint8_t*>(strip),true);
    transfer+=micros()-t;
  }
  times[sample_count++]=micros()-start;transfer_total+=transfer;wait_total+=wait;
  if(sample_count==Samples) {
    uint64_t total=0;for(auto t:times)total+=t;
    std::sort(times,times+Samples);auto pulse=te.sample();
    report("TE_RESULT,requested=%u,active=%u,phase_us=%u,frames=%u,mean_us=%lu,p50_us=%lu,p95_us=%lu,max_us=%lu,transfer_us=%lu,wait_us=%lu,timeouts=%lu,edges=%lu,period_us=%lu,internal_free=%u,internal_largest=%u,psram_free=%u,max_interval_us=%lu,dropped_reports=%lu,checkerboard=%u\n",
      synchronized,te.enabled(),phase_delay_us,Samples,(unsigned long)(total/Samples),(unsigned long)times[Samples/2],(unsigned long)times[Samples*95/100],(unsigned long)times[Samples-1],
      (unsigned long)(transfer_total/Samples),(unsigned long)(wait_total/Samples),(unsigned long)(te.timeouts()-timeout_start),(unsigned long)pulse.edges,(unsigned long)pulse.period_us,
      (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),(unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),(unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),(unsigned long)max_interval_us,(unsigned long)dropped_reports,checkerboard);
    sample_count=transfer_total=wait_total=0;timeout_start=te.timeouts();
  }
}
}
void setup() {
  Serial.setTxBufferSize(1024);Serial.begin(115200);Serial.setTxTimeoutMs(0);delay(3000);lcd.init();lcd.setRotation(0);lcd.setColorDepth(16);lcd.setBrightness(180);
  strip=static_cast<uint16_t*>(heap_caps_malloc(Width*Rows*2,MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA|MALLOC_CAP_8BIT));
  if(!strip){Serial.println("TE_ERROR,strip_allocation_failed");return;}
  te.begin(lcd,PIN_TFT_TE);
  report("TE_META,320x480,clock_hz=40000000,strip_rows=32,header_rows=32,pattern=row-copy,network=off,keys=0:off/1:TE/2:half-phase/a:auto/c:checkerboard,logging=nonblocking\n");
  mode(synchronized);
}
void loop() {
  if(!strip){delay(100);return;}
  if(Serial.available()){char key=Serial.read();if(key>='0'&&key<='2'){automatic=false;mode(key-'0');}else if(key=='a'){automatic=true;mode(0);}else if(key=='c'){checkerboard=!checkerboard;}}
  if(automatic && uint32_t(millis()-mode_started)>=15000)mode(!synchronized?1:phase_delay_us?0:2);
  frame();delay(1);
}
#endif
