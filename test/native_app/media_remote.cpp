#include "experimental/CompanionMedia.h"
#include <ArduinoJson.h>
#include <cassert>
#include <cstring>
#include <string>
#include <cstdio>
#include "../../experiments/native-app/example/media_remote.c"
struct Node {std::string text;bool visible=true,enabled=true;int value=0;unsigned preset=0;int scroll=0;};static Node nodes[128];static unsigned count;static std::string lyrics;static bool dragging=false;static std::string details;static std::string snapshot;static uint32_t snapshot_age;static bool paired_test=true;static unsigned sent=0;static bool queue_full=false;
static gadget_handle create(gadget_handle,uint32_t,const char*t,gadget_callback,void*){assert(count<128);auto*p=&nodes[count++];*p={t?t:""};return p;}
static int32_t box(gadget_handle,int32_t,int32_t,int32_t,int32_t){return 0;}
static int32_t style(gadget_handle h,uint32_t v){((Node*)h)->preset=v;if(v==GADGET_STYLE_DISABLED)((Node*)h)->enabled=false;if(v==GADGET_STYLE_ENABLED)((Node*)h)->enabled=true;return 0;}
static int32_t text(gadget_handle h,const char*t){assert(strlen(t)<=160);((Node*)h)->text=t;return 0;}
static int32_t visible(gadget_handle h,uint32_t v){((Node*)h)->visible=v;return 0;}
static int32_t value(gadget_handle h,int32_t v){assert(v>=0&&v<=100);((Node*)h)->value=v;return 0;}
static int32_t wrap(gadget_handle){return 0;}
static gadget_handle timer(uint32_t,gadget_callback,void*){return nodes;}
static int32_t read_channel(const char*c,char*out,uint32_t n,uint32_t*a){if(!strcmp(c,"lyrics")){if(lyrics.empty())return -1;strcpy(out,lyrics.c_str());*a=snapshot_age;return lyrics.size();}if(!strcmp(c,"details")){if(details.empty())return -1;strcpy(out,details.c_str());*a=snapshot_age;return details.size();}assert(!strcmp(c,"playback"));if(!paired_test)return -2;if(snapshot.empty())return -1;assert(snapshot.size()<n);strcpy(out,snapshot.c_str());*a=snapshot_age;return snapshot.size();}
static int32_t json_num(const char*j,uint32_t n,const char*k,int32_t,int32_t*out){JsonDocument d;if(deserializeJson(d,j,n)||!d[k].is<int32_t>())return -1;*out=d[k].as<int32_t>();return 0;}
static int32_t json_str(const char*j,uint32_t n,const char*k,char*out,uint32_t cap){JsonDocument d;if(deserializeJson(d,j,n)||!d[k].is<const char*>())return -1;const char*s=d[k];if(strlen(s)>=cap)return -1;strcpy(out,s);return strlen(s);}
int main(){
 native_app::companion::MediaState state;assert(state.enqueue("tab","next",100)==0);assert(state.enqueue("tab","next",101)==-1);assert(state.take(200).find("next")!=std::string::npos);assert(state.take(201)=="{}");assert(state.enqueue("tab","shell",300)==-1);assert(state.enqueue("tab","play",300)==0);assert(state.take(3300)=="{}");assert(state.enqueue("tab","next",4000)==0);state.clear();assert(state.take(4100)=="{}");
 const std::string id(64,'a');
 for(unsigned offset=0;offset<51200;offset+=800){std::string j="{\"id\":\""+id+"\",\"offset\":"+std::to_string(offset)+",\"hex\":\""+std::string(1600,'f')+"\"}";if(offset==800){auto bad=j;bad[bad.find("800")]='9';assert(state.artwork(bad.data(),bad.size())==409);}assert(state.artwork(j.data(),j.size())==200);if(offset<50400)assert(!state.image(id.c_str()));}
 assert(state.image(id.c_str())->size()==51200);assert(state.image(id.c_str())->at(0)==255);state.clear();assert(!state.image(id.c_str()));
 gadget_ui_api u{};u.struct_size=sizeof u;u.create=create;u.box=box;u.style=style;u.text=text;u.value=value;u.visible=visible;u.selected=style;u.align=style;u.wrap=wrap;u.reserve=[](uint32_t)->int32_t{return 0;};u.scroll=style;u.scroll_y=[](gadget_handle h,int32_t y)->int32_t{if(y>=0)((Node*)h)->scroll=y;return ((Node*)h)->scroll;};u.interaction_active=[](gadget_handle)->int32_t{return dragging?1:0;};
 gadget_host_api api{};api.struct_size=sizeof api;api.major=1;api.minor=12;api.ui=&u;api.timer_create=timer;api.json_string=json_str;api.json_number_scaled=json_num;api.companion_channel_read=read_channel;api.media_command=[](const char*,const char*)->int32_t{if(queue_full)return -1;++sent;return 0;};api.media_image=[](gadget_handle,const char*)->int32_t{return -1;};
 gadget_app_lifecycle lifecycle{sizeof lifecycle};char*args[]={(char*)&api,(char*)&lifecycle};assert(gadget_app_entry(2,args)==0);assert(!((Node*)buttons[1])->enabled);
 snapshot=R"({"schema":1,"available":1,"age":0,"target":"tab","source":"spotify-desktop","title":"A song","artist":"An artist","playing":1,"position":60,"duration":180,"play":1,"pause":1,"next":1,"previous":0})";read_snapshot();assert(live);assert(((Node*)title)->text=="A song");assert(((Node*)progress)->value==33);assert(!((Node*)buttons[0])->enabled);command((void*)"toggle");command((void*)"toggle");assert(sent==1);
 details=R"({"target":"tab","release_date":"1988","state":"ready"})";read_snapshot();assert(((Node*)release)->text=="Released 1988");
 details=R"({"target":"other","release_date":"1990"})";read_snapshot();assert(((Node*)release)->text.empty());
 details.clear();read_snapshot();assert(((Node*)release)->text.empty());
 JsonDocument timing_doc;deserializeJson(timing_doc,snapshot);timing_doc["position_ms"]=60800;snapshot.clear();serializeJson(timing_doc,snapshot);snapshot_age=400;read_snapshot();assert(position==61);
 timing_doc["playing"]=0;snapshot.clear();serializeJson(timing_doc,snapshot);read_snapshot();assert(position==60);
 // Navigation stays enabled immediately, including the quick second Previous
 // needed by players that restart the current song on the first press.
 timing_doc["previous"]=1;snapshot.clear();serializeJson(timing_doc,snapshot);read_snapshot();
 command((void*)"previous");assert(sent==2);read_snapshot();assert(((Node*)buttons[0])->enabled);
 queue_full=true;command((void*)"previous");assert(sent==2&&previous_pending);tick(nullptr);assert(sent==2);
 queue_full=false;tick(nullptr);assert(sent==3&&!previous_pending);tick(nullptr);assert(sent==3);
 // Deferred taps expire without being replayed later.
 queue_full=true;command((void*)"previous");for(unsigned i=0;i<5;i++)tick(nullptr);assert(!previous_pending);queue_full=false;tick(nullptr);assert(sent==3);
 // A changed target cancels the deferred tap.
 queue_full=true;command((void*)"previous");timing_doc["target"]="new-track";snapshot.clear();serializeJson(timing_doc,snapshot);queue_full=false;tick(nullptr);assert(!previous_pending&&sent==3);

 // A scrollable timed list follows the active row, pauses follow during a drag,
 // and resets for untimed lyrics and a new player target.
 details=R"({"target":"new-track","state":"ready","kind":"synced","lyrics_id":"lyrics-a","lyrics_total":3,"lyrics_current":1})";
 lyrics=R"({"target":"new-track","id":"lyrics-a","total":3,"offset":0,"count":3,"text0":"First demo line","at0":0,"text1":"Current demo line","at1":1000,"text2":"Next demo line","at2":2000})";
 select_page((void*)1);read_snapshot();assert(((Node*)lyric_list)->visible);assert(((Node*)lyric_labels[1])->text=="Current demo line");assert(((Node*)lyric_labels[1])->preset==GADGET_STYLE_ACCENT);
 dragging=true;((Node*)lyric_list)->scroll=42;read_snapshot();assert(!lyric_following);dragging=false;lyric_navigation((void*)1);read_snapshot();assert(lyric_following);
 details=R"({"target":"new-track","state":"ready","kind":"synced","lyrics_id":"long-song","lyrics_total":72,"lyrics_current":70})";
 lyrics=R"({"target":"new-track","id":"long-song","total":72,"offset":64,"count":8,"text6":"A later verse","at6":70000})";
 read_snapshot();assert(lyric_page==1);assert(((Node*)lyric_labels[6])->text=="A later verse");assert(((Node*)lyric_labels[6])->preset==GADGET_STYLE_ACCENT);
 lyric_navigation((void*)0);read_snapshot();assert(lyric_page==0&&!lyric_following);
 lyric_navigation((void*)1);read_snapshot();assert(lyric_page==1&&lyric_following);
 details=R"({"target":"new-track","state":"ready","kind":"plain","lyrics_id":"lyrics-b","lyrics_total":1,"lyrics_current":-1})";
 lyrics=R"({"target":"new-track","id":"lyrics-b","total":1,"offset":0,"count":1,"text0":"Untimed demo line","at0":-1})";
 read_snapshot();assert(((Node*)lyric_labels[0])->preset!=GADGET_STYLE_ACCENT);assert(!((Node*)lyric_follow)->enabled);assert(((Node*)lyric_labels[0])->text=="Untimed demo line");
 // Stale and oversized chunks cannot overwrite the current document.
 lyrics=R"({"target":"old-track","id":"lyrics-b","total":1,"offset":0,"count":1,"text0":"Wrong song"})";read_snapshot();assert(((Node*)lyric_labels[0])->text=="Untimed demo line");
 lyrics=R"({"target":"new-track","id":"lyrics-b","total":1,"offset":255,"count":10,"text0":"Wrong row"})";read_snapshot();assert(((Node*)lyric_labels[0])->text=="Untimed demo line");
 select_page((void*)0);read_snapshot();assert(!((Node*)lyric_list)->visible);
 snapshot_age=7000;tick(nullptr);assert(!live);assert(!((Node*)buttons[1])->enabled);command((void*)"toggle");assert(sent==3);
 paired_test=false;tick(nullptr);assert(((Node*)status)->text=="Pair in Add apps > Pair computer");lifecycle.shutdown();
 puts("PASS: media queue expiry/at-most-once, ordered artwork, stale UI, controls and pairing");
}
