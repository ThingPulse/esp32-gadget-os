#include <stddef.h>
#ifndef GADGET_APP_H
#include "gadget_app.h"
#endif
static const gadget_host_api *host;static const gadget_ui_api *ui;
static gadget_handle title,artist,source,cover,placeholder,spinner,status,progress,timing,buttons[3];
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
static void read_details(void){
 char j[2049],text[161],key[49];uint32_t age=0;int n=host->companion_channel_read("details",j,sizeof j,&age);
 unsigned valid=live&&n>0&&age<6000;
 if(valid){string(j,n,"target",key,sizeof key);valid=same(key,target);}
 const char *message="No matching lyrics";
 if(valid){string(j,n,"state",text,sizeof text);if(same(text,"off"))message="Enable lyrics and info in Companion";else if(same(text,"loading"))message="Looking up this song...";else if(same(text,"error"))message="Lookup unavailable. Try another track.";}
 else message=live?"Waiting for song information":"Start playback on your computer";
 for(unsigned i=0;i<3;i++){ui->text(detail_lines[i],"");ui->style(detail_lines[i],i==1&&page==1?GADGET_STYLE_ACCENT:GADGET_STYLE_MUTED);}
 ui->visible(detail_qr,0);ui->text(detail_footer,"");ui->text(detail_heading,page==1?"Lyrics":"About");
 if(page==1){
  if(valid){string(j,n,"kind",text,sizeof text);
   if(same(text,"synced")||same(text,"excerpt")){unsigned synced=same(text,"synced");
    string(j,n,"lyric0",text,sizeof text);ui->text(detail_lines[0],text);string(j,n,"lyric1",text,sizeof text);ui->text(detail_lines[1],text);string(j,n,"lyric2",text,sizeof text);ui->text(detail_lines[2],text);
    ui->text(detail_footer,synced?"Synced lyrics - LRCLIB":"Lyrics excerpt - LRCLIB");return;}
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
 ui->visible(source,page==0);ui->visible(title,page==0);ui->visible(artist,page==0);ui->visible(progress,page==0);ui->visible(timing,page==0);ui->visible(status,page==0);
 for(unsigned i=0;i<3;i++)ui->visible(buttons[i],page==0);
 ui->visible(detail_heading,page!=0);ui->visible(detail_footer,page!=0);
 if(page){ui->visible(cover,0);ui->visible(spinner,0);ui->visible(placeholder,0);read_details();}else ui->visible(detail_qr,0);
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
 ui=host->ui;app->major=1;app->minor=12;app->shutdown=shutdown;live=playing=busy=page=previous_pending=0;target[0]=art[0]=shown_art[0]=qr_url[0]=0;
 gadget_handle root=ui->create(0,GADGET_UI_ROOT,0,0,0);if(!root)return -1;
 gadget_handle header=make(root,GADGET_UI_CONTAINER,0,0,0,320,44,GADGET_STYLE_HEADER,0,0);make(header,GADGET_UI_BUTTON,0,0,0,44,44,GADGET_STYLE_BACK,close_app,0);label(header,"Media Remote",44,9,232,28,GADGET_STYLE_DEFAULT);
 source=label(root,"System Now Playing",50,83,220,24,GADGET_STYLE_ACCENT);
 placeholder=label(root,"\xef\x80\x81",80,111,160,160,GADGET_STYLE_VALUE);
 cover=make(root,GADGET_UI_IMAGE,0,80,111,160,160,GADGET_STYLE_DEFAULT,0,0);ui->visible(cover,0);
 spinner=make(root,GADGET_UI_SPINNER,0,140,171,40,40,GADGET_STYLE_DEFAULT,0,0);ui->visible(spinner,0);
 title=label(root,"Media Remote",14,277,292,32,GADGET_STYLE_TITLE);ui->style(title,GADGET_STYLE_MARQUEE);
 artist=label(root,"Music on your computer",14,310,292,24,GADGET_STYLE_MUTED);ui->style(artist,GADGET_STYLE_ELLIPSIS);
 progress=make(root,GADGET_UI_BAR,0,24,342,272,5,GADGET_STYLE_DEFAULT,0,0);timing=label(root,"",24,351,272,22,GADGET_STYLE_MUTED);
 const char*icons[]={"\xef\x81\x88","\xef\x81\x8b","\xef\x81\x91"};const char*actions[]={"previous","toggle","next"};
 for(unsigned i=0;i<3;++i){buttons[i]=make(root,GADGET_UI_BUTTON,icons[i],40+(int)i*84,374,72,56,GADGET_STYLE_TITLE,command,(void*)actions[i]);}ui->selected(buttons[1],1);
 status=label(root,"Waiting for Gadget Companion",12,438,296,38,GADGET_STYLE_MUTED);ui->wrap(status);
 const char *tab_names[]={"Player","Lyrics","About"};
 for(unsigned i=0;i<3;i++)tabs[i]=make(root,GADGET_UI_BUTTON,tab_names[i],8+(int)i*104,47,96,32,GADGET_STYLE_TAB,select_page,(void*)(uintptr_t)i);
 detail_heading=label(root,"Lyrics",12,87,296,28,GADGET_STYLE_ACCENT);
 for(unsigned i=0;i<3;i++){detail_lines[i]=label(root,"",16,128+(int)i*78,288,74,GADGET_STYLE_MUTED);ui->wrap(detail_lines[i]);}
 detail_qr=make(root,GADGET_UI_QRCODE,"",120,356,80,80,GADGET_STYLE_DEFAULT,0,0);ui->visible(detail_qr,0);
 detail_footer=label(root,"",12,440,296,36,GADGET_STYLE_MUTED);ui->wrap(detail_footer);
 if(!detail_footer||!spinner||!cover||!status||!buttons[2]||!host->timer_create(200,tick,0))return -1;read_snapshot();return 0;
}
