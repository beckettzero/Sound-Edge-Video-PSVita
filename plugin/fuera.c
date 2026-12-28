// [][SOUND EDGE VIDEO][] - reproductor minimo dentro de SceShell.
// La app le deja una cola y se cierra; la musica sigue en LiveArea y con juegos. No tiene interfaz, ni red,
// ni cambia lo que hace el sistema: solo pide al servicio de musica de la consola que toque cada archivo.
// Las llamadas a ese servicio siguen a playstation-shell-companion (Breezyslasher, GPL-3.0) y libShellAudio (GrapheneCt, MIT).
#include <psp2/ctrl.h>
#include <psp2/io/fcntl.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/sysmodule.h>
#include "fuera.h"
typedef struct { size_t size; const char*mod; uint32_t lib,nid; const void*fn; } HookArg; typedef struct { uintptr_t next; void*func,*old; } HookUser;
SceUID fuHookImport(uintptr_t*ref,HookArg*a);
int fuExportFunc(const char*mod,uint32_t lib,uint32_t nid,uintptr_t*fn);
void*memset(void*d,int c,size_t n){ return sceClibMemset(d,c,n); }
void*memcpy(void*d,const void*s,size_t n){ return sceClibMemcpy(d,s,n); }
#define KEY_HOLD 200000          // microsegundos con O antes de la flecha
#define KEEP_FREE (12*1024)      // memoria que siempre debe quedarle libre al menu: el plugin ya esta cargado y tocar pide muy poca mas
#define NOTE_FREE (96*1024)      // con menos, se omite el aviso y se da prioridad a la musica
enum { EV_PLAY=1, EV_STOP=2, EV_SEEK=0x11 };

static SceUID pipe_=-1; static FuHead H; static FuTrack C; static FuState S; static int logs;
static uint32_t freeb(void){ SceKernelFreeMemorySizeInfo m; m.size=sizeof m; return sceKernelGetFreeMemorySize(&m)<0?0x3FFFFC00:(uint32_t)m.size_user;   /* si no se puede saber, no se impide tocar */ }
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

// ---------- aviso del sistema con barra de progreso, como el de una descarga: "cargando" y luego "sonando".
// Si la consola no lo permite, la musica sigue igual. Medidas de los parametros: playstation-shell-companion.
typedef struct { uint16_t a[63],z0,b[63],z1; } NTxt;
static union { struct { NTxt t; uint8_t r[0x4F0-sizeof(NTxt)]; uint16_t q[63],z; } begin; struct { NTxt t; float p; uint8_t r[0x38]; } upd; struct { NTxt t; char path[0x3E8]; } fin; } N;
static FuText X; static int k; static int nst,nlive; static int(*nf[3])(void*);   // nst: 0 sin buscar, 1 listo, -1 no hay
static void n_ev(int id){}
// El menu pregunta de que aplicacion es el aviso para ponerle icono y saber que abrir al tocarlo. Quien lo crea es el propio
// menu, que no es una aplicacion: sin respuesta sale un icono generico y "No se ha podido encontrar la aplicacion".
// Solo para esa consulta, y solo si no es de otra aplicacion, se contesta con la nuestra.
static uintptr_t hk; static volatile uint32_t nown; static uint64_t nuntil;   // nown: 1 esperando, 2 contestada
static int n_owner(int app,uint8_t*st){ const HookUser*c=(const HookUser*)hk,*x=(const HookUser*)c->next; typedef int(*F)(int,uint8_t*); int r=x?((F)x->func)(app,st):((F)c->old)(app,st);
  if(nown!=1||!st||sceKernelGetSystemTimeWide()>nuntil)return r; if(r>=0&&st[0x70]==0&&sceClibStrncmp((char*)st+0xC,"NPXS",4))return r;
  nown=2; if(r<0)sceClibMemset(st,0,0x74); st[0x70]=0; sceClibMemcpy(st+0xC,FU_TITLE,10); return 0; }
static void n_hook(void){ static int did; if(did)return; did=1; HookArg a={sizeof a,"SceShell",0xA6605D6F,0x47958DE5,n_owner}; int r=fuHookImport(&hk,&a); if(r<0)hk=0; logl(0,"icono del aviso",r,0); }
static int n_find(void){ if(nst)return nst>0; nst=-1; static const uint32_t id[3]={0xFD0769B0,0xD9890A65,0x8CD688A1}; uintptr_t f=0; int r=fuExportFunc("SceNotificationUtil",0x75602769,id[0],&f);
  if(r<0){ r=sceSysmoduleLoadModule(SCE_SYSMODULE_NOTIFICATION_UTIL); logl(0,"cargar avisos",r,0); if(r<0)return 0; }
  for(int i=0;i<3;i++){ f=0; r=fuExportFunc("SceNotificationUtil",0x75602769,id[i],&f); if(r<0||!f){ logl(0,"sin avisos",r,i); return 0; } nf[i]=(int(*)(void*))f; } return nst=1; }
