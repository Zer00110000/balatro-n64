#include "localization.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
static const char *codes[]={"pt_BR","en-us","de","es_419","es_ES","fr","id","it","ja","ko","nl","pl","ru","zh_CN","zh_TW"};
static const char *names[]={"Português","English","Deutsch","Español (México)","Español (España)","Français","Bahasa Indonesia","Italiano","日本語","한국어","Nederlands","Polski","Русский","简体中文","繁體中文"};
static uint8_t *data;static const char *strings;static int current,count;
static uint32_t be(const uint8_t *p){return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];}
const char *language_code(int i){return codes[i>=0&&i<15?i:0];}
const char *language_name(int i){return names[i>=0&&i<15?i:0];}
bool language_cjk(void){return current==8||current==9||current>=13;}
void localization_load(int language){
 current=language>=0&&language<15?language:0;char path[80];snprintf(path,sizeof(path),"rom:/lang/%s.bin",language_code(current));
 FILE *f=fopen(path,"rb");assert(f);fseek(f,0,SEEK_END);long size=ftell(f);rewind(f);free(data);data=malloc(size);assert(data);assert(fread(data,1,size,f)==(size_t)size);fclose(f);
 assert(!memcmp(data,"LOC3",4));count=data[4]*256+data[5];strings=(char *)data+12+count*8;
}
const char *loc_text(const char *key){
 if(!data||!*key)return key;
 uint32_t hash=2166136261u;for(const unsigned char *p=(const unsigned char *)key;*p;p++)hash=(hash^*p)*16777619u;
 int lo=0,hi=count-1;while(lo<=hi){int m=(lo+hi)/2;const uint8_t *e=data+12+m*8;uint32_t h=be(e);if(h==hash)return strings+be(e+4);if(h<hash)lo=m+1;else hi=m-1;}return key;
}
const char *loc_item(const char *group,int i,const char *field){char key[64];snprintf(key,sizeof(key),"%s.%d.%s",group,i,field);const char *v=loc_text(key);return v==key?"":v;}
