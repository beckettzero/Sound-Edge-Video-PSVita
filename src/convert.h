#pragma once
#include "media.h"
typedef struct { const char*name,*ext,*mux; enum AVCodecID id; int lossy; int cover; } AFmt;   // cover: 1 stream, 2 comentario vorbis, 0 archivo al lado
typedef struct { const char*name,*ext,*mux; enum AVCodecID v,a; } VFmt;
extern const AFmt afmts[]; extern const int n_afmts;
extern const VFmt vfmts[]; extern const int n_vfmts;
enum { JK_AUDIO, JK_VIDEO, JK_TAGS, JK_COVERS };   // COVERS: la misma portada a todos los archivos de list
enum { JS_WAIT, JS_RUN, JS_OK, JS_ERR, JS_CANCEL };
typedef struct Job {
  char in[PL],out[PL]; int kind,fmt;
  int abr,rate,ch;                 // kbps; 0 = automatico
  double t0,t1;                    // recorte (t1<=0 = hasta el final)
  double pad0,pad1,ins_at,ins_len; // silencio al inicio, al final e intercalado (posicion dentro del corte)
  double fin,fout; float gain;     // fundidos (s) y volumen (dB)
  int vw,vh,vbr; double fps;       // video
  int fill;                        // relleno de video: 0 negro, 1 imagen congelada
  int b2pos; char b2[PL];           // otro video: 0 no, 1 al final, 2 al principio, 3 en el punto de insercion
  int a2mode; char a2[PL]; float a2gain; int a2ext;   // 0 original, 1 otro audio, 2 mezcla; a2ext: alargar hasta que acabe
  int settags; char title[256],artist[256],album[256]; int cover_mode; char cover[PL];  // 0 conservar 1 poner 2 quitar
  volatile int state,cancel; volatile float prog; volatile double speed,eta; char err[160]; int64_t us0,us1; char note[96];
  char**list; int nlist; struct Job*sub; AVPacket*cpk; int cpw,cph;
} Job;
#define MAXJ 64
extern Job* jobs[MAXJ]; extern volatile int njobs;
void conv_init(void);
int  conv_add(const Job*j);          // copia; -1 si llena
void conv_cancel(int i);
void conv_clear_done(void);
int  conv_busy(void);
void unique_path(char*o,int n,const char*dir,const char*stem,const char*ext);
int  conv_run(Job*j);
// Forma de onda para el editor (en segundo plano)
#define WN 900
typedef struct { float mn[WN],mx[WN]; volatile float prog; volatile int done,abort; double dur; char path[PL]; } Wave;
extern Wave W;
void wave_start(const char*path,double dur); void wave_stop(void);
