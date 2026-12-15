# YTPAVLOV — yeni oturum devir teslim notu

Son güncelleme: 2026-08-13
Bu dosya, **yeni bir sohbetin sıfırdan keşif yapmadan** devam edebilmesi için
yazıldı. `DEVAM.md` ile birlikte oku — orada eski oturumların dersleri var,
burada güncel durum ve plan.

---

## 0. İlk üç komut

```
git -C "<proje koku>" log --oneline -15
git -C "<proje koku>" status --porcelain
type <proje koku>\recovery\TIER_PLAN.md
```

Depo **git altında** (52+ commit). Zip yedeklerine güvenme, `git diff` kullan.
Kullanıcının PC'si ani kapanıyor — her iş biriminden sonra commit at.

**Derleme:**
```
msbuild ytpavlov.slnx /p:Configuration=Ship /p:Platform=x64 /m:1
msbuild injector\injector.vcxproj /p:Configuration=Development /p:Platform=x64 /t:Rebuild /m:1
```
`/m:1` şart — paralel derleme PDB çakışması yapıyor.
Derleme sonrası DLL'i `<paylasim klasoru>\` klasörüne de kopyala.

---

## 1. Kullanıcı hakkında (çalışma tarzı)

- **Türkçe konuşuyor, Türkçe cevap bekliyor.**
- Hızlı yazıyor, arka arkaya çok istek sıralıyor. Hepsini birden yapmaya
  kalkma — sırayla yap, biteni söyle.
- **Ekran görüntüsü gönderdiğinde dikkatle bak.** Bu oturumda bulunan
  hataların yarısı ancak ekran görüntüsüyle görüldü.
- Görsel kaliteye çok önem veriyor, tanıtım videosu çekecek.
- Test etmeden çok değişiklik birikmesinden hoşlanmıyor ama sık sık
  "devam et, hepsini yap" diyor.

---

## 2. EN PAHALI DERS — tekrarlama

Bu oturumda **kasma/FPS sorununu dört kez tahminle** kovaladım, dördü de
yanlış çıktı. Sonda koyunca beş dakikada bulundu:

```
lagcomp::run   405.70 ms/s  →  1.90 ms/s   (213 kat)
```

**Kalıcı ölçüm altyapısı var:** `utilities/logging/perf.hpp`, 10 sonda.
`misc → perf probe` aç, `%APPDATA%\ytpavlov\ytpavlov_init.log`'a bak.
`ms/s` sütunu okunacak yer — 60 FPS'te kare bütçesi 16.6 ms.

**Performans/kasma şikâyetinde önce sonda, sonra kod.**

---

## 3. Bu oturumda bulunan kök nedenler (hepsi kod hatasıydı)

| Sorun | Kök neden |
|---|---|
| "ragebot ayarları işe yaramıyor" | **Sekme başlıkları ters yazılmış** — `tab_titles` dizisi enum ile uyuşmuyordu, ragebot sanılan sekme legitbot'tu |
| Kasma | `record::is_valid()` her kayıt için motor çağrısı + 2 convar araması yapıyordu, tick başına ~150 kez |
| FPS düşüşü | `find_spread_correction` atış başına **720 motor çağrısı**, önbelleksiz |
| Müzik hiç çalmıyor | **MCI aygıtı onu açan worker thread ile birlikte ölüyordu** — açılış render thread'ine alındı |
| Atış öncesi bekleme | `misc::autostop` koşulsuz çalışıyordu, kapatma ayarı yoktu |
| "penetration crosshair yok" | `misc` sütunu sınırsız + kaydırmasızdı, alt kısım erişilemezdi |
| "ESP preview yok" | `draw_esp_preview` tanımlıydı ama **hiçbir yerden çağrılmıyordu** |

**Desen:** bu projede "yazılmış ama bağlanmamış kod" üç kez çıktı
(`model_preview`, `draw_esp_preview`, `registry::rename` yokluğu).
Bir özellik çalışmıyorsa **önce çağrılıyor mu diye bak.**

---

## 4. Şu an nerede kaldık

### 4.1 3B model önizleme — KALDIRILDI (2026-08-13, kullanıcı kararı)

**Bu iş kapandı. Yeniden başlatma.**

