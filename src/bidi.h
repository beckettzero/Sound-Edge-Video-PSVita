// Arabe: une las letras y pasa la linea a orden visual (bidi reducido a una linea, sin marcas vocalicas).
static const uint16_t AF[][3]={{0x621,0xFE80,1},{0x622,0xFE81,2},{0x623,0xFE83,2},{0x624,0xFE85,2},{0x625,0xFE87,2},{0x626,0xFE89,4},{0x627,0xFE8D,2},{0x628,0xFE8F,4},{0x629,0xFE93,2},{0x62A,0xFE95,4},{0x62B,0xFE99,4},{0x62C,0xFE9D,4},{0x62D,0xFEA1,4},{0x62E,0xFEA5,4},{0x62F,0xFEA9,2},{0x630,0xFEAB,2},{0x631,0xFEAD,2},{0x632,0xFEAF,2},{0x633,0xFEB1,4},{0x634,0xFEB5,4},{0x635,0xFEB9,4},{0x636,0xFEBD,4},{0x637,0xFEC1,4},{0x638,0xFEC5,4},{0x639,0xFEC9,4},{0x63A,0xFECD,4},{0x641,0xFED1,4},{0x642,0xFED5,4},{0x643,0xFED9,4},{0x644,0xFEDD,4},{0x645,0xFEE1,4},{0x646,0xFEE5,4},{0x647,0xFEE9,4},{0x648,0xFEED,2},{0x649,0xFEEF,2},{0x64A,0xFEF1,4},{0x67E,0xFB56,4},{0x686,0xFB7A,4},{0x698,0xFB8A,2},{0x6A9,0xFB8E,4},{0x6AF,0xFB92,4},{0x6CC,0xFBFC,4}};
static int afi(uint32_t c){ for(int i=0;i<(int)(sizeof AF/sizeof*AF);i++)if(AF[i][0]==c)return i; return -1; }
static int isar(uint32_t c){ return (c>=0x600&&c<0x700&&!(c>=0x660&&c<0x66A))||(c>=0xFB50&&c<0xFE00)||(c>=0xFE70&&c<0xFEFF); }
static int isdg(uint32_t c){ return (c>='0'&&c<='9')||(c>=0x660&&c<0x66A); }
static int neut(uint32_t c){ return c<'0'||(c>'9'&&c<'A')||(c>'Z'&&c<'a')||(c>'z'&&c<0xC0)||(c>=0x2000&&c<0x2C00); }
static int bidi(uint32_t*s,int n){
  static uint32_t o[1024]; static uint8_t t[1024],lv[1024]; int m=0;
  for(int i=0;i<n;i++)if(!((s[i]>=0x64B&&s[i]<=0x65F)||s[i]==0x670))s[m++]=s[i]; n=m; m=0;
  for(int i=0;i<n;i++){ int a=afi(s[i]); if(a<0){o[m++]=s[i];continue;}
    int p=0,q=0; if(i>0){int b=afi(s[i-1]);p=s[i-1]==0x640||(b>=0&&AF[b][2]==4);} if(AF[a][2]<2)p=0;
    if(s[i]==0x644&&i+1<n){ uint32_t x=s[i+1]; int l=x==0x622?0xFEF5:x==0x623?0xFEF7:x==0x625?0xFEF9:x==0x627?0xFEFB:0; if(l){o[m++]=l+p;i++;continue;} }
    if(AF[a][2]==4&&i+1<n){int b=afi(s[i+1]);q=s[i+1]==0x640||(b>=0&&AF[b][2]>1);}
    o[m++]=AF[a][1]+(p&&q?3:q?2:p?1:0); }
  n=m; int base=0; for(int i=0;i<n;i++){ if(isar(o[i])){base=1;break;} if(!neut(o[i])&&!isdg(o[i]))break; }
  char last=base?'R':'L'; for(int i=0;i<n;i++){ uint32_t c=o[i]; if(isar(c)&&c!=0x60C&&c!=0x61B&&c!=0x61F)last=t[i]='R'; else if(isdg(c))t[i]=last=='L'?'L':'N'; else if(c==0x60C||c==0x61B||c==0x61F||neut(c))t[i]='-'; else last=t[i]='L'; }
  for(int i=0;i<n;i++)if(t[i]=='-'){ uint32_t c=o[i]; int a=i>0&&isdg(o[i-1]),b=i+1<n&&isdg(o[i+1]); if((a&&b&&(c=='.'||c==','||c==':'))||(a&&c=='%')||(b&&(c=='+'||c=='-')&&!(i>0&&t[i-1]=='R')))t[i]=a?t[i-1]:t[i+1]; }
  for(int i=0;i<n;){ if(t[i]!='-'){i++;continue;} int j=i;while(j<n&&t[j]=='-')j++; char a=i?t[i-1]:base?'R':'L',b=j<n?t[j]:base?'R':'L'; if(a=='N')a='R'; if(b=='N')b='R'; char r=a==b?a:base?'R':'L'; while(i<j)t[i++]=r; }
  for(int i=0;i<n;i++)lv[i]=t[i]=='R'?1:t[i]=='N'?2:base?2:0;
  static const uint32_t mr[]={'(',')','[',']','<','>',0xAB,0xBB,'{','}'}; for(int i=0;i<n;i++)if(lv[i]&1)for(int k=0;k<10;k++)if(o[i]==mr[k]){o[i]=mr[k^1];break;}
  for(int l=2;l>0;l--)for(int i=0;i<n;){ if(lv[i]<l){i++;continue;} int j=i;while(j<n&&lv[j]>=l)j++; for(int a=i,b=j-1;a<b;a++,b--){uint32_t x=o[a];o[a]=o[b];o[b]=x;uint8_t y=lv[a];lv[a]=lv[b];lv[b]=y;} i=j; }
  memcpy(s,o,n*sizeof*s); return n;
}
