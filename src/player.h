#pragma once
#include "media.h"
enum { PS_IDLE, PS_OPENING, PS_PLAY, PS_PAUSE, PS_END, PS_ERROR };
typedef struct { double t0,t1; char s[256]; } Sub;
typedef struct {
  volatile int state; char path[PL]; char err[160]; MInfo info; int audio_only, has_video, hw, atrack;
  uint8_t*cover; int cover_sz; volatile int cover_new;
} Player;
extern Player P;
extern float g_eq[10]; extern volatile int g_eq_on, g_eq_dirty; extern float g_preamp;
void player_init(void);
void player_open(const char*path,double start,int audio_only,int atrack);
void player_stop(void);
void player_pause(int on);
void player_seek(double t);
double player_pos(void);
void player_stop_at(double t);             // <0 = sin limite
int  player_frame(Tex**t,float*u,float*v,int*w,int*h,double*sar);   // actualiza textura de video
const char* player_sub(double t);
void player_wave(float*l,float*r,int n);   // ultimas n muestras que se oyen
void player_set_audio_only(int on);
int  player_dropped(void);
void player_recolor(void);                 // vuelve a pintar el cuadro actual (en pausa) con el color nuevo
