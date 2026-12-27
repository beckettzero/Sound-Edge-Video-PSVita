# Instructivo de LiveArea (el librito): sce_sys/manual/001.png... Capturas en docs/manual/.
import os,re,subprocess
from PIL import Image,ImageDraw,ImageFont
from art import scene,C,Y,M,R,F,emblem,sc
W,H=960,544; TX=(228,240,248); DM=(140,160,180); BG=(4,6,12)
KEY={'X':'X','O':'O','T':None,'S':None}
def cut(d,b,fill=None,out=None,k=8,w=2):
    x0,y0,x1,y1=b; p=[(x0+k,y0),(x1,y0),(x1,y1-k),(x1-k,y1),(x0,y1),(x0,y0+k)]
    d.polygon(p,fill=fill)
    if out: d.line(p+[p[0]],fill=out,width=w,joint='curve')
def key(d,x,y,t,s): # tecla; y = linea base
    h=s*1.18; f=F('bold',s*.82); w=max(h,f.getlength(t)+s*.6) if t not in 'TS' else h; y0=y-s*.94; cut(d,(x,y0,x+w,y0+h),(8,34,48),C,int(s*.22),2); cx,cy,q=x+w/2,y0+h/2,s*.27
    if t=='T': d.polygon([(cx,cy-q*1.05),(cx+q*1.1,cy+q*.8),(cx-q*1.1,cy+q*.8)],outline=TX,width=2)
    elif t=='S': d.rectangle([cx-q,cy-q,cx+q,cy+q],outline=TX,width=2)
    elif t=='O': d.ellipse([cx-q*1.1,cy-q*1.1,cx+q*1.1,cy+q*1.1],outline=TX,width=2)
    else: d.text((cx,cy),t,font=f,fill=TX,anchor='mm')
    return w
def para(d,x,y,w,t,s=23,col=TX,lead=1.36): # {X} tecla, *resaltado*
    f,b=F('ui',s),F('bold',s); sp=f.getlength(' '); cx=x; hot=False
    for tok in re.findall(r'\{[^}]+\}\S*|\S+',t):
        parts=[]
        for p in re.split(r'(\{[^}]+\})',tok):
            if p.startswith('{'): parts.append(('k',p[1:-1])); continue
            for i,q in enumerate(p.split('*')):
                if i: hot=not hot
                if q: parts.append(('h' if hot else 't',q))
        def wd(k,v): return (max(s*1.18,F('bold',s*.82).getlength(v)+s*.6)) if k=='k' else (b if k=='h' else f).getlength(v)
        tw=sum(wd(k,v) for k,v in parts)
        if cx>x and cx+tw>x+w: cx=x; y+=s*lead
        for k,v in parts:
            if k=='k': cx+=key(d,cx,y,v,s)
            else: d.text((cx,y),v,font=b if k=='h' else f,fill=Y if k=='h' else col,anchor='ls'); cx+=wd(k,v)
        cx+=sp
    return y+s*lead
def page(n,tot,title,items,shots,foot,lang):
    im=Image.new('RGB',(W,H),BG); d=ImageDraw.Draw(im)
    for i in range(0,W,48): d.line([i,64,i,H],fill=(7,14,24))
    for i in range(64,H,48): d.line([0,i,W,i],fill=(7,14,24))
    d.rectangle([0,0,W,62],fill=(6,12,22)); d.line([0,62,W,62],fill=C,width=2); d.rectangle([24,16,31,46],fill=Y); d.text((46,42),title,font=F('title',25),fill=C,anchor='ls')
    d.text((W-26,41),f'{lang}  {n}/{tot}',font=F('mono',19),fill=DM,anchor='rs')
    full=not shots; tw=W-60 if full else 462; y=100
    for it in items:
        if it.startswith('#'): y+=3; d.text((30,y),it[1:],font=F('bold',20),fill=C,anchor='ls'); y+=30; continue
        d.polygon([(30,y-15),(38,y-8),(30,y-1)],fill=Y); y=para(d,48,y,tw-18,it)+6
    lim=H-(58 if foot else 14); assert y-37<=lim-6,(title,lang,y,lim)
    if foot: d.line([30,H-50,W-30,H-50],fill=sc(C,.35)); para(d,30,H-19,W-60,foot,18,DM)
    if shots:
        sw=420; sh=238; yy=84 if len(shots)>1 else 130
        for s in shots:
            g=Image.open(f'{R}/docs/manual/{lang.lower()}-{s}.png').convert('RGB').resize((sw,sh),Image.LANCZOS)
            hh=sh if len(shots)==1 else 190
            im.paste(g.crop((0,0,sw,hh)),(514,yy)); d.rectangle([512,yy-2,512+sw+3,yy+hh+1],outline=C,width=2); yy+=hh+16
    return im
