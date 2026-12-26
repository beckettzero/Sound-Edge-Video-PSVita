#!/usr/bin/env python3
# Genera src/lang_data.h y las fuentes data/hindi.ttf y data/korean.otf a partir de i18n/*.txt
# (misma linea = mismo texto; es.txt es la clave).  Uso: i18n.py Hind-Medium.ttf NotoSansCJK-Regular.ttc
# El hindi se compone aqui con HarfBuzz: cada glifo final recibe un codigo privado (U+F0000...).
import sys,re,uharfbuzz as hb
from fontTools.ttLib import TTFont,TTCollection
from fontTools import subset
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.pens.transformPen import TransformPen
hind,cjk=sys.argv[1:3]
L=[('en','eng','eng','English'),('zh','chi','zho','中文'),('hi','hin','hin','हिन्दी'),('es','spa','spa','Español'),('ar','ara','ara','العربية'),('fr','fre','fra','Français'),
   ('pt','por','por','Português'),('ru','rus','rus','Русский'),('id','ind','ind','Bahasa Indonesia'),('de','ger','deu','Deutsch'),('ja','jpn','jpn','日本語'),('ko','kor','kor','한국어')]
rd=lambda l:open(f'i18n/{l}.txt',encoding='utf8').read().split('\n')[:-1]
T={l[0]:rd(l[0]) for l in L}; n=len(T['es']); spec=lambda s:re.findall(r'%[-+.0-9]*[a-z%]',s)
assert len(set(T['es']))==n
for l,t in T.items():
    assert len(t)==n,(l,len(t))
    for a,b in zip(T['es'],t): assert spec(a)==spec(b),(l,a,b)
    if l not in('es',):
        D=dict(zip(T['es'],t))
        for b in t:
            if b in D and D[b]!=b: print('aviso',l,repr(b),'->',repr(D[b]))
f=TTFont(hind); gs=f.getGlyphSet(); order=f.getGlyphOrder(); hf=hb.Font(hb.Face(hb.Blob.from_file_path(hind)))
pua={}; new={}; hm=f['hmtx'].metrics
def shape(s):
    b=hb.Buffer(); b.add_str(s); b.guess_segment_properties(); hb.shape(hf,b); o=''
    for i,p in zip(b.glyph_infos,b.glyph_positions):
        assert i.codepoint,s
        k=(order[i.codepoint],p.x_offset,p.y_offset,p.x_advance)
        if k not in pua:
            pua[k]=0xF0000+len(pua); pen=TTGlyphPen(None); src=TransformPen(pen,(1,0,0,1,k[1],k[2]))
            from fontTools.pens.recordingPen import DecomposingRecordingPen
            r=DecomposingRecordingPen(gs); gs[k[0]].draw(r); r.replay(src); new[k]=pen.glyph()
        o+=chr(pua[k])
    return o
dv=lambda s:re.sub(r'[\u0900-\u097F\u200c\u200d]+',lambda m:shape(m[0]),s)
T['hi']=[dv(s) for s in T['hi']]; names=[dv(l[3]) for l in L]
cm=f.getBestCmap(); keep={c:g for c,g in cm.items() if 0x900<=c<0x980 or c==0x20}
for k,c in pua.items():
    nm=f'x{c:x}'; g=new[k]; f['glyf'][nm]=g; hm[nm]=(k[3],0); keep[c]=nm
    if g.numberOfContours: g.recalcBounds(f['glyf']); hm[nm]=(k[3],g.xMin)
f.setGlyphOrder(f['glyf'].glyphOrder)
for t in('GSUB','GPOS','GDEF','DSIG','fpgm','prep','cvt ','gasp','hdmx','VDMX','LTSH','kern'):
    if t in f: del f[t]
from fontTools.ttLib.tables._c_m_a_p import cmap_format_12
c=cmap_format_12(12); c.platformID,c.platEncID,c.language,c.format,c.reserved,c.length,c.nGroups=3,10,0,12,0,0,0; c.cmap=keep; f['cmap'].tables=[c]
o=subset.Options(); o.hinting=False; o.notdef_outline=True; o.layout_features=[]; s=subset.Subsetter(o); s.populate(unicodes=list(keep)); s.subset(f); f.save('data/hindi.ttf')
k=[x for x in TTCollection(cjk).fonts if x['name'].getDebugName(4)=='Noto Sans CJK KR'][0]
o=subset.Options(); o.hinting=False; o.layout_features=[]; o.desubroutinize=False; s=subset.Subsetter(o); s.populate(unicodes=list(range(0xAC00,0xD7A4))+list(range(0x3131,0x318F))); s.subset(k); k.save('data/korean.otf')
q=lambda s:'"'+s+'"'
with open('src/lang_data.h','w',encoding='utf8') as h:
    h.write('// Generado por i18n.py: no editar a mano\n#define NL %d\n#define NSTR %d\n#define L_ES %d\n#define L_HI %d\n'%(len(L),n,[l[0] for l in L].index('es'),[l[0] for l in L].index('hi')))
    h.write('static const char*const lcode[NL][3]={'+','.join('{"%s","%s","%s"}'%l[:3] for l in L)+'};\nconst char*const lang_name[NL]={'+','.join(map(q,names))+'};\n')
    h.write('static const char*const LS[NL][NSTR]={\n'+',\n'.join('{'+',\n'.join(q(x) for x in T[l[0]])+'}' for l in L)+'};\n')
print(n,'textos',len(pua),'glifos hindi')
