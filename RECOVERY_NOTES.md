# YTPAVLOV recovery checkpoint

## ✅ ÇÖZÜLDÜ: Chams tamamen görünmüyor — kök neden blank profile

Date: 2026-08-11 00:48

**Kök neden: kod değil, config.** `config::apply_blank_profile()`
(external/config.hpp:678) kayıtlı HER `xui::setting`'i `false`, her uint8'i `0`
yapıyor ve `config::initialize()` bunu her açılışta koşulsuz çağırıyor
(config.hpp:743). Derleme-zamanı varsayılan `enemy.enabled = true` olmasına
rağmen, blank profil bunun üstüne yazıyor. `finalize_binds()` içindeki
`normalize_chams` kurtaramıyor çünkü o yalnızca `cfg.enabled.value` true iken
primary katmanı geri açıyor. Kullanıcının `%APPDATA%\ytpavlov\configs` klasörü
boş olduğu için her enjeksiyonda tüm chams kapalı başlıyordu.

**Nasıl kanıtlandı (tahmin değil, ölçüm).** `generate_primitives` zincirinin beş
halkasına atomic sayaç eklendi ve `present`'ten init log'una dump edildi.
Canlı oturum çıktısı:

```
calls=398615 overrides_off=398615 buffer_invalid=0 node_null=0 owner_null=0 hash_null=0
pawn_seen=0 player_handled=0 item_handled=0
enemy_on=0 primary_on=0 secondary_on=0 overlay_on=0 overrides_active=0
mat_primary=0x30AB6223B00 mat_secondary=0x30AB6220300 hook_installed=1
```

398.615 çağrının tamamı ilk kapıda (`overrides_off`) dönüyor; zincirin geri
kalanı (`buffer_invalid/node_null/owner_null/hash_null` hepsi 0) sağlam, hook
kurulu, materyaller yüklü. Yani render kodunda hiçbir sorun yok.

**Elenen hipotezler (hepsi kanıtla, kayda değer):**

- *generate_primitives pattern'ı kaydı / hook yanlış fonksiyona kuruldu:* HAYIR.
  Pattern `scenesystem.dll` içinde 2 yerde eşleşiyor (file 0x3955E ve 0x6F5AC)
  ve tarayıcı ilk eşleşmeyi alıyor, ama RTTI çözümlemesi ikisinin de aynı
  vtable'a (rva 0x5D8428), aynı sınıfa (`.?AVCSceneObjectDesc@@`) ve aynı
  fonksiyona (rva 0x70520) çıktığını gösterdi. Belirsizlik zararsız.
- *Materyaller yüklenmiyor:* HAYIR. `materials::initialize()` hepsi-ya-da-hiçbiri
  (materials.cpp:517) ve başarısız olsa `INIT_FAIL` + MessageBox ile init
  tamamen iptal olurdu. Init log'u `stage: done`'a kadar temiz, materyal
  pointer'ları canlı oturumda non-null.
- *primitive struct offset'i (0x18) kaydı:* HAYIR. `owner_null=0`, filtre
  çalışıyor.

**Yapılan değişiklikler:**

- `cheat.cpp`: chams teşhis sayaçları + `dump_chams_diagnostics()`. `present`
  içinden her 600 karede bir, en fazla 5 kez init log'una yazıyor. Maliyet
  çağrı başına tek relaxed atomic increment. Kullanıcı isteğiyle kalıcı.
- `player.chams.cpp` / `item.chams.cpp`: 2026-08-10 23:58'de eklenen "adaptive
  owner filter" GERİ ALINDI. Yanlış hipoteze dayanıyordu ve cs2.exe.17504.dmp
  için eklenen foreign-primitive koruma sınırını gereksiz gevşetiyordu.
- Varsayılan profil kullanıcı isteğiyle kapalı bırakıldı; chams menüden elle
  açılacak.

