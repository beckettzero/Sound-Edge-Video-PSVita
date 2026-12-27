#include "player.h"
#include "lang.h"
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <unistd.h>
#define GR 1024
#define RING 16384
#define VQ 5
Player P; float g_eq[10]; volatile int g_eq_on,g_eq_dirty=1; float g_preamp=1;
typedef struct{AVPacket**a;int cap,h,n;int64_t bytes;}PQ;
static pthread_mutex_t M=PTHREAD_MUTEX_INITIALIZER; static pthread_cond_t C=PTHREAD_COND_INITIALIZER;
static PQ qa,qv; static volatile int ab,serial,eofd,paused,want_seek,adone,vdone,flusha,flushv; static double seekt,startt,stopat=-1;
static AVFormatContext*F; static AVCodecContext*da,*dv; static int ia,iv,is_,reqa; static pthread_t td,ta,tv; static int hd,ha,hv; static AVCodecContext*ds;
static volatile double aclk; static volatile int64_t aclk_us; static double wall0; static int64_t wallus; static double t_off;
static float ring[RING][2]; static volatile uint32_t rpos;
static struct{AVFrame*f;double t;int hw;}vq[VQ]; static int vh,vn; static Tex*vt[3]; static int vti; static int vw,vh_,vfmt=-1,shown; static double vsar; static int ndrop; static AVFrame*lastf; static volatile int redo; void player_recolor(void){redo=1;}
static Sub*subs; static int nsub,csub;
void player_init(void){ P.state=PS_IDLE; plat_audio_start(GR); }
static int pq_put(PQ*q,AVPacket*p){ if(q->n==q->cap){int c=q->cap?q->cap*2:256;AVPacket**a=malloc(c*sizeof*a);for(int i=0;i<q->n;i++)a[i]=q->a[(q->h+i)%q->cap];free(q->a);q->a=a;q->cap=c;q->h=0;} q->a[(q->h+q->n++)%q->cap]=p;q->bytes+=p->size;return 0; }
static AVPacket* pq_get(PQ*q){ if(!q->n)return NULL;AVPacket*p=q->a[q->h];q->h=(q->h+1)%q->cap;q->n--;q->bytes-=p->size;return p; }
static void pq_clear(PQ*q){ AVPacket*p; while((p=pq_get(q)))av_packet_free(&p); }
static void vq_clear(void){ while(vn){av_frame_free(&vq[vh].f);vh=(vh+1)%VQ;vn--;} }
static void lk(void){pthread_mutex_lock(&M);} static void ul(void){pthread_mutex_unlock(&M);} static void bc(void){pthread_cond_broadcast(&C);}

