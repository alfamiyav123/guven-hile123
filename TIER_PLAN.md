# YTPAVLOV — sürüm/kademe planı

> **Güncel belge:** 2026-08-14 itibarıyla Booster dahil gerçek sekiz profil ve
> kodda doğrulanan farklar `SURUM_FARKLARI.md` dosyasındadır. Bu dosyanın alt
> bölümleri karar geçmişi olarak tutuluyor; Booster, clantag ve chat reklamı
> satırlarının bazıları güncel davranışı yansıtmayabilir.

Son güncelleme: 2026-08-12

Bu dosya, bedava sürüm + katıl 1-6 için hangi özelliğin hangi kademede
açılacağını tanımlar. Kod tarafındaki karşılığı `YTPAVLOV_TIER` derleme
tanımıdır (0 = bedava, 1..6 = katıl seviyeleri).

---

## Temel kural: çalışma-zamanı kilidi DEĞİL, derleme-zamanı çıkarma

```cpp
// YANLIŞ — aimbot binary'de duruyor, flag'i çeviren açar
if ( tier >= 4 ) { aimbot_calistir(); }

// DOĞRU — aimbot o binary'de hiç derlenmemiş, kıracak sey yok
#if YTPAVLOV_TIER >= 4
    aimbot_calistir();
#endif
```

Tek kaynak, 7 MSBuild yapılandırması, 7 ayrı DLL. **6 ayrı proje değil** —
her hata düzeltmesini 7 kez yapmak zorunda kalırsın.

---

## Kademeler