**Kullanım.** Insert → Player → Enemy → "chams" kutusu. Master kutu
işaretlendiğinde tüm katmanlar kapalıysa menü otomatik `primary`'yi açıyor
(menu.player.cpp:31-37). Duvar arkası için ayrıca **"secondary layer"**
işaretlenmeli — ignoreZ geçişi odur; "önceden çalışıyordu ama duvardan
göstermiyordu" şikayetinin sebebi de buydu.

- `Ship|x64` build başarılı.
- DLL SHA-256: `F2539E7BFE79C205490B3548E90F50C3E28D021AC9D059B8B72695E4CB0DC02D`

---

## ⚠️ AŞAĞIDAKİ İKİ KAYIT HATALI — yukarıdaki bulguyla çürütüldü

Bu iki giriş spekülatif hipotezlere dayanıyordu ve ölçümle yanlışlandı.
Tarihsel kayıt olarak bırakıldı; teşhis için kullanılmamalı.

## Chams tamamen kayboldu — adaptive owner filter fix (ÇÜRÜTÜLDÜ)

Date: 2026-08-10 23:58

- Kullanıcı takibi: chams önceden çalışıyordu ama sadece duvar arkasını
  göstermiyordu (secondary/ignoreZ pass eksik). Yeni bir CS2 build sonrası
  visible pass de gitti — chams tamamen görünmez.
- Root cause: `primitive_belongs_to_scene_object` (primitive_buffer.hpp:108)
  primitive struct'ının +0x18 offset'inden owner okuyor. Yeni CS2 build'inde
  bu offset'in yeri kaymış olabilir → check daima false → apply_layer/
  apply_overlay/apply_clone içindeki her yeni primitive skip ediliyor → hiç
  chams render edilmiyor.
- Fix: player.chams.cpp ve item.chams.cpp içindeki üç apply fonksiyonuna
  adaptive owner filter eklendi. Yeni primitive'lerin en az biri owner
  check'ini geçerse filter aktif kalır (eski davranış, foreign world
  primitive korumalı). Hiçbiri geçmezse offset kaymış demektir ve tüm yeni
  primitive'ler recolor edilir (fix-öncesi davranış, chams geri gelir).
- Bu yaklaşım cs2.exe.17504.dmp (SDL callback corruption) regresyonunu
  yalnızca CS2 struct'ı gerçekten değişmişse tetikler; değişmemişse eski
  koruma birebir çalışır.
- `Ship|x64` incremental build başarılı: 11/17820 fonksiyon derlendi.
- DLL SHA-256: `688E70D7794F120AE9B873E7891C0890863C9061B2567218D1419BAADD0C5933`
- Build zamanı: 23:58:24