// ---- subtitulos
static int scmp(const void*a,const void*b){double x=((Sub*)a)->t0,y=((Sub*)b)->t0;return x<y?-1:x>y;}
static void sub_clean(char*s){char*o=s;for(char*p=s;*p;){ if(*p=='{'&&(p[1]=='\\'||p[1]=='*')){while(*p&&*p!='}')p++;if(*p)p++;} else if(*p=='<'){char*e=strchr(p,'>');if(e&&e-p<40)p=e+1;else *o++=*p++;} else if(*p=='\\'&&(p[1]=='N'||p[1]=='n')){*o++='\n';p+=2;} else if(*p=='\\'&&p[1]=='h'){*o++=' ';p+=2;} else if(*p=='\r')p++; else *o++=*p++; } while(o>s&&(o[-1]=='\n'||o[-1]==' '))o--; *o=0;}
static void sub_add(double a,double b,const char*t){ lk(); if(nsub==csub){csub=csub?csub*2:128;subs=realloc(subs,csub*sizeof(Sub));} Sub*s=&subs[nsub]; s->t0=a;s->t1=b;snprintf(s->s,256,"%s",t);sub_clean(s->s);if(s->s[0])nsub++; int bad=nsub>1&&subs[nsub-2].t0>a; if(bad)qsort(subs,nsub,sizeof(Sub),scmp); ul(); }
static double srt_t(const char*s){int h,m,x,z;return sscanf(s,"%d:%d:%d%*[,.]%d",&h,&m,&x,&z)==4?h*3600+m*60+x+z/1000.:-1;}
static void srt_load(const char*path){ char d[PL],st[256],p[PL+300],n[300]; dir_of(path,d,PL);stem_of(path,st,256); char sl[2][16];snprintf(sl[0],16,".%s.srt",lang2);snprintf(sl[1],16,".%s.srt",lang3); const char*sx[]={sl[0],sl[1],".srt",".SRT",".vtt"}; PF*f=NULL; for(int i=0;i<5&&!f;i++){snprintf(n,300,"%s%s",st,sx[i]);join(p,sizeof p,d,n);if(plat_exists(p))f=pf_open(p,0);} if(!f)return;
  int64_t z=pf_size(f); if(z>4*1024*1024||z<=0){pf_close(f);return;} char*b=malloc(z+1);z=pf_read(f,b,z);pf_close(f);if(z<0)z=0;b[z]=0;
  int bad=0;for(uint8_t*q=(uint8_t*)b;*q;q++)if(*q>=0xC0){ if((q[1]&0xC0)!=0x80){bad=1;break;} q++; while((q[1]&0xC0)==0x80)q++; } else if(*q>=0x80){bad=1;break;}
  if(bad){char*n2=malloc(z*2+1),*o=n2;for(uint8_t*q=(uint8_t*)b;*q;q++){if(*q<0x80)*o++=*q;else{*o++=0xC0|*q>>6;*o++=0x80|(*q&63);}}*o=0;free(b);b=n2;}
  char*l=b,txt[256]="";double t0=-1,t1=0; while(l&&*l){ char*e=strchr(l,'\n');if(e)*e=0; char*r=strchr(l,'\r');if(r)*r=0; char*ar=strstr(l,"-->"); if(ar){t0=srt_t(l);char*q=ar+3;while(*q==' ')q++;t1=srt_t(q);txt[0]=0;} else if(!*l){if(t0>=0&&txt[0])sub_add(t0,t1,txt);t0=-1;} else if(t0>=0){int k=strlen(txt);snprintf(txt+k,256-k,"%s%s",k?"\n":"",l);} l=e?e+1:NULL; } if(t0>=0&&txt[0])sub_add(t0,t1,txt); free(b); }
const char* player_sub(double t){ static char o[256]; o[0]=0; lk(); for(int i=nsub-1;i>=0;i--){ if(subs[i].t0<=t&&t<subs[i].t1){strcpy(o,subs[i].s);break;} if(subs[i].t0<t-15)break; } ul(); return o[0]?o:NULL; }

// ---- ecualizador de 10 bandas (biquads peaking)
static float bq[10][5],bz[10][2][2];
static void eq_calc(void){ static const float fr[]={31,62,125,250,500,1000,2000,4000,8000,16000}; for(int i=0;i<10;i++){float A=powf(10,g_eq[i]/40),w=2*M_PI*fr[i]/48000,al=sinf(w)/(2*1.1f),c=cosf(w),a0=1+al/A;bq[i][0]=(1+al*A)/a0;bq[i][1]=-2*c/a0;bq[i][2]=(1-al*A)/a0;bq[i][3]=-2*c/a0;bq[i][4]=(1-al/A)/a0;} }
static void eq_run(float*p,int n){ if(g_eq_dirty){g_eq_dirty=0;eq_calc();} if(!g_eq_on)return; for(int b=0;b<10;b++){ if(fabsf(g_eq[b])<.1f)continue; float*k=bq[b]; for(int c=0;c<2;c++){float z1=bz[b][c][0],z2=bz[b][c][1];for(int i=c;i<n*2;i+=2){float x=p[i],y=k[0]*x+z1;z1=k[1]*x-k[3]*y+z2;z2=k[2]*x-k[4]*y;p[i]=y;} bz[b][c][0]=fabsf(z1)<1e-15f?0:z1;bz[b][c][1]=fabsf(z2)<1e-15f?0:z2;} } }
static inline float soft(float x){ float a=fabsf(x); if(a<.85f)return x; float y=.85f+.15f*tanhf((a-.85f)/.15f); return x<0?-y:y; }