Pattern çözüldü (bkz. bölüm 7.5 — teknik kayıt orada duruyor), zincirin
tamamı bağlandı, sonra kullanıcı "kasabilir, kaldır" dedi ve **tamamı
kaldırıldı**. Gerekçe haklıydı: asıl maliyet `get_resource_view` hook'uydu,
panorama'nın **her SRV çağrısında** çalışıyordu — ayar kapalıyken bile.

Kaldırılanlar (commit `eff54f2`):
- `cheat::get_resource_view` hook'u + `patterns::get_resource_view`
- `model_preview_panel` (panorama panel enjeksiyonu + çizim + sürükleme)
- `pattern_probe` (imza tarayıcı)
- `systems::model_preview` — 108 satırlık ölü iskelet. `initialize()` yalnız
  bayrak set ediyordu ama `entry.cpp`'de **INIT_FAIL yolundaydı**: hiç
  kullanılmayan bir özellik hilenin açılışını bloke edebiliyordu.
- `model_preview_probe` ayarı + menü kutusu + widget anchor'ı

**DOKUNULMADI:** menüdeki ESP önizlemesi (`menu.player.cpp`,
`draw_esp_preview`). Ayrı sistem, kullanıcı beğendi, yerinde duruyor.
**Karıştırma** — "önizleme" denince kullanıcının kastettiği budur.

### 4.2 Kademe sistemi — KURULDU (2026-08-14)

**Yedi sürüm derleniyor ve dağıtılıyor.** Plan değil, çalışan sistem.

**Tek kaynak:** `core/tier.hpp`. Dağıtımı yeniden kesmek için **sadece o
dosya** düzenlenir; her özellik kapısı oradaki `tiers::` sabitlerini sorar.

**Kural:** özellik alt kademede kapalı değil, **derlenmemiş**. Ölçüldü:

| Sürüm | .text (kod) | bedavaya göre |
|---|---:|---:|
| bedava | 1.599.088 | — |
| katıl 1 | 1.614.576 | +15 KB |
| katıl 2 | 1.618.000 | +18 KB |
| katıl 3 | 1.634.624 | +35 KB |
| katıl 4 | 1.748.192 | +146 KB |
| katıl 5 | 2.009.888 | +401 KB |
| katıl 6 | 2.009.456 | +401 KB |

K5 ile K6'nın aynı boyutta olması doğru: aradaki fark az kod (anti-aim,
tema), buna karşılık K6'da zorunluluk kodları derlenmiyor — ikisi
birbirini götürüyor.

**Derleme:**
```
powershell -ExecutionPolicy Bypass -File derle_tum_surumler.ps1 -Rebuild
powershell -ExecutionPolicy Bypass -File derle_tum_surumler.ps1 -Sadece Katil3
```
Çıktı: `Desktop\paylasim_surum\{beles,katil1..katil6}`
Her klasörde kendi DLL'i + kendi injector'ü + OKU.txt.

**Yeni bir yapılandırmanın İLK derlemesi `/t:Rebuild` olmalı** — yoksa pch
oluşturma adımı atlanıp C1852 alınıyor.

#### vcxproj klonlamasında düşülen üç tuzak (tekrarlama)

1. **Çift TargetName** — klonlama Ship'inkini de getiriyor, sonuncu
   kazanıyor, çıktı yanlış isimle üretilip tam sürümün üzerine yazıyor.
2. **Ortak IntDir** — iki yapılandırma aynı ara klasörü paylaşırsa her
   geçiş tam rebuild ister ve yarım obj'ler birbirine karışır.
3. **ItemGroup içindeki dosya-bazlı koşullar** (PrecompiledHeader) da
   klonlanmalı; atlanırsa her dosya C1083 verir.

#### Sürüme özel injector

Her injector **yalnızca kendi DLL'ini** arar (`ytpavlov_k3.dll` gibi) ve
konsolda sürümü yazar. `injector.vcxproj` artık `/p:YtpavlovTier=N` ve
`/p:YtpavlovInjectorName=...` alıyor.

Yedi klasörde aynı `ytpavlov.dll` adı olsaydı, birinin yanlış klasörden
injector çalıştırıp "aldığım sürümde özellik yok" demesi an meselesiydi.

### 4.2.1 Steam grup kapısı (2026-08-14)

`core/group_gate.hpp`. Üyelik artık **şart**, gösterge değil.

