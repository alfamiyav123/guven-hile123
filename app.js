const pageContent = document.getElementById("pageContent");
const pageTitle = document.getElementById("pageTitle");
const pageEyebrow = document.getElementById("pageEyebrow");
const toast = document.getElementById("toast");
const toastTitle = document.getElementById("toastTitle");
const toastMessage = document.getElementById("toastMessage");

const checkIcon = `<svg viewBox="0 0 24 24"><path d="m6 12 4 4 8-8"/></svg>`;
let toastTimer;

function showToast(title, message) {
  toastTitle.textContent = title;
  toastMessage.textContent = message;
  toast.classList.add("show");
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => toast.classList.remove("show"), 2800);
}

function renderHome() {
  pageEyebrow.textContent = "UYE MERKEZI";
  pageTitle.innerHTML = `Tekrar hos geldin, <span>Aras.</span>`;
  pageContent.replaceChildren(document.getElementById("homeTemplate").content.cloneNode(true));

  document.getElementById("launchButton").addEventListener("click", (event) => {
    const button = event.currentTarget;
    const small = button.querySelector("small");
    const strong = button.querySelector("strong");
    if (button.classList.contains("loading")) return;
    button.classList.add("loading");
    small.textContent = "DOGRULANIYOR";
    strong.textContent = "Cihaz imzasi kontrol ediliyor";
    setTimeout(() => {
      small.textContent = "ERISIM VERILDI";
      strong.textContent = "Oturum hazir";
      button.classList.remove("loading");
      showToast("Erisim dogrulandi", "Imzali calistirma bileti 60 saniye icin hazir.");
    }, 1350);
  });
}

function renderReleases() {
  pageEyebrow.textContent = "SURUM KASASI";
  pageTitle.innerHTML = `Yetkine acik <span>paketler.</span>`;
  const releases = [
    ["VI", "Black Vault", "Build 2.8.14 / Kararli", "KULLANILABILIR", true],
    ["V", "Golden Core", "Build 2.7.9 / Kararli", "KULLANILABILIR", true],
    ["IV", "Nightfall", "Build 2.6.3 / Arsiv", "KULLANILABILIR", true],
    ["III", "Tactical", "Build 2.5.1 / Arsiv", "KULLANILABILIR", true],
    ["II", "Essentials", "Build 2.4.8 / Arsiv", "KULLANILABILIR", true],
    ["I", "Entry", "Build 2.2.0 / Eski", "KULLANILABILIR", true]
  ];
  pageContent.innerHTML = `
    <div class="generic-page page-enter">
      <section class="panel glass-card">
        <div class="panel-heading"><div><small>IMZALI DAGITIM</small><h2>Surumler</h2><p>Seviyen altındaki tum paketlere erisebilirsin. Her indirme cihaza bagli, kisa sureli bir biletle acilir.</p></div><span class="access-badge">SEVIYE VI</span></div>
        <div class="release-list">${releases.map(item => `<div class="release-row${item[4] ? "" : " locked"}"><div class="release-level">${item[0]}</div><div><strong>${item[1]}</strong><span>${item[2]}</span></div><span class="row-state ${item[4] ? "open" : ""}">${item[3]}</span></div>`).join("")}</div>
      </section>
      <aside class="panel glass-card side-summary"><div class="panel-heading"><div><small>YETKI OZETI</small><h2>Obsidyen</h2></div></div><div class="summary-orb"><strong>VI</strong></div><div class="summary-lines"><div><span>Acik paket</span><strong>6 / 6</strong></div><div><span>Guncelleme kanali</span><strong>Kararli</strong></div><div><span>Indirme bileti</span><strong>60 saniye</strong></div><div><span>Paket imzasi</span><strong>Ed25519</strong></div></div></aside>
    </div>`;
}

function renderSecurity() {
  pageEyebrow.textContent = "CIHAZ GUVENLIGI";
  pageTitle.innerHTML = `Bu bilgisayar <span>dogrulandi.</span>`;
  const checks = [
    ["TPM cihaz anahtari", "Disari aktarilamayan anahtar etkin", "DOGRULANDI"],
    ["Windows oturumu", "Yerel belirtec DPAPI ile korumali", "KORUMALI"],
    ["Paket butunlugu", "Build 2.8.14 imzasi gecerli", "GECERLI"],
    ["Aktif oturum", "Baska bir cihazda oturum yok", "TEK CIHAZ"]
  ];
  pageContent.innerHTML = `
    <div class="generic-page page-enter">
      <section class="panel glass-card">
        <div class="panel-heading"><div><small>GUVEN ZINCIRI</small><h2>Guvenlik kontrolleri</h2><p>Client her calistirmada sunucudan gelen rastgele istegi bu bilgisayarin TPM anahtariyla imzalar.</p></div><span class="access-badge">4 / 4 GECTI</span></div>
        <div class="security-list">${checks.map(item => `<div class="security-row"><div class="security-icon">${checkIcon}</div><div><strong>${item[0]}</strong><span>${item[1]}</span></div><span class="row-state open">${item[2]}</span></div>`).join("")}</div>
      </section>
      <aside class="panel glass-card side-summary"><div class="panel-heading"><div><small>KAYITLI CIHAZ</small><h2>DESKTOP-7K2A</h2><p>Cihaz degisikligi yonetici onayi gerektirir.</p></div></div><div class="summary-orb"><strong>TPM</strong></div><div class="summary-lines"><div><span>Ilk kayit</span><strong>08.08.2026</strong></div><div><span>Son dogrulama</span><strong>Simdi</strong></div><div><span>Risk puani</span><strong class="accent-text">Dusuk</strong></div></div><button class="ghost-button" data-action="verify">Yeniden dogrula</button></aside>
    </div>`;
}

