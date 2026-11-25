#include <stddef.h>
#ifndef GADGET_APP_H
#include "gadget_app.h"
#endif
static const gadget_host_api *host;static const gadget_ui_api *ui;
static gadget_handle title,artist,release,source,cover,placeholder,spinner,status,progress,timing,buttons[3];
static gadget_handle tabs[3],detail_lines[3],detail_heading,detail_footer,detail_qr;static unsigned page;
static char qr_url[161];static char target[49],art[65],shown_art[65];static unsigned live,playing,capabilities[3],busy,position,duration,previous_pending;static char previous_target[49];
static void copy(char*d,const char*s,unsigned n){unsigned i=0;while(i+1<n&&s[i]){d[i]=s[i];++i;}d[i]=0;}
static int same(const char*a,const char*b){while(*a&&*a==*b){++a;++b;}return *a==*b;}
static int32_t number(const char*j,unsigned n,const char*k){int32_t v=-1;if(host->json_number_scaled(j,n,k,1,&v))return -1;return v;}
static void string(const char*j,unsigned n,const char*k,char*out,unsigned cap){if(host->json_string(j,n,k,out,cap)<0)out[0]=0;}
static void command(void*u){
 const char*action=(const char*)u;if(!live)return;
 if(same(action,"toggle")){if(busy)return;action=playing?"pause":"play";}
 if(same(action,"previous")&&!capabilities[0])return;
 if(!same(action,"previous"))previous_pending=0;
 else if(previous_pending)return; /* At most one extra intentional tap. */
 if(host->media_command(target,action)==0){busy=3;ui->text(status,"Sending...");}
 else if(same(action,"previous")){copy(previous_target,target,sizeof previous_target);previous_pending=5;ui->text(status,"Sending...");}
 else ui->text(status,"Please wait, then try again.");
}
static void close_app(void*u){(void)u;host->request_close();}
static void shutdown(void){host=0;}
static char*digits(char*p,unsigned n){if(n>=10)p=digits(p,n/10);*p++=(char)('0'+n%10);return p;}
static char*time_text(char*p,unsigned n){p=digits(p,n/60);*p++=':';*p++=(char)('0'+n%60/10);*p++=(char)('0'+n%10);return p;}
#define LYRIC_LIMIT 256
#define LYRIC_PAGE 64
#define LYRIC_HEIGHT 56
static gadget_handle lyric_list,lyric_labels[LYRIC_PAGE],lyric_previous,lyric_follow,lyric_next;
static char lyric_text[LYRIC_LIMIT][57],lyric_id[33],lyric_target[49];
static unsigned char lyric_loaded[LYRIC_LIMIT];static int32_t lyric_at[LYRIC_LIMIT];
static unsigned lyric_total,lyric_page,lyric_following;static int32_t lyric_current,last_lyric_scroll;static unsigned lyric_synced;
static void lyric_navigation(void *u){
 unsigned action=(unsigned)(uintptr_t)u;
 if(action==1){lyric_following=1;return;}
 lyric_following=0;if(action==0&&lyric_page)lyric_page--;if(action==2&&(lyric_page+1)*LYRIC_PAGE<lyric_total)lyric_page++;
 ui->scroll_y(lyric_list,0);last_lyric_scroll=0;
}
static void reset_lyrics(void){
 lyric_total=lyric_page=lyric_synced=0;lyric_current=-1;lyric_following=1;last_lyric_scroll=0;lyric_id[0]=lyric_target[0]=0;
 for(unsigned i=0;i<LYRIC_LIMIT;i++){lyric_loaded[i]=0;lyric_text[i][0]=0;lyric_at[i]=-1;}
 ui->scroll_y(lyric_list,0);
}
static void lyric_visibility(unsigned visible){
 ui->visible(lyric_list,visible);ui->visible(lyric_previous,visible);ui->visible(lyric_follow,visible);ui->visible(lyric_next,visible);
}
static void receive_lyrics(void){
 char j[2049],key[49],id[33],field[16],text[57];uint32_t age=0;
 int n=host->companion_channel_read("lyrics",j,sizeof j,&age);if(n<=0||age>=6000)return;
 string(j,n,"target",key,sizeof key);string(j,n,"id",id,sizeof id);if(!same(key,target)||!same(id,lyric_id))return;
 int32_t total=number(j,n,"total"),offset=number(j,n,"offset"),count=number(j,n,"count");
 if(total!=(int32_t)lyric_total||offset<0||count<1||count>10||offset+count>total)return;
 for(int32_t i=0;i<count;i++){
  copy(field,"text",sizeof field);char *end=digits(field+4,(unsigned)i);*end=0;
  if(host->json_string(j,n,field,text,sizeof text)<0)continue;
  copy(lyric_text[offset+i],text,sizeof lyric_text[0]);lyric_loaded[offset+i]=1;
  copy(field,"at",sizeof field);end=digits(field+2,(unsigned)i);*end=0;lyric_at[offset+i]=number(j,n,field);
 }
}
static void render_lyrics(const char *j,unsigned n){
 char id[33],kind[32];string(j,n,"lyrics_id",id,sizeof id);string(j,n,"kind",kind,sizeof kind);
 int32_t total=number(j,n,"lyrics_total"),current=number(j,n,"lyrics_current");
 if(!id[0]||total<1||total>LYRIC_LIMIT)return;
 if(!same(id,lyric_id)||!same(target,lyric_target)||total!=(int32_t)lyric_total){reset_lyrics();copy(lyric_id,id,sizeof lyric_id);copy(lyric_target,target,sizeof lyric_target);lyric_total=(unsigned)total;}
 lyric_synced=same(kind,"synced");lyric_current=lyric_synced&&current>=0&&current<total?current:-1;
 receive_lyrics();
 if(page!=1)return;
 lyric_visibility(1);for(unsigned i=0;i<3;i++)ui->visible(detail_lines[i],0);
 int32_t scroll=ui->scroll_y(lyric_list,-1);unsigned interacting=ui->interaction_active(lyric_list)>0;
 if(interacting&&scroll!=last_lyric_scroll)lyric_following=0;
 if(lyric_following&&lyric_current>=0&&!interacting){
  unsigned next=(unsigned)lyric_current/LYRIC_PAGE;
  if(next!=lyric_page){lyric_page=next;ui->scroll_y(lyric_list,0);scroll=0;}
 }
 unsigned start=lyric_page*LYRIC_PAGE;
 for(unsigned i=0;i<LYRIC_PAGE;i++){
  unsigned at=start+i;ui->visible(lyric_labels[i],at<lyric_total);
  if(at>=lyric_total)continue;
  ui->text(lyric_labels[i],lyric_loaded[at]?lyric_text[at]:"...");
  unsigned active=lyric_current>=0&&(at==(unsigned)lyric_current||(lyric_loaded[at]&&lyric_loaded[lyric_current]&&lyric_at[at]==lyric_at[lyric_current]));
  ui->style(lyric_labels[i],active?GADGET_STYLE_ACCENT:lyric_current>=0&&at<(unsigned)lyric_current?GADGET_STYLE_MUTED:GADGET_STYLE_WHITE);
 }
 if(lyric_following&&lyric_current>=0&&!interacting){
  int32_t desired=(lyric_current-(int32_t)start)*LYRIC_HEIGHT-100;if(desired<0)desired=0;
  int32_t delta=desired-scroll,step=delta/2;if(!step&&delta)step=delta>0?1:-1;
  ui->scroll_y(lyric_list,scroll+step);
 }
 last_lyric_scroll=ui->scroll_y(lyric_list,-1);
 ui->style(lyric_previous,lyric_page?GADGET_STYLE_ENABLED:GADGET_STYLE_DISABLED);
 ui->style(lyric_next,(lyric_page+1)*LYRIC_PAGE<lyric_total?GADGET_STYLE_ENABLED:GADGET_STYLE_DISABLED);
 ui->style(lyric_follow,lyric_synced?GADGET_STYLE_ENABLED:GADGET_STYLE_DISABLED);ui->selected(lyric_follow,lyric_synced&&lyric_following);
 ui->text(detail_footer,number(j,n,"lyrics_truncated")==1?"First 256 lines - LRCLIB":lyric_synced?"Synced lyrics - LRCLIB":"No timing available - scroll to read\nLRCLIB");
}
static void read_details(void){
 char j[2049],text[161],key[49];uint32_t age=0;int n=host->companion_channel_read("details",j,sizeof j,&age);
 unsigned valid=live&&n>0&&age<6000;
 if(valid){string(j,n,"target",key,sizeof key);valid=same(key,target);}
 lyric_visibility(page==1&&valid&&number(j,n,"lyrics_total")>0&&number(j,n,"lyrics_total")<=LYRIC_LIMIT);
 if(valid){char id[33];string(j,n,"lyrics_id",id,sizeof id);if(id[0]&&number(j,n,"lyrics_total")>0){if(page!=1)render_lyrics(j,n);}else if(lyric_total)reset_lyrics();}
 else if(lyric_total)reset_lyrics();
 ui->text(release,"");
 if(page==0){if(valid){string(j,n,"release_date",text,32);if(text[0]){char date[48];copy(date,"Released ",sizeof date);copy(date+9,text,sizeof date-9);ui->text(release,date);}}return;}
 const char *message="No matching lyrics";
 if(valid){string(j,n,"state",text,sizeof text);if(same(text,"off"))message="Enable lyrics and info in Companion";else if(same(text,"loading"))message="Looking up this song...";else if(same(text,"error"))message="Lookup unavailable. Try another track.";}
 else message=live?"Waiting for song information":"Start playback on your computer";
 for(unsigned i=0;i<3;i++){ui->text(detail_lines[i],"");ui->align(detail_lines[i],page==2?0:1);ui->style(detail_lines[i],page==2?GADGET_STYLE_WHITE:GADGET_STYLE_MUTED);}
 ui->visible(detail_qr,0);ui->text(detail_footer,"");ui->text(detail_heading,page==1?"Lyrics":"About");
 if(page==1){
  if(valid&&number(j,n,"lyrics_total")>0&&number(j,n,"lyrics_total")<=LYRIC_LIMIT){render_lyrics(j,n);return;}
  if(valid){string(j,n,"kind",text,sizeof text);
   if(same(text,"synced")||same(text,"excerpt")||same(text,"plain")){unsigned synced=same(text,"synced");if(synced)ui->style(detail_lines[1],GADGET_STYLE_ACCENT);
    string(j,n,"lyric0",text,sizeof text);ui->text(detail_lines[0],text);string(j,n,"lyric1",text,sizeof text);ui->text(detail_lines[1],text);string(j,n,"lyric2",text,sizeof text);ui->text(detail_lines[2],text);
    ui->text(detail_footer,synced?"Synced lyrics - LRCLIB":"Untimed lyrics - update Companion\nfor scrolling");return;}
   if(same(text,"instrumental"))message="Instrumental - no lyrics";
  }ui->text(detail_lines[1],message);
 }else{
  if(valid){string(j,n,"about0",text,sizeof text);if(text[0]){
   ui->text(detail_lines[0],text);string(j,n,"about1",text,sizeof text);ui->text(detail_lines[1],text);string(j,n,"about2",text,sizeof text);ui->text(detail_lines[2],text);
   string(j,n,"about_kind",text,sizeof text);ui->text(detail_heading,text);
   string(j,n,"url",text,sizeof text);if(text[0]){if(!same(qr_url,text)&&ui->qr(detail_qr,text,80)==0)copy(qr_url,text,sizeof qr_url);ui->visible(detail_qr,qr_url[0]!=0);}ui->text(detail_footer,"Wikipedia / CC BY-SA\nScan for full article");return;}
  }ui->text(detail_lines[1],same(message,"No matching lyrics")?"No background information":message);
 }
}
static void select_page(void *user){page=(unsigned)(uintptr_t)user;}
static void read_snapshot(void){
 char j[2049],text[161],error[101];uint32_t age=0;int n=host->companion_channel_read("playback",j,sizeof j,&age);live=0;
 if(n>0&&number(j,n,"schema")==1&&age<6000&&number(j,n,"available")==1){
  int32_t observed=number(j,n,"age");string(j,n,"target",target,sizeof target);
  live=observed>=0&&observed<=5&&age+(unsigned)observed*1000<6000&&target[0];
  if(live){
   playing=number(j,n,"playing")==1;string(j,n,"title",text,sizeof text);ui->text(title,text[0]?text:"Untitled");string(j,n,"artist",text,sizeof text);ui->text(artist,text);
   string(j,n,"source",text,sizeof text);ui->text(source,same(text,"spotify-desktop")?"Spotify":same(text,"apple-music")?"Music":same(text,"windows")?"Windows Now Playing":"macOS Now Playing");
   string(j,n,"art",art,sizeof art);
   if(!same(art,shown_art)){
    shown_art[0]=0;
    if(art[0]&&host->media_image(cover,art)==0)copy(shown_art,art,sizeof shown_art);
   }
   unsigned loading=(art[0]&&!shown_art[0])||number(j,n,"art_loading")==1;
   ui->visible(cover,shown_art[0]!=0);ui->visible(spinner,loading);ui->visible(placeholder,!shown_art[0]&&!loading);
   capabilities[0]=number(j,n,"previous")==1;capabilities[1]=number(j,n,playing?"pause":"play")==1;capabilities[2]=number(j,n,"next")==1;
   int32_t p=number(j,n,"position"),d=number(j,n,"duration");if(p>604800)p=-1;if(d>604800)d=-1;position=p<0?0:(unsigned)p;duration=d>0?(unsigned)d:0;
   int32_t pm=number(j,n,"position_ms");
   if(pm>=0&&pm<=604800000)position=((unsigned)pm+(playing?age:0))/1000;
   else if(playing&&p>=0)position+=age/1000+(unsigned)observed;if(duration&&position>duration)position=duration;
   if(p>=0&&duration){char *end=time_text(text,position);*end++=' ';*end++='/';*end++=' ';end=time_text(end,duration);*end=0;ui->text(timing,text);ui->value(progress,(int32_t)(position*100/duration));}else{ui->text(timing,"Live / time unavailable");ui->value(progress,0);}
   string(j,n,"error",error,sizeof error);ui->text(status,error[0]?error:busy?"Sending...":loading?"Loading artwork...":playing?"Playing on your computer":"Paused");
  }
 }
 if(!live){ui->text(title,"Media Remote");ui->text(artist,"Music on your computer");ui->text(source,"System Now Playing");ui->text(status,n==-2?"Pair in Add apps > Pair computer":n<=0||age>=6000?"Waiting for Gadget Companion":"Start playback on your computer");ui->text(timing,"");ui->value(progress,0);ui->visible(cover,0);ui->visible(spinner,0);ui->visible(placeholder,1);shown_art[0]=0;}
 for(unsigned i=0;i<3;++i)ui->style(buttons[i],live&&capabilities[i]&&(i!=1||!busy)?GADGET_STYLE_ENABLED:GADGET_STYLE_DISABLED);
 for(unsigned i=0;i<3;i++){ui->selected(tabs[i],page==i);ui->visible(detail_lines[i],page!=0);}
 ui->visible(source,page==0);ui->visible(title,page==0);ui->visible(artist,page==0);ui->visible(release,page==0);ui->visible(progress,page==0);ui->visible(timing,page==0);ui->visible(status,page==0);
 for(unsigned i=0;i<3;i++)ui->visible(buttons[i],page==0);
 ui->visible(detail_heading,page!=0);ui->visible(detail_footer,page!=0);
 if(page){ui->visible(cover,0);ui->visible(spinner,0);ui->visible(placeholder,0);}else ui->visible(detail_qr,0);read_details();
 ui->text(buttons[1],playing?"\xef\x81\x8c":"\xef\x81\x8b");
}
static void tick(void*u){
 (void)u;if(busy)--busy;read_snapshot();
 if(previous_pending){
  if(!live||!capabilities[0]||!same(target,previous_target)){previous_pending=0;return;}
  /* Retry only an enqueue rejected by the single-slot host queue. Once
   * accepted, never replay it: the host consumes commands at most once. */
  if(host->media_command(previous_target,"previous")==0){previous_pending=0;busy=3;}
  else if(!--previous_pending)ui->text(status,"Please wait, then try again.");
 }
}
static gadget_handle make(gadget_handle p,unsigned kind,const char*t,int x,int y,int w,int h,unsigned style,gadget_callback cb,void*u){gadget_handle o=ui->create(p,kind,t,cb,u);if(!o)return 0;if(ui->box(o,x,y,w,h)||ui->style(o,style))return 0;return o;}
static gadget_handle label(gadget_handle p,const char*t,int x,int y,int w,int h,unsigned style){gadget_handle o=make(p,GADGET_UI_LABEL,t,x,y,w,h,style,0,0);ui->align(o,1);return o;}
__attribute__((visibility("default"))) int gadget_app_entry(int argc,char**argv){
 if(argc!=2||!argv)return -1;host=(const gadget_host_api*)argv[0];gadget_app_lifecycle*app=(gadget_app_lifecycle*)argv[1];
 if(!host||host->struct_size<sizeof(*host)||host->major!=1||host->minor<12||!host->media_command||!host->media_image||!host->companion_channel_read||!host->json_string||!host->ui||!app||app->struct_size<sizeof(*app))return -1;
 ui=host->ui;if(!ui->reserve||!ui->scroll||!ui->scroll_y||!ui->interaction_active||ui->reserve(128))return -1;app->major=1;app->minor=12;app->shutdown=shutdown;live=playing=busy=page=previous_pending=0;target[0]=art[0]=shown_art[0]=qr_url[0]=0;
 gadget_handle root=ui->create(0,GADGET_UI_ROOT,0,0,0);if(!root)return -1;
 gadget_handle header=make(root,GADGET_UI_CONTAINER,0,0,0,320,44,GADGET_STYLE_HEADER,0,0);make(header,GADGET_UI_BUTTON,0,0,0,44,44,GADGET_STYLE_BACK,close_app,0);label(header,"Media Remote",44,9,232,28,GADGET_STYLE_DEFAULT);
 source=label(root,"System Now Playing",50,83,220,24,GADGET_STYLE_ACCENT);
 placeholder=label(root,"\xef\x80\x81",80,111,160,160,GADGET_STYLE_VALUE);
 cover=make(root,GADGET_UI_IMAGE,0,80,111,160,160,GADGET_STYLE_DEFAULT,0,0);ui->visible(cover,0);
 spinner=make(root,GADGET_UI_SPINNER,0,140,171,40,40,GADGET_STYLE_DEFAULT,0,0);ui->visible(spinner,0);
 title=label(root,"Media Remote",14,274,292,30,GADGET_STYLE_TITLE);ui->style(title,GADGET_STYLE_MARQUEE);
 artist=label(root,"Music on your computer",14,306,292,22,GADGET_STYLE_MUTED);ui->style(artist,GADGET_STYLE_ELLIPSIS);
 release=label(root,"",14,330,292,20,GADGET_STYLE_MUTED);
 progress=make(root,GADGET_UI_BAR,0,24,354,272,5,GADGET_STYLE_DEFAULT,0,0);timing=label(root,"",24,362,272,22,GADGET_STYLE_MUTED);
 const char*icons[]={"\xef\x81\x88","\xef\x81\x8b","\xef\x81\x91"};const char*actions[]={"previous","toggle","next"};
 for(unsigned i=0;i<3;++i){buttons[i]=make(root,GADGET_UI_BUTTON,icons[i],40+(int)i*84,386,72,48,GADGET_STYLE_TITLE,command,(void*)actions[i]);}ui->selected(buttons[1],1);
 status=label(root,"Waiting for Gadget Companion",12,438,296,38,GADGET_STYLE_MUTED);ui->wrap(status);
 const char *tab_names[]={"Player","Lyrics","About"};
 for(unsigned i=0;i<3;i++)tabs[i]=make(root,GADGET_UI_BUTTON,tab_names[i],8+(int)i*104,47,96,32,GADGET_STYLE_TAB,select_page,(void*)(uintptr_t)i);
 detail_heading=label(root,"Lyrics",12,87,296,28,GADGET_STYLE_ACCENT);
 for(unsigned i=0;i<3;i++){detail_lines[i]=label(root,"",16,128+(int)i*78,288,74,GADGET_STYLE_MUTED);ui->wrap(detail_lines[i]);}
 detail_qr=make(root,GADGET_UI_QRCODE,"",120,356,80,80,GADGET_STYLE_DEFAULT,0,0);ui->visible(detail_qr,0);
 detail_footer=label(root,"",12,440,296,36,GADGET_STYLE_MUTED);ui->wrap(detail_footer);
 lyric_list=make(root,GADGET_UI_CONTAINER,0,12,120,296,270,GADGET_STYLE_DEFAULT,0,0);ui->scroll(lyric_list,1);
 for(unsigned i=0;i<LYRIC_PAGE;i++){lyric_labels[i]=label(lyric_list,"",4,(int)i*LYRIC_HEIGHT,280,LYRIC_HEIGHT-4,GADGET_STYLE_WHITE);ui->align(lyric_labels[i],0);ui->wrap(lyric_labels[i]);}
 lyric_previous=make(root,GADGET_UI_BUTTON,"Earlier",12,400,88,32,GADGET_STYLE_TAB,lyric_navigation,(void*)0);
 lyric_follow=make(root,GADGET_UI_BUTTON,"Follow",116,400,88,32,GADGET_STYLE_TAB,lyric_navigation,(void*)1);
 lyric_next=make(root,GADGET_UI_BUTTON,"Later",220,400,88,32,GADGET_STYLE_TAB,lyric_navigation,(void*)2);
 reset_lyrics();lyric_visibility(0);
 if(!lyric_list||!lyric_labels[LYRIC_PAGE-1]||!lyric_next||!detail_footer||!spinner||!cover||!status||!buttons[2]||!host->timer_create(200,tick,0))return -1;read_snapshot();return 0;
}
