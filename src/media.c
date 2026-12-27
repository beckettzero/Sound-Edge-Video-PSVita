#include "media.h"
#include "net.h"
#include "lang.h"
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include <math.h>
pthread_mutex_t hw_lock=PTHREAD_MUTEX_INITIALIZER; int hw_used;
int hw_acquire(void){ int r=0; if(!plat_hwdec())return 0; pthread_mutex_lock(&hw_lock); if(!hw_used)hw_used=r=1; pthread_mutex_unlock(&hw_lock); return r; }
void hw_release(void){ pthread_mutex_lock(&hw_lock); hw_used=0; pthread_mutex_unlock(&hw_lock); }
const char* base_of(const char*p){ const char*b=p,*s; for(s=p;*s;s++) if(*s=='/'||(*s==':'&&s[1])) b=s+1; return b; }
const char* ext_of(const char*p){ const char*b=base_of(p),*d=strrchr(b,'.'); return d?d+1:""; }
void stem_of(const char*p,char*o,int n){ snprintf(o,n,"%s",base_of(p)); char*d=strrchr(o,'.'); if(d&&d!=o)*d=0; }
void dir_of(const char*p,char*o,int n){ if(o!=p)snprintf(o,n,"%s",p); char*b=(char*)base_of(o); if(b>o&&b[-1]=='/')b--; *b=0; }
void join(char*o,int n,const char*d,const char*f){ int l=strlen(d); snprintf(o,n,"%s%s%s",d,(l&&d[l-1]!='/')?"/":"",f); }
static int in(const char*e,const char*l){ char b[24]; int n=strlen(e); if(!n||n>16)return 0; snprintf(b,24," %s ",e); for(char*c=b;*c;c++)if(*c>='A'&&*c<='Z')*c+=32; return strstr(l,b)!=NULL; }
int is_audio(const char*n){ return in(ext_of(n)," mp3 mp2 mp1 mpa aac m4a m4b m4r flac ogg oga opus spx wav wave w64 rf64 aif aiff aifc wma alac ape wv tta tak ofr mpc mp+ mpp ac3 eac3 ec3 dts dtshd thd mlp truehd au snd caf amr awb 3ga ra ram mka weba voc shn dsf dff at3 oma aa3 aax at9 vag xa adx hca brstm bcstm bfstm bcwav fsb gsm qcp dss sln kss nsf nsfe spc gbs gym hes ay sap vgm vgz mod xm it s3m stm mtm med okt 669 far ult ptm mptm umx mo3 psm amf dbm dsm mdl mt2 mus adts latm loas g722 g726 sbc ircam sf nist sph paf pvf xwma wsaud ads genh msf ast str dtk rsd svag vpk2 c2 ptm "); }
int is_video(const char*n){ return in(ext_of(n)," mp4 m4v mkv avi mov wmv asf flv f4v webm mpg mpeg mpe m1v m2v vob ts m2ts mts m2t 3gp 3g2 ogv ogm rm rmvb divx xvid dv mxf nut gif apng h264 264 h265 265 hevc ivf bik smk roq pmp psmf pmf y4m mjpg mjpeg wtv nsv amv mj2 swf thp vid fli flc cpk film "); }
int is_image(const char*n){ return in(ext_of(n)," jpg jpeg png bmp webp gif tif tiff tga jp2 "); }
int is_playlist(const char*n){ return in(ext_of(n)," m3u m3u8 "); }
void fmt_time(double t,char*o,int n,int ms){ if(!(t>=0))t=0; int64_t m=(int64_t)(t*10+.5); int s=m/10; if(s>=3600)snprintf(o,n,ms?"%d:%02d:%02d.%d":"%d:%02d:%02d",s/3600,s/60%60,s%60,(int)(m%10)); else snprintf(o,n,ms?"%d:%02d.%d":"%d:%02d",s/60,s%60,(int)(m%10)); }

