# YTPAVLOV - Güncel sürüm farkları

Son denetim: 2026-08-14

Bu dosya Bedava, Booster ve Katıl 1-6 sürümlerinin güncel sözleşmesidir.
Eski karar kayıtları için `TIER_PLAN.md` ve `DEVIR_TESLIM.md` durmaya devam
eder; bir çelişki olduğunda özellik dağılımında önce `core/tier.hpp`, sonra bu
dosya esas alınır.

## 1. Kaç sürüm var?

Toplam sekiz dağıtım profili vardır:

| Dağıtım | MSBuild profili | Tier | Booster | DLL | Injector |
|---|---|---:|:---:|---|---|
| Bedava | `Free` | 0 | hayır | `ytpavlov_free.dll` | `ytpavlov_free_injector.exe` |
| Booster | `Booster` | 0 | evet | `ytpavlov_booster.dll` | `ytpavlov_booster_injector.exe` |
| Katıl 1 | `Katil1` | 1 | hayır | `ytpavlov_k1.dll` | `ytpavlov_k1_injector.exe` |
| Katıl 2 | `Katil2` | 2 | hayır | `ytpavlov_k2.dll` | `ytpavlov_k2_injector.exe` |
| Katıl 3 | `Katil3` | 3 | hayır | `ytpavlov_k3.dll` | `ytpavlov_k3_injector.exe` |
| Katıl 4 | `Katil4` | 4 | hayır | `ytpavlov_k4.dll` | `ytpavlov_k4_injector.exe` |
| Katıl 5 | `Katil5` | 5 | hayır | `ytpavlov_k5.dll` | `ytpavlov_k5_injector.exe` |
| Katıl 6 | `Ship` | 6 | hayır | `ytpavlov.dll` | `ytpavlov_injector.exe` |

Booster, Katıl 1 diye yeniden numaralandırılmaz. Teknik olarak tier 0 üzerine
`YTPAVLOV_BOOSTER=1` bayrağı eklenir. Bu sayede Katıl 1-6 fiyat/listeleri ve
dosya adları değişmez.

## 2. Hızlı karşılaştırma

`Var` işareti o özelliğin o sürümde veya önceki bir seviyeden miras alınarak
bulunduğunu gösterir.

| Özellik | Bedava | Booster | K1 | K2 | K3 | K4 | K5 | K6 |
|---|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|
| Skeleton ESP | Var | Var | Var | Var | Var | Var | Var | Var |
| Oyuncu adı + can | - | Var | Var | Var | Var | Var | Var | Var |
| ESP kutusu + mermi barı | - | - | Var | Var | Var | Var | Var | Var |
| Player glow | - | - | - | Var | Var | Var | Var | Var |
| Item ESP | - | - | - | Var | Var | Var | Var | Var |
| Silah/bayrak/ok ESP | - | - | - | - | Var | Var | Var | Var |
| Projectile/inferno ESP | - | - | - | - | Var | Var | Var | Var |
| Bhop + airstrafe | Var | Var | Var | Var | Var | Var | Var | Var |
| Gelişmiş hareket | - | - | - | - | Var | Var | Var | Var |
| Legitbot | - | - | - | - | - | Var | Var | Var |
| Serbest skin changer | - | - | - | - | - | Var | Var | Var |
| Gelişmiş Misc/paneller | - | - | - | - | - | Var | Var | Var |
| Chams | - | - | - | - | - | - | Var | Var |
| Ragebot + silent | - | - | - | - | - | - | Var | Var |
| World/atmosfer | - | - | - | - | - | - | Var | Var |
| Eldiven + agent | - | - | - | - | - | - | Var | Var |
| Config paylaşımı | - | - | - | - | - | - | Var | Var |
| Anti-aim/duckpeek/quickpeek | - | - | - | - | - | - | - | Var |
| Tema seçimi | - | - | - | - | - | - | - | Var |

## 3. Sürümler tek tek

### Bedava

Temel dağıtım sürümüdür.

- Player ESP yalnızca skeleton çizimini içerir.
- Bhop, airstrafe ve fully directional ayarı vardır.
- Karambit Doppler sabittir; bıçak veya paint kit seçilemez.
- Player, sade hareket/Misc ve Community sekmeleri görünür.
- Oyuncu adı, can, kutu, ammo, glow, item ESP, aim ve world yoktur.
- Clantag zorunludur ve menüde kapatma seçeneği yoktur.
- Watermark zorunludur.
- Her round başlangıcında bir kez YTPAVLOV reklam satırı gönderilir.
- Ayarlanabilir chat spammer aracı yoktur.

### Booster

Bedava ile Katıl 1 arasında, Discord boost desteğine özel sürümdür.