function renderNews() {
  pageEyebrow.textContent = "PAVLOV HABERLER";
  pageTitle.innerHTML = `Degisiklikler ve <span>duyurular.</span>`;
  const news = [
    ["13 AGU", "Black Vault 2.8.14 yayinda", "Arayuz, log sistemi ve kararlilik guncellemeleri tamamlandi."],
    ["12 AGU", "Cihaz politikasi yenilendi", "Hesap basina tek aktif cihaz ve panelden sifirlama akisi eklendi."],
    ["10 AGU", "Katıl seviyeleri eslestiriliyor", "Altı uyelik seviyesinin otomatik yetki tablosu hazirlaniyor."],
    ["08 AGU", "Pavlov Client gelistirmesi basladi", "Yeni dagitim ve uyelik merkezinin ilk tasarim calismasi."]
  ];
  pageContent.innerHTML = `<div class="generic-page page-enter"><section class="panel glass-card"><div class="panel-heading"><div><small>DEGISIKLIK GUNLUGU</small><h2>Duyurular</h2><p>Yeni surumler, bakim zamanlari ve hesap duyurulari burada gorunecek.</p></div></div><div class="news-list">${news.map(item => `<div class="news-row"><time class="news-date">${item[0]}</time><div><strong>${item[1]}</strong><span>${item[2]}</span></div><span class="row-state">OKU →</span></div>`).join("")}</div></section><aside class="panel glass-card side-summary"><div class="panel-heading"><div><small>SISTEM DURUMU</small><h2>Tum servisler aktif</h2></div></div><div class="summary-orb"><strong>100%</strong></div><div class="summary-lines"><div><span>Kimlik servisi</span><strong>Aktif</strong></div><div><span>Surum deposu</span><strong>Aktif</strong></div><div><span>YouTube senkronu</span><strong>Aktif</strong></div></div></aside></div>`;
}

function renderSettings() {
  pageEyebrow.textContent = "CLIENT AYARLARI";
  pageTitle.innerHTML = `Deneyimi <span>ozellestir.</span>`;
  pageContent.innerHTML = `
    <div class="generic-page page-enter">
      <section class="panel glass-card">
        <div class="panel-heading"><div><small>TERCIHLER</small><h2>Ayarlar</h2><p>Bu kontroller prototipte calisir; gercek client'te yerel olarak saklanir.</p></div></div>
        <div class="settings-list">
          <div class="setting-row"><div><strong>Windows ile baslat</strong><span>Client oturum acildiginda hazir olsun</span></div><button class="toggle" aria-label="Windows ile baslat"></button></div>
          <div class="setting-row"><div><strong>Otomatik guncelle</strong><span>Yeni kararli paketleri arka planda indir</span></div><button class="toggle on" aria-label="Otomatik guncelle"></button></div>
          <div class="setting-row"><div><strong>Guvenlik bildirimleri</strong><span>Yeni oturum ve cihaz isteklerini goster</span></div><button class="toggle on" aria-label="Guvenlik bildirimleri"></button></div>
          <div class="setting-row"><div><strong>Azaltilmis hareket</strong><span>Arayuz animasyonlarini sinirla</span></div><button class="toggle" aria-label="Azaltilmis hareket"></button></div>
        </div>
      </section>
      <aside class="panel glass-card side-summary"><div class="panel-heading"><div><small>GORUNUM</small><h2>Amber Vault</h2><p>Mevcut Pavlov panelinin varsayilan temasiyla eslesir.</p></div></div><div class="summary-orb"><strong>AV</strong></div><div class="summary-lines"><div><span>Vurgu</span><strong class="accent-text">#E8B868</strong></div><div><span>Yazi tipi</span><strong>Space Grotesk</strong></div><div><span>Arayuz dili</span><strong>Turkce</strong></div></div></aside>
    </div>`;
}

const renderers = {
  home: renderHome,
  releases: renderReleases,
  security: renderSecurity,
  news: renderNews,
  settings: renderSettings
};

function navigate(page) {
  document.querySelectorAll(".nav-item").forEach(item => item.classList.toggle("active", item.dataset.page === page));
  renderers[page]();
}

document.querySelectorAll(".nav-item").forEach(item => item.addEventListener("click", () => navigate(item.dataset.page)));

document.addEventListener("click", (event) => {
  const action = event.target.closest("[data-action]")?.dataset.action;
  const destination = event.target.closest("[data-go]")?.dataset.go;
  if (action === "verify") showToast("Kontrol tamamlandi", "Cihaz ve paket imzalari gecerli.");
  if (destination) navigate(destination);
  if (event.target.closest(".notification-button")) showToast("2 yeni bildirim", "Son surum ve cihaz politikasi duyurulari hazir.");
  if (event.target.closest(".toggle")) event.target.closest(".toggle").classList.toggle("on");
});

renderHome();
