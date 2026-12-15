# CS2 VPK -> web radar icin PNG + overview metadata.
#
# Radar dokulari 1024x1024 BGRA8888, tek mip, LZ4 blok sikistirilmis.
# lz4 paketi kurulu degil; blok formati kisa oldugu icin burada acildi.

import struct, os, sys, json, re
from PIL import Image

CSGO = r"C:\Program Files (x86)\Steam\steamapps\common\Counter-Strike Global Offensive\game\csgo"
VPK  = os.path.join(CSGO, "pak01_dir.vpk")
# Script'in kendi konumundan turetiliyor: sabit yol yazmak hem makineye
# baglar, hem de dosyayi paylasan kisinin kullanici adini icinde tasir.
OUT  = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "maps")

def cstr(b,o):
    e=b.index(b'\0',o); return b[o:e].decode('utf-8','replace'), e+1

def index():
    data=open(VPK,'rb').read()
    sig,ver,tree=struct.unpack_from('<III',data,0)
    o=16 if ver==1 else 28; end=o+tree; out={}
    while o<end:
        ext,o=cstr(data,o)
        if not ext: break
        while True:
            path,o=cstr(data,o)
            if not path: break
            while True:
                name,o=cstr(data,o)
                if not name: break
                crc,pre,arch,eoff,elen=struct.unpack_from('<IHHII',data,o); o+=16
                o+=2; pd=data[o:o+pre]; o+=pre
                out[(path+'/' if path!=' ' else '')+name+'.'+ext]=(arch,eoff,elen,pd)
    return out

def read(idx,name):
    if name not in idx: return None
    arch,eoff,elen,pre=idx[name]
    if elen==0: return pre
    ap=VPK if arch==0x7fff else os.path.join(CSGO,"pak01_%03d.vpk"%arch)
    with open(ap,'rb') as f:
        f.seek(eoff); return pre+f.read(elen)

def lz4_block(src, dst_size):
    dst=bytearray(dst_size); s=0; d=0; n=len(src)
    while s<n:
        tok=src[s]; s+=1
        lit=tok>>4
        if lit==15:
            while True:
                b=src[s]; s+=1; lit+=b
                if b!=255: break
        if lit:
            dst[d:d+lit]=src[s:s+lit]; s+=lit; d+=lit
        if s>=n: break
        off=src[s]|(src[s+1]<<8); s+=2
        ml=(tok&15)+4
        if (tok&15)==15:
            while True:
                b=src[s]; s+=1; ml+=b
                if b!=255: break
        p=d-off
        if off>=ml:
            dst[d:d+ml]=dst[p:p+ml]; d+=ml
        else:
            for i in range(ml):
                dst[d]=dst[p+i]; d+=1
    return bytes(dst[:d])

def decode_vtex(raw):
    fsize,hver,rver,boff,bcount=struct.unpack_from('<IHHII',raw,0)
    blocks={}
    for i in range(bcount):
        p=8+boff+i*12
        t=raw[p:p+4].decode('ascii','replace')
        off,sz=struct.unpack_from('<II',raw,p+4)
        blocks[t]=(p+4+off,sz)
    do,ds=blocks['DATA']
    w,h,dep=struct.unpack_from('<HHH',raw,do+20)
    ifmt,nmip=struct.unpack_from('<BB',raw,do+26)
    xoff,xcount=struct.unpack_from('<II',raw,do+32)
    if ifmt!=28: return None,'format %d desteklenmiyor'%ifmt
    comp=None; eb=do+32+xoff
    for i in range(xcount):
        p=eb+i*12
        xt,xo,xs=struct.unpack_from('<III',raw,p)
        if xt==4:
            dp=p+4+xo
            a,b,cnt=struct.unpack_from('<III',raw,dp)
            comp=list(struct.unpack_from('<%dI'%cnt,raw,dp+12))
    tail=do+ds
    need=w*h*4
    if comp:
        data=lz4_block(raw[tail:tail+comp[0]], need)
    else:
        data=raw[tail:tail+need]
    if len(data)<need: return None,'veri eksik %d/%d'%(len(data),need)
    return Image.frombytes('RGBA',(w,h),data[:need],'raw','BGRA'), None

def overview(idx, m):
    raw=read(idx,"resource/overviews/%s.txt"%m)
    if not raw: return None
    t=raw.decode('utf-8','replace')
    def key(k, where=None):
        mm=re.search(r'"%s"\s+"([-0-9.]+)"'%k, where if where is not None else t, re.I)
        return float(mm.group(1)) if mm else None
    px,py,sc=key('pos_x'),key('pos_y'),key('scale')
    if None in (px,py,sc): return None
    out={'posX':px,'posY':py,'scale':sc}

    # Cok katli haritalar (nuke, vertigo, train) iki radar gorseli kullaniyor.
    # "verticalsections" icindeki "lower" bolumunun AltitudeMax'i esik: oyuncu
    # bunun altindaysa alt kat gorseli gosterilir. Tek sayi yeter, aralik degil
    # -- ust bolumun AltitudeMin'i zaten ayni degere dayaniyor.
    at = t.lower().find('"verticalsections"')
    if at != -1:
        i = t.find('{', at)
        depth, end = 0, len(t)
        for j in range(i, len(t)):
            if t[j] == '{': depth += 1
            elif t[j] == '}':
                depth -= 1
                if depth == 0: end = j; break
        block = t[i:end]
        lo = block.lower().find('"lower"')
        if lo != -1:
            li = block.find('{', lo)
            d2, le = 0, len(block)
            for j in range(li, len(block)):
                if block[j] == '{': d2 += 1
                elif block[j] == '}':
                    d2 -= 1
                    if d2 == 0: le = j; break
            thr = key('AltitudeMax', block[li:le])
            if thr is not None:
                out['lowerBelowZ'] = thr
    return out

os.makedirs(OUT,exist_ok=True)
idx=index()
maps=sorted({k.split('/')[-1].replace('_radar_psd.vtex_c','')
             for k in idx if k.startswith('panorama/images/overheadmaps/')
             and k.endswith('_radar_psd.vtex_c')})
meta={}
for m in maps:
    if m.startswith('workshop'): continue
    raw=read(idx,"panorama/images/overheadmaps/%s_radar_psd.vtex_c"%m)
    img,err=decode_vtex(raw)
    ov=overview(idx, m.replace('_lower',''))
    if img is None:
        print(f"  {m:<26} ATLANDI ({err})"); continue
    img.save(os.path.join(OUT,m+".png"),optimize=True)
    sz=os.path.getsize(os.path.join(OUT,m+".png"))
    if ov: meta[m]=ov
    print(f"  {m:<26} {img.size[0]}x{img.size[1]}  {sz//1024:>4} KB  overview={'var' if ov else 'YOK'}")

json.dump(meta,open(os.path.join(OUT,"overviews.json"),'w'),indent=1,sort_keys=True)
print(f"\n{len(meta)} harita metadata + PNG -> {OUT}")
