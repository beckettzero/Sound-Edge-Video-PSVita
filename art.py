# Arte de LiveArea de SOUND EDGE VIDEO: ciudad nocturna, emblema de anillo y suelo mojado
import math,random,os
from PIL import Image,ImageDraw,ImageFont,ImageFilter,ImageChops
R=os.path.dirname(os.path.abspath(__file__)); D=R+'/data/'; O=R+'/sce_sys/'
C=(0,240,255);Y=(252,238,10);M=(255,42,106);BK=(4,6,12)
F=lambda n,s:ImageFont.truetype(D+n+'.ttf',int(s))
sc=lambda c,k:tuple(int(v*k) for v in c)
def glow(l,rad,k=1.5): return Image.eval(l.filter(ImageFilter.GaussianBlur(rad)),lambda v:min(255,int(v*k)))
add=ImageChops.screen
def grad(W,H,stops):
    im=Image.new('RGB',(1,H))
    for y in range(H):
        t=y/(H-1)
        for (a,ca),(b,cb) in zip(stops,stops[1:]):
            if a<=t<=b: u=(t-a)/(b-a or 1); im.putpixel((0,y),tuple(int(p+(q-p)*u) for p,q in zip(ca,cb))); break
    return im.resize((W,H))
def emblem(W,H,x,y,r):
    g=Image.new('RGB',(W,H)); d=ImageDraw.Draw(g); b=lambda q:[x-q,y-q,x+q,y+q]; w=max(2,int(r*.10))
    d.arc(b(r),112,248,C,w); d.arc(b(r),-68,68,Y,w)
    for a in range(0,360,6): # marcas finas
        q0,q1=r*1.13,r*(1.2 if a%30 else 1.27); t=math.radians(a); c=C if 90<a<270 else Y
        d.line([x+math.cos(t)*q0,y+math.sin(t)*q0,x+math.cos(t)*q1,y+math.sin(t)*q1],fill=sc(c,.55),width=max(1,int(r*.018)))
    for i in range(3): d.arc(b(r*.80),20+i*120,95+i*120,sc([C,M,Y][i],.8),max(1,int(r*.025)))
    h=[.22,.46,.80,.40,1,.52,.74,.38,.20]; bw=r*.105; st=r*.155
    for i,v in enumerate(h):
        q=r*.56*v; X=x+(i-4)*st; c=C if i<4 else Y if i>4 else (255,255,255); k=bw*.35
        d.polygon([(X-bw/2+k,y-q),(X+bw/2,y-q),(X+bw/2,y+q-k),(X+bw/2-k,y+q),(X-bw/2,y+q),(X-bw/2,y-q+k)],fill=c)
    for e,c in((-1,C),(1,Y)): # corchetes laterales [ ]
        X=x+e*r*1.42; q=r*.34; t=max(2,int(r*.07)); d.line([(X-e*r*.14,y-q),(X,y-q),(X,y+q),(X-e*r*.14,y+q)],fill=c,width=t,joint='curve')
    return g