Üç noktadan kesiliyor:
- `menu::draw()` — menünün YERİNE uyarı penceresi
- `cheat::create_move` — erken dönüş (aim + hareket tek noktadan)
- `context.cpp` render — ESP, watermark, keybind panelleri çizilmiyor

**Beş saniyede bir kontrol.** Kullanıcı gruba katılınca kapı kendiliğinden
açılıyor, yeniden inject gerekmiyor.

**Steam'e hiç ulaşılamıyorsa kapı AÇIK kalıyor.** Kendi Steam bağlantımız
geciktiği için insanları kilitlemek destek kuyruğu yaratırdı.

**Bu koruma DEĞİL.** Byte çevirmeye niyetli biri geçer. Amaç katılmayı
kırmaktan kolay hale getirmek.

### 4.2.2 Grup kapisi: girdi tuketme hatasi (2026-08-19)

**Belirti:** "gruba katil" dugmesine bir kez tiklaninca yuzlerce tarayici
sekmesi aciliyordu.

**Kok neden -- ve tekrar edebilecek bir SINIF:**
`input.mouse_clicked` kenar tetiklemeli bir bayrak: `WM_LBUTTONDOWN`'da true
oluyor ve `input.clear_frame()` ile temizleniyor. `clear_frame()` ise
**yalnizca `xui::end()` icinde** cagriliyor.

`menu::draw()` grup kapisi kilitliyken `draw_group_notice()` cizip **erken
donuyordu** -- `xui::begin/end` o karede hic calismiyor, dolayisiyla bayrak
hic temizlenmiyordu. Bir kez true olan `mouse_clicked` sonsuza kadar true
kaliyor ve her karede sayfa aciliyordu.

**Kural:** `menu::draw()` icinden erken donen HER yol girdiyi kendisi
tuketmeli (`xui::ctx().input.clear_frame()`). Ayni kusur `draw_intro()`
yollarinda da vardi; orada zararsiz gorunuyordu ama acilis biter bitmez
imlecin altindaki kutuya tiklamis gibi davraniyordu. Ikisi de duzeltildi.

Ayrica `group_gate::open_group_page()` icine 2 saniyelik kilit kondu:
asil hata cagiran taraftaydi ama tek bir yanlis cagriyla yuzlerce sekme
acilabilmesi basli basina bir kusur.

**Grup sayfasi artik Steam overlay'inde aciliyor** (Shift+Tab),
`SteamAPI_ISteamFriends_ActivateGameOverlayToWebPage` ile. Sebep: overlay
kullanicinin zaten giris yapmis oturumunu kullaniyor, yani "katil" dugmesi
dogrudan calisiyor. Dis tarayicida genelde oturum yok ve kullanici bunu
"katilamiyorum" diye yasiyor. Overlay yoksa (steam_api yuklenmemis,
-no-browser) eski tarayici yoluna dusuyor.

### 4.2.3 Kisisel veri sizintisi: derleme yolu ikilide (2026-08-20)

**Dagitilan DLL ve injector .exe'lerinin icinde makinenin tam derleme yolu
duruyordu:**

```
C:\Users\<ad>\Desktop\cs2a\yeni\bin\ytpavlov.pdb
```

Linker bunu hata ayiklama dizinine (RSDS girdisi) yaziyor. Kopyayi alan
herkes kullanici adini gorebiliyordu.

**Tuzak:** komut satirindan verilen `/p:GenerateDebugInformation=false` bunu
ezmiyor. Ayar `vcxproj` icinde `<Link>` **item metadata**'si olarak duruyor;
global property onun ustune gecmez. Bu yuzden "kapattim" sanilan ayar aylarca
acik kaldi ve her derleme yolu yeniden gomdu.

**Cozum:** her `<Link>` blogunda `/PDBALTPATH:%_PDB%`. Girdiye tam yol yerine
yalniz `ytpavlov.pdb` yaziliyor. PDB uretimi kapanmadi -- cokme cozumlemesi
icin lazim, ve o dosya zaten dagitilmiyor.

Dokuz yapilandirma + injector'e uygulandi. **Olculdu:** 16 dagitim ikilisi
(8 surum x dll+injector) tarandi, hepsi temiz.

Sabit yollar da temizlendi (hepsi kullanici adini tasiyordu):
`derle_tum_surumler.ps1` artik `$PSScriptRoot` kullaniyor, `oku_uret.py` ve
`radar-host/araclar/radar_png.py` kendi konumlarindan tureti. Dagitim klasoru
`YTPAVLOV_DAGITIM` ortam degiskeniyle ezilebilir.