static void n_name(uint16_t*o){ if(X.name[0]&&k==(int)H.start){ sceClibMemcpy(o,X.name,126); return; } const char*p=C.path,*s=p; for(;*p;p++)if(*p=='/'||*p==':')s=p+1; const char*e=p; while(e>s&&*e!='.')e--; if(e==s)e=p; int n=0;
  for(p=s;p<e&&n<62;){ uint32_t c=(uint8_t)*p++; int k=c>=0xF0?3:c>=0xE0?2:c>=0xC0?1:0; if(k)c&=0x3F>>k; while(k--&&p<e)c=c<<6|(*p++&63); if(c>=0x10000){ c-=0x10000; o[n++]=0xD800|c>>10; c=0xDC00|(c&1023); } o[n++]=c; } }
static char why[32];   // motivo del ultimo fallo: sale en el segundo renglon del aviso
static void n_why(const char*c,int rc){ sceClibSnprintf(why,sizeof why,"%s %08X",c,(unsigned)rc); }
static void n_text(NTxt*t,const uint16_t*a){ sceClibMemset(&N,0,sizeof N); sceClibMemcpy(t->a,a,sizeof t->a); n_name(t->b); }
static void n_show(int pc){ if(!X.load[0]||(!nlive&&pc>50)||!n_find())return; if(nlive){ n_text(&N.upd.t,X.load); N.upd.p=pc; nf[1](&N); return; }
  n_text(&N.begin.t,X.load); sceClibMemcpy(N.begin.q,X.hide,sizeof N.begin.q); void(*h)(int)=n_ev; sceClibMemcpy((uint8_t*)&N+0x4E8,&h,sizeof h); n_hook(); if(hk){ nuntil=sceKernelGetSystemTimeWide()+4000000; nown=1; } int r=nf[0](&N); logl(0,"aviso",r,0); if(r<0)nst=-1; else nlive=1; }
static void n_end(int ok){ if(!nlive)return; nlive=0; if(hk)logl(0,"dueno del aviso",nown,0); nown=0; n_text(&N.fin.t,ok?X.play:X.fail); if(!ok&&why[0]){ sceClibMemset(N.fin.t.b,0,sizeof N.fin.t.b); for(int i=0;why[i];i++)N.fin.t.b[i]=why[i]; } int r=nf[2](&N); logl(0,ok?"aviso: sonando":"aviso: fallo",r,0); }