def city(W,H,hz,S,seed):
    rnd=random.Random(seed); im=Image.new('RGB',(W,H)); mask=Image.new('L',(W,H)); d=ImageDraw.Draw(im); m=ImageDraw.Draw(mask); g=Image.new('RGB',(W,H)); gd=ImageDraw.Draw(g)
    for layer,(hmin,hmax,wmin,wmax,base,lit) in enumerate([(.26,.60,22,46,(13,24,44),.16),(.14,.46,30,64,(9,15,30),.24),(.05,.26,40,92,(5,8,17),.30)]):
        x=-10*S
        while x<W:
            w=rnd.randint(wmin,wmax)*S; u=abs((x+w/2)/W-.5)*2; h=hz*(hmin+(hmax-hmin)*rnd.random())*(.50+.62*u); y=hz-h
            d.rectangle([x,y,x+w,hz],fill=base); m.rectangle([x,y,x+w,hz],fill=255)
            if rnd.random()<.45: aw=w*.5; ah=h*.12; d.rectangle([x+aw/2,y-ah,x+aw*1.5,y],fill=base); m.rectangle([x+aw/2,y-ah,x+aw*1.5,y],fill=255); y0=y-ah
            else: y0=y
            if rnd.random()<.5: d.line([x+w/2,y0-14*S,x+w/2,y0],fill=base,width=S); m.line([x+w/2,y0-14*S,x+w/2,y0],fill=255,width=S); gd.ellipse([x+w/2-1.5*S,y0-15*S,x+w/2+1.5*S,y0-12*S],fill=M)
            ws,hs=5*S,7*S; hue=rnd.choice([C,C,Y,(150,190,255)])
            for wy in range(int(y+6*S),int(hz-4*S),hs):
                for wx in range(int(x+4*S),int(x+w-5*S),ws):
                    if rnd.random()<lit: gd.rectangle([wx,wy,wx+2.4*S,wy+3*S],fill=sc(hue,(.25+.55*rnd.random())*(.55+.22*layer)))
            if layer==2 or rnd.random()<.25: # filo y rotulos de neon
                c=rnd.choice([C,Y,M]); gd.line([x,y,x+w,y],fill=sc(c,.8),width=max(1,S))
                if h>70*S and rnd.random()<.75:
                    sx=x+rnd.choice([3*S,w-12*S]); sy=y+12*S; sh=min(h*.5,60*S); gd.rectangle([sx,sy,sx+9*S,sy+sh],outline=c,width=max(1,int(1.4*S)))
                    q=sy+4*S
                    while q<sy+sh-5*S: gd.rectangle([sx+3*S,q,sx+6*S,q+3*S],fill=c); q+=6*S
            x+=w+rnd.randint(0,5)*S
    return im,mask,g
W_=(238,247,255)
TOK=[('[',.55,0),(']',.55,0),('g',0,0),('[',1,C),('SOUND',1,C),(' ',0,0),('EDGE',1,W_),(' ',0,0),('VIDEO',1,Y),(']',1,Y),('g',0,0),('[',.55,0),(']',.55,0)]
def word(W,H,cx,by,s,sub):
    f=F('title',s); bw=s*.27; adv=lambda t:s*.13 if t=='g' else s*.38 if t==' ' else s*.36 if len(t)==1 else f.getlength(t)+s*.10
    tot=sum(adv(t) for t,_,_ in TOK); lay=Image.new('RGB',(W,H)); d=ImageDraw.Draw(lay); x=cx-tot/2; x0=x; lw=max(2,int(s*.095))
    for t,k,c in TOK:
        u=(x-x0)/tot; c=c or tuple(int(p+(q-p)*u) for p,q in zip(C,Y)); c=sc(c,k); a=adv(t)
        if t in '[]':
            y0,y1=by-s*.86,by+s*.14; X=x+(s*.05 if t=='[' else a-s*.05); e=bw if t=='[' else -bw; d.line([(X+e,y0),(X,y0),(X,y1),(X+e,y1)],fill=c,width=lw,joint='curve')
        elif t not in 'g ': d.text((x+s*.05,by),t,font=f,fill=c,anchor='ls')
        x+=a
    a=lay.convert('L').point(lambda v:255 if v>40 else 0); red=Image.composite(Image.new('RGB',(W,H),sc(M,.85)),Image.new('RGB',(W,H)),a); out=lay.copy()
    for fy,dx in((.30,.10),(.62,-.08)): y=int(by-s*.8+s*fy); h=max(2,int(s*.05)); st=lay.crop((0,y,W,y+h)); out.paste((0,0,0),(0,y,W,y+h)); out.paste(st,(int(dx*s),y))
    res=Image.composite(out,ImageChops.offset(red,int(s*.04),int(s*.03)),out.convert('L').point(lambda v:255 if v>30 else 0))
    if sub:
        d=ImageDraw.Draw(res); f=F('bold',sub*1.12); sp=sub*.11; ps=[('BY ',(225,238,246)),('[][BECKETT]',C),('[][ELL][]',Y)]; x=cx-sum(f.getlength(ch)+sp for t,_ in ps for ch in t)/2
        for t,c in ps:
            for ch in t: d.text((x,by+sub*2.05),ch,font=f,fill=c,anchor='ls',stroke_width=max(1,int(sub*.022)),stroke_fill=c); x+=f.getlength(ch)+sp
    return res