static void set_clock(double t){ aclk=t; aclk_us=plat_us(); }
double player_pos(void){ if(P.state==PS_IDLE||P.state==PS_ERROR)return 0; if(want_seek)return seekt; double t=aclk; if(!paused&&P.state==PS_PLAY&&aclk_us){double d=(plat_us()-aclk_us)/1e6; if(ia<0||adone)t+=d; else t+=d<.08?d:.08;} if(t<0)t=0; if(P.info.dur>0&&t>P.info.dur)t=P.info.dur; return t; }

static void* th_audio(void*u){
  plat_thread_prio(PR_AUDIO); AVFrame*f=av_frame_alloc(); SwrContext*sw=NULL; int lr=0,lf=-1; AVChannelLayout ll={0}; static float acc[GR*2]; static int16_t out[GR*2]; int an=0; float*tmp=NULL;int tcap=0; double pts=startt; int drain=0,started=0,sent=0; int ser=serial; double skip=startt;
  static const int16_t zero[GR*2];
  while(!ab){
    lk(); if(flusha){flusha=0;avcodec_flush_buffers(da);an=0;drain=0;sent=0;ser=serial;pts=seekt;skip=seekt;adone=0;if(sw)swr_init(sw);memset(bz,0,sizeof bz);}
    while(!ab&&!flusha&&paused){ if(started){ul();plat_audio_out(zero);plat_audio_out(zero);lk();started=0;} pthread_cond_wait(&C,&M);} if(ab||flusha){ul();continue;} started=1;
    AVPacket*p=NULL; int r=avcodec_receive_frame(da,f);
    if(r==AVERROR(EAGAIN)){ while(!ab&&!flusha&&!paused&&!(p=pq_get(&qa))&&!eofd){ul();if(plat_us()-aclk_us>60000)plat_audio_out(zero);else plat_sleep_us(3000);lk();} if(ab||flusha||paused){ if(p){av_packet_free(&p);} ul();continue;} bc();
      ul(); if(p){avcodec_send_packet(da,p);av_packet_free(&p);} else if(!sent){avcodec_send_packet(da,NULL);sent=1;} else drain=1; if(!drain)continue; }
    else { ul(); if(r==AVERROR_EOF)drain=1; else if(r<0)continue; }
    int n=0;
    if(!drain){
      if(f->pts!=AV_NOPTS_VALUE){ double t=f->pts*av_q2d(F->streams[ia]->time_base)-t_off; if(fabs(t-(pts+0))>.05||an==0)pts=t-(double)an/48000; }
      if(!sw||lr!=f->sample_rate||lf!=f->format||av_channel_layout_compare(&ll,&f->ch_layout)){ swr_free(&sw); AVChannelLayout st=AV_CHANNEL_LAYOUT_STEREO; if(!f->ch_layout.nb_channels)av_channel_layout_default(&f->ch_layout,2); if(f->ch_layout.order==AV_CHANNEL_ORDER_UNSPEC)av_channel_layout_default(&f->ch_layout,f->ch_layout.nb_channels); if(swr_alloc_set_opts2(&sw,&st,AV_SAMPLE_FMT_FLT,48000,&f->ch_layout,f->format,f->sample_rate,0,NULL)<0||swr_init(sw)<0){swr_free(&sw);av_frame_unref(f);continue;} lr=f->sample_rate;lf=f->format;av_channel_layout_uninit(&ll);av_channel_layout_copy(&ll,&f->ch_layout); }
      int mx=swr_get_out_samples(sw,f->nb_samples)+32; if(mx>tcap){tcap=mx;free(tmp);tmp=malloc(tcap*8);} uint8_t*o=(uint8_t*)tmp; n=swr_convert(sw,&o,tcap,(const uint8_t**)f->extended_data,f->nb_samples); av_frame_unref(f); if(n<0)n=0;
      // salto exacto: descartar muestras previas al punto pedido
      if(skip>0&&pts+(an+n)/48000.<skip){ pts+=n/48000.; continue; } if(skip>0){ int d=(int)((skip-pts)*48000)-an; if(d>0&&d<n){memmove(tmp,tmp+d*2,(n-d)*8);n-=d;pts+=d/48000.;} skip=-1; }
      eq_run(tmp,n);
    }
    int i=0; do{ int c=GR-an; if(c>n-i)c=n-i; if(c>0){memcpy(acc+an*2,tmp+i*2,c*8);an+=c;i+=c;} if(drain&&an>0&&an<GR){memset(acc+an*2,0,(GR-an)*8);an=GR;}
      if(an==GR){ float g=g_preamp; uint32_t rp=rpos; for(int k=0;k<GR;k++){float a=soft(acc[k*2]*g),b=soft(acc[k*2+1]*g);ring[(rp+k)&(RING-1)][0]=a;ring[(rp+k)&(RING-1)][1]=b;out[k*2]=a*32767;out[k*2+1]=b*32767;} rpos=rp+GR; plat_audio_out(out); if(ser==serial&&!want_seek)set_clock(pts-(double)GR/48000); pts+=GR/48000.; an=0; }
    }while(i<n&&!ab&&!flusha);
    if(drain){ lk(); if(!adone){adone=1;set_clock(pts-GR/48000.);bc();} while(!ab&&!flusha)pthread_cond_wait(&C,&M); ul(); }
  }
  av_frame_free(&f);swr_free(&sw);free(tmp);av_channel_layout_uninit(&ll);return NULL; }

