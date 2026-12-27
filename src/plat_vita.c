#include "plat.h"
#include "lang.h"
#include "vcolor.h"
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/clib.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/dirent.h>
#include <psp2/io/stat.h>
#include <psp2/io/devctl.h>
#include <psp2/ctrl.h>
#include <psp2/avconfig.h>
#include <psp2/registrymgr.h>
#include <psp2/touch.h>
#include <psp2/audioout.h>
#include <psp2/power.h>
#include <psp2/rtc.h>
#include <psp2/appmgr.h>
#include <psp2/apputil.h>
#include <psp2/sysmodule.h>
#include <psp2/notificationutil.h>
#include <psp2/common_dialog.h>
#include <psp2/ime_dialog.h>
#include <psp2/shellutil.h>
#include <psp2/system_param.h>
#include <vita2d.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdio.h>

unsigned int _newlib_heap_size_user = 176*1024*1024;
unsigned int sceUserMainThreadStackSize = 1024*1024;

struct Tex { vita2d_texture*t; int w,h,fmt; };
static vita2d_texture* dead[64]; static int ndead;
static int g_bgm;
// Memoria de vertices en tres partes, una por cuadro: asi no se pisa lo que la grafica aun esta leyendo (un cuadro usa menos de 1 MB)
#define VPOOL (1700*1024)
static const char* drives[12]={"ux0:","uma0:","imc0:","xmc0:","ur0:","grw0:"}; static int ndrv=6;

static void pw_init(void);
int plat_init(void){
  sceIoMkdir("ux0:data",0777);
  { SceIoStat st; if(sceIoGetstat("ux0:data/SOUNDEDGE",&st)<0&&sceIoRename("ux0:data/CYBERSOUND","ux0:data/SOUNDEDGE")<0) sceIoRename("ux0:data/NEONWAVE","ux0:data/SOUNDEDGE"); } // conserva listas y ajustes de versiones anteriores
  sceIoMkdir("ux0:data/SOUNDEDGE",0777); sceIoMkdir("ux0:music",0777); sceIoMkdir("ux0:video",0777);
  sceSysmoduleLoadModule(SCE_SYSMODULE_AVCDEC);
  sceSysmoduleLoadModule(SCE_SYSMODULE_IME);
  plat_clock(CLK_MAX);
  vita2d_init_advanced(3*VPOOL);
  vita2d_set_clear_color(RGBA8(4,6,12,255));
  vita2d_set_vblank_wait(1);
  SceAppUtilInitParam ip; SceAppUtilBootParam bp; memset(&ip,0,sizeof ip); memset(&bp,0,sizeof bp);
  sceAppUtilInit(&ip,&bp);
  { SceUID d=sceIoDopen("ux0:music"); if(d>=0) sceIoDclose(d); else if(sceAppUtilMusicMount()>=0) drives[ndrv++]="music0:"; } // respaldo por si no hay permisos ampliados
  { SceUID d=sceIoDopen("ux0:video"); if(d>=0) sceIoDclose(d); else if(sceAppUtilPhotoMount()>=0) drives[ndrv++]="photo0:"; }
  SceCommonDialogConfigParam cp; sceCommonDialogConfigParamInit(&cp);
  sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_LANG,(int*)&cp.language);
  sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_ENTER_BUTTON,(int*)&cp.enterButtonAssign);
  sceCommonDialogSetConfigParam(&cp);
  sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
  sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT,SCE_TOUCH_SAMPLING_STATE_START);
  sceShellUtilInitEvents(0);
  pw_init();
  plat_thread_prio(PR_UI);
  return 0;
}
void plat_exit(void){ plat_screen(1); vita2d_wait_rendering_done(); vita2d_fini(); sceKernelExitProcess(0); }
void plat_exit_now(void){ plat_log("cierre"); sceKernelExitProcess(0); }
void plat_log(const char*f,...){ char b[200]; int n=snprintf(b,40,"%7.2f ",sceKernelGetProcessTimeWide()/1e6); va_list a; va_start(a,f); n+=vsnprintf(b+n,sizeof b-n-3,f,a); va_end(a); if(n>(int)sizeof b-3)n=sizeof b-3; b[n++]='\r'; b[n++]='\n';
  static const char*p="ux0:data/SOUNDEDGE/salida.txt"; SceIoStat s; memset(&s,0,sizeof s); int big=sceIoGetstat(p,&s)>=0&&s.st_size>20000; SceUID h=sceIoOpen(p,SCE_O_WRONLY|SCE_O_CREAT|(big?SCE_O_TRUNC:SCE_O_APPEND),0666); if(h>=0){ sceIoWrite(h,b,n); sceIoClose(h); } }