static int io_r(void*u,uint8_t*b,int n){ int r=pf_read(u,b,n); return r>0?r:r==0?AVERROR_EOF:AVERROR(EIO); }
static int io_w(void*u,uint8_t*b,int n){ int t=0; while(t<n){int r=pf_write(u,b+t,n-t); if(r<=0)return AVERROR(EIO); t+=r;} return n; }
static int64_t io_s(void*u,int64_t o,int w){ if(w&AVSEEK_SIZE)return pf_size(u); w&=~AVSEEK_FORCE; return pf_seek(u,o,w); }
static int abort_cb(void*u){ return u?*(volatile int*)u:0; }
static AVIOContext* mkio(PF*f,int wr){ int sz=wr?256*1024:128*1024; uint8_t*b=av_malloc(sz); return b?avio_alloc_context(b,sz,wr,f,io_r,io_w,io_s):NULL; }
AVFormatContext* m_open(const char*path,volatile int*ab,char*err,int en){
  PF*p=pf_open_ab(path,ab); if(!p){ if(err)snprintf(err,en,"%s",is_ftp(path)?net_err():"No se pudo abrir el archivo"); return NULL; }
  AVFormatContext*f=avformat_alloc_context(); f->pb=mkio(p,0); f->flags|=AVFMT_FLAG_CUSTOM_IO|AVFMT_FLAG_GENPTS; f->interrupt_callback.callback=abort_cb; f->interrupt_callback.opaque=(void*)ab;
  f->probesize=2*1024*1024; f->max_analyze_duration=3*AV_TIME_BASE;
  AVIOContext*io=f->pb; int r=avformat_open_input(&f,base_of(path),NULL,NULL);
  if(r<0){ if(err){char e[96];av_strerror(r,e,96);snprintf(err,en,tr("Formato no reconocido (%s)"),e);} av_freep(&io->buffer); avio_context_free(&io); pf_close(p); return NULL; }
  r=avformat_find_stream_info(f,NULL);
  if(r<0&&!f->nb_streams){ if(err)snprintf(err,en,"Archivo dañado o vacío"); m_close(&f); return NULL; }
  return f;
}
void m_close(AVFormatContext**f){ if(!f||!*f)return; AVIOContext*io=(*f)->pb; PF*p=io?io->opaque:NULL; avformat_close_input(f); if(io){av_freep(&io->buffer);avio_context_free(&io);} pf_close(p); }
int m_create(AVFormatContext**f,const char*mux,const char*path){
  int r=avformat_alloc_output_context2(f,NULL,mux,path); if(r<0)return r;
  PF*p=pf_open(path,1); if(!p){avformat_free_context(*f);*f=NULL;return AVERROR(EACCES);} (*f)->pb=mkio(p,1); (*f)->flags|=AVFMT_FLAG_CUSTOM_IO; return 0; }
