#pragma once
#include "plat.h"
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
#include <libavutil/audio_fifo.h>
#include <libavutil/imgutils.h>
#include <libavutil/opt.h>
#define PL 768
typedef struct { char title[256],artist[256],album[256],acodec[32],vcodec[32],container[32]; double dur; int rate,ch,bits,kbps; int w,h; double fps; int has_a,has_v,natr; int64_t size; } MInfo;
AVFormatContext* m_open(const char*path,volatile int*abort,char*err,int en);
void m_close(AVFormatContext**f);
int  m_create(AVFormatContext**f,const char*muxer,const char*path);   // salida
void m_create_end(AVFormatContext*f);
int  m_vstream(AVFormatContext*f);    // video real (no portada)
int  m_astream(AVFormatContext*f,int nth);
void m_info(AVFormatContext*f,MInfo*i);
AVCodecContext* m_decoder(AVStream*s,int threads,int hw);
uint8_t* m_cover(AVFormatContext*f,const char*path,int sz);           // RGBA sz*sz (malloc) o NULL
AVFrame* m_image_file(const char*path);                             // decodifica primer cuadro
AVFrame* m_image_mem(const uint8_t*d,int n,enum AVCodecID id);
uint8_t* m_square(AVFrame*f,int sz);
AVPacket* m_cover_jpeg(const char*img,int max,int*w,int*h);          // recorta cuadrado y codifica JPEG
const char* ext_of(const char*p);
const char* base_of(const char*p);
void stem_of(const char*p,char*o,int n);
void dir_of(const char*p,char*o,int n);
void join(char*o,int n,const char*d,const char*f);
int  is_audio(const char*n); int is_video(const char*n); int is_image(const char*n); int is_playlist(const char*n);
void fmt_time(double t,char*o,int n,int ms);
extern pthread_mutex_t hw_lock; extern int hw_used;
int hw_acquire(void); void hw_release(void);