// Eventos del sistema: salir a LiveArea, volver y cerrar. La app no se congela (ATTRIBUTE en param.sfo).
int sceAppMgrReceiveEventNum(int*n); int sceAppMgrReceiveEvent(void*e);
static int g_front=1,g_quit;
static void sys_ev(int e){ plat_log("evento %08X",(unsigned)e); if(e==0x20000001)g_quit=1; else if(e==0x10000002)g_front=0; else if(e==0x10000001||e==0x10000003)g_front=1; }
int plat_running(void){
  static int64_t nx; int64_t t=plat_us(); if(t<nx)return !g_quit; nx=t+100000;
  int k=0; struct { int event; SceUID app; char param[56]; } e; if(sceAppMgrReceiveEventNum(&k)==0)while(k-->0){ memset(&e,0,sizeof e); if(sceAppMgrReceiveEvent(&e)<0)break; sys_ev(e.event); }
  SceAppMgrAppState st; memset(&st,0,sizeof st);
  if(_sceAppMgrGetAppState(&st,sizeof st,0x03570011)>=0) for(int n=st.systemEventNum;n>0;n--){ SceAppMgrSystemEvent ev; memset(&ev,0,sizeof ev); if(sceAppMgrReceiveSystemEvent(&ev)<0)break; sys_ev(ev.systemEvent); }
  return !g_quit;
}
int plat_front(void){ return g_front; }
void plat_idle(int busy){ static int64_t t0; int64_t t=plat_us(); if(busy||!t0)t0=t; if(t-t0>(g_front?300LL:600LL)*1000000){ t0=t; scePowerRequestSuspend(); } }
void plat_frame_begin(void){
  if(ndead){ vita2d_wait_rendering_done(); for(int i=0;i<ndead;i++) vita2d_free_texture(dead[i]); ndead=0; }
  vita2d_start_drawing(); static int part; part=(part+1)%3; if(part)vita2d_pool_malloc(part*VPOOL);
  vita2d_clear_screen(); gfx_additive(0);
}
void plat_frame_end(void){ vita2d_disable_clipping(); vita2d_end_drawing(); vita2d_common_dialog_update(); vita2d_swap_buffers(); }
static int addm;
void gfx_col(const VC*v,int n){
  if(n<=0) return;
  vita2d_color_vertex*o=vita2d_pool_memalign(n*sizeof*o,sizeof(vita2d_color_vertex)); if(!o) return;
  for(int i=0;i<n;i++){ o[i].x=v[i].x;o[i].y=v[i].y;o[i].z=.5f; uint32_t c=v[i].c;
    if(addm){ uint32_t a=c>>24; c=0xFF000000|(((c>>16&255)*a/255)<<16)|(((c>>8&255)*a/255)<<8)|((c&255)*a/255); } // vita2d suma sin alfa
    o[i].color=c; }
  vita2d_draw_array(SCE_GXM_PRIMITIVE_TRIANGLES,o,n);
}
void gfx_tex(Tex*t,const VT*v,int n,uint32_t tint){
  if(!t||n<=0) return;
  vita2d_texture_vertex*o=vita2d_pool_memalign(n*sizeof*o,sizeof(vita2d_texture_vertex)); if(!o) return;
  for(int i=0;i<n;i++){ o[i].x=v[i].x;o[i].y=v[i].y;o[i].z=.5f;o[i].u=v[i].u;o[i].v=v[i].v; }
  vita2d_draw_array_textured(t->t,SCE_GXM_PRIMITIVE_TRIANGLES,o,n,tint);
}
void gfx_additive(int on){ addm=on; vita2d_set_blend_mode_add(on); }
void gfx_clip(int x,int y,int w,int h){ vita2d_enable_clipping(); vita2d_set_clip_rectangle(x,y,x+w,y+h); }
void gfx_noclip(void){ vita2d_disable_clipping(); }
Tex* tex_new(int w,int h,int fmt){
  Tex*t=calloc(1,sizeof*t); if(!t) return NULL; t->w=w;t->h=h;t->fmt=fmt;
  if(fmt==TF_RGBA) t->t=vita2d_create_empty_texture_format(w,h,SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR);
  else if(fmt==TF_A8) t->t=vita2d_create_empty_texture_format(w,h,SCE_GXM_TEXTURE_FORMAT_U8_R111);
  else {
    t->w=w=(w+31)&~31; t->h=h=(h+15)&~15;
    vita2d_texture*x=calloc(1,sizeof*x); void*p=NULL;
    int sz=(w*h*3/2+0x3FFFF)&~0x3FFFF;
    SceUID id=sceKernelAllocMemBlock("nw_yuv",SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,sz,NULL);
    if(id<0||sceKernelGetMemBlockBase(id,&p)<0){ free(x); free(t); return NULL; }
    sceGxmMapMemory(p,sz,SCE_GXM_MEMORY_ATTRIB_READ|SCE_GXM_MEMORY_ATTRIB_WRITE);
    sceGxmTextureInitLinear(&x->gxm_tex,p,fmt==TF_YUV709?SCE_GXM_TEXTURE_FORMAT_YUV420P3_CSC1:SCE_GXM_TEXTURE_FORMAT_YUV420P3_CSC0,w,h,0);
    x->data_UID=id; t->t=x;
    memset(p,0,w*h); memset((uint8_t*)p+w*h,128,w*h/2);
  }
  if(!t->t){ free(t); return NULL; }
  vita2d_texture_set_filters(t->t,SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);
  return t;
}
void tex_free(Tex*t){ if(!t) return; if(ndead<64) dead[ndead++]=t->t; free(t); }
uint8_t* tex_data(Tex*t){ return vita2d_texture_get_datap(t->t); }
int tex_stride(Tex*t){ return t->fmt>=TF_YUV601?t->w:(int)vita2d_texture_get_stride(t->t); }
int tex_w(Tex*t){return t->w;} int tex_h(Tex*t){return t->h;}
void tex_yuv(Tex*t,uint8_t*const d[3],const int ls[3],int w,int h){
  uint8_t*p=sceGxmTextureGetData(&t->t->gxm_tex); if(w>t->w)w=t->w; if(h>t->h)h=t->h;
  for(int y=0;y<h;y++) vc_row(p+y*t->w,d[0]+y*ls[0],w,0);
  uint8_t*u=p+t->w*t->h,*v=u+t->w*t->h/4; int cw=(w+1)/2,ch=(h+1)/2,cs=t->w/2;
  for(int y=0;y<ch;y++){ vc_row(u+y*cs,d[1]+y*ls[1],cw,1); vc_row(v+y*cs,d[2]+y*ls[2],cw,2); }
}
void plat_input(RawIn*r){
  SceCtrlData c; memset(&c,0,sizeof c); sceCtrlPeekBufferPositive(0,&c,1); uint32_t b=c.buttons,k=0;
  static int swap=-1; if(swap<0){ int e=1; sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_ENTER_BUTTON,&e); swap=(e==SCE_SYSTEM_PARAM_ENTER_BUTTON_CIRCLE); }
  if(b&SCE_CTRL_CROSS)k|=swap?K_O:K_X; if(b&SCE_CTRL_CIRCLE)k|=swap?K_X:K_O; if(b&SCE_CTRL_SQUARE)k|=K_S; if(b&SCE_CTRL_TRIANGLE)k|=K_T;
  if(b&SCE_CTRL_UP)k|=K_UP; if(b&SCE_CTRL_DOWN)k|=K_DOWN; if(b&SCE_CTRL_LEFT)k|=K_LEFT; if(b&SCE_CTRL_RIGHT)k|=K_RIGHT;
  if(b&SCE_CTRL_LTRIGGER)k|=K_L; if(b&SCE_CTRL_RTRIGGER)k|=K_R; if(b&SCE_CTRL_START)k|=K_START; if(b&SCE_CTRL_SELECT)k|=K_SELECT;
  r->held=k; r->lx=(c.lx-128)/128.f; r->ly=(c.ly-128)/128.f; r->rx=(c.rx-128)/128.f; r->ry=(c.ry-128)/128.f;
  SceTouchData t; memset(&t,0,sizeof t); sceTouchPeek(SCE_TOUCH_PORT_FRONT,&t,1);
  r->touch=t.reportNum>0; if(r->touch){ r->tx=t.report[0].x/2.f; r->ty=t.report[0].y/2.f; }
}
struct FS { SceUID f; };
FS* fs_open(const char*p,int w){ SceUID f=sceIoOpen(p,w?(SCE_O_RDWR|SCE_O_CREAT|SCE_O_TRUNC):SCE_O_RDONLY,0777); if(f<0) return NULL; FS*x=malloc(sizeof*x); x->f=f; return x; }
int fs_read(FS*p,void*b,int n){ return sceIoRead(p->f,b,n); }
int fs_write(FS*p,const void*b,int n){ return sceIoWrite(p->f,b,n); }
int64_t fs_seek(FS*p,int64_t o,int w){ return sceIoLseek(p->f,o,w); }
int64_t fs_size(FS*p){ SceIoStat s; memset(&s,0,sizeof s); return sceIoGetstatByFd(p->f,&s)<0?-1:s.st_size; }
void fs_close(FS*p){ if(p){ sceIoClose(p->f); free(p);} }
int fs_list(const char*dir,ListCb cb,void*u){
  SceUID d=sceIoDopen(dir); if(d<0) return d; SceIoDirent e;
  for(;;){ memset(&e,0,sizeof e); if(sceIoDread(d,&e)<=0) break; if(!strcmp(e.d_name,".")||!strcmp(e.d_name,"..")) continue;
    cb(u,e.d_name,SCE_S_ISDIR(e.d_stat.st_mode)?1:0,e.d_stat.st_size); }
  sceIoDclose(d); return 0;
}
int fs_mkdir(const char*p){ return sceIoMkdir(p,0777); }
int fs_rmdir(const char*p){ return sceIoRmdir(p); }
int fs_remove(const char*p){ return sceIoRemove(p); }
int fs_rename(const char*a,const char*b){ return sceIoRename(a,b); }
int fs_exists(const char*p){ SceIoStat s; return sceIoGetstat(p,&s)>=0; }
const char* plat_root(void){ return "ux0:data/SOUNDEDGE"; }
const char* plat_asset(const char*n,char*b,int s){ snprintf(b,s,"app0:data/%s",n); return b; }
const char*const* plat_drives(void){ return drives; }
int64_t plat_free_space(const char*p){ char dev[16]; const char*c=strchr(p,':'); if(!c||c-p>12) return -1; memcpy(dev,p,c-p+1); dev[c-p+1]=0;
  SceIoDevInfo i; memset(&i,0,sizeof i); if(sceIoDevctl(dev,0x3001,NULL,0,&i,sizeof i)<0) return -1; return i.free_size; }

