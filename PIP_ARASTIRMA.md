# İkinci render (PiP) — araştırma kaydı

Son güncelleme: 2026-08-18

Amaç: bomba atınca ekranın köşesinde, bombanın gittiği yeri **gerçek kamera
görüntüsü** olarak göstermek. Şu an elimizde şematik panel var
(`render_landing_panel`); bu dosya gerçek render denemesinin nerede kaldığını
tutuyor.

## Kesin elenen

**`CSceneView` renderer DEĞİL.** RTTI'den vtable çözüldü
(`scenesystem.dll` rva `0x5E6078`), 40 sanal fonksiyonun tamamı disassemble
edildi: en büyüğü **309 bayt**, en fazla **4 çağrı**. Hepsi getter/setter.
Bir sahne render fonksiyonu binlerce bayt ve yüzlerce çağrı olurdu.

Bu yolu tekrar denemeye gerek yok.

## Doğrulanmış bulgular

RTTI sınıfları (`scenesystem.dll`):
- `CSceneView` / `ISceneView`
- `CSceneViewDebugOverlays` / `ISceneViewDebugOverlays`
- **`CBlitTextureToRenderTargetLayer`** — motorda texture'ı render target'a
  blit eden katman **var**. PiP'in ihtiyacı olan makine mevcut.

`filesystem_stdio.dll`: `CFileSystem_Stdio`, `IFileSystem`,
`CPackedStoreMemoryMappedFile`.

## Aday render fonksiyonları

`.text` içindeki tüm relative call hedefleri toplanıp fonksiyon sınırları
çıkarıldı (7175 aday), sonra boyut + iç çağrı sayısı + xref ile sıralandı:

| RVA | Boyut | İç çağrı | Xref |
|---|---:|---:|---:|
| `0x002E10B0` | 16256 | 259 | 54 |
| `0x00465500` | 10944 | 428 | 1 |
| `0x00454430` | 8766 | 478 | 1 |
| `0x0046EC50` | 8128 | 613 | 1 |
| `0x0045CBB8` | 8136 | 402 | 1 |

Script: `scratchpad/find_renderer.py` (capstone + PE bölüm ayrıştırma).

## Neden burada durdu

Aday listesi var ama **hangisinin view render olduğu çalıştırmadan
doğrulanamıyor**. Ve doğru fonksiyon bulunsa bile geriye şunlar kalıyor:

1. Geçerli bir ikinci `view_setup` kurmak
2. Render target oluşturup ona yönlendirmek
3. Motorun reentrant çağrıya dayanıp dayanmadığı — bilinmiyor

Bunları çözmenin tek yolu **çalışırken denemek**: çağır, çökerse bir sonrakini
dene. Beş adayla bu, çok sayıda çökme demek.

Bu projede aynı sınıf iş bir kez yapıldı (3B model önizleme): pattern çözüldü,
zincir bağlandı, sonra **kaldırıldı** çünkü asıl maliyet hook'un ayar kapalıyken
bile her çağrıda çalışmasıydı. PiP daha pahalı: ikinci render sahne maliyetini
kabaca ikiye katlar. Ölçüm: `frame::total` 6.0 ms/kare (~166 FPS), yani tam
çözünürlükte ~12 ms (~83 FPS).

## Devam edilecekse sıra

1. Adayları xref'ten geriye takip et — `client.dll`'den hangisi çağrılıyor
2. `override_view` hook'unun çağrıldığı yerden ileri git; view setup'ı kim
   tüketiyorsa render odur
3. `CBlitTextureToRenderTargetLayer` kullanımlarını incele — render target
   akışı oradan okunabilir
4. Ancak bunlardan sonra çalıştırıp dene, ve **tek adayla**, çökme kaydı tutarak

## Şu anki alternatif (çalışıyor)

`render_landing_panel` — tepeden bakış şeması: yol, sekme noktaları, iniş
nişangahı, trace ile çıkarılmış duvarlar, oyuncu konumu, mesafe. İkinci render
gerektirmiyor, ve duvarın arkasını da gösteriyor — gerçek kameranın
yapamayacağı şey.

## 2026-08-19 — mimari anlaşıldı, "çağır ve gör" yolu geçersiz

Kullanıcı çökme turunu onayladı; tura girmeden önce statik daraltma yapıldı ve
sonuç turu gereksiz kıldı.

`CSceneSystem` ve `CRenderingPipelineForward` vtable'ları çıkarıldı:

| Sınıf | vtable rva | En büyük slot |
|---|---|---|
| `CSceneSystem` | `0x5E5678` | 506 bayt / 14 çağrı |
| `CRenderingPipelineForward` | `0x5DE858` | 524 bayt / 16 çağrı |

Hiçbiri sahne renderer'ı değil. `CSceneView` (40 slot, en büyüğü 309 bayt) de
değildi.

**Sebep, sınıf listesinde:** `CRenderGraphBuilder`, `CSceneLayer`,
`CResolveLayerRenderer`, `CSimplePostProcessingLayerRenderer`,
`CBlitTextureToRenderTargetLayer`, `PooledTextureResourceManager`...

CS2 **graf tabanlı** render kullanıyor. Her kare bir render grafiği kuruluyor
(katmanlar, geçişler, kaynaklar) ve çalıştırılıyor. "Sahneyi şu view ile çiz"
diye çağrılabilecek tek bir fonksiyon **yok**.

### Bunun anlamı

Çökme turu işe yaramaz: aranan şekilde bir fonksiyon olmadığı için adayları tek
tek çağırmak sadece çökme üretir, bilgi üretmez.

Doğru yol farklı ve çok daha büyük: ikinci bir `CSceneView` kurup sahne
sisteminin kare başına çizdiği view listesine **eklemek**. O zaman motor onu
kendi grafiğinin parçası olarak çizer. Gereken:

1. Geçerli bir `CSceneView` örneği kurmak (ctor'u bulmak, alanlarını doldurmak)
2. Sistemin view listesini bulmak ve ona güvenle eklemek
3. Çıktısını bir render target'a yönlendirmek (`CBlitTextureToRenderTargetLayer`
   bu iş için var, kullanımı incelenmeli)
4. Kare sonunda listeden çıkarmak

Bu, tek fonksiyon bulup çağırmaktan kat kat büyük bir iş ve her adımı canlı
testte doğrulanmalı.

### Karar

Video öncesi girilmemeli. Şematik panel aynı bilgiyi veriyor ve duvar arkasını
da gösteriyor. Bu dosya, ileride devam edilirse başlangıç noktasıdır.