static void* th_video(void*u){
  plat_thread_prio(PR_DECODE); AVFrame*f=av_frame_alloc(); int sent=0,errs=0; struct SwsContext*sc=NULL; double tb=av_q2d(F->streams[iv]->time_base),skip=startt,last=startt; int okf=0;
  while(!ab){
    lk(); if(flushv){flushv=0;if(okf||!P.hw)avcodec_flush_buffers(dv);vq_clear();sent=0;vdone=0;skip=seekt;dv->skip_frame=AVDISCARD_DEFAULT;bc();} ul();
    int r=avcodec_receive_frame(dv,f);
    if(r==AVERROR(EAGAIN)){ AVPacket*p=NULL; lk(); while(!ab&&!flushv&&!(p=pq_get(&qv))&&!eofd)pthread_cond_wait(&C,&M); bc(); ul(); if(ab||flushv){av_packet_free(&p);continue;}
      if(p){ int e=avcodec_send_packet(dv,p); 
        if(e<0&&e!=AVERROR(EAGAIN)&&P.hw&&!okf&&++errs>8){ avcodec_free_context(&dv);hw_release();P.hw=0;dv=m_decoder(F->streams[iv],3,0);errs=0; if(!dv){av_packet_free(&p);break;} lk();seekt=player_pos();want_seek=1;bc();ul(); }
        av_packet_free(&p); } else if(!sent){avcodec_send_packet(dv,NULL);sent=1;} else {lk();vdone=1;bc();while(!ab&&!flushv)pthread_cond_wait(&C,&M);ul();} continue; }
    if(r==AVERROR_EOF){lk();vdone=1;bc();while(!ab&&!flushv)pthread_cond_wait(&C,&M);ul();continue;}
    if(r<0){ if(P.hw&&!okf&&++errs>8){ avcodec_free_context(&dv);hw_release();P.hw=0;dv=m_decoder(F->streams[iv],3,0);if(!dv)break;lk();seekt=player_pos();want_seek=1;bc();ul(); } else plat_sleep_us(500); continue; }
    okf=1; int64_t bt=f->best_effort_timestamp!=AV_NOPTS_VALUE?f->best_effort_timestamp:f->pts; double t=bt!=AV_NOPTS_VALUE?bt*tb-t_off:last+1/(P.info.fps>1?P.info.fps:25); last=t;
    if(t<skip-.04){av_frame_unref(f);continue;} skip=-1;
    double late=player_pos()-t; if(!P.hw)dv->skip_frame=late>.35?AVDISCARD_NONREF:AVDISCARD_DEFAULT; if(late>.12&&!paused&&ia>=0&&ndrop%8!=7){ndrop++;av_frame_unref(f);continue;} if(late>.12)ndrop++;
    AVFrame*o=av_frame_alloc();
    if((f->format==AV_PIX_FMT_YUV420P||f->format==AV_PIX_FMT_YUVJ420P)&&f->width<=1920&&f->linesize[0]>0)av_frame_move_ref(o,f);
    else { int w=f->width,h=f->height; if(w>960){h=h*960/w;w=960;} w&=~1;h&=~1;if(w<2)w=2;if(h<2)h=2; sc=sws_getCachedContext(sc,f->width,f->height,f->format,w,h,AV_PIX_FMT_YUV420P,SWS_FAST_BILINEAR,NULL,NULL,NULL); o->format=AV_PIX_FMT_YUV420P;o->width=w;o->height=h;o->sample_aspect_ratio=f->sample_aspect_ratio;av_frame_get_buffer(o,32);if(sc)sws_scale(sc,(const uint8_t*const*)f->data,f->linesize,0,f->height,o->data,o->linesize);av_frame_unref(f); }
    lk(); while(!ab&&!flushv&&vn==VQ)pthread_cond_wait(&C,&M); if(ab||flushv)av_frame_free(&o); else {int k=(vh+vn++)%VQ;vq[k].f=o;vq[k].t=t;} ul();
  }
  av_frame_free(&f);sws_freeContext(sc);return NULL; }