static int port=-1;
int plat_audio_start(int fr){
  port=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM,fr,48000,SCE_AUDIO_OUT_MODE_STEREO);
  if(port<0) port=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_MAIN,fr,48000,SCE_AUDIO_OUT_MODE_STEREO);
  if(port>=0){ int v[2]={SCE_AUDIO_VOLUME_0DB,SCE_AUDIO_VOLUME_0DB}; sceAudioOutSetVolume(port,SCE_AUDIO_VOLUME_FLAG_L_CH|SCE_AUDIO_VOLUME_FLAG_R_CH,v); }
  return port<0?-1:0;
}
void plat_audio_out(const int16_t*p){ if(port>=0) sceAudioOutOutput(port,p); else sceKernelDelayThread(20000); }
void plat_audio_stop(void){ if(port>=0){ sceAudioOutOutput(port,NULL); sceAudioOutReleasePort(port); port=-1; } }
static int sport=-1;
int plat_sfx_start(int fr){
  sport=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_MAIN,fr,48000,SCE_AUDIO_OUT_MODE_STEREO);
  if(sport<0) sport=sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_VOICE,fr,48000,SCE_AUDIO_OUT_MODE_STEREO);
  if(sport>=0){ int v[2]={SCE_AUDIO_VOLUME_0DB,SCE_AUDIO_VOLUME_0DB}; sceAudioOutSetVolume(sport,SCE_AUDIO_VOLUME_FLAG_L_CH|SCE_AUDIO_VOLUME_FLAG_R_CH,v); }
  return sport;
}
void plat_sfx_out(const int16_t*p){ if(sport>=0) sceAudioOutOutput(sport,p); }
int64_t plat_us(void){ return sceKernelGetProcessTimeWide(); }
void plat_sleep_us(int us){ sceKernelDelayThread(us); }
void plat_thread_prio(int p){ static const int pr[]={70,96,120,175}; sceKernelChangeThreadPriority(sceKernelGetThreadId(),pr[p]); }
int plat_thread(pthread_t*t,void*(*fn)(void*),void*a,int st){ pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at,st); int r=pthread_create(t,&at,fn,a); pthread_attr_destroy(&at); return r; }

