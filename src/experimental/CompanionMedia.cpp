#include "experimental/CompanionMedia.h"
#include <ArduinoJson.h>
#include <cstring>
namespace native_app::companion {
namespace {
bool identifier(const char*s,size_t max){if(!s||!*s||strnlen(s,max+1)>max)return false;for(;*s;++s)if(!((*s>='a'&&*s<='z')||(*s>='A'&&*s<='Z')||(*s>='0'&&*s<='9')||*s=='-'))return false;return true;}
int hex(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;}
}
int MediaState::artwork(const char*json,size_t size){
 if(!json||size>2048)return 400;JsonDocument d;if(deserializeJson(d,json,size)||!d.is<JsonObject>()||!d["id"].is<const char*>()||!d["hex"].is<const char*>()||!d["offset"].is<unsigned>())return 400;
 const char*id=d["id"],*data=d["hex"];size_t n=strlen(data),offset=d["offset"].as<unsigned>();
 if(!identifier(id,64)||strlen(id)!=64||!n||n>1600||n%2||offset>image_bytes||n/2>image_bytes-offset)return 400;
 for(size_t i=0;i<n;++i)if(hex(data[i])<0)return 400;
 if(offset==0){transfer_=id;ready_.clear();pixels_.clear();pixels_.reserve(image_bytes);}
 if(transfer_!=id||offset!=pixels_.size())return 409;
 for(size_t i=0;i<n;i+=2)pixels_.push_back(uint8_t(hex(data[i])*16+hex(data[i+1])));
 if(pixels_.size()==image_bytes)ready_=transfer_;
 return 200;
}
const std::vector<uint8_t>* MediaState::image(const char*id)const{return id&&ready_==id&&!ready_.empty()?&pixels_:nullptr;}
int MediaState::enqueue(const char*target,const char*action,uint64_t now){
 if(!identifier(target,48)||!action||(strcmp(action,"play")&&strcmp(action,"pause")&&strcmp(action,"next")&&strcmp(action,"previous")))return -1;
 if(!command_.empty()&&now>=command_time_&&now-command_time_<3000)return -1;
 JsonDocument d;d["id"]=++sequence_;d["target"]=target;d["action"]=action;command_.clear();serializeJson(d,command_);command_time_=now;return 0;
}
std::string MediaState::take(uint64_t now){auto result=command_;command_.clear();return result.empty()||now<command_time_||now-command_time_>=3000?"{}":result;}
void MediaState::clear(){std::vector<uint8_t>().swap(pixels_);transfer_.clear();ready_.clear();command_.clear();}
}