static void* th_demux(void*u){
  plat_thread_prio(PR_DECODE); F=m_open(P.path,&ab,P.err,sizeof P.err); if(!F){if(!ab)P.state=PS_ERROR;return NULL;}
  m_info(F,&P.info); t_off=F->start_time!=AV_NOPTS_VALUE?F->start_time/(double)AV_TIME_BASE:0; if(!P.info.title[0])stem_of(P.path,P.info.title,256);
  ia=m_astream(F,reqa<0?-1:reqa); iv=P.audio_only?-1:m_vstream(F); P.has_video=m_vstream(F)>=0;
  if(iv<0||P.audio_only){uint8_t*c=m_cover(F,P.path,256);lk();av_free(P.cover);P.cover=c;P.cover_sz=256;P.cover_new=1;ul();} else {lk();av_freep(&P.cover);P.cover_new=1;ul();}
  if(ia>=0){da=m_decoder(F->streams[ia],1,0);if(!da)ia=-1;}
  if(iv>=0){ dv=NULL; P.hw=0; if(hw_acquire()){dv=m_decoder(F->streams[iv],1,1);if(dv)P.hw=1;else hw_release();} if(!dv)dv=m_decoder(F->streams[iv],3,0); if(!dv)iv=-1; }
  is_=-1; if(iv>=0){ srt_load(P.path); if(!nsub){ int b=-1; for(unsigned i=0;i<F->nb_streams;i++)if(F->streams[i]->codecpar->codec_type==AVMEDIA_TYPE_SUBTITLE){const AVCodecDescriptor*d=avcodec_descriptor_get(F->streams[i]->codecpar->codec_id);if(!d||!(d->props&AV_CODEC_PROP_TEXT_SUB))continue;AVDictionaryEntry*l=av_dict_get(F->streams[i]->metadata,"language",NULL,0);if(b<0||(l&&(!strncmp(l->value,lang3,3)||!strncmp(l->value,lang3b,3))))b=i;} if(b>=0){ds=m_decoder(F->streams[b],1,0);if(ds)is_=b;} } }
  if(ia<0&&iv<0){ if(!ab){snprintf(P.err,sizeof P.err,P.has_video?"Este video no tiene audio":"No hay audio ni video que se pueda decodificar");P.state=PS_ERROR;} return NULL; }
  for(unsigned i=0;i<F->nb_streams;i++)if((int)i!=ia&&(int)i!=iv&&(int)i!=is_)F->streams[i]->discard=AVDISCARD_ALL;
  if(startt>.1){int64_t t=(startt+t_off)*AV_TIME_BASE;if(avformat_seek_file(F,-1,INT64_MIN,t,t,0)<0){av_seek_frame(F,-1,t,AVSEEK_FLAG_BACKWARD);}} else startt=0;
  set_clock(startt); wall0=startt;wallus=plat_us(); lk(); if(ab){ul();return NULL;} P.state=paused?PS_PAUSE:PS_PLAY;
  if(ia>=0&&!plat_thread(&ta,th_audio,NULL,512*1024))ha=1; if(iv>=0&&!plat_thread(&tv,th_video,NULL,1024*1024))hv=1; ul();
  int64_t maxb=6*1024*1024; AVPacket*p=NULL;
  while(!ab){
    lk(); if(want_seek){ int64_t t=(seekt+t_off)*AV_TIME_BASE; ul(); if(avformat_seek_file(F,-1,INT64_MIN,t,t,0)<0&&av_seek_frame(F,-1,t,AVSEEK_FLAG_BACKWARD)<0)av_seek_frame(F,-1,t,AVSEEK_FLAG_ANY); lk(); serial++;pq_clear(&qa);pq_clear(&qv);if(ha)flusha=1;if(hv)flushv=1;adone=vdone=0;eofd=0;set_clock(seekt);want_seek=0;if(P.state==PS_END)P.state=paused?PS_PAUSE:PS_PLAY;bc(); }
    if(eofd){ // esperar a que acaben
      if((!ha||adone)&&(!hv||(vdone&&vn==0))&&qa.n==0&&P.state!=PS_END&&!want_seek)P.state=PS_END; struct timespec ts; ul(); plat_sleep_us(20000); (void)ts; continue; }
    if(qa.bytes+qv.bytes>maxb||((ia<0||qa.n>400)&&(iv<0||qv.n>150))){pthread_cond_wait(&C,&M);ul();continue;} ul();
    if(!p)p=av_packet_alloc(); int r=av_read_frame(F,p);
    if(r<0){ if(r==AVERROR(EAGAIN)){plat_sleep_us(2000);continue;} lk();eofd=1;bc();ul();continue; }
    if(p->stream_index==is_&&ds){ AVSubtitle sb;int g=0; double t=p->pts*av_q2d(F->streams[is_]->time_base)-t_off,d=p->duration*av_q2d(F->streams[is_]->time_base); int dup=0; lk();for(int i=0;i<nsub;i++)if(fabs(subs[i].t0-t)<.001)dup=1;ul(); if(!dup&&avcodec_decode_subtitle2(ds,&sb,&g,p)>=0&&g){for(unsigned i=0;i<sb.num_rects;i++){const char*s=sb.rects[i]->ass?sb.rects[i]->ass:sb.rects[i]->text;if(s&&sb.rects[i]->ass)for(int k=0;k<8&&s;k++){s=strchr(s,',');if(s)s++;} if(s)sub_add(t,t+(d>0?d:4),s);}avsubtitle_free(&sb);} av_packet_unref(p);continue; }
    lk(); if(want_seek){ul();av_packet_unref(p);continue;} if(p->stream_index==ia&&ha){pq_put(&qa,p);p=NULL;} else if(p->stream_index==iv&&hv){pq_put(&qv,p);p=NULL;} else av_packet_unref(p); bc(); ul();
  }
  av_packet_free(&p);return NULL; }