static uint16_t ime_t[64],ime_i[SCE_IME_DIALOG_MAX_TEXT_LENGTH+1],ime_b[SCE_IME_DIALOG_MAX_TEXT_LENGTH+1]; static int ime_on;
static void u8to16(const char*s,uint16_t*o,int n){ int k=0; const uint8_t*p=(const uint8_t*)s;
  while(*p&&k<n-2){ uint32_t c=*p++; if(c>=0xF0&&p[0]&&p[1]&&p[2]){c=(c&7)<<18|(p[0]&63)<<12|(p[1]&63)<<6|(p[2]&63);p+=3;} else if(c>=0xE0&&p[0]&&p[1]){c=(c&15)<<12|(p[0]&63)<<6|(p[1]&63);p+=2;} else if(c>=0xC0&&p[0]){c=(c&31)<<6|(p[0]&63);p++;}
    if(c>=0x10000){c-=0x10000;o[k++]=0xD800|(c>>10);o[k++]=0xDC00|(c&1023);} else o[k++]=c; } o[k]=0; }
static void u16to8(const uint16_t*s,char*o,int n){ int k=0; while(*s&&k<n-5){ uint32_t c=*s++; if(c>=0xD800&&c<0xDC00&&*s){c=0x10000+((c-0xD800)<<10)+(*s++-0xDC00);}
    if(c<0x80)o[k++]=c; else if(c<0x800){o[k++]=0xC0|c>>6;o[k++]=0x80|(c&63);} else if(c<0x10000){o[k++]=0xE0|c>>12;o[k++]=0x80|(c>>6&63);o[k++]=0x80|(c&63);} else {o[k++]=0xF0|c>>18;o[k++]=0x80|(c>>12&63);o[k++]=0x80|(c>>6&63);o[k++]=0x80|(c&63);} } o[k]=0; }