> **2026-08-13 güncellemesi.** Fiyatlar ve dağılım kullanıcı tarafından
> yeniden belirlendi. Chams ve silent artık K2'de değil **K5'te** ("katıl
> 4'ten sonra"). Kod tarafındaki karşılığı `core/tier.hpp` — dağıtımı
> yeniden kesmek için **yalnızca o dosya** düzenlenir.

| Kademe | Fiyat | Tek cümleyle |
|---|---:|---|
| Bedava | — | İskelet ESP + tek bıçak |
| Katıl 1 | 25 ₺ | Kutu/isim/can + glow |
| Katıl 2 | 50 ₺ | Glow renk ayarlı, item ESP |
| Katıl 3 | 75 ₺ | ESP'nin tamamı + hareket takımı |
| Katıl 4 "reis" | 100 ₺ | **Legitbot + skin changer** + paneller |
| Katıl 5 | 500 ₺ | **Chams + silent + ragebot + world** |
| Katıl 6 | 1600 ₺ | Her şey, hiçbir zorunluluk yok |

**Fiyat sıçraması bilinçli:** K4 (100 ₺) ile K5 (500 ₺) arası beş kat.
Ayrım net olmalı ki sıçrama haklı görünsün — K4 "legit oyna, güzel görün",
K5 "rage". Aradaki fark bir özellik değil, bir oyun tarzı.

---

### BEDAVA (tier 0) — açık dağıtım

**Görsel**
- Player ESP: **yalnızca `skeleton`**. Kutu, isim, can, silah, bayrak, ok
  yok. (Kullanıcı kararı: "sadece skeleton esp")

**Hareket**
- `bhop` + `airstrafe` + `fully directional`
  (airstrafe olmadan bhop hızlanmaz, üçü birlikte gitmeli)

**Skin**
- 1 sabit bıçak: **Karambit | Doppler**. Seçim yok, menüde skins sekmesi
  hiç derlenmiyor. Bıçak `tier.hpp`'de sabit, config'den değil — json elle
  düzenlenerek başka bıçağa çevrilemez.

**Zorunlu / kaldırılamaz**
- Clantag `discord.gg/ytpavlov` — menüde kutusu **yok**
- Watermark sağ üstte — menüde kutusu **yok**
- **Her round başında 1 kez** chat'e `discord.gg/ytpavlov`
  ⚠️ Bu maç başına ~30 mesaj demek. Sunucuların çoğu link spam'ine ban
  veriyor. Kullanıcı bilerek istedi; şikâyet gelirse ilk düşürülecek şey.
- Steam grup daveti penceresi (her sürümde, aşağıya bak)

**Panel**
- Yalnızca **player** ve **community** sekmeleri derleniyor
- Community: discord, steam grup, curator, media, **donate**, **bilgilerim**

**Yok**
- Ragebot, legitbot, chams, glow, world, config paylaşımı, skin seçimi,
  tema, paneller (bomba/spectator/istatistik)

---

### KATIL 1 — 25 ₺

Bedava + şunlar:
- ESP temel takım: `bounding box`, `name`, `health bar`
- Sabit bıçak yükseltmesi

### KATIL 2 — 50 ₺

Katıl 1 + şunlar:
- `glow` — oyuncu parlaması, renk ayarlı
- Item ESP (silah, bomba yerde)

### KATIL 3 — 75 ₺

Katıl 2 + şunlar:
- ESP'nin tamamı: silah adı, info flags, ok göstergeleri
- Hareket takımının tamamı: jumpbug, edgebug, edgejump, fastladder, slowwalk

### KATIL 4 — 100 ₺ ("reis")

Katıl 3 + şunlar:
- **Legitbot**: aimbot (fov, smooth, hitbox), rcs, triggerbot, autowall
- **Skin changer serbest**: silah + bıçak seçimi
- Paneller: bomba, C4 ESP, spectator listesi, oturum istatistikleri
- Bu kademe "legit oyna, güzel görün" paketidir

### KATIL 5 — 500 ₺

Katıl 4 + şunlar:
- **Chams** (tüm katmanlar: primary, secondary, overlay, ragdoll,
  backtrack, onshot)
- **Ragebot**: backtrack, extrapolation, hitchance, min damage, multipoint,
  hitbox seçici, **silent**, no spread, trigger only
- Eldiven + agent changer
- World/atmosfer: skybox, ışıklandırma, sis, hava durumu, post-process
- Config kaydet/yükle/paylaş (share kodu)

### KATIL 6 — 1600 ₺ — tam sürüm

- Her şey açık, **hiçbir zorunluluk yok**
- Clantag isteğe bağlı, watermark isteğe bağlı, chat reklamı yok
- `double tap`, `anti-aim`, `duck peek`, `quick peek`, `zeusbot`,
  `knifebot`, `auto revolver`, tema sistemi, taşınabilir paneller

---

## Kademe karşılaştırma tablosu

| Özellik | Bedava | K1 | K2 | K3 | K4 | K5 | K6 |
|---|:--:|:--:|:--:|:--:|:--:|:--:|:--:|
| **Fiyat** | — | 25₺ | 50₺ | 75₺ | 100₺ | 500₺ | 1600₺ |
| Skeleton ESP | ✔ | ✔ | ✔ | ✔ | ✔ | ✔ | ✔ |
| ESP temel (kutu/isim/can) | — | ✔ | ✔ | ✔ | ✔ | ✔ | ✔ |
| Glow | — | — | ✔ | ✔ | ✔ | ✔ | ✔ |
| Item ESP | — | — | ✔ | ✔ | ✔ | ✔ | ✔ |
| ESP tamamı (silah/bayrak/ok) | — | — | — | ✔ | ✔ | ✔ | ✔ |
| bhop + airstrafe | ✔ | ✔ | ✔ | ✔ | ✔ | ✔ | ✔ |
| Hareket tamamı | — | — | — | ✔ | ✔ | ✔ | ✔ |
| **Legitbot** | — | — | — | — | ✔ | ✔ | ✔ |
| Skin changer (serbest) | — | — | — | — | ✔ | ✔ | ✔ |
| Paneller (bomba/spec/istatistik) | — | — | — | — | ✔ | ✔ | ✔ |
| **Chams** | — | — | — | — | — | ✔ | ✔ |
| **Ragebot + silent** | — | — | — | — | — | ✔ | ✔ |
| World / atmosfer | — | — | — | — | — | ✔ | ✔ |
| Eldiven / agent | — | — | — | — | — | ✔ | ✔ |
| Config paylaşımı | — | — | — | — | — | ✔ | ✔ |
| Anti-aim / double tap | — | — | — | — | — | — | ✔ |
| Tema sistemi | — | — | — | — | — | — | ✔ |
| Sabit bıçak | Karambit Doppler | ↑ | ↑ | ↑ | serbest | serbest | serbest |
| Clantag zorunlu | ✔ | ✔ | ✔ | ✔ | ✔ | ✔ | isteğe bağlı |
| Watermark zorunlu | ✔ | ✔ | ✔ | ✔ | ✔ | ✔ | isteğe bağlı |
| Chat reklamı (round başı) | ✔ | ✔ | ✔ | ✔ | ✔ | ✔ | — |
| Steam grup zorunlu | ✔ | ✔ | ✔ | ✔ | ✔ | ✔ | ✔ |

**Kodda karşılığı:** `core/tier.hpp` içindeki `tiers::` sabitleri. Tablo ile
o dosya birbirinden ayrılırsa doğru olan **dosyadır** — tablo belge, o kod.

---

## Grup/curator daveti — HER kademede zorunlu

Kullanıcı kararı (2026-08-13): topluluk katılımı **tier 6 dahil her sürümde**
isteniyor. Önceki plan K6'yı muaf tutuyordu, artık tutmuyor.

```
ilk inject
  → ISteamFriends::GetClanCount + GetClanByIndex ile gruba üye mi bak
  → üyeyse : pencere hiç çıkmaz, hile açılır
  → değilse: onay penceresi
       [Gruba katıl]      → ActivateGameOverlayToWebPage(grup url)
       [Curator takip et] → aynı şekilde
       [Devam et]
```

**Not:** grup üyeliği yerel doğrulanabilir (`GetClanCount` / `GetClanByIndex`,
düz C export, `utilities/steam/impl/friends.cpp`'deki 8 satırlık desen
kopyalanır). **Curator takibi doğrulanamaz** — istemci API'si yok, saf rica
olarak kalmalı.

**Tavsiye değişmedi:** katılmayana kapıyı kapatma. Üye değilse pencere her
inject'te tekrar çıksın ama "devam et" hep çalışsın. Sert kapı ilk gün
patch'lenir ve o patch forumlara düşer; yumuşak kapı patch'lenmez çünkü
uğraşmaya değmez.

---

## Bedava sürümün ek talepleri (2026-08-13)

Kullanıcının ayrıca istediği, henüz **yapılmamış** işler:

- [ ] **Donate sekmesi** — community içinde
- [ ] **"Bilgilerim" sekmesi** — kullanıcının kendi bilgileri
- [ ] **Müzik** bedava sürümde de çalsın
- [ ] Reklam metninde kullanıcının kendi adı geçsin

Yapılanlar: clantag ✔, watermark ✔, round chat ✔, sabit bıçak ✔,
sekme süzme ✔.

---

## Uygulama sırası

1. ~~`YTPAVLOV_TIER` tanımı~~ ✔ `core/tier.hpp`
2. ~~Menü sekmelerini kademeye göre gizle~~ ✔ `tab_available`
3. ~~Sabit skin zorlaması~~ ✔ Karambit Doppler, `knives.cpp`
4. ~~Clantag / watermark zorunluluğu~~ ✔
5. ~~Round başına chat mesajı~~ ✔ `other::do_tier_advert`
6. **Free|x64 dışındaki 5 yapılandırma** (K1..K5) — sıradaki iş
7. Özellik `run()` çağrılarını `#if` ile çıkar (ESP alt kırılımı dahil)
8. Steam grup kontrolü + davet penceresi
9. Donate + bilgilerim sekmeleri
10. 7 çıktıyı masaüstünde `paylasim_surum/` altında klasörle

**Önce mevcut özellikler otursun.** Kademe mimarisine erken girmek, her hata
düzeltmesini 7 kez yapmak demek.
