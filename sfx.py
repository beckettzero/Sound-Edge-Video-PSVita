# Sonidos de interfaz de CYBERSOUND: ocho temas futuristas minimalistas (sintesis original)
# d Distopia: sintetizador analogico lento, grave y brumoso, con sala grande
# e Orbita: ecos de sonar en el vacio | f Terminal: contactos secos de laboratorio | g Holograma: brillo difuso | h Nebula: velos sin ataque
# a Cristal: gotas de vidrio puras | b Pulso: toques redondos y calidos | c Aire: soplos y roces casi sin tono
import numpy as np, os
from scipy.signal import butter,sosfilt,fftconvolve
SR=48000; R=os.path.dirname(os.path.abspath(__file__)); rng=np.random.default_rng(7)
N=lambda s:int(s*SR); T=lambda s:np.arange(N(s))/SR
F=lambda x,f,k,o=2: sosfilt(butter(o,f,k,fs=SR,output='sos'),x,axis=0)
def env(t,a,d): return np.where(t<a,.5-.5*np.cos(np.pi*np.minimum(t/a,1)),np.exp(-(t-a)/d))
def st(y,p=0): return np.stack([y*np.cos((p+1)*np.pi/4),y*np.sin((p+1)*np.pi/4)],1)*1.414
def glass(f,d,a=.003,p=0,g=1): # seno con un parcial inarmonico que muere enseguida
    t=T(a+d*7); return g*st(np.sin(2*np.pi*f*t)*env(t,a,d)+.16*np.sin(2*np.pi*f*2.756*t)*env(t,a,d*.28)+.05*np.sin(2*np.pi*f*5.404*t)*env(t,a,d*.12),p)
def pulse(f,d,a=.006,p=0,g=1): # toque redondo: fundamental, octava suave y filtro que se cierra
    t=T(a+d*7); return g*st((np.sin(2*np.pi*f*t+.55*np.exp(-t/(d*.4))*np.sin(2*np.pi*f*t))+.22*np.sin(2*np.pi*2*f*t)*np.exp(-t/(d*.5)))*env(t,a,d),p)
def air(f,s,q=.55,pk=.35,g=1,p0=0,p1=0): # soplo filtrado
    n=N(s); x=rng.standard_normal((n,2)); x=F(x,[f*(1-q/2),min(f*(1+q/2),20000)],'band',1); u=np.linspace(0,1,n); e=np.where(u<pk,np.sin(np.pi/2*u/pk)**2,np.cos(np.pi/2*(u-pk)/(1-pk))**3); p=np.linspace(p0,p1,n); x=x/np.abs(x).max()*e[:,None]; return g*x*np.stack([np.cos((p+1)*np.pi/4),np.sin((p+1)*np.pi/4)],1)*1.414
def mix(*ev):
    n=max(N(a)+len(y) for a,y in ev); o=np.zeros((n,2))
    for a,y in ev: o[N(a):N(a)+len(y)]+=y
    return o
