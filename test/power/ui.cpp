#include "ui/PowerSettings.h"
#include "ui/I18n.h"
#include "hal/PowerSaving.h"
#include "services/ConfigStoreService.h"
#include <lvgl.h>
#include <cassert>
#include <fstream>
#include <vector>
#include <cstdlib>
static unsigned ticks=1;
static unsigned char frame[320*480*3];
static void collect(lv_obj_t *o, const lv_obj_class_t *type, std::vector<lv_obj_t*> &out) {
    if(lv_obj_check_type(o,type))out.push_back(o);
    for(unsigned i=0;i<lv_obj_get_child_count(o);++i)collect(lv_obj_get_child(o,i),type,out);
}
int main() {
    assert(ConfigStoreService::instance().begin());
    power_saving::load(); assert(!power_saving::preferences().enabled);
    lv_init(); lv_tick_set_cb([](){return ticks;}); auto *display=lv_display_create(320,480);
    static unsigned char buffer[320*40*4];
    lv_display_set_color_format(display,LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_buffers(display,buffer,nullptr,sizeof(buffer),LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display,[](lv_display_t*d,const lv_area_t*a,uint8_t*p){
        for(int y=a->y1;y<=a->y2;++y)for(int x=a->x1;x<=a->x2;++x){
            int src=((y-a->y1)*(a->x2-a->x1+1)+x-a->x1)*4,dst=(y*320+x)*3;
            frame[dst]=p[src+2];frame[dst+1]=p[src+1];frame[dst+2]=p[src];
        }lv_display_flush_ready(d);
    });
    i18n::init();i18n::apply_fonts(display);lv_sysmon_hide_performance(display);
    auto *parent=lv_screen_active();open_power_settings(parent);auto *screen=lv_screen_active();
    std::vector<lv_obj_t*> switches,choices;
    collect(screen,&lv_switch_class,switches);collect(screen,&lv_dropdown_class,choices);
    assert(switches.size()==1&&choices.size()==3);
    lv_obj_add_state(switches[0],LV_STATE_CHECKED);lv_obj_send_event(switches[0],LV_EVENT_VALUE_CHANGED,nullptr);
    lv_dropdown_set_selected(choices[0],1);lv_obj_send_event(choices[0],LV_EVENT_VALUE_CHANGED,nullptr);
    lv_dropdown_set_selected(choices[1],2);lv_obj_send_event(choices[1],LV_EVENT_VALUE_CHANGED,nullptr);
    lv_dropdown_set_selected(choices[2],2);lv_obj_send_event(choices[2],LV_EVENT_VALUE_CHANGED,nullptr);
    power_saving::load();auto p=power_saving::preferences();
    assert(p.enabled&&p.dim_seconds==30&&p.dim_percent==20&&p.sleep_seconds==60);
    ticks+=100;lv_timer_handler();lv_refr_now(display);
    if(const char *path=std::getenv("POWER_PREVIEW")){
        std::ofstream f(path,std::ios::binary);f<<"P6\n320 480\n255\n";f.write((char*)frame,sizeof(frame));
    }
    lv_screen_load(parent);lv_obj_delete(screen);ticks+=6000;lv_timer_handler();
    open_power_settings(parent);screen=lv_screen_active();switches.clear();choices.clear();
    collect(screen,&lv_switch_class,switches);collect(screen,&lv_dropdown_class,choices);
    assert(lv_obj_has_state(switches[0],LV_STATE_CHECKED));
    assert(lv_dropdown_get_selected(choices[0])==1&&lv_dropdown_get_selected(choices[1])==2&&lv_dropdown_get_selected(choices[2])==2);
    lv_obj_remove_state(switches[0],LV_STATE_CHECKED);lv_obj_send_event(switches[0],LV_EVENT_VALUE_CHANGED,nullptr);
    power_saving::load();assert(!power_saving::preferences().enabled);
    lv_screen_load(parent);lv_obj_delete(screen);ticks+=6000;lv_timer_handler();
}