// ---------- cola
static int on,started,tries,fails,replays,held; static uint32_t want,prev,top,len; static uint64_t tplay,tseek,treplay,back;
static uint64_t now(void){ return sceKernelGetSystemTimeWide(); }
static int load(int i){ SceUID f=sceIoOpen(FU_QUEUE,SCE_O_RDONLY,0); if(f<0)return 0; int r=sceIoPread(f,&C,sizeof C,(SceOff)sizeof(FuHead)+(SceOff)i*sizeof(FuTrack)); sceIoClose(f); C.path[sizeof C.path-1]=0; return r==sizeof C; }
static void end(const char*msg,int playing,uint32_t ms){ m_event(EV_STOP); m_track(0x30001); on=0; state(playing,ms,0); logl(0,msg,k,(int)ms); n_end(playing); }
static int play(int i,uint32_t at){
  if(!load(i))return -1; k=i; int a=m_event(EV_STOP),b=m_open(C.path); (void)a; if(at>=2000)m_seekt(at); int c=m_event(EV_PLAY);
  want=at>=2000?at:0; started=0; tries=0; prev=~0u; top=0; len=C.durMs; tplay=now(); tseek=back=0; replays=held=0; treplay=now(); logl(0,"cancion",b<0?b:c,i); if(b>=0)state(1,at,0); else n_why("E5",b); return b;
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
      started=1; fails=0; n_end(1); top=t; if(!len)len=m_len(); return;
    }
    if(st!=1&&T-treplay>3000000){ treplay=T; m_event(EV_PLAY); } // el puerto aun estaba ocupado
    prev=t; if(T-tplay>15000000){ n_why("E6",st); fails++; next(0); } return;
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
// O + derecha siguiente, O + izquierda anterior. O debe llevar un momento presionado y sin otros botones,
// para que un juego que use O y la cruceta no cambie de cancion a cada rato. El juego tambien recibe los botones.
static uint32_t kprev; static uint64_t kt; static int kseen;
static void keys(void){
  if(!H.res[0])return; SceCtrlData c; sceClibMemset(&c,0,sizeof c); int r=sceCtrlPeekBufferPositive2(0,&c,1); if(r<0){ if(!kseen){ kseen=1; logl(0,"no se leen botones",r,0); } return; }
  uint32_t b=c.buttons&0xFFFF,ar=b&(SCE_CTRL_LEFT|SCE_CTRL_RIGHT),was=kprev; kprev=b; uint64_t T=now();
  if(b&&!kseen){ kseen=1; logl(0,"botones",b,0); }
  if(!(b&SCE_CTRL_CIRCLE)||(b&~(SCE_CTRL_CIRCLE|SCE_CTRL_LEFT|SCE_CTRL_RIGHT))){ kt=0; return; }
  if(!kt){ kt=ar?0:T; return; } if(T-kt<KEY_HOLD||(ar!=SCE_CTRL_LEFT&&ar!=SCE_CTRL_RIGHT)||(was&(SCE_CTRL_LEFT|SCE_CTRL_RIGHT)))return;
  logl(0,"O y flecha",ar,k); if(ar==SCE_CTRL_LEFT)prevs(); else if(k+1>=(int)H.count&&!H.repeat)play(0,0); else next(0);
}
// Espera atenta: si mientras tanto abren la app, devuelve 1
static int nap(uint32_t us){ uint32_t c=0; SceUInt to=us; uint64_t T=now(); int r=sceKernelReceiveMsgPipe(pipe_,&c,sizeof c,1,NULL,&to); if(r>=0&&c==FU_STOP)return 1; uint64_t d=now()-T; if(d<us)sceKernelDelayThread(us-(uint32_t)d); return 0; }
static void quit_start(int rc){ load(H.start); state(rc>=0,H.posMs,rc); logl(0,rc>=0?"la app volvio antes de empezar":"no se pudo empezar",rc,0); n_end(rc>=0); }
static void start(void){
  if(on)end("cola nueva",0,0);
  SceUID f=sceIoOpen(FU_QUEUE,SCE_O_RDONLY,0); int r=f<0?f:sceIoRead(f,&H,sizeof H); if(f>=0)sceIoClose(f);
  if(r!=sizeof H||H.magic!=FU_MAGIC||!H.count||H.start>=H.count){ logl(0,"cola invalida",r,0); return; }
  f=sceIoOpen(FU_TEXT,SCE_O_RDONLY,0); r=f<0?0:sceIoRead(f,&X,sizeof X); if(f>=0)sceIoClose(f); if(r!=sizeof X)X.load[0]=0;
  k=H.start; load(k); why[0]=0; for(int i=0;i<5;i++){ if(nlive||freeb()>=NOTE_FREE)n_show(10+i*15); if(nap(400000)){ quit_start(0); return; } } // la app ya solto el puerto de musica y termina de cerrarse
  // Al salir, el menu carga sus propias pantallas y puede faltar memoria o seguir ocupado el audio: se insiste unos segundos
  for(int i=0;freeb()<KEEP_FREE;i++){ if(i>=16){ n_why("E1",freeb()>>10); quit_start(-2); return; } if(nap(500000)){ quit_start(0); return; } }
  for(int i=0;!find();i++){ if(i>=6){ n_why("E2",0); quit_start(-3); return; } if(nap(500000)){ quit_start(0); return; } }
  for(int i=0;(r=m_track(0x30000))<0;i++){ logl(0,"servicio ocupado",r,i); if(i>=8){ n_why("E3",r); quit_start(r); return; } if(nap(600000)){ quit_start(0); return; } }
  logl(0,"servicio",r,H.count); on=1; fails=0; kprev=0; kt=0;
  for(int i=0;(r=play(H.start,H.posMs))<0;i++){ if(i>=6){ fails=1; next(0); return; } if(nap(700000)){ m_track(0x30001); on=0; quit_start(0); return; } }
}
static int th(SceSize n,void*a){
  logl(0,"listo",0,0);
  uint64_t tt=0; for(;;){ uint32_t cmd=0; SceUInt to=H.res[0]?40000:250000; int r=sceKernelReceiveMsgPipe(pipe_,&cmd,sizeof cmd,1,NULL,on?&to:NULL);
    if(r>=0){ if(cmd==FU_PLAY)start(); else if(cmd==FU_STOP){ int st=0; uint32_t t=0; if(on){ m_status(&st,&t); if(!started&&want)t=want; end("la app retoma",1,t); } else state(0,S.posMs,S.rc); } }
    else if(on){ keys(); if(on&&now()-tt>=250000){ tt=now(); tick(); } } else sceKernelDelayThread(250000); }
  return 0;
}
int module_start(SceSize n,const void*a){
  uint32_t fr=freeb(); logl(1,"inicio",0,0); if(fr<KEEP_FREE+20*1024){ logl(0,"poca memoria: el plugin no se queda",0,0); return SCE_KERNEL_START_NO_RESIDENT; }
  pipe_=sceKernelCreateMsgPipe(FU_PIPE,0x40,0x81,0x1000,NULL); SceUID t=pipe_<0?-1:sceKernelCreateThread("SoundEdgeFuera",th,0xA0,0x4000,0,0,NULL);
  if(pipe_<0||t<0){ logl(0,"sin recursos",pipe_,t); if(pipe_>=0)sceKernelDeleteMsgPipe(pipe_); if(t>=0)sceKernelDeleteThread(t); return SCE_KERNEL_START_NO_RESIDENT; }
  sceKernelStartThread(t,0,NULL); return SCE_KERNEL_START_SUCCESS;
}
int module_stop(SceSize n,const void*a){ return SCE_KERNEL_STOP_CANCEL; }
