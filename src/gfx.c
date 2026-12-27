#include "gfx.h"
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#define AT 1024
#define HN 4096
typedef struct{uint32_t key;int16_t x,y,w,h,l,t;float adv;}G;
static G gt[HN]; static FT_Library ft; static FT_Face face[8]; static int fsz[8]; static Tex*atlas; static int ax,ay,ah,full;
uint32_t PC[5],PX[7];
static const uint32_t D0[5]={0xFFFFF000u,0xFF0AEEFCu,0xFF6A2AFFu,0xFFFFF7EEu,0xFF0C0604u};
uint32_t bgc(uint32_t o){ if(PC[4]==D0[4]&&PC[0]==D0[0])return o; int d=0; for(int s=0;s<24;s+=8){int k=(int)(o>>s&255)-(int)(D0[4]>>s&255);if(k>d)d=k;} float k=d/255.f*1.15f; uint32_t r=o&0xFF000000u; for(int s=0;s<24;s+=8){int v=(PC[4]>>s&255)+(int)((PC[0]>>s&255)*k*.8f+255*k*.12f);r|=(uint32_t)(v>255?255:v)<<s;} return r; }
static float lum(uint32_t c){return .299f*(c&255)+.587f*(c>>8&255)+.114f*(c>>16&255);}
static uint32_t ink(uint32_t c){return lum(c)>115?(PC[4]|0xFF000000u):0xFFFFFFFFu;}
void pal_set(const uint32_t c[5]){ for(int i=0;i<5;i++)PC[i]=c[i]|0xFF000000u; int def=PC[3]==D0[3]&&PC[4]==D0[4]; PX[0]=def?0xFFD3C0ABu:mix(PC[4],PC[3],.76f);PX[1]=def?0xFF927C68u:mix(PC[4],PC[3],.52f);PX[2]=bgc(0xE61A0F0Au);PX[3]=PC[4];PX[4]=ink(PC[1]);PX[5]=ink(PC[0]); }
uint32_t mix(uint32_t a,uint32_t b,float t){ uint32_t o=0; if(t<0)t=0;if(t>1)t=1; for(int s=0;s<32;s+=8){int p=a>>s&255,q=b>>s&255;o|=(uint32_t)(p+(q-p)*t)<<s;} return o; }
int text_init(void){
  static const char*fn[]={"ui.ttf","bold.ttf","title.ttf","mono.ttf","dejavu.ttf","cjk.ttf","hindi.ttf","korean.otf"}; char b[256];
  if(FT_Init_FreeType(&ft))return -1;
  for(int i=0;i<8;i++) if(FT_New_Face(ft,plat_asset(fn[i],b,256),0,&face[i])) face[i]=NULL;
  atlas=tex_new(AT,AT,TF_A8); memset(tex_data(atlas),0,tex_stride(atlas)*AT); ax=ay=1; return face[0]?0:-1;
}
void text_frame(void){ if(full){ memset(gt,0,sizeof gt); ax=ay=1; ah=0; full=0; } }
static G* glyph(int f,int sz,uint32_t cp){
  uint32_t k=(cp<<10)|(sz&127)<<3|(f+1); uint32_t h=(k*2654435761u)>>20; 
  for(int i=0;i<HN;i++,h=(h+1)&(HN-1)){ if(gt[h].key==k)return &gt[h]; if(!gt[h].key)break; }
  int ff=f; FT_UInt gi=0; int ord[5]={cp>=0xF0000?6:f,4,5,6,7};
  for(int i=0;i<5&&!gi;i++) if(face[ord[i]]){ gi=FT_Get_Char_Index(face[ord[i]],cp); if(gi)ff=ord[i]; }
  FT_Face F=face[ff]; if(!F)return NULL; if(fsz[ff]!=sz){FT_Set_Pixel_Sizes(F,0,sz);fsz[ff]=sz;}
  if(FT_Load_Glyph(F,gi,FT_LOAD_TARGET_LIGHT))return NULL;
  // trazo mas grueso: numeros y datos (MONO), texto normal un poco, y negritas en idiomas cuya tipografia no las trae
  float em=f==F_MONO?.050f:f==F_UI?.022f:(f==F_BOLD||f==F_TITLE)&&ff>=4?.045f:0;
  if(em>0&&F->glyph->format==FT_GLYPH_FORMAT_OUTLINE){ int e=(int)(sz*64*em); FT_Outline_EmboldenXY(&F->glyph->outline,e,e*6/10); FT_Outline_Translate(&F->glyph->outline,-e/2,-e*3/10); }
  if(FT_Render_Glyph(F->glyph,FT_RENDER_MODE_LIGHT))return NULL;
  FT_Bitmap*b=&F->glyph->bitmap; if(ax+(int)b->width+1>=AT){ax=1;ay+=ah+1;ah=0;} if(ay+(int)b->rows+1>=AT){full=1;return NULL;}
  G*g=&gt[h]; g->key=k;g->x=ax;g->y=ay;g->w=b->width;g->h=b->rows;g->l=F->glyph->bitmap_left;g->t=F->glyph->bitmap_top;g->adv=F->glyph->advance.x/64.f;
  uint8_t*d=tex_data(atlas); int st=tex_stride(atlas); for(int y=0;y<(int)b->rows;y++)memcpy(d+(ay+y)*st+ax,b->buffer+y*b->pitch,b->width);
  ax+=b->width+1; if((int)b->rows>ah)ah=b->rows; return g;
}
static uint32_t u8n(const char**s){ const uint8_t*p=(const uint8_t*)*s; uint32_t c=*p++; int n=c>=0xF0?3:c>=0xE0?2:c>=0xC0?1:0; if(n)c&=0x3F>>n; else if(c>=0x80)c=0xFFFD; while(n--){if((*p&0xC0)!=0x80){c=0xFFFD;break;}c=c<<6|(*p++&63);} *s=(const char*)p; return c; }
#include "bidi.h"
static int run_(int f,float sz,float x,float y,uint32_t c,const char*s,int draw){
  static VT v[256*6]; int n=0; float x0=x; x=floorf(x);y=floorf(y); x0=x; const float q=1.f/AT;
  static uint32_t vis[1024]; int vn=0,vi=0; if(s)for(const char*p=s;*p;p++)if((uint8_t)*p>=0xD8&&(uint8_t)*p<=0xDB){ while(*s&&vn<1000)vis[vn++]=u8n(&s); vn=bidi(vis,vn); s=NULL; break; }
  while(vi<vn||(s&&*s)){ uint32_t cp=vi<vn?vis[vi++]:u8n(&s); if(cp<32)cp=' '; G*g=glyph(f,(int)sz,cp); if(!g)continue;
    if(draw&&g->w){ float X=x+g->l,Y=y-g->t,X1=X+g->w,Y1=Y+g->h,u=g->x*q,w=g->y*q,u1=(g->x+g->w)*q,w1=(g->y+g->h)*q;
      VT a={X,Y,u,w},b={X1,Y,u1,w},d={X,Y1,u,w1},e={X1,Y1,u1,w1}; v[n++]=a;v[n++]=b;v[n++]=d;v[n++]=b;v[n++]=e;v[n++]=d; if(n>=256*6){gfx_tex(atlas,v,n,c);n=0;} }
    x+=g->adv; }
  if(n)gfx_tex(atlas,v,n,c); return (int)(x-x0+.5f);
}
int text(int f,float sz,float x,float y,uint32_t c,const char*s){return run_(f,sz,x,y,c,s,1);}
int text_w(int f,float sz,const char*s){return run_(f,sz,0,0,0,s,0);}
void text_c(int f,float sz,float cx,float y,uint32_t c,const char*s){text(f,sz,cx-text_w(f,sz,s)/2.f,y,c,s);}
void text_r(int f,float sz,float rx,float y,uint32_t c,const char*s){text(f,sz,rx-text_w(f,sz,s),y,c,s);}
int textf(int f,float sz,float x,float y,uint32_t c,const char*fm,...){char b[512];va_list a;va_start(a,fm);vsnprintf(b,512,fm,a);va_end(a);return text(f,sz,x,y,c,b);}
int text_clip(int f,float sz,float x,float y,float mw,uint32_t c,const char*s,float t){
  int w=text_w(f,sz,s); if(w<=mw)return text(f,sz,x,y,c,s);
  if(t<0){ char b[512]; snprintf(b,508,"%s",s); int n=strlen(b); while(n>0){ n--; while(n>0&&((uint8_t)b[n]&0xC0)==0x80)n--; strcpy(b+n,"…"); if(text_w(f,sz,b)<=mw)break; } return text(f,sz,x,y,c,b); }
  float gap=60,per=w+gap,o=0; t=fmodf(t,per/45+1.5f); if(t>1.5f)o=(t-1.5f)*45;
  gfx_clip(x,y-sz*1.2f,mw,sz*1.7f); text(f,sz,x-o,y,c,s); if(o>0)text(f,sz,x-o+per,y,c,s); gfx_noclip(); return mw;
}
static VC buf[6*2048]; 
void tri(float ax,float ay,float bx,float by,float cx,float cy,uint32_t c){VC v[3]={{ax,ay,c},{bx,by,c},{cx,cy,c}};gfx_col(v,3);}
static void quad(float x,float y,float w,float h,uint32_t a,uint32_t b,uint32_t c,uint32_t d){VC v[6]={{x,y,a},{x+w,y,b},{x,y+h,c},{x+w,y,b},{x+w,y+h,d},{x,y+h,c}};gfx_col(v,6);}
void rect(float x,float y,float w,float h,uint32_t c){quad(x,y,w,h,c,c,c,c);}
void grad_v(float x,float y,float w,float h,uint32_t a,uint32_t b){quad(x,y,w,h,a,a,b,b);}
void grad_h(float x,float y,float w,float h,uint32_t a,uint32_t b){quad(x,y,w,h,a,b,a,b);}
void line(float x0,float y0,float x1,float y1,float w,uint32_t c){float dx=x1-x0,dy=y1-y0,l=sqrtf(dx*dx+dy*dy);if(l<.01f)return;float nx=-dy/l*w/2,ny=dx/l*w/2;VC v[6]={{x0+nx,y0+ny,c},{x1+nx,y1+ny,c},{x0-nx,y0-ny,c},{x1+nx,y1+ny,c},{x1-nx,y1-ny,c},{x0-nx,y0-ny,c}};gfx_col(v,6);}
static void cutpts(float x,float y,float w,float h,float k,float p[6][2]){float q[6][2]={{x+k,y},{x+w,y},{x+w,y+h-k},{x+w-k,y+h},{x,y+h},{x,y+k}};memcpy(p,q,sizeof q);}
void cut(float x,float y,float w,float h,float k,uint32_t c){float p[6][2];cutpts(x,y,w,h,k,p);VC v[12];int n=0;for(int i=1;i<5;i++){VC a={p[0][0],p[0][1],c},b={p[i][0],p[i][1],c},d={p[i+1][0],p[i+1][1],c};v[n++]=a;v[n++]=b;v[n++]=d;}gfx_col(v,n);}
void cut_line(float x,float y,float w,float h,float k,float lw,uint32_t c){float p[6][2];cutpts(x+lw/2,y+lw/2,w-lw,h-lw,k,p);for(int i=0;i<6;i++){int j=(i+1)%6;line(p[i][0],p[i][1],p[j][0],p[j][1],lw,c);}}
void panel(float x,float y,float w,float h,uint32_t b){cut(x,y,w,h,12,PANEL);cut_line(x,y,w,h,12,1.5f,al(b,.55f));line(x+w*.72f,y+1,x+w-1,y+1,3,b);line(x+1,y+h-1,x+w*.18f,y+h-1,3,b);}
void ribbon(const float*p,int n,float w,uint32_t c,float glow){
  if(n<2)return; int k=0; float hw=w/2,gw=hw+glow; uint32_t z=al(c,0),g=al(c,.32f);
  for(int i=0;i+1<n;i++){ float ax=p[i*2],ay=p[i*2+1],bx=p[i*2+2],by=p[i*2+3]; 
    float N[2][2]; for(int e=0;e<2;e++){int j=i+e;int a=j>0?j-1:j,b=j<n-1?j+1:j;float dx=p[b*2]-p[a*2],dy=p[b*2+1]-p[a*2+1],l=sqrtf(dx*dx+dy*dy)+1e-5f;N[e][0]=-dy/l;N[e][1]=dx/l;}
    const float off[5]={-gw,-hw-.5f,0,hw+.5f,gw}; const uint32_t col[5]={z,g,c,g,z};
    for(int s=0;s<4;s++){ if((s==0||s==3)&&glow<=0)continue; VC A={ax+N[0][0]*off[s],ay+N[0][1]*off[s],col[s]},B={bx+N[1][0]*off[s],by+N[1][1]*off[s],col[s]},C={ax+N[0][0]*off[s+1],ay+N[0][1]*off[s+1],col[s+1]},D={bx+N[1][0]*off[s+1],by+N[1][1]*off[s+1],col[s+1]};
      buf[k++]=A;buf[k++]=B;buf[k++]=C;buf[k++]=B;buf[k++]=D;buf[k++]=C; } if(k>6*2000){gfx_col(buf,k);k=0;} }
  gfx_col(buf,k);
}
void disc(float x,float y,float r,uint32_t c){VC v[96];int n=0;for(int i=0;i<32;i++){float a=i*6.28318f/32,b=(i+1)*6.28318f/32;VC p={x,y,c},q={x+cosf(a)*r,y+sinf(a)*r,c},s={x+cosf(b)*r,y+sinf(b)*r,c};v[n++]=p;v[n++]=q;v[n++]=s;}gfx_col(v,n);}
void ring(float x,float y,float r,float w,uint32_t c){float p[66*2];for(int i=0;i<65;i++){float a=i*6.28318f/64;p[i*2]=x+cosf(a)*r;p[i*2+1]=y+sinf(a)*r;}ribbon(p,65,w,c,0);}
void image_uv(Tex*t,float x,float y,float w,float h,float u,float v,uint32_t c){VT q[6]={{x,y,0,0},{x+w,y,u,0},{x,y+h,0,v},{x+w,y,u,0},{x+w,y+h,u,v},{x,y+h,0,v}};gfx_tex(t,q,6,c);}
void image(Tex*t,float x,float y,float w,float h,uint32_t c){image_uv(t,x,y,w,h,1,1,c);}
// Encoge la letra hasta que quepa; si aun asi no cabe, corta con puntos suspensivos
static float fit(int f,float sz,float mw,const char*s){ float z=sz; while(z>sz*.66f&&text_w(f,z,s)>mw)z-=1; return z; }
int text_fit(int f,float sz,float x,float y,float mw,uint32_t c,const char*s){ return text_clip(f,fit(f,sz,mw,s),x,y,mw,c,s,-1); }
void text_cfit(int f,float sz,float cx,float y,float mw,uint32_t c,const char*s){ float z=fit(f,sz,mw,s); int w=text_w(f,z,s); if(w>mw)w=mw; text_clip(f,z,cx-w/2.f,y,mw,c,s,-1); }