void m_create_end(AVFormatContext*f){ if(!f)return; AVIOContext*io=f->pb; if(io){ avio_flush(io); PF*p=io->opaque; av_freep(&io->buffer); avio_context_free(&io); f->pb=NULL; pf_close(p);} avformat_free_context(f); }
int m_vstream(AVFormatContext*f){ int b=-1; for(unsigned i=0;i<f->nb_streams;i++){AVStream*s=f->streams[i]; if(s->codecpar->codec_type==AVMEDIA_TYPE_VIDEO&&!(s->disposition&AV_DISPOSITION_ATTACHED_PIC)&&avcodec_find_decoder(s->codecpar->codec_id)){ if(b<0||s->codecpar->width>f->streams[b]->codecpar->width)b=i; }} return b; }
int m_astream(AVFormatContext*f,int nth){ int k=0,first=-1; if(nth<=0){ int r=av_find_best_stream(f,AVMEDIA_TYPE_AUDIO,-1,-1,NULL,0); if(nth<0)return r<0?-1:r; } for(unsigned i=0;i<f->nb_streams;i++)if(f->streams[i]->codecpar->codec_type==AVMEDIA_TYPE_AUDIO){ if(first<0)first=i; if(k++==nth)return i; } return first; }
static void tag(AVFormatContext*f,int a,const char*k,char*o){ AVDictionaryEntry*e=av_dict_get(f->metadata,k,NULL,0); if(!e&&a>=0)e=av_dict_get(f->streams[a]->metadata,k,NULL,0); if(e)snprintf(o,256,"%s",e->value); }
void m_info(AVFormatContext*f,MInfo*i){
  memset(i,0,sizeof*i); int a=m_astream(f,-1),v=m_vstream(f); tag(f,a,"title",i->title);tag(f,a,"artist",i->artist);tag(f,a,"album",i->album); if(!i->artist[0])tag(f,a,"album_artist",i->artist);
  if(f->duration!=AV_NOPTS_VALUE)i->dur=f->duration/(double)AV_TIME_BASE; i->kbps=f->bit_rate/1000; snprintf(i->container,32,"%s",f->iformat->name); char*c=strchr(i->container,',');if(c)*c=0;
  for(unsigned k=0;k<f->nb_streams;k++)i->natr+=f->streams[k]->codecpar->codec_type==AVMEDIA_TYPE_AUDIO;
  if(a>=0){ AVCodecParameters*p=f->streams[a]->codecpar; i->has_a=1; snprintf(i->acodec,32,"%s",avcodec_get_name(p->codec_id)); i->rate=p->sample_rate;i->ch=p->ch_layout.nb_channels;i->bits=p->bits_per_raw_sample?p->bits_per_raw_sample:p->bits_per_coded_sample; if(v<0&&p->bit_rate>0)i->kbps=p->bit_rate/1000; }
  if(v>=0){ AVStream*s=f->streams[v]; i->has_v=1; snprintf(i->vcodec,32,"%s",avcodec_get_name(s->codecpar->codec_id)); i->w=s->codecpar->width;i->h=s->codecpar->height;AVRational r=av_guess_frame_rate(f,s,NULL);i->fps=r.den?av_q2d(r):0; }
  i->size=f->pb?avio_size(f->pb):0;
}
AVCodecContext* m_decoder(AVStream*s,int th,int hw){
  const AVCodec*c=NULL; AVCodecParameters*p=s->codecpar;
  if(hw&&p->codec_id==AV_CODEC_ID_H264&&(p->format==AV_PIX_FMT_YUV420P||p->format==AV_PIX_FMT_YUVJ420P||p->format<0)&&p->width<=1920&&p->height<=1088) c=avcodec_find_decoder_by_name(
#ifdef __vita__
    "h264_vita"
#else
    "hevc" // en PC: simula un decodificador que falla
#endif
  );
  if(hw&&!c)return NULL;
  if(!c&&p->codec_id==AV_CODEC_ID_H264)c=avcodec_find_decoder_by_name("h264");
  if(!c)c=avcodec_find_decoder(p->codec_id); if(!c)return NULL;
  AVCodecContext*x=avcodec_alloc_context3(c); if(!x)return NULL; avcodec_parameters_to_context(x,p); x->pkt_timebase=s->time_base;
  if(hw){ x->pix_fmt=AV_PIX_FMT_YUV420P; x->thread_count=1; } else { x->thread_count=th; x->thread_type=FF_THREAD_FRAME|FF_THREAD_SLICE; }
  if(!hw&&p->codec_type==AVMEDIA_TYPE_VIDEO&&plat_hwdec()&&p->width*p->height>640*400){ x->skip_loop_filter=AVDISCARD_ALL; x->flags2|=AV_CODEC_FLAG2_FAST; }
  if(avcodec_open2(x,c,NULL)<0)avcodec_free_context(&x);
  return x;
}
AVFrame* m_image_mem(const uint8_t*d,int n,enum AVCodecID id){
  if(n<16)return NULL;
  if(d[0]==0xFF&&d[1]==0xD8)id=AV_CODEC_ID_MJPEG; else if(!memcmp(d,"\x89PNG",4))id=AV_CODEC_ID_PNG; else if(!memcmp(d,"RIFF",4)&&!memcmp(d+8,"WEBP",4))id=AV_CODEC_ID_WEBP; else if(d[0]=='B'&&d[1]=='M')id=AV_CODEC_ID_BMP; else if(!memcmp(d,"GIF8",4))id=AV_CODEC_ID_GIF;
  const AVCodec*c=avcodec_find_decoder(id); if(!c)return NULL; AVCodecContext*x=avcodec_alloc_context3(c); AVPacket*p=av_packet_alloc(); AVFrame*f=av_frame_alloc(); int ok=0; x->thread_count=1;
  if(id==AV_CODEC_ID_MJPEG&&n>1500000)x->lowres=2;
  if(avcodec_open2(x,c,NULL)>=0&&av_new_packet(p,n)>=0){ memcpy(p->data,d,n); if(avcodec_send_packet(x,p)>=0){ avcodec_send_packet(x,NULL); ok=avcodec_receive_frame(x,f)>=0; } }
  av_packet_free(&p); avcodec_free_context(&x); if(!ok)av_frame_free(&f); return f; }