ES=[
('PRIMEROS PASOS',['Copia tu música a *ux0:music* y tus videos a *ux0:video*. También puedes abrir otras carpetas.','La primera vez eliges el idioma. Se cambia en AJUSTES, en la primera opción.','{L} {R} cambian de pestaña.','{START} pausa o continúa desde cualquier pestaña.','{X} acepta y {O} regresa.','{T} abre las opciones de lo que tengas resaltado.'],['exp'],'Si no ves ux0:music, activa "Habilitar homebrews no seguros" en Ajustes de HENkaku.'),
('EXPLORAR',['{X} reproduce el archivo. La lista sigue con los demás de la carpeta.','{S} marca varios archivos para convertirlos o agregarlos juntos.','{T} sobre un archivo: convertir, recortar, portada, listas, renombrar o borrar.','{T} sobre una carpeta: reproducirla completa o agregarla a una lista.','Subtítulos: un *.srt* con el mismo nombre que el video.'],['mm'],'Lee MP3, FLAC, OGG, Opus, M4A, WMA, WAV, módulos, MP4, MKV, AVI, WEBM y más.'),
('SONANDO',['Izquierda y derecha eligen un botón. {X} lo activa.','Arriba y abajo pasan a la barra de tiempo: ahí saltas de 10 en 10 segundos.','La palanca derecha salta 5 segundos.','{S} cambia el fondo. En un video, deja solo la música.','{SELECT} apaga la pantalla y sigue sonando. Ahí {L} {R} cambian de pista.'],['play'],'El botón de encendido suspende la consola. Para seguir oyendo usa {SELECT}'),
('MÚSICA FUERA DE LA APP',['En SONANDO presiona {T} y elige *Seguir sonando fuera de la app*.','La app se cierra. Espera unos segundos y la lista sigue en LiveArea o con un juego.','Volumen *+ +* pasa a la siguiente. Volumen *– –* pasa a la anterior.','Un solo toque o dejarlo presionado cambia el volumen normal.','Para elegir otra canción, abre la app: sigue donde iba.'],['out'],'Suenan MP3, M4A, AAC y WAV, sin ecualizador. Con el volumen al máximo, + + no cambia de canción.'),
('LISTAS Y ECUALIZADOR',['En LISTAS, {S} crea una lista nueva y {X} abre la resaltada.','Para agregar canciones: {T} sobre un archivo o carpeta y *Añadir a lista*.','El botón del ecualizador en SONANDO abre su panel.','Lo que cambies se guarda solo para esa canción.','Las demás usan el ecualizador general de AJUSTES.'],['eq'],'Las listas se guardan como M3U8 en ux0:data/SOUNDEDGE/listas'),
('CONVERTIR Y EDITAR',['En EXPLORAR presiona {T} sobre el archivo y elige qué hacer.','*Audio:* recorta, inserta silencio, fundidos, volumen y portada.','*Video:* corta, alarga, une otro video o cambia el audio.','El avance se ve en TAREAS. Puedes seguir oyendo música.','El resultado queda en *convertidos*. Los editores guardan una copia.'],['ved'],'Guardar portada o etiquetas sí reemplaza el archivo original.'),
('AJUSTES Y AYUDA',['Diez paletas de color y un editor para crear las tuyas.','Ocho temas de sonido, o un sonido para cada acción.','*¿Quedó música sonando fuera?* Abre la app: la detiene y continúa ahí.','*¿No se pudo dejar fuera?* Reinicia la consola e intenta otra vez.','*¿La consola no arranca bien?* Enciéndela con {L} presionado para no cargar plugins.'],['set'],'Descargas y cambios: github.com/beckettzero/Sound-Edge-Video-PSVita'),
]
EN=[
('GETTING STARTED',['Copy your music to *ux0:music* and your videos to *ux0:video*. Other folders work too.','You choose the language on first launch. It is the first option in SETTINGS.','{L} {R} change tabs.','{START} pauses or resumes from any tab.','{X} accepts and {O} goes back.','{T} opens the options for the highlighted item.'],['exp'],'If ux0:music is missing, turn on "Enable unsafe homebrew" in HENkaku Settings.'),
('BROWSE',['{X} plays the file. The queue goes on with the rest of the folder.','{S} selects several files to convert or add together.','{T} on a file: convert, trim, cover, playlists, rename or delete.','{T} on a folder: play all of it or add it to a playlist.','Subtitles: an *.srt* with the same name as the video.'],['mm'],'Reads MP3, FLAC, OGG, Opus, M4A, WMA, WAV, modules, MP4, MKV, AVI, WEBM and more.'),
('PLAYING',['Left and right choose a button. {X} activates it.','Up and down move to the time bar, where you jump 10 seconds at a time.','The right stick jumps 5 seconds.','{S} changes the background. On a video, it keeps only the music.','{SELECT} turns the screen off and keeps playing. {L} {R} then change tracks.'],['play'],'The power button suspends the console. To keep listening use {SELECT}'),
('MUSIC OUTSIDE THE APP',['In PLAYING press {T} and choose *Keep playing outside the app*.','The app closes. Wait a few seconds and the list goes on in LiveArea or in a game.','Volume *+ +* skips to the next song. Volume *– –* goes to the previous one.','A single press or holding the button changes the volume as usual.','To pick another song, open the app: it continues where it was.'],['out'],'Plays MP3, M4A, AAC and WAV, no equalizer. At maximum volume, + + cannot change song.'),
('PLAYLISTS AND EQUALIZER',['In PLAYLISTS, {S} creates a new one and {X} opens the highlighted one.','To add songs: {T} on a file or folder, then *Add to playlist*.','The equalizer button in PLAYING opens its panel.','Your changes are saved for that song only.','The other songs use the general equalizer in SETTINGS.'],['eq'],'Playlists are saved as M3U8 in ux0:data/SOUNDEDGE/listas'),
('CONVERT AND EDIT',['In BROWSE press {T} on the file and choose what to do.','*Audio:* trim, insert silence, fades, volume and cover.','*Video:* cut, extend, join another video or change the audio.','Progress is shown in TASKS. You can keep listening to music.','Results go to the *convertidos* folder. The editors save a copy.'],['ved'],'Saving a cover or tags does replace the original file.'),
('SETTINGS AND HELP',['Ten color palettes and an editor to create your own.','Eight sound themes, or one sound for each action.','*Music still playing outside?* Open the app: it stops it and continues there.','*Could not leave it outside?* Restart the console and try again.','*Console not starting well?* Turn it on holding {L} to skip plugins.'],['set'],'Downloads and changes: github.com/beckettzero/Sound-Edge-Video-PSVita'),
]
if __name__=='__main__':
    O=R+'/sce_sys/manual/'; os.makedirs(O,exist_ok=True); tot=1+len(ES)+len(EN)
    im=scene(W,H,104,150,49,326,23); d=ImageDraw.Draw(im); cut(d,(150,408,810,508),(5,10,18),C,14)
    d.text((W/2,444),'INSTRUCTIVO  /  MANUAL',font=F('title',24),fill=Y,anchor='ms'); d.text((W/2,484),f'Español: páginas 2 a {1+len(ES)}    ·    English: pages {2+len(ES)} to {tot}',font=F('bold',20),fill=TX,anchor='ms')
    P=[im]+[page(2+i,tot,*p,'ES') for i,p in enumerate(ES)]+[page(2+len(ES)+i,tot,*p,'EN') for i,p in enumerate(EN)]
    for i,p in enumerate(P):
        p.save('/tmp/_m.png'); subprocess.run(['pngquant','--force','--speed','1','--strip','-o',f'{O}{i+1:03d}.png','256','/tmp/_m.png'],check=True)