- Bedava sürümdeki her şey vardır.
- Oyuncu adı ve can barı eklenir.
- ESP kutusu ve mermi barı hâlâ yoktur.
- Clantag açılıp kapatılabilir.
- Ayarlanabilir chat spammer vardır ve ilk açılışta `ytpavlov booster`
  metniyle açık gelir.
- Watermark ve round başlangıcı reklamı zorunlu kalır.
- Menü hesap rozeti `BOOSTER` yazar.

### Katıl 1

İlk ücretli görsel yükseltmedir.

- Skeleton, oyuncu adı ve can vardır.
- ESP kutusu ve mermi barı eklenir.
- Bhop ve airstrafe devam eder.
- Clantag açılıp kapatılabilir.
- Ayarlanabilir chat spammer vardır; varsayılan olarak kapalıdır.
- Glow ve item ESP henüz yoktur.
- Sabit Karambit Doppler devam eder.

### Katıl 2

Glow ve yerdeki eşya bilgisini açar.

- Katıl 1 içeriğinin tamamı vardır.
- Player glow ve renk ayarları eklenir.
- Item ESP eklenir; pistol, SMG, rifle, shotgun, sniper ve utility grupları
  ayrı ayrı ayarlanabilir.
- World sekmesi yalnızca `esp` alt sekmesiyle görünür.
- Item chams, item glow, projectile ESP ve atmosfer ayarları henüz yoktur.

### Katıl 3

Tam ESP ve gelişmiş hareket seviyesidir.

- Katıl 2 içeriğinin tamamı vardır.
- Player ESP'ye silah adı/ikonu, info flags ve ekran dışı oklar eklenir.
- Projectile ve inferno ESP eklenir.
- Jumpbug, fastladder, edgejump, edgestop, edgebug ve slowwalk eklenir.
- Legitbot, serbest skin changer ve paneller henüz yoktur.

### Katıl 4

`Legit oyna, güzel görün` seviyesidir.

- Katıl 3 içeriğinin tamamı vardır.
- Legitbot, recoil control, trigger seçenekleri ve autowall yolu açılır.
- Silah ve bıçak skin changer serbest olur; sabit bıçak zorlaması kalkar.
- Gelişmiş Misc sekmesi açılır: impact/hit ayarları, hareket ayarları,
  removals, camera, HUD, autobuy ve benzeri yardımcılar görünür.
- Bomba/C4, spectator ve oturum istatistiği panelleri açılır.
- Chams, ragebot, world/atmosfer ve config paylaşımı henüz yoktur.

### Katıl 5

Rage ve gelişmiş görsel seviyesidir.

- Katıl 4 içeriğinin tamamı vardır.
- Player, item, viewmodel, ragdoll, backtrack ve onshot chams yolları açılır.
- Ragebot, silent, hitchance, minimum damage, multipoint, hitbox seçimi,
  backtrack ve extrapolation açılır.
- Double tap, auto revolver, zeusbot ve knifebot açılır.
- World/atmosfer açılır: skybox, dünya rengi, ışık, bloom, gamma, DOF,
  hava, sis, ıslaklık ve rüzgâr.
- Eldiven ve agent changer açılır.
- Config kaydetme/yükleme ve share-code paylaşımı açılır.
- Tema seçimi, anti-aim, duckpeek, quickpeek ve test strafer hâlâ Katıl 6'ya
  özeldir.

### Katıl 6

Tam sürümdür.

- Katıl 5 içeriğinin tamamı vardır.
- Anti-aim, duckpeek, quickpeek ve test strafer gibi `misc_full` yollar açılır.
- Menü tema seçimi açılır.
- Clantag isteğe bağlıdır.
- Watermark isteğe bağlıdır.
- Zorunlu round başlangıcı reklamı tamamen kaldırılır.
- Ayarlanabilir chat spammer araç olarak durur ancak varsayılan kapalıdır.

## 4. Reklam sistemleri birbirinden farklıdır

Projede karıştırılmaması gereken üç ayrı davranış vardır:

| Davranış | Bedava | Booster | K1-K5 | K6 |
|---|:---:|:---:|:---:|:---:|
| Clantag | zorunlu | isteğe bağlı | isteğe bağlı | isteğe bağlı |
| Watermark | zorunlu | zorunlu | zorunlu | isteğe bağlı |
| Round başlangıcı reklamı | zorunlu | zorunlu | zorunlu | yok |
| Ayarlanabilir chat spammer | yok | var, varsayılan açık | var, varsayılan kapalı | var, varsayılan kapalı |

Round reklamı, chat spammer ayarından bağımsızdır. Chat spammer kapatılsa bile
Katıl 6 dışındaki sürümler round başında tek reklam satırını gönderir.

Steam grup kapısı sekiz profilin tamamında vardır. Grupta olmayan kullanıcıda
menü ve özellikler kilitlenir; üyelik yaklaşık beş saniyede bir yeniden
kontrol edilir.

