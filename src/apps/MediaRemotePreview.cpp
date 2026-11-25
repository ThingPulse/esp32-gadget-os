/* Desktop-only adapter: runs the exact installable app source against LVGL.
 * It does not pretend to execute an Xtensa ELF on the desktop. */
#ifndef ARDUINO
#include "AppRegistry.h"
#include "experimental/NativeUi.h"
#include "experimental/NativeSettings.h"
#include "ui/I18n.h"
#include "ui/UiNav.h"
#include <ArduinoJson.h>
#include <fstream>
#include <iterator>
#include <cstdlib>
#include <cmath>
#include <climits>
#include <cstring>
#include <ctime>
#include "../../experiments/native-app/sdk/gadget_app.h"
#define MEDIA_UNUSED_URL "https://preview.invalid/usage"
#define gadget_app_entry media_remote_preview_entry
namespace media_source {
#include "../../experiments/native-app/example/media_remote.c"
}
#undef gadget_app_entry
#undef MEDIA_UNUSED_URL
namespace {
lv_obj_t *screen_obj, *home;
lv_timer_t *app_timer;
gadget_app_lifecycle lifecycle;
bool closing=false;
const char *sample=R"({"schema":1,"available":1,"age":0,"target":"demo-tab","source":"spotify-desktop","title":"Golden Hour","artist":"North Coast - Demo","playing":1,"position":84,"duration":222,"play":1,"pause":1,"next":1,"previous":1,"art":"demo"})";
bool preview_playing=true;unsigned preview_track=0;

void log_message(const char *s){printf("[Media Remote preview] %s\n",s);}
gadget_handle timer_create(uint32_t ms,gadget_callback cb,void *user){
 struct TimerContext {gadget_callback callback;void *user;};static TimerContext context;context={cb,user};app_timer=lv_timer_create([](lv_timer_t *t){auto *c=static_cast<TimerContext*>(lv_timer_get_user_data(t));if(!closing)c->callback(c->user);},ms,&context);return app_timer;
}
void close_app(){if(closing)return;closing=true;native_app::ui::suspend();lv_async_call([](void*){if(app_timer)lv_timer_delete(app_timer);app_timer=nullptr;native_app::ui::end();native_app::settings::end();if(lifecycle.shutdown)lifecycle.shutdown();ui_load_screen(home,true);},nullptr);}
void dispatch(gadget_callback cb,void *user){if(!closing&&cb)cb(user);}
int32_t setting_get(const char *k,char *v,uint32_t n){return closing?-1:native_app::settings::get(k,v,n);}
int32_t setting_set(const char *k,const char *v){return closing?-1:native_app::settings::set(k,v);}
int32_t channel_read(const char *channel,char *out,uint32_t cap,uint32_t *age_ms){
 if(!channel||!age_ms)return -1;*age_ms=0;
 if(!strcmp(channel,"lyrics")){
  const char *lines[]={"The morning light is on the sea","A new day carries us away","We follow where the wind will lead","Beyond the hills and open fields","The evening paints the water gold","We take the long road home again","A quiet sky above the shore","Tomorrow brings another dawn"};
  JsonDocument d;d["target"]="demo-tab";d["id"]="preview-lyrics";d["total"]=8;d["offset"]=0;d["count"]=8;
  for(int i=0;i<8;i++){d["text"+std::to_string(i)]=lines[i];d["at"+std::to_string(i)]=i*1000;}
  auto n=measureJson(d);if(n>=cap)return -1;serializeJson(d,out,cap);return n;
 }
 if(!strcmp(channel,"details")){
  const char *details=R"({"target":"demo-tab","state":"ready","release_date":"1988-07-18","kind":"synced","lyrics_id":"preview-lyrics","lyrics_total":8,"lyrics_current":1,"lyric0":"The morning light is on the sea","lyric1":"A new day carries us away","lyric2":"We follow where the wind will lead","about0":"North Coast is a fictional band used to preview the Media Remote screen.","about1":"This sample shows where a short song or artist introduction would appear.","about2":"Real information is fetched from Wikipedia when a matching article is found.","about_kind":"About the artist","url":"https://en.wikipedia.org/"})";
  JsonDocument d;deserializeJson(d,details);
  if(const char *index=getenv("GADGET_MEDIA_LYRIC_INDEX"))d["lyrics_current"]=atoi(index);
  if(getenv("GADGET_MEDIA_PLAIN_LYRICS")){d["kind"]="plain";d["lyrics_current"]=-1;}
  size_t size=measureJson(d);if(size>=cap)return -1;serializeJson(d,out,cap);return size;
 }
 if(strcmp(channel,"playback"))return -1;
 std::string body=sample;const char *path=getenv("GADGET_MEDIA_SNAPSHOT");
 if(path){std::ifstream f(path);body.clear();char c;while(body.size()<=2048&&f.get(c))body+=c;if(body.empty())return -1;}
 JsonDocument d;if(body.size()>2048||deserializeJson(d,body))return -1;
 if(d["generated_at"].is<int64_t>()){auto delta=std::max<int64_t>(0,std::time(nullptr)-d["generated_at"].as<int64_t>());if(delta>=604800)return -1;*age_ms=static_cast<uint32_t>(delta*1000);}
 if(!path){d["playing"]=preview_playing?1:0;d["title"]=preview_track%2?"Coastal Drive":"Golden Hour";}
 const char *art_state=getenv("GADGET_MEDIA_ARTWORK_STATE");
 if(art_state&&(!strcmp(art_state,"missing")||!strcmp(art_state,"pending"))){d["art"]="";d["art_loading"]=!strcmp(art_state,"pending")?1:0;}
 size_t n=measureJson(d);if(n>=cap)return -1;serializeJson(d,out,cap);return n;
}
int32_t json_string(const char*s,uint32_t n,const char*k,char*out,uint32_t cap){JsonDocument d;if(!s||n>2048||deserializeJson(d,s,n)||!d[k].is<const char*>())return -1;const char*v=d[k];size_t len=strlen(v);if(len>=cap)return -1;memcpy(out,v,len+1);return len;}
int32_t json_number(const char *s,uint32_t n,const char *key,int32_t scale,int32_t *out){
 if(!s || !n || n>2048 || !out || scale<1)return -1;JsonDocument doc;
 if(deserializeJson(doc,s,n) || !doc.is<JsonObject>() || !doc[key].is<double>())return -1;
 double v=std::round(doc[key].as<double>()*scale);if(!std::isfinite(v)||v<INT32_MIN||v>INT32_MAX)return -1;*out=(int32_t)v;return 0;
}
void launch(){
 home=lv_screen_active();screen_obj=lv_obj_create(nullptr);closing=false;
 lv_obj_set_style_bg_color(screen_obj,lv_color_hex(0x172131),0);
 lv_obj_set_style_text_color(screen_obj,lv_color_white(),0);
 lv_obj_set_style_text_font(screen_obj,LV_FONT_DEFAULT,0);
 lv_obj_set_flex_flow(screen_obj,LV_FLEX_FLOW_COLUMN);
 lv_obj_set_flex_align(screen_obj,LV_FLEX_ALIGN_CENTER,LV_FLEX_ALIGN_CENTER,LV_FLEX_ALIGN_CENTER);
 native_app::ui::begin(screen_obj,dispatch);native_app::settings::begin("media-remote-preview");
 static const gadget_host_api api={sizeof(api),1,12,log_message,nullptr,nullptr,nullptr,nullptr,timer_create,close_app,nullptr,json_number,&native_app::ui::api,setting_get,setting_set,nullptr,nullptr,[]()->int32_t{return 0;},json_string,nullptr,nullptr,channel_read,nullptr,
 [](const char*,const char*action)->int32_t{if(!strcmp(action,"play"))preview_playing=true;else if(!strcmp(action,"pause"))preview_playing=false;else ++preview_track;return 0;},
 [](gadget_handle image,const char*)->int32_t{const char *state=getenv("GADGET_MEDIA_ARTWORK_STATE");if(state&&!strcmp(state,"loading"))return -1;static uint16_t pixels[160*160];for(unsigned y=0;y<160;++y)for(unsigned x=0;x<160;++x){bool sun=(int(x)-108)*(int(x)-108)+(int(y)-52)*(int(y)-52)<28*28;unsigned r=sun?248:y>110?23:40+y/2,g=sun?219:y>110?60:85+y/3,b=sun?165:y>110?64:100;pixels[y*160+x]=(r>>3)<<11|(g>>2)<<5|(b>>3);}return native_app::ui::image_rgb565(image,(const uint8_t*)pixels,160,160);}};
 lifecycle={sizeof(lifecycle),1,2,nullptr};char *args[]={(char*)&api,(char*)&lifecycle};
 ui_load_screen(screen_obj,false);media_source::media_remote_preview_entry(2,args);

}
#if !GADGET_OS_APP_STORE_SIMULATOR
APP_REGISTER_COLOR_RANK("Media Remote\nPreview",LV_SYMBOL_LIST,launch,0x237e77,91);
#endif
}
void media_remote_simulator_launch(){launch();}
#endif