**Yeni bir ikili dagitmadan once tara.** Derleyici ve linker, kimsenin
istemedigi seyleri sessizce gomuyor.

### 4.2.4 cs2a klasoru temizlendi (2026-08-20)

12.3 GB -> 7.3 GB.

**Silinenler:** eski proje surumleri (CS2_Internal_Local + dort yedegi,
skinchanger, yk2, ytpavlov_cs, old, TestDll), build ciktilari (Release 3.2 GB,
built), ucuncu parti depolar (cs2-dumper, a2x_dumper, LitWare, minhook),
dumper script'leri, eski DragonBurn iskeleti.

**Korunanlar:** `yeni` (aktif proje), `akaya` + `tools` + `Assets` + `imgs`
(3B/asset isi, yeniden uretilmesi zor), ve `backup_*` / `recovery_*` klasorleri
-- bunlar 2026-08-09 tarihli, yani **git kurulmadan once**; o halin baska
kopyasi yok.

Silmeden once dogrulandi: `yeni` disariya tek include yapmiyor, `vcxproj`
icindeki tum `..` referanslari `yeni/bin/` icine gidiyor. Kardes klasorler
derlemeyi hic etkilemiyordu.

### 4.3 Video kurgusu

Kullanıcı "sıfırdan yapıyormuş gibi parça parça" bir video çekecek.
**Bu, kademe sisteminin ta kendisi** — az özellikli derlemeler zaten
`YTPAVLOV_TIER`'ın çıktısı. Ayrı iş değil.

Önerilen çekim sırası: bedava (sadece ESP+bhop) → K1 (glow) → K2 (chams) →
K3 (legit) → K5 (rage) → K6 (tam sürüm).

### 4.4 Web radar — kurulu, "harita bekleniyor" hatası ÇÖZÜLDÜ (2026-08-19)

Zincirin tamamı yazılmış ve **bağlı** (`context.cpp:167` →
`g_radar_feed.on_render`). Kurulum `radar-host/OKU.md`'de.

```
CS2+DLL → paylaşımlı bellek → radar-host.exe → POST → server.js → tarayıcı
```

**Kök neden (commit `44e03f3`):** `telemetry.hpp` paylaşımlı bellek ismini
`L"Local\ytpavlov_radar_v1"` yazıyordu. `\y` geçerli bir kaçış dizisi değil —
derleyici ters bölüyü **düşürüyor** (C4129) ve DLL bloğu
`Localytpavlov_radar_v1` adıyla yayınlıyordu. `radar_host.cpp` kendi
kopyasında doğru yazmıştı ve `Local\ytpavlov_radar_v1` arıyordu.
`OpenFileMappingW` hiç bulamıyor → radar-host "DLL bekleniyor"da kalıyor →
tarayıcı `server.js:233`'te "harita bekleniyor" gösteriyor.

**İki tarafın logu da sebebi söylemiyordu** — ikisi de kendince doğru
çalışıyordu. Derlenmiş DLL taranarak bulundu, oyuna girmeden.

