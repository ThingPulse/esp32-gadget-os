#include "experimental/NativeApp.h"
#include "experimental/NativeAppStore.h"
#include "experimental/NativeStore.h"
#include "experimental/NativeSimulator.h"
#include "ui/I18n.h"
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <string>

void apply_display_preferences(){}
static lv_obj_t *home;
static unsigned char frame[320*480*3],buffer[320*48*4];
static lv_obj_t *find(lv_obj_t *obj,const char *text){
    if(lv_obj_check_type(obj,&lv_label_class)&&!strcmp(lv_label_get_text(obj),text))return obj;
    for(unsigned i=0;i<lv_obj_get_child_count(obj);++i)if(auto *result=find(lv_obj_get_child(obj,i),text))return result;
    return nullptr;
}
static lv_obj_t *find_spinner(lv_obj_t *obj){
 if(lv_obj_check_type(obj,&lv_spinner_class))return obj;
 for(unsigned i=0;i<lv_obj_get_child_count(obj);++i)if(auto *result=find_spinner(lv_obj_get_child(obj,i)))return result;
 return nullptr;
}
static void click(const char *text){
    auto *label=find(lv_screen_active(),text);if(!label)std::cerr<<"Missing store control: "<<text<<"\n";assert(label);
    lv_obj_send_event(lv_obj_get_parent(label),LV_EVENT_CLICKED,nullptr);
    native_app::poll();native_app::poll();lv_obj_update_layout(lv_screen_active());
}
bool native_launcher_is_active(){return home&&lv_screen_active()==home;}
void native_launcher_release(){auto *old=lv_screen_active();home=nullptr;lv_screen_load(lv_obj_create(nullptr));lv_obj_delete(old);}
void native_launcher_restore(){
    auto *old=lv_screen_active();home=lv_obj_create(nullptr);lv_screen_load(home);lv_obj_delete(old);
    lv_obj_set_flex_flow(home,LV_FLEX_FLOW_ROW_WRAP);
    native_app::app_store::create_tile(home);native_app::store::create_tiles(home);
}
static void capture(const char *directory,const char *name){
    lv_obj_update_layout(lv_screen_active());lv_refr_now(nullptr);
    std::ofstream f(std::string(directory)+"/"+name+".ppm",std::ios::binary);
    f<<"P6\n320 480\n255\n";f.write((char*)frame,sizeof frame);
}
void media_remote_simulator_launch();
static uint32_t clock_ms=1;
int main(int argc,char**argv){
 assert(argc==2);lv_init();lv_tick_set_cb([](){return clock_ms;});auto*d=lv_display_create(320,480);
 lv_display_set_color_format(d,LV_COLOR_FORMAT_XRGB8888);lv_display_set_buffers(d,buffer,nullptr,sizeof buffer,LV_DISPLAY_RENDER_MODE_PARTIAL);
 lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*a,uint8_t*p){int w=a->x2-a->x1+1;for(int y=a->y1;y<=a->y2;++y)for(int x=a->x1;x<=a->x2;++x){int dest=(y*320+x)*3,src=((y-a->y1)*w+x-a->x1)*4;frame[dest]=p[src+2];frame[dest+1]=p[src+1];frame[dest+2]=p[src];}lv_display_flush_ready(d);});
 i18n::init();i18n::apply_fonts(d);lv_sysmon_hide_performance(d);native_launcher_restore();
 setenv("GADGET_MEDIA_ARTWORK_STATE","loading",1);
 media_remote_simulator_launch();lv_obj_update_layout(lv_screen_active());
 auto *spinner=find_spinner(lv_screen_active());assert(spinner&&!lv_obj_has_flag(spinner,LV_OBJ_FLAG_HIDDEN));
 assert(find(lv_screen_active(),"Loading artwork..."));clock_ms+=300;lv_timer_handler();capture(argv[1],"media-remote-loading");
 setenv("GADGET_MEDIA_ARTWORK_STATE","pending",1);clock_ms+=1100;lv_timer_handler();assert(!lv_obj_has_flag(spinner,LV_OBJ_FLAG_HIDDEN));
 setenv("GADGET_MEDIA_ARTWORK_STATE","missing",1);clock_ms+=1100;lv_timer_handler();assert(lv_obj_has_flag(spinner,LV_OBJ_FLAG_HIDDEN));
 unsetenv("GADGET_MEDIA_ARTWORK_STATE");clock_ms+=1100;lv_timer_handler();assert(lv_obj_has_flag(spinner,LV_OBJ_FLAG_HIDDEN));
 assert(find(lv_screen_active(),"Playing on your computer"));
 click("Lyrics");clock_ms+=250;lv_timer_handler();assert(find(lv_screen_active(),"A new day carries us away"));capture(argv[1],"media-remote-lyrics");
 auto *line=find(lv_screen_active(),"A new day carries us away");assert(line);assert(lv_color_eq(lv_obj_get_style_text_color(line,LV_PART_MAIN),lv_color_hex(0x63e6be)));
 setenv("GADGET_MEDIA_LYRIC_INDEX","5",1);for(unsigned i=0;i<10;i++){clock_ms+=250;lv_timer_handler();}capture(argv[1],"media-remote-lyrics-follow");
 auto *later=find(lv_screen_active(),"We take the long road home again");assert(later);assert(lv_color_eq(lv_obj_get_style_text_color(later,LV_PART_MAIN),lv_color_hex(0x63e6be)));assert(lv_obj_get_scroll_y(lv_obj_get_parent(later))>0);
 setenv("GADGET_MEDIA_PLAIN_LYRICS","1",1);clock_ms+=250;lv_timer_handler();assert(!lv_color_eq(lv_obj_get_style_text_color(later,LV_PART_MAIN),lv_color_hex(0x63e6be)));capture(argv[1],"media-remote-lyrics-plain");
 unsetenv("GADGET_MEDIA_PLAIN_LYRICS");unsetenv("GADGET_MEDIA_LYRIC_INDEX");
 click("About");clock_ms+=250;lv_timer_handler();assert(find(lv_screen_active(),"About the artist"));capture(argv[1],"media-remote-about");
 click("Player");clock_ms+=250;lv_timer_handler();
 click(LV_SYMBOL_LEFT);clock_ms+=100;lv_timer_handler();
 for(unsigned cycle=0;cycle<20;++cycle){media_remote_simulator_launch();lv_obj_update_layout(lv_screen_active());assert(find(lv_screen_active(),"Media Remote"));
  if(!cycle){assert(find(lv_screen_active(),"Golden Hour"));capture(argv[1],"media-remote");click(LV_SYMBOL_PAUSE);clock_ms+=1100;lv_timer_handler();assert(find(lv_screen_active(),LV_SYMBOL_PLAY));capture(argv[1],"media-remote-paused");for(unsigned i=0;i<15;++i){clock_ms+=250;lv_timer_handler();}click(LV_SYMBOL_NEXT);clock_ms+=1100;lv_timer_handler();assert(find(lv_screen_active(),"Coastal Drive"));}
  click(LV_SYMBOL_LEFT);clock_ms+=100;lv_timer_handler();assert(native_launcher_is_active());
 }
 puts("PASS: Media Remote real LVGL artwork, controls, rendering and 20 lifecycles");
}
