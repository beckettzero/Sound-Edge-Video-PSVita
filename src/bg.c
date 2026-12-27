#include "bg.h"
#include "plat.h"
#include "../plugin/fuera.h"
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <stdlib.h>
int bg_plays(const char*p){ const char*e=strrchr(p,'.'); static const char*const k[]={"mp3","m4a","aac","wav"}; if(e&&strlen(p)<sizeof(((FuTrack*)0)->path))for(int i=0;i<4;i++)if(!strcasecmp(e+1,k[i]))return 1; return 0; }
static int queue(const char*p,const BgTrack*t,int n,int start,double pos,int repeat,int vol){
  FILE*f=fopen(p,"wb"); if(!f)return -1; FuHead h={FU_MAGIC,n,start,(uint32_t)(pos*1000),repeat,{vol}}; int ok=fwrite(&h,sizeof h,1,f)==1;
  for(int i=0;i<n&&ok;i++){ FuTrack k; memset(&k,0,sizeof k); k.id=t[i].id; k.durMs=(uint32_t)(t[i].dur*1000); snprintf(k.path,sizeof k.path,"%s",t[i].path); ok=fwrite(&k,sizeof k,1,f)==1; }
  return fclose(f)==0&&ok?0:-1;
}
#ifdef __vita__
#include <psp2/appmgr.h>
#include <psp2/kernel/threadmgr.h>
int sceAppMgrGetIdByName(SceUID*pid,const char*name);
SceUID scStubOpenMsgPipe(const char*name); int scStubCloseMsgPipe(SceUID id);
typedef struct { size_t size; SceUID pid; size_t args; void*argp; int flags; } TaiArgs;
SceUID scStubTaiLoadStartModuleForPidForUser(const char*path,TaiArgs*a);
static int send(SceUID p,uint32_t c){ SceUInt to=500000; return sceKernelSendMsgPipe(p,&c,sizeof c,1,NULL,&to); }
static int state(FuState*s){ FILE*f=fopen(FU_STATE,"rb"); if(!f)return 0; int r=fread(s,sizeof*s,1,f)==1&&s->magic==FU_MAGIC; fclose(f); return r; }
static void note(const char*w,int rc){ FILE*f=fopen(FU_DIR "/fuera-app.txt","w"); if(f){ fprintf(f,"%s: 0x%08X\n",w,(unsigned)rc); fclose(f); } }
int bg_hand(const BgTrack*t,int n,int start,double pos,int repeat,int vol){
  int rc=queue(FU_QUEUE,t,n,start,pos,repeat,vol); if(rc<0){ note("cola",rc); return -1; }
  SceUID p=scStubOpenMsgPipe(FU_PIPE);
  if(p<0){ TaiArgs a; memset(&a,0,sizeof a); a.size=sizeof a; rc=sceAppMgrGetIdByName(&a.pid,"NPXS19999"); if(rc<0){ note("menu",rc); return -1; }
    rc=scStubTaiLoadStartModuleForPidForUser("ux0:app/" FU_TITLE "/module/fuera.suprx",&a); if(rc<0){ note("cargar",rc); return -1; }
    for(int i=0;i<20&&(p=scStubOpenMsgPipe(FU_PIPE))<0;i++)sceKernelDelayThread(50000); }
  if(p<0){ note("tuberia",p); return -1; }
  rc=send(p,FU_PLAY); scStubCloseMsgPipe(p); note("entregada",rc); return rc<0?-1:0;
}
int bg_take(int*id,double*pos){
  SceUID p=scStubOpenMsgPipe(FU_PIPE); if(p<0)return 0;      // no hay nada fuera
  FuState a={0},b={0}; int had=state(&a),rc=send(p,FU_STOP); scStubCloseMsgPipe(p); if(rc<0)return 0;
  for(int i=0;i<140;i++){ sceKernelDelayThread(25000); if(state(&b)&&(!had||b.serial!=a.serial))break; b.magic=0; }
  if(b.magic!=FU_MAGIC||!b.playing)return 0; *id=b.id; *pos=b.posMs/1000.0; return 1;
}
#else
int bg_hand(const BgTrack*t,int n,int s,double pos,int r,int vol){ char p[300]; snprintf(p,300,"%s/fuera.cola",plat_root()); int q=queue(p,t,n,s,pos,r,vol); fprintf(stderr,"entrega %d pistas desde %d (id %d) en %.1f rep %d: %s\n",n,s,t[s].id,pos,r,t[s].path); return q<0||getenv("NW_NOBG")?-1:0; }
int bg_take(int*id,double*pos){ const char*e=getenv("NW_TAKE"); return e&&sscanf(e,"%d,%lf",id,pos)==2; }
#endif