void plat_notify(const char*s){ static uint16_t b[0x410]; memset(b,0,sizeof b); u8to16(s,b,120); if(sceSysmoduleLoadModule(SCE_SYSMODULE_NOTIFICATION_UTIL)>=0)sceNotificationUtilSendNotification(b); }
void plat_ime_open(const char*title,const char*init){
  if(ime_on) return; u8to16(title,ime_t,64); u8to16(init?init:"",ime_i,200); memset(ime_b,0,sizeof ime_b);
  SceImeDialogParam p; sceImeDialogParamInit(&p);
  p.supportedLanguages=0x0001FFFF; p.languagesForced=SCE_TRUE; p.type=SCE_IME_TYPE_DEFAULT; p.option=0;
  p.title=ime_t; p.maxTextLength=180; p.initialText=ime_i; p.inputTextBuffer=ime_b;
  ime_on=sceImeDialogInit(&p)>=0?1:-1;
}
int plat_ime_poll(char*o,int n){
  if(ime_on<=0){ ime_on=0; return -1; }
  if(sceImeDialogGetStatus()!=SCE_COMMON_DIALOG_STATUS_FINISHED) return 0;
  SceImeDialogResult r; memset(&r,0,sizeof r); sceImeDialogGetResult(&r); sceImeDialogTerm(); ime_on=0;
  if(r.button==SCE_IME_DIALOG_BUTTON_ENTER){ u16to8(ime_b,o,n); return 1; }
  return -1;
}
static int clkmode=-1;
void plat_clock(int m){ clkmode=m; static const int a[]={222,333,444}; scePowerSetArmClockFrequency(a[m]); scePowerSetBusClockFrequency(222); scePowerSetGpuClockFrequency(m==CLK_MAX?222:166); scePowerSetGpuXbarClockFrequency(166); }
// Pantalla apagada = brillo 0. scePowerRequestDisplayOff() deja la app sin botones y tarda en volver.
// El sistema no recuerda este cambio: el nivel del usuario sigue en el registro y de ahi se restaura.
static volatile int dark,woken;
static void bright_user(void){ int v=0; if(sceRegMgrGetKeyInt("/CONFIG/DISPLAY","brightness",&v)<0||v<21||v>65536)v=65536; sceAVConfigSetDisplayBrightness(v); }
void plat_screen(int on){
  if(on){ if(dark)bright_user(); scePowerRequestDisplayOn(); dark=0; return; }
  if(sceAVConfigSetDisplayBrightness(0)<0) scePowerRequestDisplayOff(); // PS TV u otro caso sin control de brillo
  dark=1;
}
void plat_screen_sleep(void){ if(dark)bright_user(); dark=0; scePowerRequestDisplayOff(); } // la apaga el sistema: cualquier boton la enciende y puede suspender
int plat_screen_woken(void){ if(!woken)return 0; woken=0; return 1; }
// Al salir con PS o al suspender nadie mas devolveria el brillo: se restaura en cuanto avisa el sistema.
#define WAKE_EV (SCE_POWER_CB_BUTTON_PS_PRESS|SCE_POWER_CB_BUTTON_PS_HOLD|SCE_POWER_CB_BUTTON_PS_START_PRESS|SCE_POWER_CB_BUTTON_PS_POWER_PRESS|SCE_POWER_CB_BUTTON_POWER_PRESS|SCE_POWER_CB_BUTTON_POWER_HOLD| \
  SCE_POWER_CB_APP_SUSPEND|SCE_POWER_CB_SYSTEM_SUSPEND|SCE_POWER_CB_APP_RESUME|SCE_POWER_CB_APP_RESUMING|SCE_POWER_CB_SYSTEM_RESUMING|SCE_POWER_CB_SYSTEM_RESUME)
