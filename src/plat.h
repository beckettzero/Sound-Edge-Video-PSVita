// SOUND EDGE VIDEO - capa de plataforma (Vita real / PC para pruebas)
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <pthread.h>
#define SW 960
#define SH 544
#define RGBA(r,g,b,a) ((((uint32_t)(a)&255)<<24)|(((uint32_t)(b)&255)<<16)|(((uint32_t)(g)&255)<<8)|((uint32_t)(r)&255))
typedef struct { float x,y; uint32_t c; } VC;
typedef struct { float x,y,u,v; } VT;          // u,v normalizados 0..1
enum { TF_RGBA, TF_A8, TF_YUV601, TF_YUV709 };
typedef struct Tex Tex;
int  plat_init(void);
void plat_exit(void);
void plat_exit_now(void);              // salir estando fuera de pantalla: sin tocar graficos ni audio
void plat_notify(const char*s);        // aviso del sistema, visible en LiveArea
void plat_log(const char*f,...);       // salida.txt: que paso al salir y volver
int  plat_running(void);              // 0 cuando el usuario cierra la app desde LiveArea
int  plat_front(void);                // 0 mientras se esta fuera de la app
int  plat_resumed(void);              // 1 una vez tras volver de la suspension
void plat_idle(int busy);             // con busy=0 mucho rato, pide suspender
void plat_frame_begin(void);
void plat_frame_end(void);
void gfx_col(const VC*v,int n);
void gfx_tex(Tex*t,const VT*v,int n,uint32_t tint);
void gfx_additive(int on);
void gfx_clip(int x,int y,int w,int h);
void gfx_noclip(void);
Tex* tex_new(int w,int h,int fmt);
void tex_free(Tex*t);
uint8_t* tex_data(Tex*t);
int  tex_stride(Tex*t);
int  tex_w(Tex*t); int tex_h(Tex*t);
void tex_yuv(Tex*t,uint8_t*const d[3],const int ls[3],int w,int h);

enum { K_X=1,K_O=2,K_S=4,K_T=8,K_UP=16,K_DOWN=32,K_LEFT=64,K_RIGHT=128,K_L=256,K_R=512,K_START=1024,K_SELECT=2048 };
typedef struct { uint32_t held; float lx,ly,rx,ry; int touch; float tx,ty; } RawIn;
void plat_input(RawIn*r);

typedef struct PF PF;
PF*  pf_open(const char*p,int write);
int  pf_read(PF*,void*,int);
int  pf_write(PF*,const void*,int);
int64_t pf_seek(PF*,int64_t,int whence);
int64_t pf_size(PF*);
void pf_close(PF*);
// Archivos del sistema; lo demas usa pf_* y plat_list/plat_exists (net.c), que tambien leen "ftp://"
typedef struct FS FS;
FS*  fs_open(const char*p,int write);
int  fs_read(FS*,void*,int);
int  fs_write(FS*,const void*,int);
int64_t fs_seek(FS*,int64_t,int whence);
int64_t fs_size(FS*);
void fs_close(FS*);
int  fs_exists(const char*p);
int  fs_mkdir(const char*p);
int  fs_rmdir(const char*p);
int  fs_remove(const char*p);
int  fs_rename(const char*a,const char*b);
typedef void(*ListCb)(void*u,const char*name,int dir,int64_t size);
int  fs_list(const char*dir,ListCb cb,void*u);
int  plat_list(const char*dir,ListCb cb,void*u);  // <0 si falla
#define plat_mkdir fs_mkdir
#define plat_remove fs_remove
#define plat_rename fs_rename
int  plat_exists(const char*p);
const char* plat_root(void);     // carpeta de datos de la app
const char* plat_asset(const char*name,char*buf,int n);
const char* const* plat_drives(void);
int64_t plat_free_space(const char*path);

int  plat_audio_start(int frames);    // 48000 Hz estereo s16
void plat_audio_out(const int16_t*pcm); // bloqueante
void plat_audio_stop(void);

int  plat_sfx_start(int frames);      // puerto aparte para sonidos de interfaz
void plat_sfx_out(const int16_t*pcm);

int64_t plat_us(void);
void plat_sleep_us(int us);
enum { PR_AUDIO, PR_DECODE, PR_UI, PR_BG };
void plat_thread_prio(int p);
int  plat_thread(pthread_t*t,void*(*fn)(void*),void*arg,int stack);

void plat_ime_open(const char*title,const char*initial);
int  plat_ime_poll(char*out,int n);  // 0 abierto, 1 ok, -1 cancelado

enum { CLK_LOW, CLK_MID, CLK_MAX };
void plat_clock(int mode);
void plat_screen(int on);
void plat_screen_sleep(void);         // devuelve el control al sistema con la pantalla apagada
int  plat_screen_woken(void);         // 1 si el sistema la encendio (PS, encendido, suspension)
void plat_keepalive(int playing,int screen_on);
void plat_bgm(int playing);   // puerto BGM: sigue sonando en LiveArea
int  plat_battery(int*charging);
int  plat_syslang(void);               // idioma de la consola (indice de lang.h)
void plat_clocktime(int*h,int*m);
int  plat_hwdec(void);
