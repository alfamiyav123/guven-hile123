"""
Her surum klasoru icin OKU.txt uretir.

Icerik tier.hpp'deki dagilimla ayni kaynaktan gelmiyor -- burada elle
yaziliyor. Ikisi ayrilirsa dogru olan tier.hpp'dir; bu dosya musteriye ne
anlatildigini tutar.
"""

import io
import os

# Masaustunden turetiliyor. Sabit yol yazmak dosyayi bu makineye baglar ve
# icinde kullanici adini tasir; bu script paylasilan surumleri uretiyor.
DAGITIM = os.environ.get(
    "YTPAVLOV_DAGITIM",
    os.path.join(os.path.expanduser("~"), "Desktop", "paylasim_surum"))

SURUMLER = [
    dict(klasor="beles",  ad="BEDAVA",   fiyat=None, dll="ytpavlov_free.dll", inj="ytpavlov_free_injector.exe"),
    dict(klasor="booster", ad="BOOSTER", fiyat="Discord sunucusunu boostla", dll="ytpavlov_booster.dll", inj="ytpavlov_booster_injector.exe"),
    dict(klasor="katil1", ad="KATIL 1",  fiyat="25 TL",   dll="ytpavlov_k1.dll", inj="ytpavlov_k1_injector.exe"),
    dict(klasor="katil2", ad="KATIL 2",  fiyat="50 TL",   dll="ytpavlov_k2.dll", inj="ytpavlov_k2_injector.exe"),
    dict(klasor="katil3", ad="KATIL 3",  fiyat="75 TL",   dll="ytpavlov_k3.dll", inj="ytpavlov_k3_injector.exe"),
    dict(klasor="katil4", ad="KATIL 4",  fiyat="100 TL",  dll="ytpavlov_k4.dll", inj="ytpavlov_k4_injector.exe"),
    dict(klasor="katil5", ad="KATIL 5",  fiyat="500 TL",  dll="ytpavlov_k5.dll", inj="ytpavlov_k5_injector.exe"),
    dict(klasor="katil6", ad="KATIL 6",  fiyat="1600 TL", dll="ytpavlov.dll",    inj="ytpavlov_injector.exe"),
]

# Booster ve Katil 1 ayni ortak rahatliklari farkli yollardan alir. Katil
# surumlerini Booster'in alt seviyesiymis gibi yazmamak icin ortak liste iki
# profile ayri ayri eklenir.
ORTAK_UYELIK = ["Oyuncu ismi (ESP)",
                "Can bari (ESP)",
                "Clantag acilip kapatilabilir",
                "Ayarlanabilir chat spammer"]

# Her kademede EKLENEN ozellikler (bir onceki ucretli kademeye gore)
EKLENEN = {
    "beles":  ["Iskelet ESP (dusman kemik cizgileri)",
               "Bunnyhop + airstrafe",
               "Karambit | Doppler bicak (sabit, secilemez)"],
    "booster": ORTAK_UYELIK +
               ["Chat spammer ilk acilista 'ytpavlov booster' metniyle acik"],
    "katil1": ORTAK_UYELIK +
              ["ESP kutusu (bounding box)",
               "Mermi bari"],
    "katil2": ["Glow (oyuncu parlamasi, renk ayarli)",
               "Item ESP (yerdeki silahlar, bomba)"],
    "katil3": ["ESP'nin tamami: silah adi, info flags, ok gostergeleri",
               "Hareket takiminin tamami: jumpbug, edgebug, edgejump,",
               "  fastladder, slowwalk"],
    "katil4": ["LEGITBOT: aimbot (fov, smooth, hitbox), recoil control,",
               "  triggerbot, autowall",
               "Skin changer serbest: silah + bicak secimi",
               "Paneller: bomba, C4 ESP, spectator listesi, oturum istatistikleri"],
    "katil5": ["CHAMS (tum katmanlar: primary, secondary, overlay,",
               "  ragdoll, backtrack, onshot)",
               "RAGEBOT: backtrack, extrapolation, hitchance, min damage,",
               "  multipoint, hitbox secici, SILENT, no spread, trigger only",
               "Eldiven + agent changer",
               "World / atmosfer: skybox, isiklandirma, sis, hava durumu",
               "Config kaydet / yukle / paylas (share kodu)"],
    "katil6": ["Anti-aim, double tap, duck peek, quick peek",
               "Zeusbot, knifebot, auto revolver",
               "Tema sistemi, tasinabilir paneller",
               "ZORUNLULUKLAR KALKTI: clantag, watermark ve chat",
               "  reklami istege bagli"],
}

SIRA = ["beles", "booster", "katil1", "katil2", "katil3", "katil4", "katil5", "katil6"]


