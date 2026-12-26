#include "lang.h"
#include "lang_data.h"
#include <string.h>
#include <stdint.h>
int lang=L_ES; const char*lang2="es",*lang3="spa",*lang3b="spa"; static int16_t ht[1024]; static volatile int up;
static unsigned hs(const char*s){ unsigned h=2166136261u; while(*s)h=(h^(uint8_t)*s++)*16777619u; return (h^h>>15)&1023; }
static void init(void){ static int16_t t[1024]; memset(t,0,sizeof t); for(int i=0;i<NSTR;i++){unsigned h=hs(LS[L_ES][i]);while(t[h])h=(h+1)&1023;t[h]=i+1;} memcpy(ht,t,sizeof t); up=1; }
void lang_set(int i){ if(!up)init(); if(i<0||i>=NL)i=0; lang2=lcode[i][0];lang3=lcode[i][1];lang3b=lcode[i][2]; lang=i; }
int lang_find(const char*c){ for(int i=0;i<NL;i++)if(!strcmp(c,lcode[i][0]))return i; return -1; }
const char* lang_code(int i){ return lcode[i][0]; }
const char* trl(int l,const char*s){ if(l==L_ES||!s||!*s||!up)return s; for(unsigned h=hs(s);ht[h];h=(h+1)&1023)if(!strcmp(LS[L_ES][ht[h]-1],s))return LS[l][ht[h]-1]; return s; }
const char* tr(const char*s){ return trl(lang,s); }
const char* trk(const char*s){ return trl(lang==L_HI?0:lang,s); }