def fin(x,peak,rs=.35,m=.12,dark=5000): # sala corta y limpia, sin distorsion
    n=N(rs); t=np.arange(n)/SR; ir=F(rng.standard_normal((n,2))*np.exp(-t/(rs*.2))[:,None],dark,'low'); ir=F(ir,400,'high'); ir/=np.sqrt((ir**2).sum(0)); o=np.zeros((len(x)+n+N(.01),2))
    w=np.stack([fftconvolve(x[:,c],ir[:,c]) for c in(0,1)],1); o[:len(x)]+=x; o[N(.01):N(.01)+len(w)]+=w*m; o=F(o,120,'high'); e=np.abs(o).max(1); k=np.nonzero(e>e.max()*.002)[0][-1]+1; o=o[:k]; f=min(N(.03),k//3); o[-f:]*=np.linspace(1,0,f)[:,None]**2; return o/np.abs(o).max()*peak
D4,A4,D5,E5,A5,D6,E6,A6=293.66,440,587.33,659.26,880,1174.7,1318.5,1760
def pad(fs,s,a,d,g):
    t=T(s); o=np.zeros((len(t),2))
    for f in fs:
        for c in(0,1): o[:,c]+=np.sin(2*np.pi*f*(1+(c-.5)*.0022)*t+rng.random()*6.28)
    return o/len(fs)*g*env(t,a,d)[:,None]
def brass(fs,s,a,d,cut=1500,g=1): # sierras desafinadas con filtro que abre y cierra despacio
    t=T(s); o=np.zeros((len(t),2)); vib=1+.0028*np.sin(2*np.pi*4.6*t+rng.random()*6)*np.clip((t-.25)/.6,0,1)
    for f in fs:
        for j,dt in enumerate((-.0045,.0012,.0050)):
            for c in(0,1):
                ph=np.cumsum(f*vib*(1+dt*(1 if c else -1)))/SR+rng.random(); y=np.zeros(len(t))
                for h in range(1,min(26,int(6000/f))+1): y+=np.sin(2*np.pi*h*ph)/h*np.exp(-(h*f/(cut*(.22+.78*env(t,a*1.25,d*.8))))**2)
                o[:,c]+=y
    o=o/(len(fs)*3)*env(t,a,d)[:,None]
    return g*o
def thock(f,g=1,p=0): # tecla mecanica amortiguada
    t=T(.07); n=F(rng.standard_normal(len(t)),[500,2600],'band',1)*np.exp(-t/.0035)*.5; return g*st((np.sin(2*np.pi*f*t)*np.exp(-t/.012)+.35*np.sin(2*np.pi*f*2.41*t)*np.exp(-t/.006)+n)*np.minimum(1,t/.0008),p)
def ping(f,d,p=0,g=1): # sonar: seno limpio con repeticiones que se alejan
    y=glass(f,d,.005,p,g)*1.; n=N(.13); o=np.zeros((len(y)+n*3,2))
    for i,k in enumerate((1,.24,.09,.03)): o[n*i:n*i+len(y)]+=y*k*(1 if i%2==0 else 1)*np.array([1-.35*(i%2),1-.35*((i+1)%2 if i else 0)])
    return o
def relay(f,p=0,g=1): # contacto: dos resonancias muy cortas, sin nota clara
    t=T(.045); n=F(rng.standard_normal(len(t)),[f*.7,min(f*2.6,18000)],'band',1)*np.exp(-t/.0028)*.8; return g*st((n+.7*np.sin(2*np.pi*f*.5*t)*np.exp(-t/.007)+.3*np.sin(2*np.pi*f*1.37*t)*np.exp(-t/.004))*np.minimum(1,t/.0006),p)
def holo(f,d,a=.004,g=1): # cuatro voces separadas que flotan en estereo
    t=T(a+d*7); o=np.zeros((len(t),2))
    for i,x in enumerate((-.007,-.0025,.003,.0068)):
        y=np.sin(2*np.pi*f*(1+x)*t+i*1.7)+.14*np.sin(2*np.pi*f*2*(1-x)*t+i); o+=st(y,(-.9,.4,-.4,.9)[i])
    return g*o/4*env(t,a,d)[:,None]
def style(k):
    if k=='d': return {
      'move1':(mix((0,thock(262)),(.004,brass([293.7],.14,.012,.03,900,.30))),.24),'move2':(mix((0,thock(275,1,-.15)),(.004,brass([293.7],.14,.012,.03,820,.30))),.24),'move3':(mix((0,thock(250,1,.15)),(.004,brass([293.7],.14,.012,.03,1000,.30))),.24),
      'value':(thock(330),.16),'select':(mix((0,thock(220,.8)),(.006,brass([146.8,220],.75,.028,.14,1700,1.1))),.50),'back':(mix((0,thock(185,.8)),(.006,brass([110,164.8],.65,.030,.12,950,1.1))),.46),
      'tab':(mix((0,air(1300,.30,.9,.45,.35,-.8,.8)),(.10,thock(240,.45)),(.05,brass([220],.40,.07,.08,900,.55))),.36),'open':(mix((0,brass([146.8,220,293.7],1.0,.13,.20,1500,1)),(0,air(2400,.5,.9,.6,.10)),(.10,thock(230,.25))),.44),
      'ok':(mix((0,brass([146.8,220],1.6,.05,.30,1700,.9)),(.16,brass([293.7,440],1.7,.07,.38,2100,.8))),.50),'error':(mix((0,thock(140,.7)),(0,brass([110,116.5],.95,.02,.20,850,1.1))),.54),
      'boot':(mix((0,air(420,3.0,.9,.45,.40,-.5,.5)),(0,brass([73.4,110,146.8],4.2,.95,.95,900,1.0)),(.75,brass([220,293.7],3.6,.55,.95,2000,.85)),(1.35,brass([349.2,659.3],3.0,.60,.80,2600,.38))),.62)}
    if k=='a': return {
      'move1':(glass(D6,.016,.002),.17),'move2':(glass(D6*1.012,.016,.002,-.15),.17),'move3':(glass(D6*.988,.016,.002,.15),.17),'value':(glass(A6,.010,.002),.13),
      'select':(mix((0,glass(A5,.055,.003,-.1)),(.055,glass(E6,.085,.003,.15,.8))),.38),'back':(mix((0,glass(E5,.050,.004,.1)),(.055,glass(A4,.075,.004,-.1,.9))),.34),
      'tab':(mix((0,air(5200,.12,.6,.4,.16,-.7,.7)),(.03,glass(D6,.035,.003,.2,.8))),.27),'open':(mix((0,air(4200,.20,.7,.7,.12)),(.05,glass(D5,.10,.012,-.2,.7)),(.09,glass(A5,.10,.012,.2,.6))),.33),
      'ok':(mix((0,glass(D5,.16,.005,-.2)),(.10,glass(A5,.22,.005,.2,.8))),.40),'error':(mix((0,glass(233.1,.06,.005)),(0,glass(246.9,.06,.005,0,.7)),(.13,glass(233.1,.09,.005)),(.13,glass(246.9,.09,.005,0,.7))),.44),
      'boot':(mix((0,pad([D4,A4,D5],2.4,.75,.42,.8)),(.0,air(3000,1.1,.9,.8,.10)),(.80,glass(A5,.30,.006,-.2,.55)),(.98,glass(D6,.42,.006,.25,.40))),.50)}
    if k=='b': return {
      'move1':(pulse(A4,.014,.003),.24),'move2':(pulse(A4*1.015,.014,.003,-.12),.24),'move3':(pulse(A4*.985,.014,.003,.12),.24),'value':(pulse(A5,.009,.003),.18),
      'select':(mix((0,pulse(D5,.050,.004)),(0,air(2600,.03,.8,.2,.10))),.46),'back':(pulse(330,.060,.006),.42),
      'tab':(mix((0,pulse(A4,.028,.005,-.35)),(.045,pulse(A4,.036,.005,.35,.75))),.34),'open':(mix((0,pad([D4,A4],.32,.09,.07,.8)),(.07,pulse(D5,.06,.010,0,.55))),.42),
      'ok':(mix((0,pulse(D5,.09,.006,-.15)),(.11,pulse(D5*1.5,.17,.006,.15,.85))),.46),'error':(mix((0,pulse(207.7,.055,.006)),(.12,pulse(207.7,.085,.006))),.52),
      'boot':(mix((0,pad([D4,D4*1.5,D5],2.3,.85,.38,1)),(.88,pulse(A5,.24,.010,0,.42))),.54)}
    if k=='e': return { # sonar
      'move1':(ping(784,.022),.19),'move2':(ping(800,.022,-.2),.19),'move3':(ping(768,.022,.2),.19),'value':(ping(1046,.012),.15),
      'select':(ping(587,.15,0,1),.40),'back':(ping(392,.13,0,1),.38),'tab':(mix((0,ping(523,.05,-.6)),(.09,ping(523,.05,.6,.6))),.30),'open':(mix((0,ping(440,.14)),(0,air(700,.4,.8,.5,.12))),.36),
      'ok':(mix((0,ping(587,.22,-.3)),(.24,ping(880,.26,.3,.8))),.42),'error':(mix((0,ping(262,.08)),(.17,ping(247,.12))),.48),'boot':(mix((0,pad([146.8,220,293.7],2.8,1.0,.5,.8)),(.9,ping(587,.35,-.3,.6)),(1.5,ping(880,.4,.3,.4))),.52)}
    if k=='f': return { # contacto seco
      'move1':(relay(1500),.20),'move2':(relay(1580,-.1),.20),'move3':(relay(1420,.1),.20),'value':(relay(2300,0,.6),.14),
      'select':(mix((0,relay(1100)),(.045,relay(1650,0,.8))),.34),'back':(mix((0,relay(1300,0,.8)),(.045,relay(820))),.32),'tab':(mix((0,relay(1200,-.5)),(.03,relay(1200,.5,.7)),(.06,relay(1200,-.5,.4))),.26),'open':(mix((0,relay(900)),(.04,air(3600,.10,.4,.3,.22))),.30),
      'ok':(mix((0,relay(1100)),(.07,relay(1100,0,.7)),(.07,pulse(D5,.10,.008,0,.5))),.36),'error':(mix(*[(i*.075,relay(520,0,1-.15*i)) for i in range(3)]),.42),'boot':(mix(*[(.12*i+.03*(i%3),relay(900+90*((i*5)%7),(-1)**i*.4,.35)) for i in range(9)],(.7,pad([D4,A4],1.7,.5,.35,.9))),.46)}
    if k=='g': return { # brillo difuso
      'move1':(holo(988,.018),.17),'move2':(holo(1005,.018),.17),'move3':(holo(970,.018),.17),'value':(holo(1318,.010),.13),
      'select':(holo(740,.10,.014),.36),'back':(holo(494,.09,.014),.34),'tab':(mix((0,air(5600,.16,.5,.45,.12,-.8,.8)),(.02,holo(880,.04,.02,.7))),.26),'open':(mix((0,holo(494,.12,.05)),(.05,holo(740,.12,.05,.6))),.32),
      'ok':(mix((0,holo(740,.20,.03)),(.12,holo(1109,.26,.04,.6))),.38),'error':(mix((0,holo(277,.07,.01)),(.14,holo(262,.10,.01))),.44),'boot':(mix((0,holo(370,.7,.8)),(.5,holo(554,.7,.6,.6)),(1.0,holo(1109,.5,.4,.22))),.48)}
    if k=='h': return { # velos
      'move1':(pad([440],.12,.018,.022,.9),.15),'move2':(pad([447],.12,.018,.022,.9),.15),'move3':(pad([433],.12,.018,.022,.9),.15),'value':(pad([659.3],.09,.012,.016,.9),.12),
      'select':(pad([293.7,440],.6,.04,.11,.9),.36),'back':(pad([220,329.6],.55,.04,.10,.9),.36),'tab':(mix((0,air(1500,.35,.9,.5,.30,-.8,.8)),(.04,pad([369.99],.35,.07,.05,.7))),.26),'open':(pad([293.7,369.99,440],.9,.12,.16,.9),.32),
      'ok':(mix((0,pad([293.7,440],1.2,.07,.24,.9)),(.18,pad([587.3],1.1,.10,.24,.6))),.38),'error':(mix((0,pad([233.1,246.9],.7,.03,.14,.9))),.42),'boot':(mix((0,pad([146.8,220,293.7,369.99],3.6,1.1,.75,.9)),(0,air(1200,2.6,.9,.5,.14))),.50)}
    return {
      'move1':(mix((0,air(3400,.026,.5,.18)),(0,glass(2100,.004,.001,0,.25))),.16),'move2':(mix((0,air(3900,.026,.5,.18)),(0,glass(2200,.004,.001,0,.25))),.16),'move3':(mix((0,air(3000,.026,.5,.18)),(0,glass(2000,.004,.001,0,.25))),.16),'value':(air(6000,.016,.5,.2),.12),
      'select':(mix((0,air(2400,.05,.6,.12)),(.012,pulse(D5,.034,.006,0,.55))),.36),'back':(mix((0,air(1300,.10,.7,.22)),(.02,pulse(D4*1.12,.036,.008,0,.5))),.34),
      'tab':(air(3000,.17,.75,.5,1,-.9,.9),.26),'open':(mix((0,air(1900,.26,.8,.72)),(.16,pulse(A4,.055,.012,0,.45))),.32),
      'ok':(mix((0,air(2600,.26,.7,.3,.45)),(.03,pad([D5,A5],.6,.05,.12,.75))),.36),'error':(mix((0,air(620,.09,.6,.2)),(.13,air(520,.14,.6,.2)),(0,pulse(196,.05,.006,0,.5)),(.13,pulse(185,.07,.006,0,.5))),.44),
      'boot':(mix((0,air(900,1.5,.9,.72,.55,-.4,.4)),(0,air(4200,1.3,.8,.85,.22,.5,-.5)),(.45,pad([D4,A4,E5],1.9,.65,.36,.75))),.46)}
if __name__=='__main__':
    for k in 'abcdefgh':
        os.makedirs(f'{R}/data/sfx/{k}',exist_ok=True)
        for n,(x,p) in style(k).items():
            y=fin(x,p,1.1 if n=='boot' else .6 if n=='ok' else .32,.22 if n in('boot','ok') else .11) if k in 'abc' else fin(x,p,{'boot':2.4,'ok':1.6,'move1':.35,'move2':.35,'move3':.35,'value':.3}.get(n,1.0),{'e':.30,'f':.05,'g':.24,'h':.34}[k],3800) if k!='d' else fin(x,p,{'boot':3.2,'ok':2.0,'select':1.3,'back':1.2,'open':1.6,'error':1.3,'tab':.9}.get(n,.45),{'boot':.55,'ok':.5}.get(n,.34 if n not in('move1','move2','move3','value') else .16),2600); d=rng.random(y.shape)-rng.random(y.shape); np.clip(y*32767+d*.5,-32768,32767).astype('<i2').tofile(f'{R}/data/sfx/{k}/{n}.pcm')
            m=y.mean(1);P=np.abs(np.fft.rfft(m))**2;q=np.fft.rfftfreq(len(m),1/SR);print(k,f'{n:7}{len(y)/48:6.0f}ms centro {(P*q).sum()/P.sum():5.0f}Hz <200 {P[q<200].sum()/P.sum()*100:3.0f}% salto max {np.abs(np.diff(m)).max():.3f}')
