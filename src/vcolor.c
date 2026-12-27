#include "vcolor.h"
#include <string.h>
#include <math.h>
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif
const char*const vc_names[VC_PRESETS]={"Original","Cine","Vivo","Película oscura","Cálido","Frío","Noche","Blanco y negro","Sepia","Neón","Personal"};
const float vc_pre[VC_PRESETS-1][VC_N]={{0},{0,14,10,12,0},{0,14,42,0,0},{24,12,14,0,0},{2,2,6,32,0},{0,4,2,-32,0},{-16,-6,-10,55,0},{0,14,-100,0,0},{2,6,-100,44,16},{0,16,55,-14,30}};
static volatile int on; static int mul[3]={64,64,64},add[3];
static int cl(float x,int a,int b){ int i=(int)lroundf(x); return i<a?a:i>b?b:i; }
void vc_set(const float*v){ int any=0; if(v)for(int i=0;i<VC_N;i++)any|=fabsf(v[i])>.5f; if(!any){ on=0; return; }
  float c=1+v[VC_CON]*.006f,s=v[VC_SAT]<0?1+v[VC_SAT]*.01f:1+v[VC_SAT]*.0095f,t=v[VC_TMP],g=v[VC_TIN];   // entrada*mul/64 + add/64
  mul[0]=cl(c*64,20,126); add[0]=cl((112*(1-mul[0]/64.f)+v[VC_BRI]*.55f)*64,-16000,16000);
  mul[1]=mul[2]=cl(s*64,0,126); float k=128*(1-mul[1]/64.f); add[1]=cl((k-t*.26f+g*.14f)*64,-16000,16000); add[2]=cl((k+t*.20f+g*.20f)*64,-16000,16000); on=1; }
void vc_row(uint8_t*d,const uint8_t*s,int n,int p){
  if(!on||(mul[p]==64&&!add[p])){ memcpy(d,s,n); return; } int m=mul[p],a=add[p],i=0;
#ifdef __ARM_NEON
  uint8x8_t vm=vdup_n_u8(m); int16x8_t va=vdupq_n_s16(a);
  for(;i+16<=n;i+=16){ uint8x16_t x=vld1q_u8(s+i); int16x8_t l=vqaddq_s16(vreinterpretq_s16_u16(vmull_u8(vget_low_u8(x),vm)),va),h=vqaddq_s16(vreinterpretq_s16_u16(vmull_u8(vget_high_u8(x),vm)),va); vst1q_u8(d+i,vcombine_u8(vqrshrun_n_s16(l,6),vqrshrun_n_s16(h,6))); }
#endif
  for(;i<n;i++){ int x=s[i]*m+a; if(x>32767)x=32767; x=(x+32)>>6; d[i]=x<0?0:x>255?255:x; } }
