// [][SOUND EDGE VIDEO][] - reproductor minimo dentro de SceShell.
// La app le deja una cola y se cierra; la musica sigue en LiveArea y con juegos. No tiene interfaz, ni red,
// ni modifica funciones del sistema: solo pide al servicio de musica de la consola que toque cada archivo.
// Las llamadas a ese servicio siguen a playstation-shell-companion (Breezyslasher, GPL-3.0) y libShellAudio (GrapheneCt, MIT).
#include <psp2/avconfig.h>
#include <psp2/io/fcntl.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>
#include "fuera.h"
int fuExportFunc(const char*mod,uint32_t lib,uint32_t nid,uintptr_t*fn);
void*memset(void*d,int c,size_t n){ return sceClibMemset(d,c,n); }
void*memcpy(void*d,const void*s,size_t n){ return sceClibMemcpy(d,s,n); }
#define KEEP_FREE (64*1024)      // memoria que siempre debe quedarle libre al menu
enum { EV_PLAY=1, EV_STOP=2, EV_SEEK=0x11 };

static SceUID pipe_=-1; static FuHead H; static FuTrack C; static FuState S; static int logs;
static uint32_t freeb(void){ SceKernelFreeMemorySizeInfo m; m.size=sizeof m; return sceKernelGetFreeMemorySize(&m)<0?0:(uint32_t)m.size_user; }
static void logl(int first,const char*what,int a,int b){
  if(!first&&logs++>200)return; char s[128]; int n=sceClibSnprintf(s,sizeof s,"%s: 0x%08X, %d; libre %u KB\r\n",what,(unsigned)a,b,(unsigned)(freeb()>>10));
  SceUID f=sceIoOpen(FU_LOG,SCE_O_WRONLY|SCE_O_CREAT|(first?SCE_O_TRUNC:SCE_O_APPEND),0666); if(f<0)return; sceIoWrite(f,s,n); sceIoClose(f);
}
static void state(int playing,uint32_t ms,int rc){ S.magic=FU_MAGIC; S.id=C.id; S.posMs=ms; S.playing=playing; S.serial++; S.rc=rc; S.freeKB=freeb()>>10; SceUID f=sceIoOpen(FU_STATE,SCE_O_WRONLY|SCE_O_CREAT|SCE_O_TRUNC,0666); if(f<0)return; sceIoWrite(f,&S,sizeof S); sceIoClose(f); }

// ---------- servicio de musica de SceShell
typedef void*(*GetObj)(void); static GetObj getobj;
typedef struct { const void*p[4][2]; } Par;
typedef int(*Invoke)(void*o,int method,Par*in,int nin,int*res,Par*out,int nout);
static const int who[3]={0,1,8};
static void arg(Par*a,int i,const void*p,uint32_t n){ a->p[i][0]=p; a->p[i][1]=(const void*)(uintptr_t)n; }
static int call(int m,Par*in,int nin,Par*out,int nout){ void*o=getobj?getobj():NULL; if(!o)return -1; Invoke f=(*(Invoke*const*)o)[5]; int res=0,r=f(o,m,in,nin,&res,out,nout); return r?r:res; }
static int m_track(int m){ Par i; sceClibMemset(&i,0,sizeof i); arg(&i,0,who,sizeof who); return call(m,&i,1,NULL,0); }
static int m_event(int e){ int c[2]={e,0}; Par i; sceClibMemset(&i,0,sizeof i); arg(&i,0,c,sizeof c); arg(&i,1,who,sizeof who); return call(0x30006,&i,2,NULL,0); }
static int m_open(const char*p){ char o[16]; sceClibMemset(o,0,sizeof o); Par i; sceClibMemset(&i,0,sizeof i); arg(&i,0,who,sizeof who); arg(&i,1,p,sceClibStrnlen(p,0x401)); arg(&i,2,o,sizeof o); return call(0x30004,&i,3,NULL,0); }
static int m_seekt(uint32_t ms){ Par i; sceClibMemset(&i,0,sizeof i); arg(&i,0,&ms,sizeof ms); arg(&i,1,who,sizeof who); return call(0x3000B,&i,2,NULL,0); }
static int m_status(int*st,uint32_t*ms){ uint32_t b[0x70/4]; sceClibMemset(b,0,sizeof b); Par i,o; sceClibMemset(&i,0,sizeof i); sceClibMemset(&o,0,sizeof o); arg(&i,0,who,sizeof who); arg(&o,0,b,sizeof b); int r=call(0x30007,&i,1,&o,1); *st=b[4]; *ms=b[11]; return r; }
static uint32_t m_len(void){ static uint32_t b[0x1810/4]; Par i,o; sceClibMemset(&i,0,sizeof i); sceClibMemset(&o,0,sizeof o); arg(&i,0,who,sizeof who); arg(&o,0,b,sizeof b); int r=call(0x3001B,&i,1,&o,1); return r>=0&&(int)b[2]>0?b[2]:0; }
static int find(void){ if(getobj)return 1; static const char*const nm[2]={"SceShellSvc","SceShellUtil"}; uintptr_t f=0; for(int i=0;i<2;i++)if(fuExportFunc(nm[i],0x773242C7,0xB31E7F1C,&f)>=0&&f){ getobj=(GetObj)f; return 1; } return 0; }

