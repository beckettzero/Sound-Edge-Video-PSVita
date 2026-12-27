// Backend de PC: rasteriza por software y se maneja con un guion (NW_SCRIPT)
#include "plat.h"
#include "lang.h"
#include "vcolor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>
static uint32_t fb[SW*SH]; static int cx0,cy0,cx1=SW,cy1=SH,addm;
struct Tex{int w,h,fmt;uint8_t*d;};
static FILE*scr; static RawIn in; static int run=1,taph; static char ime_txt[256]; static int imeo;
static FILE*pcmf;
int plat_init(void){ const char*s=getenv("NW_SCRIPT"); if(s)scr=fopen(s,"r"); s=getenv("NW_PCM"); if(s)pcmf=fopen(s,"wb"); mkdir(plat_root(),0777); return 0; }
void plat_exit(void){ if(pcmf)fclose(pcmf); exit(0);} int plat_running(void){return run;}
static int draw,ws;static int64_t wt;
void plat_frame_begin(void){ if(!draw)return; for(int i=0;i<SW*SH;i++)fb[i]=0xFF0C0604; cx0=cy0=0;cx1=SW;cy1=SH;addm=0; }
static void shot(const char*n){ FILE*f=fopen(n,"wb"); fprintf(f,"P6 %d %d 255\n",SW,SH); for(int i=0;i<SW*SH;i++){uint8_t c[3]={fb[i],fb[i]>>8,fb[i]>>16};fwrite(c,1,3,f);} fclose(f); }
static uint32_t key(const char*s){ static const char*n[]={"X","O","S","T","UP","DOWN","LEFT","RIGHT","L","R","START","SELECT"}; for(int i=0;i<12;i++)if(!strcmp(s,n[i]))return 1u<<i; fprintf(stderr,"tecla? %s\n",s); return 0; }
void plat_frame_end(void){
  static int64_t last; int64_t n=plat_us(); if(n-last<16000)usleep(16000-(n-last)); last=plat_us();
  if(taph&&--taph==0){in.held=0;in.touch=0;wt=plat_us()+50000;return;} if(taph)return; if(plat_us()<wt)return; if(ws==1){ws=2;draw=1;return;}
  static char sn[500]; if(ws==2){shot(sn);ws=0;draw=0;} char l[600],a[500]; while(scr&&fgets(l,sizeof l,scr)){ float x,y; int k;
    if(sscanf(l,"press %499s",a)==1){in.held=key(a);taph=2;return;}
    if(sscanf(l,"hold %499s %d",a,&k)==2){in.held=key(a);taph=k;return;}
    if(sscanf(l,"tap %f %f",&x,&y)==2){in.touch=1;in.tx=x;in.ty=y;taph=2;return;}
    if(sscanf(l,"wait %d",&k)==1){wt=plat_us()+k*16667LL;return;}
    if(sscanf(l,"text %499[^\n]",a)==1){strcpy(ime_txt,a);continue;}
    if(sscanf(l,"shot %499s",a)==1){strcpy(sn,a);ws=2;draw=1;return;}
    if(!strncmp(l,"quit",4)){run=0;return;} }
  if(scr&&feof(scr))run=0;
}
static inline void px(int x,int y,float r,float g,float b,float a){ uint32_t*p=&fb[y*SW+x]; float dr=*p&255,dg=*p>>8&255,db=*p>>16&255; float k=addm?1:1-a; r=dr*k+r*a;g=dg*k+g*a;b=db*k+b*a; if(r>255)r=255;if(g>255)g=255;if(b>255)b=255; *p=0xFF000000|(int)b<<16|(int)g<<8|(int)r; }
#define TRI(...) float ar=(B.x-A.x)*(C.y-A.y)-(C.x-A.x)*(B.y-A.y); if(fabsf(ar)<1e-6)continue; \
 int x0=floorf(fminf(A.x,fminf(B.x,C.x))),x1=ceilf(fmaxf(A.x,fmaxf(B.x,C.x))),y0=floorf(fminf(A.y,fminf(B.y,C.y))),y1=ceilf(fmaxf(A.y,fmaxf(B.y,C.y))); \
 if(x0<cx0)x0=cx0;if(y0<cy0)y0=cy0;if(x1>cx1)x1=cx1;if(y1>cy1)y1=cy1; float ia=1/ar; \
 for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){ float fx=x+.5f,fy=y+.5f; float w1=((fx-A.x)*(C.y-A.y)-(C.x-A.x)*(fy-A.y))*ia,w2=((B.x-A.x)*(fy-A.y)-(fx-A.x)*(B.y-A.y))*ia,w0=1-w1-w2; if(w0<0||w1<0||w2<0||w0==0||(w1==0&&ar<0))continue; __VA_ARGS__ }
