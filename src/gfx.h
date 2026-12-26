#pragma once
#include "plat.h"
// Paleta editable: PC[] = principal, acento, alerta, texto, fondo
extern uint32_t PC[5],PX[7];
#define CYAN  (PC[0])
#define YEL   (PC[1])
#define MAG   (PC[2])
#define WHITE (PC[3])
#define DIM   (PX[0])
#define DIM2  (PX[1])
#define PANEL (PX[2])
#define BLACK (PX[3])
#define INKY  (PX[4])   // texto sobre el color de acento
#define INKC  (PX[5])   // texto sobre el color principal
#define GREEN 0xFF9BFF3Bu
void pal_set(const uint32_t c[5]);
uint32_t bgc(uint32_t orig);          // tono de fondo de la paleta original llevado a la actual
static inline uint32_t al(uint32_t c,float a){ if(a<0)a=0; if(a>1)a=1; return (c&0xFFFFFF)|((uint32_t)(((c>>24)&255)*a)<<24); }
uint32_t mix(uint32_t a,uint32_t b,float t);
enum { F_UI, F_BOLD, F_TITLE, F_MONO };
int  text_init(void);
void text_frame(void);
int  text(int f,float sz,float x,float y,uint32_t c,const char*s);         // y = linea base; devuelve ancho
int  text_w(int f,float sz,const char*s);
int  text_clip(int f,float sz,float x,float y,float maxw,uint32_t c,const char*s,float t); // marquesina si no cabe
int  text_fit(int f,float sz,float x,float y,float maxw,uint32_t c,const char*s);   // reduce la letra si no cabe
void text_cfit(int f,float sz,float cx,float y,float maxw,uint32_t c,const char*s);
void text_c(int f,float sz,float cx,float y,uint32_t c,const char*s);
void text_r(int f,float sz,float rx,float y,uint32_t c,const char*s);
int  textf(int f,float sz,float x,float y,uint32_t c,const char*fmt,...);
void rect(float x,float y,float w,float h,uint32_t c);
void grad_v(float x,float y,float w,float h,uint32_t a,uint32_t b);
void grad_h(float x,float y,float w,float h,uint32_t a,uint32_t b);
void line(float x0,float y0,float x1,float y1,float w,uint32_t c);
void tri(float ax,float ay,float bx,float by,float cx,float cy,uint32_t c);
void cut(float x,float y,float w,float h,float k,uint32_t c);           // panel con esquinas cortadas
void cut_line(float x,float y,float w,float h,float k,float lw,uint32_t c);
void panel(float x,float y,float w,float h,uint32_t border);
void ribbon(const float*xy,int n,float w,uint32_t c,float glow);       // linea neon suave
void disc(float x,float y,float r,uint32_t c);
void ring(float x,float y,float r,float w,uint32_t c);
void image(Tex*t,float x,float y,float w,float h,uint32_t tint);
void image_uv(Tex*t,float x,float y,float w,float h,float u1,float v1,uint32_t tint);
