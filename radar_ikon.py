# CS2 VPK -> web radar icin silah/ekipman SVG ikonlari.
#
# CS2 ikonlari .vsvg_c olarak tutuyor: Source 2 kaynak sarmalayicisi, icinde
# duz SVG metni duruyor. Cikarma yontemi projenin kendi icons.cpp'sindeki
# decompile_vsvg ile ayni -- DATA blogunda <svg ... </svg> araligini almak.
#
# SVG secildi cunku tarayici onlari dogrudan ciziyor: rasterlemek, boyut secmek
# ya da renk gomulemek gerekmiyor; ikon CSS ile renklendirilebiliyor.

import struct, os, sys

CSGO = r"C:\Program Files (x86)\Steam\steamapps\common\Counter-Strike Global Offensive\game\csgo"
VPK  = os.path.join(CSGO, "pak01_dir.vpk")
OUT  = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "icons")

SRC = "panorama/images/icons/equipment/"

def cstr(b, o):
    e = b.index(b'\0', o)
    return b[o:e].decode('utf-8', 'replace'), e + 1

def index():
    data = open(VPK, 'rb').read()
    sig, ver, tree = struct.unpack_from('<III', data, 0)
    o = 16 if ver == 1 else 28
    end, out = o + tree, {}
    while o < end:
        ext, o = cstr(data, o)
        if not ext: break
        while True:
            path, o = cstr(data, o)
            if not path: break
            while True:
                name, o = cstr(data, o)
                if not name: break
                crc, pre, arch, eoff, elen = struct.unpack_from('<IHHII', data, o); o += 16
                o += 2
                pd = data[o:o+pre]; o += pre
                out[(path + '/' if path != ' ' else '') + name + '.' + ext] = (arch, eoff, elen, pd)
    return out

def read(idx, name):
    if name not in idx: return None
    arch, eoff, elen, pre = idx[name]
    if elen == 0: return pre
    ap = VPK if arch == 0x7fff else os.path.join(CSGO, "pak01_%03d.vpk" % arch)
    with open(ap, 'rb') as f:
        f.seek(eoff)
        return pre + f.read(elen)

def decompile_vsvg(raw):
    # Blok tablosunu gezip DATA'yi bulmak yerine dogrudan SVG metnini ariyoruz.
    # Sonuc ayni, ve blok duzeni degisse bile calisiyor.
    at = raw.find(b'<svg')
    if at == -1: return None
    end = raw.rfind(b'</svg>')
    if end == -1 or end < at: return None
    return raw[at:end + 6]

# item tanim indeksi -> ikon dosya adi. Sayfadaki WEP tablosuyla ayni indeksler.
DEFS = {
    1:'deagle', 2:'elite', 3:'fiveseven', 4:'glock', 7:'ak47', 8:'aug', 9:'awp',
    10:'famas', 11:'g3sg1', 13:'galilar', 14:'m249', 16:'m4a1', 17:'mac10',
    19:'p90', 23:'mp5sd', 24:'ump45', 25:'xm1014', 26:'bizon', 27:'mag7',
    28:'negev', 29:'sawedoff', 30:'tec9', 31:'taser', 32:'hkp2000', 33:'mp7',
    34:'mp9', 35:'nova', 36:'p250', 38:'scar20', 39:'sg556', 40:'ssg08',
    41:'knifegg', 42:'knife', 43:'flashbang', 44:'hegrenade', 45:'smokegrenade',
    46:'molotov', 47:'decoy', 48:'incgrenade', 49:'c4', 59:'knife_t',
    60:'m4a1_silencer', 61:'usp_silencer', 63:'cz75a', 64:'revolver',
    500:'bayonet', 503:'knife_css', 505:'knife_flip', 506:'knife_gut',
    507:'knife_karambit', 508:'knife_m9_bayonet', 509:'knife_tactical',
    512:'knife_falchion', 514:'knife_survival_bowie', 515:'knife_butterfly',
    516:'knife_push', 517:'knife_cord', 518:'knife_canis', 519:'knife_ursus',
    520:'knife_gypsy_jackknife', 521:'knife_outdoor', 522:'knife_stiletto',
    523:'knife_widowmaker', 525:'knife_skeleton', 526:'knife_kukri',
}

# Silah disi ama radarda ise yarayanlar: rozetlerde kullaniliyor.
EXTRA = ['defuser', 'helmet', 'armor', 'kevlar', 'planted_c4', 'healthshot']

def main():
    os.makedirs(OUT, exist_ok=True)
    idx = index()

    want = sorted(set(DEFS.values()) | set(EXTRA))
    ok, missing, failed = 0, [], []

    for name in want:
        raw = read(idx, SRC + name + ".vsvg_c")
        if raw is None:
            missing.append(name); continue
        svg = decompile_vsvg(raw)
        if not svg:
            failed.append(name); continue
        open(os.path.join(OUT, name + ".svg"), 'wb').write(svg)
        ok += 1

    print("%d ikon -> %s" % (ok, OUT))
    if missing: print("  VPK'da yok :", ", ".join(missing))
    if failed:  print("  cozulemedi :", ", ".join(failed))

    # Sayfanin indeks -> dosya adi eslemesi. Elle iki yerde tutmak yerine
    # buradan uretiliyor, boylece ikisi ayrisamiyor.
    import json
    path = os.path.join(OUT, "weapons.json")
    json.dump({str(k): v for k, v in sorted(DEFS.items())},
              open(path, 'w'), indent=1)
    print("  esleme     : weapons.json (%d silah)" % len(DEFS))

if __name__ == '__main__':
    main()
