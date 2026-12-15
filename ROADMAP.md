# AÇIK LİSTE (2026-08-12, video çekimi öncesi)

Öncelik sırasına göre. Her madde bitince işaretle.

## Hatalar
- [x] Dil değişmiyor — combo yığındaki yerel değişkene işaretçi tutuyordu
- [ ] "ATMOSPHERE" başlığındaki font bozuk
- [ ] Media arka plan videosu/sesi yalnızca media sekmesinde çalışıyor;
      açıkken tüm sekmelerde sürsün
- [ ] FPS optimizasyonu (ölçüm önce, tahmin sonra)

## Tasarım
- [ ] İkon seti — SVG olarak projeye gömülecek (mevcut ikonlar yetersiz)
- [ ] Velocity counter + chart: arka plan kaldırılıp yalnız çizgi/yazı
      kalacak, "velocity'den kopyalanmış" görünmeyecek
- [ ] Spectators paneli yeniden tasarım
- [ ] Keybinds paneli yeniden tasarım
- [ ] Bomba paneli ince ayar
- [x] Sol üstte logo yanına hesap adı

## Özellik
- [ ] ESP sekmesinde 3B CS2 karakter önizlemesi
      (model_preview sistemi var ama hiç bağlanmamış —
       generate_primitives'e ayrı render yolu gerekiyor)
- [ ] Hitbox öncelik sıralaması (Ignore/Fourth/Third/Second/First)
- [ ] Backtrack ayarlarının menüye açılması
- [ ] Fake angle ("mevlana") — en sona

---

# YTPAVLOV — geliştirme planı

Tarih: 2026-08-11
Yedek noktası: `ytpavlov-PRE-REDESIGN-2026-08-11-044155.zip`

Her aşama sonunda: build + SHA-256 + yedek zip + kullanıcı testi.
Bir aşama onaylanmadan sonrakine geçilmez.

---

## Aşama 0 — Temel (her şeyi kilitleyen sorun)

**Sorun.** `config::apply_blank_profile()` her açılışta HER ayarı sıfırlar.
Derleme-zamanı varsayılanlar (`enabled = true` yazan onlarca satır) hiç
yürürlüğe girmez. Bu yüzden şu ana kadar 6 ayrı özellik "bozuk" sanıldı:
chams, aimbot tuşu, mermi değeri, armor, item chams, steam avatar.

**Çözüm.** Menüye "önerilen ayarlar" eylemi. Hiçbir şeyi zorla açmaz;
kullanıcı tıklayınca mantıklı bir başlangıç seti yüklenir.

- [ ] `settings::apply_recommended_preset()`
- [ ] Menüde düğme (config sekmesi)
- [ ] Preset içeriği: enemy chams (primary+secondary), ESP kutu/isim/can/mermi,
      armor şeridi, ammo değeri, item chams, glow

---

## Aşama 1 — Gerçek hatalar

- [ ] **Media sekmesi donması.** Sekmeye girince anlık kasma/çökme.
      Muhtemel sebep: görsellerin sekme açılışında senkron yüklenmesi.
      Çözüm: tembel yükleme + sekmeden çıkınca boşaltma.
- [ ] **Aimbot tuşu.** `legit.cpp:14` master `m_legitbot.enabled` kapalıysa
      tuş hiç okunmuyor. Ayrıca `aimbot` silah grubuna özel.
      Preset sonrası tekrar test; hâlâ sorun varsa aim zincirine sayaç.
- [ ] **Chams tuhaflıkları.** Kullanıcının bahsettiği kalan sorunlar
      (test sonrası netleşecek).
- [ ] **matte / duvar arkası.** `csgo_unlitgeneric.vfx` geçişi yapıldı,
      test bekliyor.

---

## Aşama 2 — Bilgi ve HUD tamlığı

- [ ] **Ammo metin modu.** Bar yerine/yanında düz metin (`24 | 3`),
      konum seçilebilir.
- [ ] **İsim satırı zenginleştirme.**
  - Steam avatarı (yapıldı) + avatar yoksa **varsayılan Steam pp'si**
  - Para miktarı
  - Ek bilgi rozetleri (kit, kask, dürbün)
- [ ] **Spectators paneli.**
  - Steam avatarı + ikonu
  - İzleyenin **takım rengi**
  - Sayaç (yapıldı)
  - Konum taşınabilir
- [ ] **Tuş listesi paneli.** Aktif özellikleri ve atanmış tuşları gösteren
      panel (referans: "Tuş Listesi").
- [ ] **Grenade/molotof uyarısı.** Gelen el bombasının **nereye düşeceği** ve
      kalan süre. Yörünge sistemi zaten var (`projectile.trajectory.cpp`),
      üstüne iniş noktası + uyarı katmanı.

---

## Aşama 3 — Taşınabilir paneller

Ortak bir "sürüklenebilir widget" altyapısı, sonra hepsine uygulanır:

- [ ] Altyapı: konum config'e kayıtlı, sürükle-bırak, ekran sınırına yapışma
- [ ] Bomba paneli
- [ ] Spectators
- [ ] Velocity (counter + chart)
- [ ] Tuş listesi
- [ ] Watermark

---

## Aşama 4 — Aim

- [ ] **Backtrack ayarları.** Süre, mesafe, görünürlük koşulu.
- [ ] **Hassasiyet presetleri.** Low / medium / high tek seçimle.
- [ ] **Hitbox seçici.** Referanstaki gibi 3B model üzerinde tıklanabilir
      bölge seçimi (kafa, göğüs, karın, kollar, bacaklar).
- [ ] **Rage modu tamamlama.** Eksik ayarların doldurulması.
- [ ] **Triggerbot.** Şans yüzdesi, tepki süresi, minimum hasar,
      sadece dürbünde, tuşlu/tuşsuz.
- [ ] **Otomatik kafa vuruşu.** Vuruş mesafesinde hedef varsa
      (önde/arkada fark etmez) otomatik kafaya yönelme.
      NOT: bu rage davranışı, legit ile çakışır — ayrı mod olarak.
- [ ] **Fake angle ("mevlana").** Başkaları dönerken görsün, kendi aimin
      normal kalsın. En riskli madde, en sona bırakıldı.

---

## Aşama 5 — Ekstralar

- [ ] **Sohbet spammer.** Hazır metinler (örn. `discord.gg/ytpavlov`) +
      özel metin girişi, açma/kapama, aralık ayarı.
- [ ] **ESP glow geliştirme.** Kalınlık, yoğunluk, sadece görünürken vb.

---

## Aşama 6 — Tema ve dil

- [ ] **Tek tema.** Mevcut mor tema temel alınır, ilk açılışta o gelir.
      Renk ayarlanabilir kalır. Tüm panellerde tutarlı köşe/boşluk/tipografi.
- [ ] **TR/EN yerelleştirme.** `locale.hpp` üzerinden tüm metinler,
      eksik çeviriler tamamlanır.
- [ ] **Community/donate sekmeleri.** Metin ve yerleşim düzeltmesi
      ("YTPAVLOV COMMUNITY" başlığı dahil).
- [ ] **Eski kalıntı temizliği.** Kullanılmayan isimler, tutarsız etiketler.

---

## Notlar

- Blank profile sorunu çözülene kadar her yeni özellik "bozuk" görünecek.
  Bu yüzden Aşama 0 ilk sırada.
- Fake angle ve otomatik kafa vuruşu davranışsal olarak riskli; en sona
  bırakıldı ve ayrı mod olarak eklenecek.
- Her aşamada `recovery/` altına zip yedek + `RECOVERY_NOTES.md` girdisi.