def govde(s):
    k = s["klasor"]
    idx = SIRA.index(k)

    if k == "beles":
        katmanlar = ["beles"]
    elif k == "booster":
        katmanlar = ["beles", "booster"]
    else:
        katil_no = int(k.replace("katil", ""))
        katmanlar = ["beles"] + [f"katil{i}" for i in range(1, katil_no + 1)]

    satirlar = []
    satirlar.append("========================================")
    satirlar.append("  YTPAVLOV - " + s["ad"])
    if s["fiyat"]:
        satirlar.append("  " + s["fiyat"])
    satirlar.append("========================================")
    satirlar.append("")
    satirlar.append("  discord.gg/ytpavlov")
    satirlar.append("  ytpavlov.com")
    satirlar.append("")
    satirlar.append("")
    satirlar.append("NASIL KULLANILIR")
    satirlar.append("----------------")
    satirlar.append("1. Steam grubuna katil (ZORUNLU):")
    satirlar.append("   steamcommunity.com/groups/ytpavlov")
    satirlar.append("2. CS2'yi ac ve bir maca gir")
    satirlar.append("3. " + s["inj"] + " calistir")
    satirlar.append("4. Menu icin INSERT tusuna bas")
    satirlar.append("")
    satirlar.append("Grupta degilsen menu ACILMAZ ve hicbir ozellik calismaz.")
    satirlar.append("Gruba katildiktan ~5 saniye sonra kendiliginden acilir,")
    satirlar.append("yeniden inject etmene gerek yok.")
    satirlar.append("")
    satirlar.append("")
    satirlar.append("BU SURUMDE NE VAR")
    satirlar.append("-----------------")
    for onceki in katmanlar:
        profil = next(x for x in SURUMLER if x["klasor"] == onceki)
        if onceki == "beles":
            satirlar.append("  [bedava]")
        else:
            satirlar.append("")
            satirlar.append("  [" + profil["ad"].lower() + "]")
        for oz in EKLENEN[onceki]:
            # Iki bosluk ile baslayan girdiler bir onceki maddenin devami,
            # kendi tiresini almamali.
            satirlar.append("      " + oz.strip() if oz.startswith("  ")
                            else "    - " + oz)
    satirlar.append("")

    if idx < len(SIRA) - 1:
        satirlar.append("")
        satirlar.append("UST SURUMDE NE VAR")
        satirlar.append("------------------")
        ust = SIRA[idx + 1]
        ust_ad = SURUMLER[idx + 1]["ad"]
        ust_fiyat = SURUMLER[idx + 1]["fiyat"]
        satirlar.append("  " + ust_ad + " (" + (ust_fiyat or "-") + "):")
        for oz in EKLENEN[ust]:
            satirlar.append("      " + oz.strip() if oz.startswith("  ")
                            else "    - " + oz)
        satirlar.append("")
        satirlar.append("  Yukseltmek icin Discord'a yaz.")
        satirlar.append("")

    if idx < len(SIRA) - 1:
        satirlar.append("")
        satirlar.append("KALDIRILAMAYAN SEYLER")
        satirlar.append("---------------------")
        if k == "beles":
            satirlar.append("Bu surumde sunlar kapatilamaz:")
            satirlar.append("  - Clantag (discord.gg/ytpavlov)")
        else:
            satirlar.append("Clantag istege baglidir. Zorunlu kalanlar:")
        satirlar.append("  - Sag ust kosedeki watermark")
        satirlar.append("  - Her round basinda bir kez chat'e site adresi")
        satirlar.append("")
        satirlar.append("Watermark sadece KATIL 6'da istege baglidir;")
        satirlar.append("zorunlu round reklami da sadece KATIL 6'da kalkar.")
        satirlar.append("")

    satirlar.append("")
    satirlar.append("DOSYALAR")
    satirlar.append("--------")
    satirlar.append("  " + s["dll"])
    satirlar.append("  " + s["inj"])
    satirlar.append("")
    satirlar.append("Injector SADECE kendi dll'ini arar. Baska surumun")
    satirlar.append("dosyalariyla karistirma, calismaz.")
    satirlar.append("")
    satirlar.append("")
    satirlar.append("ANTIVIRUS")
    satirlar.append("---------")
    satirlar.append("Windows Defender bu dosyalari silebilir. Klasoru istisnaya ekle:")
    satirlar.append("  Windows Guvenligi -> Virus ve tehdit korumasi ->")
    satirlar.append("  Ayarlari yonet -> Dislamalar -> Disleme ekle -> Klasor")
    satirlar.append("")
    satirlar.append("")
    satirlar.append("UYARI / SORUMLULUK")
    satirlar.append("------------------")
    satirlar.append("- VAC korumali sunucularda kullanildiginda HESABIN BANLANABILIR.")
    satirlar.append("  Risk tamamen sana aittir.")
    satirlar.append("- Yazilim 'oldugu gibi' sunulur, hicbir garanti verilmez.")
    satirlar.append("- Hesap kaybi, ban ya da baska zararlardan gelistirici")
    satirlar.append("  sorumlu tutulamaz.")
    satirlar.append("- Kullanmakla bu sartlari kabul etmis sayilirsin.")
    satirlar.append("")

    if idx == 0:
        satirlar.append("")
        satirlar.append("DAGITIM")
        satirlar.append("-------")
        satirlar.append("- Bedava surumu serbestce paylasabilirsin.")
        satirlar.append("- Satmak, baska isimle dagitmak ya da icerigini")
        satirlar.append("  degistirip yaymak yasaktir.")
        satirlar.append("")
    else:
        satirlar.append("")
        satirlar.append("DAGITIM")
        satirlar.append("-------")
        satirlar.append("Bu surum SANA ozeldir. Paylasmak, satmak ya da")
        satirlar.append("baskasina vermek yasaktir. Tespit edilirse erisimin")
        satirlar.append("kalici olarak kapatilir.")
        satirlar.append("")

    satirlar.append("")
    satirlar.append("========================================")
    satirlar.append("  discord.gg/ytpavlov  |  ytpavlov.com")
    satirlar.append("========================================")
    satirlar.append("")

    return "\r\n".join(satirlar)


if __name__ == "__main__":
    yazilan = 0
    for s in SURUMLER:
        klasor = os.path.join(DAGITIM, s["klasor"])
        if not os.path.isdir(klasor):
            print(f"  atlandi (klasor yok): {s['klasor']}")
            continue

        yol = os.path.join(klasor, "OKU.txt")
        io.open(yol, "w", encoding="utf-8", newline="").write(govde(s))
        print(f"  yazildi: {s['klasor']}\\OKU.txt")
        yazilan += 1

    print(f"\n{yazilan} dosya yazildi.")