AVFrame* m_image_file(const char*path){ PF*p=pf_open(path,0); if(!p)return NULL; int64_t n=pf_size(p); AVFrame*f=NULL; if(n>16&&n<24*1024*1024){ uint8_t*b=malloc(n); if(b){ if(pf_read(p,b,n)==n)f=m_image_mem(b,n,AV_CODEC_ID_NONE); free(b);} } pf_close(p); return f; }
static struct SwsContext* sq(AVFrame*f,int sz,enum AVPixelFormat pf,const uint8_t*s[4]){
  int m=f->width<f->height?f->width:f->height; const AVPixFmtDescriptor*d=av_pix_fmt_desc_get(f->format); if(!d||m<1)return NULL; int x=((f->width-m)/2)&~7,y=((f->height-m)/2)&~7;
  for(int i=0;i<4;i++)s[i]=f->data[i]; int step[4]={0}; av_image_fill_max_pixsteps(step,NULL,d); int pal=d->flags&AV_PIX_FMT_FLAG_PAL;
  for(int i=0;i<4&&f->data[i];i++){ if(pal&&i==1)continue; int cs=(i==1||i==2)?d->log2_chroma_w:0,ch=(i==1||i==2)?d->log2_chroma_h:0; s[i]=f->data[i]+(y>>ch)*f->linesize[i]+(x>>cs)*step[i]; }
  return sws_getContext(m,m,f->format,sz,sz,pf,SWS_BILINEAR|SWS_ACCURATE_RND,NULL,NULL,NULL); }
static int sqm(AVFrame*f){return f->width<f->height?f->width:f->height;}
uint8_t* m_square(AVFrame*f,int sz){ if(!f)return NULL; const uint8_t*s[4]; struct SwsContext*c=sq(f,sz,AV_PIX_FMT_RGBA,s); if(!c)return NULL; uint8_t*o=av_malloc(sz*sz*4+64); uint8_t*d[4]={o};int ls[4]={sz*4}; sws_scale(c,s,f->linesize,0,sqm(f),d,ls); sws_freeContext(c); for(int i=3;i<sz*sz*4;i+=4)o[i]=255; return o; }
uint8_t* m_cover(AVFormatContext*f,const char*path,int sz){
  AVFrame*fr=NULL; if(f)for(unsigned i=0;i<f->nb_streams&&!fr;i++){AVStream*s=f->streams[i]; if((s->disposition&AV_DISPOSITION_ATTACHED_PIC)&&s->attached_pic.data)fr=m_image_mem(s->attached_pic.data,s->attached_pic.size,s->codecpar->codec_id);}
  if(!fr){ char d[PL],st[256],p[PL+300]; dir_of(path,d,PL); stem_of(path,st,256); static const char*ex[]={"jpg","png","jpeg","webp"}; static const char*nm[]={"cover","folder","portada","front"};
    for(int i=0;i<4&&!fr;i++){char n[300];snprintf(n,300,"%s.%s",st,ex[i]);join(p,sizeof p,d,n);if(plat_exists(p))fr=m_image_file(p);}
    for(int k=0;k<4&&!fr;k++)for(int i=0;i<2&&!fr;i++){char n[32];snprintf(n,32,"%s.%s",nm[k],ex[i]);join(p,sizeof p,d,n);if(plat_exists(p))fr=m_image_file(p);} }
  if(!fr)return NULL; uint8_t*o=m_square(fr,sz); av_frame_free(&fr); return o; }
AVPacket* m_cover_jpeg(const char*img,int max,int*w,int*h){
  AVFrame*f=m_image_file(img); if(!f)return NULL; int m=sqm(f),sz=(m<max?m:max)&~15; if(sz<16)sz=16; const uint8_t*s[4]; struct SwsContext*c=sq(f,sz,AV_PIX_FMT_YUVJ420P,s); AVPacket*pk=NULL; if(!c){av_frame_free(&f);return NULL;}
  AVFrame*o=av_frame_alloc(); o->format=AV_PIX_FMT_YUVJ420P;o->width=o->height=sz;o->color_range=AVCOL_RANGE_JPEG;av_frame_get_buffer(o,0); sws_scale(c,s,f->linesize,0,m,o->data,o->linesize); sws_freeContext(c);
  const AVCodec*e=avcodec_find_encoder(AV_CODEC_ID_MJPEG); AVCodecContext*x=avcodec_alloc_context3(e); x->width=x->height=sz;x->pix_fmt=AV_PIX_FMT_YUVJ420P;x->time_base=(AVRational){1,25};x->flags|=AV_CODEC_FLAG_QSCALE;x->global_quality=4*FF_QP2LAMBDA;x->thread_count=1;
  if(avcodec_open2(x,e,NULL)>=0){ o->quality=4*FF_QP2LAMBDA;o->pts=0; pk=av_packet_alloc(); if(avcodec_send_frame(x,o)<0||avcodec_receive_packet(x,pk)<0)av_packet_free(&pk); }
  avcodec_free_context(&x);av_frame_free(&o);av_frame_free(&f);*w=*h=sz;return pk; }