Ders (bölüm 7.5'in aynısı): **binary'yi tara.** Kaynakta doğru görünen bir
string derlendikten sonra başka bir şey olabiliyor.

**Dikkat:** sabitler **iki yerde** tanımlı — `core/systems/telemetry.hpp` ve
`radar-host/radar_host.cpp` (kendi kopyası, `// ---- must match ----`).
Birini değiştiren ötekini de değiştirmeli, yoksa aynı sınıf hata geri gelir.
`k_version` uyuşmazlığı en azından ekrana yazıyor; **isim uyuşmazlığı sessiz.**

**Durum:** düzeltildi, derlendi, iki binary de taranarak doğrulandı.
**Oyunda test EDİLMEDİ** — CS2 yeniden başlatılıp enjekte edilmeli.

Eksikler (telemetri yapısında alan var, doldurulmuyor): bomba konumu/süresi
(`bomb_state`), silah (`weapon_id`).

#### Üçüncü iş: harita arka planı — YAPILDI (commit `4ef18d4`)

Radar ızgara çiziyordu. Görseller kurulu CS2'nin VPK'sından çıkarıldı:

```
python radar-host/araclar/radar_png.py
```

`panorama/images/overheadmaps/*_radar_psd.vtex_c` → PNG. Dokular 1024x1024
**BGRA8888 + LZ4 blok sıkıştırılmış**; `lz4` paketi kurulu olmadığı için blok
açma script'in içinde (format kısa). 18 harita çıktı, `ar_shoots` ve `cs_italy`
DXT5 olduğu için atlandı — o haritalarda ızgara çizilir, oyuncular yine doğru
yerde durur.

`resource/overviews/*.txt` içinden `pos_x`/`pos_y`/`scale` okunup
`maps/overviews.json`'a yazıldı. **Çıkan değerler `server.js`'teki elle yazılmış
tabloyla birebir aynı çıktı** (dust2: -2476, 3239, 4.4) — çıkarımın doğruluğu
böyle doğrulandı. Sayfa artık ikisini birleştiriyor: 9 değil 14 haritada konum
çözülüyor.

`server.js` `/maps/<ad>.(png|json)` rotası servis ediyor. Desen kasten dar
(nokta ve bölü geçmiyor); yol aşımı denemeleri ölçüldü, 404 dönüyor. Görsel
yoksa sayfa sessizce ızgaraya düşer, radar çalışmaya devam eder.

CS2 güncellenip radar görselleri değişirse script'i tekrar çalıştırmak yeterli.

#### İkinci hata: controller ↔ pawn (commit `c0249e0`)

İsim düzeltilince veri aktı ama **oyuncular 0,0,0'da, canları 0** çıktı.

`entities::classify_entity` `CCSPlayerController`'ı `type::player` yapıyor —
liste **controller** veriyor. `radar_feed` konum/can/açı alanlarını doğrudan
controller'dan okuyordu. Okuma hata vermiyor, sadece controller'ın scene
node'u dünya orijininde duruyor.

**Teşhisi geciktiren şey:** takım numaraları **doğru** geliyordu (5×T, 5×CT),
çünkü `m_iTeamNum` iki tarafta da aynı okunuyor. "Takım doğruysa entity de
doğrudur" varsayımı yanlıştı.

Doğru bölüşüm — `legit.cpp:144` deseni (`m_hPawn` + `g_entities.lookup`):

| controller | pawn |
|---|---|
| isim, steam id, `m_bPawnIsAlive` | konum, can, takım, göz açısı |

**Harita adı ayrı bir konu, hata değil.** `s_map_name` yalnız
`cheat::level_initialization` hook'unda doluyor. Maç sürerken enjekte
edersen hook hiç tetiklenmez ve harita adı boş kalır → tarayıcı "harita
bekleniyor" der. **Sıra: CS2'yi aç → enjekte et → SONRA haritaya gir.**
Global vars'tan offset tahmin ederek okumaya kalkma.

#### Video çekiminden SONRA kaldırılacaklar (kullanıcı kararı, 2026-08-19)

Radar videoda gösterilecek kadar iyi; kalıcı özellik değil.

- [ ] **Web radar tamamen kaldırılacak** — `radar_feed` (misc), `telemetry`
      (systems), `context.cpp:167` çağrısı, menü kutusu `menu.misc.cpp:634`,
      `radar-host/` klasörü. Ölü kod bırakma; 3B önizlemede olduğu gibi
      kullanılmayan iskelet açılışı bloke edebiliyor.
- [ ] **`misc → camera` içindeki "custom model" satırı kaldırılacak** —
      `menu.misc.cpp:626` (`xui::combo`), veri kaynağı
      `changer/impl/custom_models.cpp`. Kullanıcı ekran görüntüsünde
      kırmızıyla işaretledi. `menu.skins.cpp` de `g_custom_models` kullanıyor
      (126, 1432) — oradaki kullanım ayrı, körlemesine silme.

---

## 5. Test edilmeyi bekleyenler

60+ commit atıldı, çoğu oyunda denenmedi. Kullanıcı test turunu **bilinçli
olarak erteledi** ("3'ü es geçelim"), yani bu liste bir borç:

- **Müzik** — kök neden çözüldü, yumuşak açılıp kapanıyor
- **Kasma** — 213 kat düzeldi, doğrulanmalı
- `ragebot → full auto` (always-on + 180 fov + no spread + autostop kapalı)
- Penetration crosshair **dünya uzayında** (`misc → stick to surface`)
- Hasar sayıları (Metin2 tarzı), kill lightning (gökten inen)
- ESP önizlemesi (silah ikonu + info flags dahil) — kullanıcı **beğendi**, çalışıyor
- Agents karakter önizlemesi (T/CT büyük kartlar)
- Glass panel stili (watermark + keybinds)
- Tooltip'ler (checkbox hover)
- **Config sekmesi (2026-08-13)** — `new` isim akışı + durum mesajları

---

## 6. Bilinen açık işler (küçük)

- Injector `.exe` **İngilizce metinle yeniden derlenmedi** — çalışırken
  kilitliydi. Konsolu kapat, injector'ü rebuild et, `arkadas`'a kopyala.
- Tooltip'ler sadece `checkbox`'ta. Slider/combo için `tips::offer` çağrısı
  eklemek yeterli (`xui.cpp`).
- Bomba paneli "40 diyor 40 vurmuyor" — doğrulanmadı.
- Log tasarımı `minimal` yapıldı, kullanıcı beğendi.

### Derleme notu (2026-08-13)

PDB üretimi kapatılarak derleniyor:
```
/p:DebugInformationFormat=None /p:GenerateDebugInformation=false
```
Sebep: PC ani kapanınca `vc143.pdb` bozuluyor ve sonraki her derleme
`error C1033` veriyordu. Ship sürümünde debug sembolüne ihtiyaç yok, üstelik
link daha hızlı. Kalan `LNK4020` uyarıları bunun normal sonucu, zararsız.

**Derleme çalışırken `bin/ytpavlov.dll`'e DOKUNMA** — linker o dosyaya
yazıyor, üzerine kopyalamak derlemeyi düşürüyor (bu oturumda bir kez oldu).

**`Invalid PE file!` hatası** injector'ün suçu değil: yarım linklenmiş DLL
demektir. Boyuta bak, ~15 MB değilse derleme tamamlanmamıştır.

### Sıradaki iş sırası

1. ~~Görsel iş listesi~~ — sekme ikonları yapıldı, kalanı bekliyor
2. ~~Kademe sistemi~~ ✔ **kuruldu, yedi sürüm dağıtılıyor**
3. **TEST TURU** ← şimdi burada. Yedi sürümün hiçbiri oyunda denenmedi.

### 2026-08-14 — TEST EDİLMEYİ BEKLEYEN (hiçbiri oyunda denenmedi)

Bu turda yazılan her şey derlendi ama **oyunda çalıştığı görülmedi**:

- **Steam grup kapısı** — grupta olmayan hesapla denenmeli. Menü açılmamalı,
  ESP çizilmemeli, bhop çalışmamalı. Katılınca ~5 sn içinde açılmalı.
- **Sürüme özel injector'ler** — her biri kendi DLL'ini buluyor mu
- **Kademe dağılımı** — K3'te ragebot olmamalı, K5'te olmalı vb.
- **K6'da zorunlulukların kalkması** — clantag/watermark kapatılabilmeli
- **Karambit Doppler** (bedava-K3), skin changer (K4+)

**Beklenen hata sınıfı:** kaçırılmış menü kapısı. Bu turda iki tane çıktı
(chams sütunu, clantag'in `set_info` hook'u) ve ikisini de kullanıcı ekran
görüntüsüyle buldu. Aynısı başka sekmelerde de olabilir.

### YAPILMAYAN İSTEKLER (kullanıcı istedi, henüz yok)

- **Bomba kamerası** — bomba atılınca sağ altta gittiği yeri gösteren
  kamera görüntüsü. Değerlendirilmedi. Uyarı: CS2'de ikinci bir kamera
  render etmek, kaldırılan 3B önizleme kadar zorlu bir iş; ölçmeden
  başlanmamalı.
- **"İyice şifreleme"** — projede `xs()` string obfuscation ve bütünlük
  kontrolü zaten var. Gerçek packer (VMProtect/Themida) ayrı ticari ürün,
  alınmadı. Kod içi önlemler kırılmayı zorlaştırır, imkânsız kılmaz.
- Görsel liste kalanı: ATMOSPHERE fontu, silah adlarına ikon, "3 nokta"
  göstergeleri, bomba paneli tasarımı (üçü ekran görüntüsü ister)

## 7. Yapılmayacaklar (karar verildi)

- **Fake angle / mevlana** — kullanıcı iptal etti
- **Avatar kopyalama** — teknik olarak imkânsız (avatar Steam sunucusunda,
  başkalarının gördüğünü değiştiremezsin)
- **Resolver / fakelag** — projede yok, sadece share-code kelime listesinde
  isimleri geçiyor. Ürün açıklamasında "HvH ready" yazma.

---

## 7.5 — PATTERN ÇÖZÜLDÜ (2026-08-13, tıkanma kalktı)

Aşağıdaki 8. ve 9. bölümler **artık geçmiş kayıt**. Tıkanma noktası kalktı.

**Nasıl çözüldü: oyuna hiç girmeden, diskteki DLL analiz edilerek.**
IDA gerekmedi. `C:\Program Files (x86)\Steam\...\rendersystemdx11.dll`
Python + capstone ile tarandı (script'ler geçici klasördeydi, mantık burada).

**Bulgular:**
- Yayınlanan ~105 baytlık imza shipped DLL'de **sıfır eşleşme** — ölü olduğu
  kesinleşti (probe "41 bayt tutuyor" diyordu, o kısım jenerik prologdu).
- Fonksiyon duruyor, Valve **register dağıtımını** değiştirmiş:
  ```
  yayınlanan              bu sürüm
  33 DB   xor ebx,ebx     33 FF     xor edi,edi
  89 5D ? mov [rbp],ebx   89 7D 50  mov [rbp+50],edi
  48 8B 02 + 4C 8B F2     48 8B DA  mov rbx,rdx
  ```
- Gerçek adres: `rendersystemdx11.dll+0x18AA0`

**İkiz tuzağı (önemli):** `+0x18FE0`'da birebir ikizi var, ilk **174 bayt**
aynı. Tarayıcı tavanı 128 bayt olduğu için imzayla ayırt edilemiyorlar.
**Arite ile ayırt edildi:**

| | +0x18AA0 (doğru) | +0x18FE0 (ikiz) |
|---|---|---|
| Yığına yazılan | sadece `[rsp+0x20]` → 5 param | `[rsp+0x20]`+`[rsp+0x28]` → 6 param |
| 5. parametre | `qword` (pointer) | `dword` (int) |
| Xref | 8 | 2 |

Hook prototipimiz `(..., const char* a5)` = 5 param + pointer → **+0x18AA0**.
Düşük adreste ve `resolve_pattern` ilk eşleşmede durduğu için imza 2 yere
uysa da doğru olana bağlanıyor. Sıra değişirse görünür olsun diye panel
enjeksiyon logu artık **çözülen offseti** yazıyor.

**Yeni imza (67 bayt, patterns.cpp):**
```
rendersystemdx11.dll:48895C24??48897424??48897C24??48894C24??554154415541564157
488D6C24??4881EC????????33FF4D0FBEF8897D??450FB6E14C8B2D????????488BDA4885D2
```
(tek satır; değişken alanlar — rip displacement, dallanma hedefi, çerçeve
offseti — maskeli, o yüzden aynı sınıf değişikliğe dayanır)

**Yol gösterici ders:** imza kırıldığında oyunda probe döndürmeye gerek yok.
DLL diskte duruyor, Python+capstone ile 10 dakikada çözülüyor. Aynı yöntem
diğer pattern'ler için de geçerli.

### Bu turda ayrıca düzeltilen (kopyala-yapıştır hataları)

`cheat.cpp` içinde **üç ayrı yerde** aynı çağrı tekrarlanmıştı:
- hook kaydı `get_resource_view` **3 kez** → log'daki "3 unavailable" buydu
- `g_model_preview_panel.on_frame_stage_notify()` **2 kez** (her karede 2 kez)
- `g_model_preview_panel.on_level_change()` **2 kez**

Hepsi teke indirildi.

---

## 8-9. 3B ÖNİZLEME ölçüm kayıtları — SİLİNDİ

Özellik kaldırıldı (bkz. 4.1). O bölümlerdeki "pattern tıkanması" analizi
artık geçersiz; imzanın nasıl çözüldüğü teknik kayıt olarak **bölüm 7.5**'te
duruyor. Aynı yöntem (diskteki DLL'i Python+capstone ile tarayıp değişken
alanları maskeleyerek imza üretmek) başka pattern kırıldığında da geçerli.