def scene(w,h,er,ey,ts,ty,sub,seed=11,S=2,hz=.72,fl=0):
    W,H=w*S,h*S; HZ=int(H*hz); im=grad(W,H,[(0,(5,7,18)),(.45,(10,20,48)),(hz,(38,24,70)),(hz+.001,(4,7,14)),(1,(3,5,10))])
    halo=Image.new('RGB',(W,H)); d=ImageDraw.Draw(halo); q=er*S*1.5; d.ellipse([W/2-q,ey*S-q,W/2+q,ey*S+q],fill=(10,70,96)); d.ellipse([W/2-W*.42,HZ-H*.10,W/2+W*.42,HZ+H*.10],fill=(60,26,70)); im=add(im,halo.filter(ImageFilter.GaussianBlur(60*S)))
    e=flank(W,H,W/2,ey*S,er*S,S) if fl else emblem(W,H,W/2,ey*S,er*S)
    c,m,g=city(W,H,HZ,S,seed); im=Image.composite(c,im,m); im=add(add(im,glow(g,4*S,1.6)),g)
    fog=Image.new('RGB',(W,H)); ImageDraw.Draw(fog).rectangle([0,HZ-H*.05,W,HZ],fill=(20,52,78)); im=add(im,fog.filter(ImageFilter.GaussianBlur(22*S)))
    im=add(add(im,glow(e,16*S,.9)),glow(e,4*S,.55)); im=Image.composite(e,im,e.convert('L').point(lambda v:min(255,int(v*2.2))))
    # reflejo en el suelo mojado
    fh=H-HZ; ref=im.crop((0,max(0,HZ-fh*2),W,HZ)).transpose(Image.FLIP_TOP_BOTTOM).resize((W,fh)).filter(ImageFilter.GaussianBlur(3*S)); px=Image.new('RGB',(W,fh)); rnd=random.Random(3)
    for y in range(0,fh,S): px.paste(ref.crop((0,y,W,y+S)),(int(math.sin(y*.09/S)*3*S+rnd.randint(-2,2)*S),y))
    fade=Image.linear_gradient('L').transpose(Image.FLIP_TOP_BOTTOM).resize((W,fh)).point(lambda v:int(v*.72)); fl=im.crop((0,HZ,W,H)); im.paste(Image.composite(px,fl,fade),(0,HZ)); 
    ln=Image.new('RGB',(W,H)); d=ImageDraw.Draw(ln); d.line([0,HZ,W,HZ],fill=C,width=S)
    for i in range(1,8): y=HZ+fh*(i/8)**1.9; d.line([0,y,W,y],fill=sc(C,.10+.02*i),width=S)
    im=add(add(im,glow(ln,5*S,1.4)),ln)
    rain=Image.new('RGB',(W,H)); d=ImageDraw.Draw(rain); rnd=random.Random(5)
    for _ in range(int(w*.32)): x=rnd.random()*W; y=rnd.random()*H; l=(8+rnd.random()*20)*S; d.line([x,y,x-l*.16,y+l],fill=sc((150,205,230),.10+.16*rnd.random()),width=S)
    im=add(im,rain)
    if ts:
        t=word(W,H,W/2,ty*S,ts*S,sub*S); sh=t.convert('L').point(lambda v:255 if v>10 else 0).filter(ImageFilter.MaxFilter(7)).filter(ImageFilter.GaussianBlur(9*S)); im=Image.composite(Image.new('RGB',(W,H),BK),im,sh.point(lambda v:min(225,int(v*1.25)))); tm=t.convert('L').point(lambda v:255 if v>24 else int(v*10)); im=add(im,glow(t,7*S,1.0)); im=Image.composite(t,im,tm)
    v=Image.new('L',(W,H),0); ImageDraw.Draw(v).ellipse([-W*.12,-H*.2,W*1.12,H*1.2],fill=255); v=v.filter(ImageFilter.GaussianBlur(70*S)); im=Image.composite(im,Image.eval(im,lambda p:int(p*.45)),v)
    return im.resize((w,h),Image.LANCZOS)