// ---------- cola
static int on,k,started,tries,fails,replays,held; static uint32_t want,prev,top,len; static uint64_t tplay,tseek,treplay,back;
static uint64_t now(void){ return sceKernelGetSystemTimeWide(); }
static int load(int i){ SceUID f=sceIoOpen(FU_QUEUE,SCE_O_RDONLY,0); if(f<0)return 0; int r=sceIoPread(f,&C,sizeof C,(SceOff)sizeof(FuHead)+(SceOff)i*sizeof(FuTrack)); sceIoClose(f); C.path[sizeof C.path-1]=0; return r==sizeof C; }
static void end(const char*why,int playing,uint32_t ms){ m_event(EV_STOP); m_track(0x30001); on=0; state(playing,ms,0); logl(0,why,k,(int)ms); }
static int play(int i,uint32_t at){
  if(!load(i))return -1; k=i; int a=m_event(EV_STOP),b=m_open(C.path); (void)a; if(at>=2000)m_seekt(at); int c=m_event(EV_PLAY);
  want=at>=2000?at:0; started=0; tries=0; prev=~0u; top=0; len=C.durMs; tplay=now(); tseek=back=0; replays=held=0; treplay=now(); logl(0,"cancion",b<0?b:c,i); if(b>=0)state(1,at,0); return b;
}
static void next(int ended){
  for(;;){ if(fails>=5){ end("fallaron cinco seguidas",0,0); return; }
    int n=ended&&H.repeat==2?k:k+1; if(n>=(int)H.count){ if(!H.repeat){ end("fin de la lista",0,0); return; } n=0; }
    if(play(n,0)>=0)return; fails++; k=n; ended=0; }
}
static void tick(void){
  int st=0; uint32_t t=0; if(m_status(&st,&t)<0)return; uint64_t T=now();
  if(!started){
    if(st==1&&prev!=~0u&&t>prev){
      if(want&&(t+5000<want||t>want+6000)&&tries<3){ if(!tseek||T-tseek>700000){ tries++; tseek=T; m_seekt(want); m_event(EV_SEEK); } prev=~0u; return; }
      if(!want&&t>=5000&&tries<2){ tries++; m_seekt(0); m_event(EV_SEEK); prev=~0u; return; } // el servicio puede empezar un archivo donde quedo antes
      started=1; fails=0; top=t; if(!len)len=m_len(); return;
    }
    if(st!=1&&T-treplay>3000000){ treplay=T; m_event(EV_PLAY); } // el puerto aun estaba ocupado
    prev=t; if(T-tplay>15000000){ fails++; next(0); } return;
  }
  if(st==1&&t>=top)top=t;
  int near=len&&top+10000>=len;
  if(near&&(st!=1||t+5000<top)){ next(1); return; }
  if(replays&&st==1&&t<5000&&top>10000){ next(1); return; }   // era su final: la reanudacion la empezo de nuevo
  if(st!=1){ // detenida antes de su final. El boton de encendido lo hace una vez: se reanuda; si la vuelven a pausar enseguida, se respeta
    if(held)return; if(back&&T-back<10000000){ held=1; logl(0,"en pausa",st,(int)t); return; }
    if(replays<8&&T-treplay>600000){ treplay=T; replays++; m_event(EV_PLAY); if(replays==1||replays==8)logl(0,"se detuvo; reanudar",st,(int)t); }
  } else { if(replays&&!back)back=T; held=0; if(back&&T-back>=10000000)back=0,replays=0; }
}
static void prevs(void){ for(int i=0;i<5;i++){ int n=k-1; if(n<0)n=H.repeat?(int)H.count-1:0; if(play(n,0)>=0){ fails=0; return; } k=n; if(!n&&!H.repeat)break; } next(0); }
// Volumen + + siguiente, - - anterior: dos pasos seguidos y nada mas en medio segundo; el volumen vuelve a donde estaba.
// Uno solo, tres o mas, o dejarlo presionado, cambian el volumen como siempre.
enum { V_QUIET=500000, V_GAP=700000 };
static int vbase=-1,vlast,vup,vdn; static uint64_t vt;
static void vol(void){
  int v; if(!H.res[0]||sceAVConfigGetSystemVol(&v)<0)return; uint64_t T=now(); if(vbase<0){ vbase=vlast=v; vup=vdn=0; return; }
  if(v!=vlast){ if(T-vt>V_GAP&&(vup||vdn)){ vup=vdn=0; vbase=vlast; } if(v>vlast)vup+=v-vlast; else vdn+=vlast-v; vlast=v; vt=T; return; }
  if((!vup&&!vdn)||T-vt<V_QUIET)return;
  int up=vup,dn=vdn; vup=vdn=0; logl(0,"volumen",up,-dn);
  if((up==2&&!dn)||(dn==2&&!up)){ sceAVConfigSetSystemVol(vbase); if(sceAVConfigGetSystemVol(&v)>=0)vlast=v;
    if(dn)prevs(); else if(k+1>=(int)H.count&&!H.repeat)play(0,0); else next(0); }
  vbase=vlast;
}
static void start(void){
  if(on)end("cola nueva",0,0);
  SceUID f=sceIoOpen(FU_QUEUE,SCE_O_RDONLY,0); int r=f<0?f:sceIoRead(f,&H,sizeof H); if(f>=0)sceIoClose(f);
  if(r!=sizeof H||H.magic!=FU_MAGIC||!H.count||H.start>=H.count){ logl(0,"cola invalida",r,0); return; }
  sceKernelDelayThread(2000000); // la app ya solto el puerto de musica y termina de cerrarse
  if(freeb()<KEEP_FREE){ load(H.start); state(0,H.posMs,-2); logl(0,"poca memoria: no se toca",0,0); return; }
  if(!find()){ load(H.start); state(0,H.posMs,-3); logl(0,"sin servicio de musica",0,0); return; }
  r=m_track(0x30000); logl(0,"servicio",r,H.count); if(r<0){ load(H.start); state(0,H.posMs,r); return; }
  on=1; fails=0; vbase=-1; if(play(H.start,H.posMs)<0){ fails=1; next(0); }
}
static int th(SceSize n,void*a){
  logl(0,"listo",0,0);
  uint64_t tt=0; for(;;){ uint32_t cmd=0; SceUInt to=H.res[0]?50000:250000; int r=sceKernelReceiveMsgPipe(pipe_,&cmd,sizeof cmd,1,NULL,on?&to:NULL);
    if(r>=0){ if(cmd==FU_PLAY)start(); else if(cmd==FU_STOP){ int st=0; uint32_t t=0; if(on){ m_status(&st,&t); if(!started&&want)t=want; end("la app retoma",1,t); } else state(0,S.posMs,S.rc); } }
    else if(on){ vol(); if(on&&now()-tt>=250000){ tt=now(); tick(); } } else sceKernelDelayThread(250000); }
  return 0;
}
int module_start(SceSize n,const void*a){
  uint32_t fr=freeb(); logl(1,"inicio",0,0); if(fr<KEEP_FREE+32*1024){ logl(0,"poca memoria: el plugin no se queda",0,0); return SCE_KERNEL_START_NO_RESIDENT; }
  pipe_=sceKernelCreateMsgPipe(FU_PIPE,0x40,0x81,0x1000,NULL); SceUID t=pipe_<0?-1:sceKernelCreateThread("SoundEdgeFuera",th,0xA0,0x4000,0,0,NULL);
  if(pipe_<0||t<0){ logl(0,"sin recursos",pipe_,t); if(pipe_>=0)sceKernelDeleteMsgPipe(pipe_); if(t>=0)sceKernelDeleteThread(t); return SCE_KERNEL_START_NO_RESIDENT; }
  sceKernelStartThread(t,0,NULL); return SCE_KERNEL_START_SUCCESS;
}
int module_stop(SceSize n,const void*a){ return SCE_KERNEL_STOP_CANCEL; }