## 5. Teknik kapılar

Merkez dosya `ytpavlov/project/core/tier.hpp` içindedir.

| Kod sabiti | Açıldığı profil |
|---|---|
| `esp_skeleton`, `movement_basic` | Bedava ve üstü |
| `esp_name`, `esp_health` | Booster veya Katıl 1+ |
| `esp_box`, `esp_ammo` | Katıl 1+ |
| `glow`, `item_esp` | Katıl 2+ |
| `esp_full`, `projectile_esp`, `movement_full` | Katıl 3+ |
| `legitbot`, `skin_changer`, `panels` | Katıl 4+ |
| `chams`, `ragebot`, `world`, `config_sharing`, `glove_agent` | Katıl 5+ |
| `themes`, `misc_full` | Katıl 6 |

Ana render, create-move, glow, chams, world ve menü girişleri `if constexpr`
ve bazı yerlerde `#if` ile ayrılmıştır. Release profillerinde whole-program
optimization ve function-level linking açıktır; çağrılmayan üst kademe
fonksiyonlarının alt DLL'lerden atılması hedeflenir.

## 6. Şifreleme ve koruma durumu

Şu anda gerçekten olanlar:

- `xs()` kullanılan stringler `xorstr.hpp` ile derleme zamanında gizlenir.
- Her profil farklı `YTPAVLOV_TIER` / `YTPAVLOV_BOOSTER` tanımıyla ayrı DLL
  üretir.
- Üst özelliklerin ana giriş çağrıları alt profillerde derleme zamanında
  kaldırılır.
- PDB dağıtılmaz; dağıtım betiği debug bilgisini kapatır.
- Tier'a özel injector yalnızca kendi DLL adını arar.

Olmayan veya tamamlanmamış korumalar:

- VMProtect/Themida benzeri gerçek bir packer projede yoktur.
- DLL'nin tamamı disk üzerinde şifreli değildir.
- `security::integrity::initialize()` şu anda modül hash cache'ini bilinçli
  olarak doldurmuyor; eski CS2 pattern'i çöktüğü için aktif bütünlük koruması
  sayılmaz.
- Steam grup kapısı lisans/DRM değildir ve binary patch'ine karşı kesin koruma
  sağlamaz.

Sonuç: mevcut yapı sıradan string taramasını ve yanlış DLL kullanımını
zorlaştırır; profesyonel tersine mühendisliğe karşı `kırılamaz şifreleme`
değildir. Gerçek packer eklemek ayrı ürün/lisans, performans ve yanlış pozitif
antivirüs kararı gerektirir.

## 7. Derleme ve dağıtım

Tüm sürümler:

```powershell
powershell -ExecutionPolicy Bypass -File .\derle_tum_surumler.ps1 -Rebuild
```

Seçili sürümler:

```powershell
powershell -ExecutionPolicy Bypass -File .\derle_tum_surumler.ps1 -Rebuild -Sadece Free,Booster,Katil2,Ship
```

Çıktılar `C:\Users\<ad>\Desktop\paylasim_surum` altındaki `beles`, `booster`
ve `katil1`-`katil6` klasörlerine gider. Derleme logları
`bin\derleme_loglari` altındadır.

## 8. 2026-08-14 devam kaydı

- Booster'a özel oyuncu adı/can farkı doğrulandı.
- Booster chat spammer kaynağı ve varsayılan açık ayarı eklendi.
- Bedava sürümden ayarlanabilir chat spammer menüsü ve çalışma yolu çıkarıldı.
- Item ESP, planla uyumlu olarak Katıl 2'ye alındı.
- Katıl 2 için yalnız ESP alt sekmesini gösteren World sekmesi açıldı.
- Projectile ESP ayrı kapı olarak Katıl 3'e bağlandı.
- Düşük sürümlere sade hareket/Misc paneli eklendi.
- Rage, legit, chams, glow, world ve hareket ana çağrıları tier kapılarıyla
  sıkılaştırıldı.
- Tema seçimi gerçekten Katıl 6'ya bağlandı.
- Ani kapanmada bozulan `menu.world.cpp` Git'teki sağlam kaynaktan geri
  kuruldu; diğer kullanıcı değişikliklerine dokunulmadı.
- Sekiz profil de güncel kaynakla başarıyla derlendi:
  `ytpavlov_free.dll`, `ytpavlov_booster.dll`, `ytpavlov_k1.dll`,
  `ytpavlov_k2.dll`, `ytpavlov_k3.dll`, `ytpavlov_k4.dll`,
  `ytpavlov_k5.dll` ve `ytpavlov.dll`.

Bu dosyanın sonundaki doğrulama kaydı, yeni profiller derlendikçe güncellenir.
