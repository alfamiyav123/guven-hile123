# Web radar — kurulum

Üç parça var. Hiçbiri senin PC'nde port açmaz.

```
CS2 + DLL ──> paylaşımlı bellek ──> radar-host.exe ──POST──> VDS ──> tarayıcı
   (PC)                                (PC)                  (sunucu)  (izleyici)
```

İzleyiciler sadece VDS'i görür. Senin IP'n hiçbir yerde geçmez, çünkü bağlantıyı
**senin makinen dışarı doğru** kuruyor.

---

## 1. VDS tarafı

Node.js gerekiyor (18+). Başka bir şey yok — `npm install` yok, bağımlılık yok.

```bash
# server.js dosyasını VDS'e kopyala
FEED_TOKEN=uzun-bir-parola node server.js
```

Varsayılan port 8080. Değiştirmek için `PORT=9000`.

Sunucunun güvenlik duvarında **o portu açman gerekiyor** — orası sunucu, işi bu.
Açılması gereken tek port bu, ve senin PC'nde değil.

**İzleyiciye de parola sormak istersen:**

```bash
FEED_TOKEN=besleme-parolasi VIEW_TOKEN=izleyici-parolasi node server.js
```

O zaman link `http://vds-adresin:8080/?t=izleyici-parolasi` olur. Link yayılırsa
`VIEW_TOKEN`'ı değiştir, eski link ölür.

### HTTPS istersen

`server.js` düz HTTP konuşuyor. TLS için önüne nginx ya da Caddy koy:

```
radar.senindomainin.com {
    reverse_proxy localhost:8080
}
```

Sonra `radar-host.ini` içinde `https=1` ve `port=443` yap.

---

## 2. PC tarafı

`radar-host.exe` ile `radar-host.ini` aynı klasörde dursun. İlk çalıştırmada ini
kendini oluşturur:

```ini
host=vds-ip-adresin
port=8080
https=0
token=uzun-bir-parola      ; VDS'teki FEED_TOKEN ile AYNI olmalı
interval_ms=100
```

`token` iki tarafta aynı değilse sunucu `403` döner ve veri geçmez.

---

## 3. Sıra

1. VDS'te `node server.js` — çalışır durumda bırak
2. CS2'yi aç, DLL'i enjekte et
3. Menüde `misc → web radar` **aç**
4. `radar-host.exe` çalıştır

Konsolda görmen gerekenler:

| Nerede | Satır | Anlamı |
|---|---|---|
| Oyun konsolu | `[radar] telemetri acildi (...)` | DLL belleğe yazıyor |
| radar-host | `DLL'e baglanildi` | Bellek okunuyor |
| radar-host | `de_dust2 \| 10 oyuncu \| 431 gonderim` | Veri akıyor |

Sonra `http://vds-adresin:8080` — radar canlı.

---

## Sorun giderme

**`DLL bekleniyor...`** — `misc → web radar` kapalı, ya da DLL enjekte değil.

**`Sunucuya ulasilamiyor`** — VDS'te `node server.js` çalışmıyor, ya da güvenlik
duvarı portu kapalı. `host` ve `port` ini'de doğru mu bak.

**`403 bad token`** — `radar-host.ini` içindeki `token` ile VDS'teki `FEED_TOKEN`
farklı.

**Sayfa açılıyor ama `harita bekleniyor`** — harita adı boş geliyor demektir.
`s_map_name` yalnızca harita yüklenirken (`level_initialization` hook'u) doluyor,
yani **maç sürerken enjekte edersen boş kalır**. Doğru sıra: CS2'yi aç →
ana menüdeyken enjekte et → sonra haritaya gir.

**Sayfa açılıyor ama `... için harita verisi yok`** — o haritanın overview
değerleri yok. `maps/overviews.json` VPK'dan üretiliyor; yeniden üret:

```
python araclar/radar_png.py
```

Elle eklemek istersen üç sayı yeterli, oyun konsolunda haritaya girince çıkıyor:

```
[radar] de_dust2: pos -2476,3239 scale 4.40 gorsel=var
```

**`Surum uyusmuyor`** — DLL ile `radar-host.exe` farklı sürümden. İkisini de
aynı anda yeniden derle.

---

## Şu an ne var, ne yok

| Var | Yok |
|---|---|
| Oyuncu konumu, takım, can, **bakış konisi** | Duman / molotov alanları |
| Oyuncu adları + tıklanabilir **Steam profili** | Atılmış silahlar |
| **Aktif silah** (isimle) | Skor / round bilgisi |
| **Bomba**: konum, taşıyan, ekili, geri sayım, defuse | |
| **Harita arka planı** (18 harita) | |
| **Dikey katman** — nuke / vertigo / train alt katı | |
| Canlı akış (SSE), otomatik yeniden bağlanma | |
| Token ile erişim, ölü/canlı ayrımı | |

Oyuncu satırına tıklayınca Steam profili yeni sekmede açılır.

**Dikey katman** otomatik: çok katlı haritalarda referans önce yerel oyuncunun
yüksekliği, o yoksa yaşayanların **ortancası** — ortalama değil, çünkü asansör
boşluğundaki tek bir oyuncu bütün haritayı alt kata çevirebilirdi. Alt kattayken
sol üstte "alt kat" yazar.

Bomba geri sayımı kısaldıkça haritadaki halka daha hızlı atar; 10 saniyenin
altında üstteki sayaç kırmızıya döner.

---

## Harita görselleri

`maps/` klasöründeki PNG'ler kurulu CS2'nin VPK'sından üretildi:

```
python araclar/radar_png.py
```

CS2 güncellenip radar görselleri değişirse ya da yeni harita gelirse bu komutu
tekrar çalıştır. Script `pak01_dir.vpk`'yı okuyup
`panorama/images/overheadmaps/*_radar_psd.vtex_c` dokularını PNG'ye çeviriyor ve
`resource/overviews/*.txt` içinden `pos_x`/`pos_y`/`scale` değerlerini
`maps/overviews.json`'a yazıyor.

Dokular 1024x1024 BGRA8888 ve **LZ4 blok sıkıştırılmış**; `lz4` paketi gerekmiyor,
açma script'in içinde. Üç eski harita (`ar_shoots`, `cs_italy`) DXT5 formatında,
şimdilik atlanıyor — o haritalarda ızgara çizilir, oyuncular yine doğru yerde.

Sayfa görseli bulamazsa sessizce ızgaraya düşer; radar çalışmaya devam eder.