Test:
1. CS2'yi tamamen kapat (mutex serbest kalsın).
2. CS2'yi aç, pratik/deathmatch gir.
3. Yeni `bin/ytpavlov.dll`'i inject et.
4. Enemy chams görünüyor mu? Secondary (ignoreZ) da çalışıyor mu?
5. Çalışıyorsa: filter fix çalıştı, ama uzun vadeli olarak yeni CS2
   `mesh_primitive` struct offset'lerini yeniden mapping'lemek gerek
   (RE ile 0x18 → yeni scene_object offset'i bul).

## Post-shutdown clean rebuild (chams görünmüyor raporu) (ÇÜRÜTÜLDÜ)

Date: 2026-08-10 23:45

- Kullanıcı PC ani kapanma sonrası chams'ın "hiç görünmediğini" bildirdi.
- Kod tarafında `on_generate_primitives` ve `apply_layer/apply_overlay` zinciri
  incelendi; mantıksal hata bulunmadı. En son build (22:31) chams-toggle SEH
  fix'ini içeriyor ama PC kapanması nedeniyle intermediates bozuk olabilirdi.
- `player.chams.cpp` içindeki `onshot` metotları (push/update/shutdown/has_active/
  is_active/get_scene_object/get_alpha) dosyanın geri kalanıyla tutarsız K&R
  brace stilindeydi; hepsi Allman/proje stiline normalize edildi. Davranış
  değişmedi, sadece formatting.
- Corrupt olma ihtimaline karşı `bin/intermediates/ytpavlov.pch` ve
  `bin/intermediates/vc143.pdb` silindi ve `Ship|x64` clean rebuild yapıldı.
- `Ship|x64` DLL rebuild başarılı, tek MSBuild worker'ıyla.
- DLL SHA-256: `D07A26EA9258E430200C04F69462462F4ED3093787D5A30FB60FA3B762B81F50`
- Injector SHA-256: `E0388A46E613097AF0DB4E2DD8396F639CFBEB9716FA207A38A66499B3C4E3A6`
- Guarded injector: aktif projede farklı target yok, standart injector'ın
  kopyası olarak `ytpavlov_injector_guarded.exe` bin klasörüne eklendi.
- Duplicate-injection guard hâlâ etkin; test etmeden önce CS2 tam kapatılıp
  yeniden başlatılmalı (eski mapping oturumdan silinmeli).

Test adımları:
1. CS2'yi tamamen kapat (mutex serbest bırakılsın).
2. CS2'yi yeniden başlat ve pratik oyun aç.
3. `bin/ytpavlov_injector.exe`'yi çalıştır, DLL yüklensin.
4. Insert ile menüyü aç, Player > Chams > Enemy'nin enabled olduğunu doğrula.
5. Duvar arkası enemy chams görünmüyorsa, dxdiag/dmp dosyalarını topla.

Configuration: Ship|x64
Output: `bin/ytpavlov.dll`

---

## Historical checkpoints

Date: 2026-08-10
Configuration: Development|x64
Output: `bin/ytpavlov.dll`

Verified fixes:

- Removed `SAFE_MENU_BOOT` from the Development build so gameplay feature hooks initialize again.
- Simplified the startup splash to logo, title, and progress only.
- Restored the arrow cursor and saved cursor position when Insert opens the menu.
- Added UTF-8/UTF-16 conversion for custom sound folders and `.wav` filenames.
- Removed the global chams primitive re-sort that copied and partitioned the
  complete scene list on every renderer callback.
- Marked only newly generated overlay/ignore-Z primitives as draw-last.
- Removed disabled crash-interception atomics from hot memory/render paths.
- Enabled `/O2`, `/Ob2`, and intrinsics for the Development DLL.
- Deferred skybox discovery, throttled radar refresh, and avoided repeated
  local-player alpha writes.

Verification:

- Low-priority, single-worker MSBuild completed successfully.
- Output SHA-256: `D0355ABB2A3BA72AF25E0D451ACE50EF0B1B7DFD03A96D74CF5C497E5A8E8D7C`
- Checkpoint archive: `recovery/ytpavlov-fps-fix-2026-08-10.zip`
- Archive SHA-256: `33778ED40D37C3A21878B734F743A941078275A50BE9A907FD291402EE25D661`

Build notes:

- A sudden shutdown corrupted generated `ytpavlov.pch` and `vc143.pdb` files.
- The bad PCH was removed and the bad compiler PDB was renamed to `vc143.pdb.corrupt` before rebuilding.

## 6 FPS root-path fix

Date: 2026-08-10 04:22

- Added a single atomic fast path to `generate_primitives`: when chams are off,
  the hook no longer resolves an owner or schema for every map model.
- Kept the fallback owner path needed by current CS2 scene objects, but cached
  entity class hashes per render thread when primitive overrides are active.
- Restricted third-person attachment traversal to actual weapon/utility entity
  classes instead of testing every prop in the scene.
- Skipped backtrack/on-shot scene-object searches while those layers are off.
- Skipped rage prediction for normal guns while the rage master toggle is off.
- Skipped projectile entity collection when every projectile ESP group is off.
- Deferred GIF decoding and audio extraction until the menu is actually opened,
  removing the post-injection media stall while the panel is closed.
- `Development|x64` rebuilt successfully with one MSBuild worker.
- Output SHA-256: `692961CD7C982F25E3B27644646144C0D494E50DCDFE4E408B5E3BAF3E69923A`
- Checkpoint archive: `recovery/ytpavlov-fps-root-fix-2026-08-10.zip`
- Archive SHA-256: `C0795FA934E8B7CC7F2DD54AD4BE99E5A2C8F15911CA1B555A04BF39309E1F70`

## Steam avatar startup crash fix

Date: 2026-08-10 04:36

- Analyzed `cs2.exe.21572.dmp` with the matching private PDB.
- Confirmed the access violation at
  `features::esp::other::detail::avatar_cache::get` line 34: the local-only
  build called `SteamAPI_ISteamFriends_GetMediumFriendAvatar` with a null
  Steam Friends interface.
- Added atomic availability state and null-safe calls for Steam Friends,
  Utils, and User wrappers.
- Spectator rendering now skips avatars without caching the temporary failure
  while Steam profile interfaces are unavailable.
- Added defensive pointer, export, image handle, and image dimension checks.
- `Development|x64` rebuilt successfully with one MSBuild worker.
- Output SHA-256: `0619EB7346211AADC836B85CC436B7AC0F45A7150967AADA1FB4F8C0A4BFF9C4`
- Checkpoint archive: `recovery/ytpavlov-steam-avatar-crash-fix-2026-08-10.zip`
- Archive SHA-256: `3AD4DF1B3C406EF86987DBBEE9F73E647B262D176EC94F1E7AAE2534801DA3BA`

## Persistent 5-7 FPS root fix

Date: 2026-08-10 05:02

- Found 207 `PATTERN` call sites covering 138 different signatures. Successful
  resolutions were not cached, so hot input, prediction, render, and feature
  paths repeatedly scanned complete game modules every tick or frame.
- Made every `PATTERN` call site resolve once and added a process-wide cache so
  duplicate first-time requests share the already resolved address.
- Removed no-op command interpreter, frame input, and D3D11 render-target hooks.
- Avoided lag-record bone capture while rage, legit, backtrack, and on-shot
  consumers are all disabled; cleanup paths still run when layers are disabled.
- Kept the primitive hook's disabled fast path free of diagnostic scope work.
- Evil Morty now preloads while the menu is open and remains visible as a
  static frame below 24 FPS; animation resumes automatically at a safe rate.
- `Development|x64` rebuilt successfully with one MSBuild worker.
- Output SHA-256: `ED25B7661FAC90B27B049BE72F2DACA86B2CBDA86D9EBE81A132E6654721AF79`
- Checkpoint archive: `recovery/ytpavlov-pattern-cache-fps-fix-2026-08-10.zip`
- Archive SHA-256: `9BA180B18AEB5E5886864875064B866E1A51F98A122FA1EDCE8EB18E31F07215`

## Chams and weapon icon stability fix

Date: 2026-08-10

- Master chams now falls back to the primary layer when a saved config has all
  child layers disabled.
- Removed direct primitive draw-order/flag writes from secondary, overlay,
  backtrack, on-shot, and item chams passes. Natural append order now keeps the
  secondary pass behind primary and overlay after the base pass.
- Invalid saved material IDs are normalized before gameplay hooks consume them.
- Replaced the old pink occluded defaults with amber and exposed quick color
  swatches directly beside box and chams rows.
- SVG icons now upload NanoSVG RGBA output directly to D3D11 instead of using a
  render-thread COM/WIC PNG encode/decode round trip.
- Verified all 44 configured equipment icons against the installed CS2 VPK:
  44 matched and 44 contained valid SVG data.
- `Development|x64` rebuilt successfully with one MSBuild worker.
- Output SHA-256: `D62D466581E577CD1CDD24BFA34BEEB45F091D4A3427497B0E33A154BCCB7FED`
- Checkpoint archive: `recovery/ytpavlov-chams-icons-stable-2026-08-10.zip`
- Archive SHA-256: `1BF4A55D7C95F9F4092ED42D9FDF2E2BF91E9ADB774BFED5CBDC929313F98A17`

## ESP overlay visibility-cache crash fix

Date: 2026-08-10 19:09

- Analyzed `cs2.exe.17204.dmp` with the matching private PDB.
- Confirmed the access violation in the manual-mapped DLL at offset
  `0x3C7E53`, inside `overlay::get_info` while its thread-local visibility
  `unordered_map` attempted to clear corrupted storage.
- Removed the dynamic thread-local cache and its allocation/clear path.
- Visibility results now use a fixed 2048-slot cache indexed by the validated
  player-controller entity index; a pawn change resets only that slot.
- Preserved the 75 ms visibility refresh interval and safe uncached fallback
  for controller indices outside the fixed cache.
- `Development|x64` rebuilt successfully with one MSBuild worker, BelowNormal
  priority, and one-CPU affinity.
- Output SHA-256: `5376D2F72997803FEB9CE83754E60CA945477B8807F5390FB1B298E89FB856DC`
- Checkpoint archive: `recovery/ytpavlov-esp-overlay-crash-fix-2026-08-10-1909.zip`
- Archive SHA-256: `04B1B3116C142E2A8F0B0DE0A70A704BA38455F19A96731353224C14D9A04389`

## Chams TLS crash and player weapon icon fix

Date: 2026-08-10 19:36

- Analyzed `cs2.exe.26276.dmp` with the matching DLL and private PDB.
- Confirmed chams entered an exception-dispatch recursion and exhausted the
  render worker stack. The last project frames before recursion were
  `cached_schema_hash`, `generate_primitives`, and `set_shader_param`.
- Removed both remaining compiler `thread_local` caches from the project.
  Manual-mapped modules cannot safely assume TLS has been provisioned on
  pre-existing CS2 render workers.
- Replaced them with allocation-free 4096-slot process caches. Per-slot SRW
  locks protect concurrent render workers while schema reads and entity
  validation remain outside the lock.
- Added a null guard before reading an entity schema name.
- Found the weapon icon regression in config initialization: the blank profile
  writes zero to all uint8 enums and zero maps to player weapon `text` mode.
- Migrated blank/legacy player weapon display values from `text` to `icon`
  after initialization, config loads, resets, and share imports.
- Normalized active weapon names to lowercase before VPK icon lookup.
- Removed six unreferenced stale/corrupt/perf/test build artifacts totaling
  1,281,779,674 bytes. Active intermediates, DLL/PDB, configs, source, and
  recovery data were preserved.
- `Development|x64` rebuilt successfully with one MSBuild worker, BelowNormal
  priority, and one-CPU affinity.
- Output SHA-256: `054A715B04353550170442BEEE69605E63DEF76649A34D94D4D20AA61BCE2097`
- Checkpoint archive: `recovery/ytpavlov-chams-tls-icons-fix-2026-08-10-1936.zip`
- Archive SHA-256: `426C5E23C71DAFEC9FB502E6BD8AB3978043C0EB5E8F508B2B34413EA6BC8D43`

## Backtrack chams crash, ignore-Z, and team skin fix

Date: 2026-08-10 20:25

- Analyzed `cs2.exe.19108.dmp` with the matching DLL and private PDB. The
  access violation was inside `client.dll` after backtrack/on-shot
  `object::create` called the outdated `get_world_group_id` pattern with a
  scene-node pointer that no longer matches the function signature.
- Removed that stale call. Backtrack and on-shot clones now use the verified
  render world-group handle API with the supported world group ID `0`.
- Analyzed `cs2.exe.17504.dmp`; its SDL callback pointer had been corrupted.
  Every player, item, overlay, and translucent chams primitive is now checked
  against its expected scene-object owner before material or color writes.
  Foreign world primitives are skipped instead of being recolored or mutated.
- Fixed the missing wall-visible chams pass. Blank configs initialized every
  material enum to `0` (`liquid`), so secondary layers silently stayed
  depth-tested. Primary/overlay layers now normalize to visible materials and
  secondary layers normalize to their ignore-Z counterparts at config load and
  again at render time.
- Added explicit key and activation-mode controls for legit aim, triggerbot,
  and rage aim settings.
- Gun, knife, and glove changers now invalidate caches on CT/T transitions,
  reject oversized weapon-handle arrays, filter team-specific definitions,
  and verify live fallback skin state before treating a weapon as applied.
- Knife/glove menu selection preserves the other team's compatible choice
  instead of erasing every CT and T definition.
- `Ship|x64` rebuilt successfully with one MSBuild worker, BelowNormal
  priority, and one-CPU affinity in 242.5 seconds.
- Output SHA-256: `4EE2031B667F6510DE41B54859EFAA9677C4F4DF64ED6C79379D118DC67BF558`
- Checkpoint archive: `recovery/ytpavlov-backtrack-chams-team-skins-2026-08-10-2025.zip`
- Archive SHA-256: `BCC302FA782A205E7228AD3F119BB9083CB07543D46110974B089E54F11D50AA`

## Scoreboard weapon, dropped-item ESP, and occlusion fix

Date: 2026-08-10 21:37

- Fixed intermittent scoreboard weapon icons. Panorama no longer rotates a
  working image through invalid `.vsvg_c`/alias candidates; it uses the
  canonical equipment `.svg` path and refreshes cached rows every 250 ms when
  the scoreboard rebuilds them.
- Removed the periodic C++ scoreboard cache reset that caused icon flicker.
  The Panorama row heartbeat now repairs rebuilt rows without re-reading all
  player equipment every tick.
- Removed hidden item overlay/chams/glow master gates that were not exposed by
  the menu. The visible category toggles are now authoritative.
- Blank item profiles enable all six item categories and normalize a zero or
  negative item ESP range to 50 metres. Unknown item groups are rejected before
  config indexing.
- Enemy secondary chams now clears the scene object's occlusion-culling bit
  before primitive generation, allowing the ignore-Z pass to be submitted when
  the model is fully behind geometry.
- Analyzed `cs2.exe.3212.dmp`. The access violation was at
  `client.dll+0x151262B`, where a refcounted object pointer contained `-1`.
  Removed the stale `scene_object+0xC0 = -1` backtrack clone write and the
  matching primitive-owner read. Owner resolution now uses the schema-backed
  `scene_object+0x110 -> CGameSceneNode::m_pOwner` path only.
- `Ship|x64` rebuilt successfully with one MSBuild worker, BelowNormal priority,
  and one-CPU affinity in 176.6 seconds.
- Output SHA-256: `0DE03E6CF2D2A26F0BFED9683CF4077645AD3C18DD0EC9F12BEC9A897044244C`
- Checkpoint archive: `recovery/ytpavlov-scoreboard-itemesp-occlusion-fix-2026-08-10-213833.zip`
- Archive SHA-256: `16EFC2E4743BE970E6ED9EA73729EB788FB956E0396ACE0EBB6AA795BA5A637B`

## Intermittent crash signature and duplicate-injection guard

Date: 2026-08-10 21:47

- Analyzed follow-up dump `cs2.exe.4260.dmp` from `21:28:07`. It has the
  exact same access violation as `cs2.exe.3212.dmp`: `client.dll+0x151262B`
  reads a refcounted pointer whose value is `0xFFFFFFFFFFFFFFFF`.
- Both matching dumps predate the build that removed the stale
  `scene_object+0xC0 = -1` write and owner-handle read. No crash dump exists
  after the corrected DLL build time.
- Compared the ten newest dump signatures. Every other historical project
  crash family maps to an already removed path: stale world-group call,
  foreign primitive mutation, render-worker TLS storage, or visibility cache.
- Added a named process-session mutex in the DLL attach path. A second manual
  map into the same CS2 session now returns failure before CRT, hooks, threads,
  or scene-object managers are initialized.
- Added the same mutex check to the injector so a repeated launch reports that
  ytpavlov is already present and exits before opening/mapping the process.
- The existing injector executable was running and locked during this build,
  so the guarded version was emitted as `bin/ytpavlov_injector_guarded.exe`
  without terminating the user's live CS2/injector processes.
- The live CS2 process started at `21:28:14` and was injected at `21:28:37`,
  before the corrected DLL existed. That live process still contains the old
  mapped code and must not be injected again.
- `Ship|x64` DLL rebuilt successfully with one MSBuild worker, BelowNormal
  priority, and one-CPU affinity in 9.6 seconds.
- DLL SHA-256: `2F5402C9E2319237BB985B0A07F0B83F793E4F7BC2F9C73CB40BBC1F3F81BFAB`
- Guarded injector SHA-256: `969982A65BEB7605BF2679FC6F7D5F15A8698C0A867E8765A972CD3B33D0027E`
- Checkpoint archive: `recovery/ytpavlov-intermittent-crash-guard-2026-08-10-214836.zip`
- Archive SHA-256: `57560F552520438126F43DB2FF7F2993FEEE00A56EEEBDB57006488C1DB5F87C`

## Chams-toggle crash: manual-map unwind registration fix

Date: 2026-08-10 22:32

- Analyzed the new post-build dump `cs2.exe.10588.dmp` from `22:23:03`.
  The access violation was at an unregistered manual-map address
  `0x280793BA365`, reading address `0x7`.
- Matched the dump's 64-byte instruction window uniquely against the built
  DLL. The remote image base was `0x280793A0000` and the crash RVA was
  `0x1A365`, inside `memory::detail::safe_read_impl<c_ui_panel*>`.
- The scoreboard HUD global temporarily contained `UINTPTR_MAX`; adding its
  child-panel offset wrapped the requested address to `0x7`. The chams click
  coincided with this always-running HUD resolver; the failing instruction was
  not in player chams.
- Added a process-wide low/canonical/overflow range check before every
  `safe_read` and `safe_write` dereference. The HUD resolver also rejects
  explicit invalid sentinel values before adding offsets.
- Found the systemic reason `safe_read` did not catch the access violation:
  the manual mapper never registered the x64 PE exception directory. Added
  `RtlAddFunctionTable` before TLS/DLL entry and `RtlDeleteFunctionTable` when
  DLL entry fails.
- Verified the final injector shellcode is `0x2D0` bytes within its `0x1000`
  copy budget. The DLL `.pdata` directory is `0x147FC` bytes, exactly 6,997
  `RUNTIME_FUNCTION` entries with no remainder.
- Verified the final injector import table contains both
  `RtlAddFunctionTable` and `RtlDeleteFunctionTable`.
- `Ship|x64` rebuilt successfully with one worker, BelowNormal priority, and
  one-CPU affinity in 111.0 seconds. Both injector targets rebuilt without
  warnings.
- DLL SHA-256: `02DCD28C081B4416E675A0062B6DFA0C421B18641225F72AF92D2ACEB9A4DE68`
- Standard injector SHA-256: `1850E6A1E3458FFD0FE0D56C4B2C061C1A3EB8795077143C911B947D05FA0240`
- Guarded injector SHA-256: `54B101AF3C537A2B7683F5860E3E43B6038C6CF8F1DAA2F684E6B30FD3635B01`
- Checkpoint archive: `recovery/ytpavlov-chams-toggle-seh-fix-2026-08-10-223420.zip`
- Archive SHA-256: `64E11D631C08A4E75D605ECB9F5B5CC93AD60175E8D6A616F464930173E56F49`