void player_stop(void){
  lk();ab=1;bc();ul(); if(hd){ // despertar repetidamente por si un hilo entra a esperar tarde
    pthread_join(td,NULL);hd=0;} if(ha){lk();bc();ul();pthread_join(ta,NULL);ha=0;} if(hv){lk();bc();ul();pthread_join(tv,NULL);hv=0;}
  pq_clear(&qa);pq_clear(&qv);vq_clear();av_frame_free(&lastf);avcodec_free_context(&da);avcodec_free_context(&dv);avcodec_free_context(&ds);if(P.hw){hw_release();P.hw=0;}m_close(&F);nsub=0;shown=0;P.state=PS_IDLE;stopat=-1;want_seek=0; }
void player_open(const char*path,double st,int ao,int at){
  player_stop(); if(path!=P.path)snprintf(P.path,PL,"%s",path); P.err[0]=0;P.audio_only=ao;P.atrack=at;P.has_video=0;memset(&P.info,0,sizeof P.info);stem_of(path,P.info.title,256); startt=seekt=st;reqa=at;ab=0;paused=0;eofd=adone=vdone=flusha=flushv=want_seek=0;ia=iv=-1;ndrop=0;serial++;aclk=st;aclk_us=0;P.state=PS_OPENING;
  memset(bz,0,sizeof bz); if(!plat_thread(&td,th_demux,NULL,1024*1024))hd=1; else P.state=PS_ERROR; }