def flank(W,H,x,y,r,S): # emblema abierto alrededor del boton
    g=Image.new('RGB',(W,H)); d=ImageDraw.Draw(g); b=lambda q:[x-q,y-q,x+q,y+q]; w=int(13*S)
    d.arc(b(r),152,208,C,w); d.arc(b(r),-28,28,Y,w)
    d.arc(b(r-20*S),158,202,sc(M,.8),2*S); d.arc(b(r-20*S),-22,22,sc(C,.8),2*S)
    for a in range(-28,29,4):
        for e,c in((1,Y),(-1,C)):
            t=math.radians(a); q0=r+13*S; q1=r+(26 if a%16==0 else 20)*S; d.line([x+e*math.cos(t)*q0,y+math.sin(t)*q0,x+e*math.cos(t)*q1,y+math.sin(t)*q1],fill=sc(c,.6),width=S)
    h=[.50,.86,.42,1,.62,.34,.72,.26,.14]; bw=9*S; k=3*S
    for i,v in enumerate(h):
        q=52*S*v
        for e,c in((1,Y),(-1,C)):
            X=x+e*(r+44*S+i*15*S); d.polygon([(X-bw/2+k,y-q),(X+bw/2,y-q),(X+bw/2,y+q-k),(X+bw/2-k,y+q),(X-bw/2,y+q),(X-bw/2,y-q+k)],fill=sc(c,1-.06*i))
    return g
def save(im,p):
    import subprocess
    im.convert('RGB').save('/tmp/_a.png'); subprocess.run(['pngquant','--force','--speed','1','--floyd=1','--strip','-o',O+p,'256','/tmp/_a.png'],check=True)
if __name__=='__main__':
    # icono: la burbuja recorta en circulo, todo queda dentro
    S=8; W=128*S; im=grad(W,W,[(0,(8,16,40)),(.6,(12,26,56)),(1,(4,6,14))]); c,m,g=city(W,W,int(W*.90),3,4); dim=Image.eval(c,lambda v:int(v*1.0)); im=Image.composite(dim,im,m); im=add(im,Image.eval(g,lambda v:int(v*.45)))
    k=Image.new('L',(W,W),0); ImageDraw.Draw(k).ellipse([W*.17,W*.17,W*.83,W*.83],fill=235); im=Image.composite(Image.new('RGB',(W,W),BK),im,k.filter(ImageFilter.GaussianBlur(20)))
    e=emblem(W,W,W/2,W/2,W*.315); im=add(add(im,glow(e,34,1.25)),e); im=Image.composite(e,im,e.convert('L').point(lambda v:255 if v>150 else 0)); save(im.resize((128,128),Image.LANCZOS),'icon0.png')
    save(scene(960,544,104,170,49,352,23),'pic0.png')
    save(scene(840,500,190,218,46,382,23,seed=21,hz=.80,fl=1),'livearea/contents/bg.png')
    # miniatura: el sistema dibuja su boton Iniciar en la franja inferior; el emblema va arriba, libre
    im=scene(280,158,38,56,0,0,0,seed=8,S=4,hz=.86); v=Image.linear_gradient('L').resize((280,158)).point(lambda p:int(max(0,p-150)*1.6)); im=Image.composite(Image.new('RGB',(280,158),BK),im,v); save(im,'livearea/contents/startup.png')