#define CH(c,s) ((c)>>(s)&255)
#define MIX(s) (w0*CH(A.c,s)+w1*CH(B.c,s)+w2*CH(C.c,s))
void gfx_col(const VC*v,int n){ if(!draw)return; for(int i=0;i+2<n;i+=3){ VC A=v[i],B=v[i+1],C=v[i+2]; TRI( px(x,y,MIX(0),MIX(8),MIX(16),MIX(24)/255); ) } }
void gfx_tex(Tex*t,const VT*v,int n,uint32_t c){ if(!t||!draw)return; float cr=CH(c,0)/255.f,cg=CH(c,8)/255.f,cb=CH(c,16)/255.f,ca=CH(c,24)/255.f;
 for(int i=0;i+2<n;i+=3){ VT A=v[i],B=v[i+1],C=v[i+2]; TRI( float u=(w0*A.u+w1*B.u+w2*C.u)*t->w-.5f,vv=(w0*A.v+w1*B.v+w2*C.v)*t->h-.5f; if(u<0)u=0;if(vv<0)vv=0; int ix=u,iy=vv; float f=u-ix,g=vv-iy; int jx=ix+1<t->w?ix+1:ix,jy=iy+1<t->h?iy+1:iy; if(ix>=t->w||iy>=t->h)continue;
  if(t->fmt==TF_A8){ float a=(t->d[iy*t->w+ix]*(1-f)+t->d[iy*t->w+jx]*f)*(1-g)+(t->d[jy*t->w+ix]*(1-f)+t->d[jy*t->w+jx]*f)*g; if(a>0)px(x,y,cr*255,cg*255,cb*255,a/255*ca); }
  else if(t->fmt==TF_RGBA){ float q[4]; uint8_t*a=t->d+(iy*t->w+ix)*4; uint8_t*b=t->d+(iy*t->w+jx)*4; uint8_t*e=t->d+(jy*t->w+ix)*4; uint8_t*h=t->d+(jy*t->w+jx)*4; for(int k=0;k<4;k++)q[k]=(a[k]*(1-f)+b[k]*f)*(1-g)+(e[k]*(1-f)+h[k]*f)*g; px(x,y,q[0]*cr,q[1]*cg,q[2]*cb,q[3]/255*ca); }
  else { int Y=t->d[iy*t->w+ix]; uint8_t*U=t->d+t->w*t->h; uint8_t*V=U+t->w*t->h/4; int o=iy/2*(t->w/2)+ix/2; float yy=1.164f*(Y-16),uu=U[o]-128,ww=V[o]-128,r=yy+1.596f*ww,gg=yy-.391f*uu-.813f*ww,b=yy+2.018f*uu; r=r<0?0:r>255?255:r;gg=gg<0?0:gg>255?255:gg;b=b<0?0:b>255?255:b; px(x,y,r*cr,gg*cg,b*cb,ca); } ) } }