static volatile int resumed; int plat_resumed(void){ if(!resumed)return 0; resumed=0; return 1; }
static int pw_cb(int id,int n,int ev,void*u){ if(ev&SCE_POWER_CB_SYSTEM_RESUME)resumed=1; if((ev&WAKE_EV)&&dark){ plat_screen(1); woken=1; } return 0; }
static int pw_th(SceSize n,void*a){ SceUID c=sceKernelCreateCallback("se_power",0,pw_cb,NULL); if(c<0||scePowerRegisterCallback(c)<0)return 0; for(;;)sceKernelDelayThreadCB(60*1000*1000); return 0; }
static void pw_init(void){ SceUID t=sceKernelCreateThread("se_power",pw_th,90,0x4000,0,0,NULL); if(t>=0)sceKernelStartThread(t,0,NULL); }
void plat_keepalive(int playing,int scr){
  if(playing) sceKernelPowerTick(1);               // no auto-suspender
  if(playing&&(scr||dark)){ sceKernelPowerTick(4); sceKernelPowerTick(6); } // no apagar/atenuar OLED (video); a oscuras, que el sistema no quite los botones
}
void plat_bgm(int on){ if(on==g_bgm) return; g_bgm=on; if(on) sceAppMgrAcquireBgmPort(); else sceAppMgrReleaseBgmPort(); }
int plat_battery(int*c){ if(c)*c=scePowerIsBatteryCharging(); return scePowerGetBatteryLifePercent(); }
void plat_clocktime(int*h,int*m){ SceDateTime t; memset(&t,0,sizeof t); sceRtcGetCurrentClockLocalTime(&t); *h=t.hour; *m=t.minute; }
int plat_hwdec(void){ return 1; }
// FFmpeg, x264 y libopenmpt crean hilos sin indicar pila y la predeterminada es demasiado chica para H.264.
int __real_pthread_create(pthread_t*,const pthread_attr_t*,void*(*)(void*),void*);
int __wrap_pthread_create(pthread_t*t,const pthread_attr_t*a,void*(*f)(void*),void*u){
  if(a) return __real_pthread_create(t,a,f,u);
  pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at,512*1024);
  int r=__real_pthread_create(t,&at,f,u); pthread_attr_destroy(&at); return r;
}
int plat_syslang(void){ int v=1; sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_LANG,&v); static const char*const m[]={"ja","en","fr","es","de","en","en","pt","ru","ko","zh","zh","en","en","en","en","en","pt","en","en"}; return lang_find(v>=0&&v<20?m[v]:"en"); }