void player_pause(int on){ lk(); if(P.state==PS_PLAY||P.state==PS_PAUSE||P.state==PS_OPENING){ if(on&&!paused)set_clock(ia<0||adone?player_pos():aclk); paused=on; if(P.state!=PS_OPENING)P.state=on?PS_PAUSE:PS_PLAY; if(!on)aclk_us=plat_us(); bc(); } ul(); }
void player_seek(double t){ if(P.state<PS_PLAY||P.state>PS_END)return; if(t<0)t=0; if(P.info.dur>0&&t>P.info.dur-.3)t=P.info.dur-.3; if(t<0)t=0; lk();seekt=t;want_seek=1;bc();ul(); }
void player_stop_at(double t){stopat=t;}
void player_set_audio_only(int on){ if(P.state<PS_PLAY||!P.has_video||P.audio_only==on)return; double t=player_pos();int ps=paused;char p[PL];strcpy(p,P.path);player_open(p,t,on,P.atrack);if(ps)player_pause(1); }
int player_dropped(void){return ndrop;}
int player_frame(Tex**T,float*u,float*v,int*w,int*h,double*sar){
  if(stopat>0&&P.state==PS_PLAY&&player_pos()>=stopat){stopat=-1;player_pause(1);}
  if(P.state<PS_PLAY||!hv)return 0; double t=player_pos(); AVFrame*f=NULL;
  lk(); while(vn&&(vq[vh].t<=t+.008||(!shown&&vq[vh].t<t+1))){av_frame_free(&f);f=vq[vh].f;vq[vh].f=NULL;vh=(vh+1)%VQ;vn--;if(!shown)break;} if(f)bc(); ul();
  int again=!f&&redo&&lastf&&shown; if(f||again)redo=0; if(again)f=lastf;
  if(f){ int fm=f->height>=720?TF_YUV709:TF_YUV601; if(f->colorspace==AVCOL_SPC_BT709)fm=TF_YUV709; int tw=(f->width+31)&~31,th=(f->height+15)&~15; 
    if(!vt[0]||tex_w(vt[0])!=tw||tex_h(vt[0])!=th||fm!=vfmt){for(int i=0;i<3;i++){tex_free(vt[i]);vt[i]=tex_new(f->width,f->height,fm);}vfmt=fm;}
    vti=(vti+1)%3; if(vt[vti])tex_yuv(vt[vti],f->data,f->linesize,f->width,f->height); vw=f->width;vh_=f->height;vsar=f->sample_aspect_ratio.num>0?av_q2d(f->sample_aspect_ratio):1; if(vsar<.3||vsar>3.5)vsar=1; shown=1; if(!again){av_frame_free(&lastf);lastf=f;} }
  if(!shown||!vt[vti])return 0; *T=vt[vti];*u=(vw-.5f)/tex_w(vt[vti]);*v=(vh_-.5f)/tex_h(vt[vti]);*w=vw;*h=vh_;*sar=vsar;return 1; }
void player_wave(float*l,float*r,int n){ uint32_t e=rpos-GR; double el=(plat_us()-aclk_us)*48000/1e6; if(el>0&&el<GR)e+=(int)el; e-=n; if(P.state!=PS_PLAY){for(int i=0;i<n;i++)l[i]=r[i]=0;return;} for(int i=0;i<n;i++){l[i]=ring[(e+i)&(RING-1)][0];r[i]=ring[(e+i)&(RING-1)][1];} }