void gfx_additive(int a){addm=a;} void gfx_clip(int x,int y,int w,int h){cx0=x<0?0:x;cy0=y<0?0:y;cx1=x+w>SW?SW:x+w;cy1=y+h>SH?SH:y+h;} void gfx_noclip(void){cx0=cy0=0;cx1=SW;cy1=SH;}
Tex*tex_new(int w,int h,int f){Tex*t=calloc(1,sizeof*t);if(f>=TF_YUV601){w=(w+31)&~31;h=(h+15)&~15;}t->w=w;t->h=h;t->fmt=f;t->d=calloc(1,w*h*4);return t;}
void tex_free(Tex*t){if(t){free(t->d);free(t);}} uint8_t*tex_data(Tex*t){return t->d;} int tex_stride(Tex*t){return t->fmt==TF_RGBA?t->w*4:t->w;} int tex_w(Tex*t){return t->w;} int tex_h(Tex*t){return t->h;}
void tex_yuv(Tex*t,uint8_t*const d[3],const int l[3],int w,int h){ uint8_t*U=t->d+t->w*t->h,*V=U+t->w*t->h/4; for(int y=0;y<h;y++)vc_row(t->d+y*t->w,d[0]+y*l[0],w,0); for(int y=0;y<h/2;y++){vc_row(U+y*t->w/2,d[1]+y*l[1],w/2,1);vc_row(V+y*t->w/2,d[2]+y*l[2],w/2,2);} }
void plat_input(RawIn*r){*r=in;}
struct FS{FILE*f;}; FS*fs_open(const char*p,int w){FILE*f=fopen(p,w?"w+b":"rb");if(!f)return NULL;FS*x=malloc(sizeof*x);x->f=f;return x;}
int fs_read(FS*p,void*b,int n){return fread(b,1,n,p->f);} int fs_write(FS*p,const void*b,int n){return fwrite(b,1,n,p->f);} int64_t fs_seek(FS*p,int64_t o,int w){fseeko(p->f,o,w);return ftello(p->f);}
int64_t fs_size(FS*p){struct stat s;fstat(fileno(p->f),&s);return s.st_size;} void fs_close(FS*p){if(p){fclose(p->f);free(p);}}
int fs_list(const char*d,ListCb cb,void*u){DIR*D=opendir(d);if(!D)return-1;struct dirent*e;while((e=readdir(D))){if(e->d_name[0]=='.')continue;char b[1200];snprintf(b,1200,"%s/%s",d,e->d_name);struct stat s;if(stat(b,&s))continue;cb(u,e->d_name,S_ISDIR(s.st_mode),s.st_size);}closedir(D);return 0;}
int fs_mkdir(const char*p){return mkdir(p,0777);} int fs_rmdir(const char*p){return rmdir(p);} int fs_remove(const char*p){return remove(p);} int fs_rename(const char*a,const char*b){return rename(a,b);} int fs_exists(const char*p){return access(p,0)==0;}
const char*plat_root(void){return "/tmp/sedata";} const char*plat_asset(const char*n,char*b,int s){const char*d=getenv("NW_DATA");snprintf(b,s,"%s/%s",d?d:"data",n);return b;}
const char*const*plat_drives(void){static const char*const d[]={"/tmp/vita/ux0:","/tmp/vita/uma0:",NULL};return d;} int64_t plat_free_space(const char*p){return 23456789012LL;}
static int fr; int plat_audio_start(int f){fr=f;return 0;} static int64_t nx; void plat_audio_out(const int16_t*p){ if(pcmf)fwrite(p,4,fr,pcmf); int64_t n=plat_us(); if(nx<n-100000)nx=n; if(nx>n)usleep(nx-n); nx+=fr*1000000LL/48000; } void plat_audio_stop(void){}
static FILE*sf;static int sfr;int plat_sfx_start(int f){sfr=f;const char*s=getenv("NW_SFX");if(s)sf=fopen(s,"wb");return 0;} void plat_sfx_out(const int16_t*p){if(sf)fwrite(p,4,sfr,sf);usleep(sfr*1000000LL/48000);}
int64_t plat_us(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000000LL+t.tv_nsec/1000;} void plat_sleep_us(int u){usleep(u);} void plat_thread_prio(int p){}
int plat_thread(pthread_t*t,void*(*f)(void*),void*a,int s){return pthread_create(t,NULL,f,a);}
void plat_ime_open(const char*t,const char*i){imeo=3; if(!ime_txt[0])strncpy(ime_txt,i?i:"",255);} int plat_ime_poll(char*o,int n){if(--imeo>0)return 0;snprintf(o,n,"%s",ime_txt);ime_txt[0]=0;return 1;}
void plat_clock(int m){} static int dk;void plat_screen(int on){dk=!on;fprintf(stderr,"[%lld] pantalla %d\n",(long long)plat_us()/1000,on);} void plat_screen_sleep(void){dk=0;fprintf(stderr,"[%lld] pantalla sistema\n",(long long)plat_us()/1000);} int plat_screen_woken(void){return 0;} void plat_keepalive(int p,int s){} void plat_bgm(int p){} int plat_battery(int*c){if(c)*c=0;return 87;} void plat_clocktime(int*h,int*m){*h=20;*m=20;} int plat_hwdec(void){return getenv("NW_HW")!=NULL;}
int plat_syslang(void){ const char*l=getenv("NW_LANG"); int i=l?lang_find(l):-1; return i<0?lang_find("es"):i; }
int plat_front(void){ const char*f=getenv("NW_BG"); int a,b; double t=plat_us()/1e6; static double t0; if(!t0)t0=t; return !(f&&sscanf(f,"%d-%d",&a,&b)==2&&t-t0>a&&t-t0<b); }
void plat_idle(int busy){} int plat_resumed(void){return 0;}
#include <stdarg.h>
void plat_exit_now(void){ plat_log("cierre"); _exit(0); } void plat_log(const char*f,...){ va_list a; va_start(a,f); fprintf(stderr,"[salida] "); vfprintf(stderr,f,a); fputc(10,stderr); va_end(a); }
void plat_notify(const char*s){ fprintf(stderr,"[aviso] %s\n",s); }
