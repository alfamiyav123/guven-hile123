// Web radar server. Runs on the VDS; nothing here runs on the gaming PC.
//
// Two jobs:
//   POST /feed   -- radar-host.exe pushes the latest snapshot here
//   GET  /       -- viewers load the page
//   GET  /live   -- viewers stream updates (Server-Sent Events)
//
// SSE rather than WebSocket on purpose: the feed is one-way, and SSE is plain
// HTTP, so it survives proxies and needs no extra dependency. `npm install` is
// not required to run this file.
//
//   node server.js
//
// Behind nginx/Caddy for TLS if you want https; this speaks plain HTTP.

'use strict';

const http = require('http');
const fs = require('fs');
const path = require('path');

const PORT = Number(process.env.PORT || 8080);

// Binds to loopback only unless told otherwise. On a gaming PC the server is
// reached through a tunnel, which connects from this machine outward -- nothing
// needs to accept connections from the network, and a socket listening on every
// interface is one router rule away from being reachable by anyone.
//
// On a VDS the whole point is to accept connections, so set HOST=0.0.0.0 there.
const HOST = process.env.HOST || '127.0.0.1';

// Radar arka planlari: kurulu CS2 VPK'sindan cikarilmis 1024x1024 PNG'ler
// + overview metadata. Sunucuyla ayni klasorde `maps/` altinda dururlar.
// Klasor yoksa sayfa izgaraya duser, sunucu yine calisir.
const MAPS_DIR = path.join(__dirname, 'maps');

// Silah / ekipman ikonlari, ayni VPK'dan cikarilmis SVG olarak
// (araclar/radar_ikon.py). Klasor yoksa sayfa ikonsuz calisir.
const ICONS_DIR = path.join(__dirname, 'icons');

const ASSET_DIRS = { maps: MAPS_DIR, icons: ICONS_DIR };
const ASSET_TYPE = {
  '.png':  'image/png',
  '.svg':  'image/svg+xml',
  '.json': 'application/json',
};

// Must match radar-host.ini. Anyone with the link can watch, so rotate it
// between matches if the link gets around.
const FEED_TOKEN = process.env.FEED_TOKEN || 'degistir';

// Optional: require ?t=... from viewers too. Empty means the page is open to
// anyone holding the URL.
const VIEW_TOKEN = process.env.VIEW_TOKEN || '';

// Latest snapshot only. There is no history to keep -- a viewer joining
// mid-match wants the current frame, not the last thousand.
let latest = { map: '', ts: 0, players: [] };
let lastFeedAt = 0;

const viewers = new Set();

function broadcast(payload) {
  const line = `data: ${JSON.stringify(payload)}\n\n`;
  for (const res of viewers) {
    // A viewer whose socket has filled up is dropped rather than allowed to
    // back-pressure the feed; they will reconnect on their own.
    if (!res.write(line)) {
      viewers.delete(res);
      res.end();
    }
  }
}

const server = http.createServer((req, res) => {
  const url = new URL(req.url, 'http://localhost');

  if (req.method === 'POST' && url.pathname === '/feed') {
    let body = '';
    let tooBig = false;

    req.on('data', (chunk) => {
      body += chunk;
      // A malformed or hostile sender must not be able to grow this without
      // bound; 256 KB is far above a full 64-player frame.
      if (body.length > 262144) {
        tooBig = true;
        req.destroy();
      }
    });

    req.on('end', () => {
      if (tooBig) return;

      let data;
      try {
        data = JSON.parse(body);
      } catch {
        res.writeHead(400).end('bad json');
        return;
      }

      if (data.t !== FEED_TOKEN) {
        res.writeHead(403).end('bad token');
        return;
      }

      delete data.t;
      latest = data;
      lastFeedAt = Date.now();

      broadcast(latest);
      res.writeHead(204).end();
    });
    return;
  }

  if (VIEW_TOKEN && url.searchParams.get('t') !== VIEW_TOKEN) {
    res.writeHead(403).end('token gerekli');
    return;
  }

  if (url.pathname === '/live') {
    res.writeHead(200, {
      'Content-Type': 'text/event-stream',
      'Cache-Control': 'no-cache',
      Connection: 'keep-alive',
      'X-Accel-Buffering': 'no',
    });

    res.write('retry: 2000\n\n');
    res.write(`data: ${JSON.stringify(latest)}\n\n`);

    viewers.add(res);
    req.on('close', () => viewers.delete(res));
    return;
  }

  if (url.pathname === '/state') {
    res.writeHead(200, { 'Content-Type': 'application/json' });
    res.end(JSON.stringify({ ...latest, stale: Date.now() - lastFeedAt > 3000 }));
    return;
  }

  // Disk'ten servis ediliyor, sayfaya gomulmuyor: harita basina 1024x1024
  // PNG gomulemeyecek kadar buyuk, ustelik tarayici bunlari harita
  // degisimleri boyunca onbellekte tutuyor.
  //
  // Desen kasten dar: dosya adinda nokta ve bolu isareti gecmiyor, yani istek
  // hedef klasorun disina cikamaz. Klasor adi da sabit bir listeden secildigi
  // icin yol birlestirme keyfi bir dizine acilamiyor.
  const asset = /^\/(maps|icons)\/([a-z0-9_]+)(\.png|\.svg|\.json)$/.exec(url.pathname);
  if (asset) {
    const [, dir, name, ext] = asset;
    fs.readFile(path.join(ASSET_DIRS[dir], name + ext), (err, buf) => {
      if (err) { res.writeHead(404).end('yok'); return; }
      res.writeHead(200, {
        'Content-Type': ASSET_TYPE[ext],
        'Cache-Control': 'public, max-age=86400',
      });
      res.end(buf);
    });
    return;
  }

  if (url.pathname === '/' || url.pathname === '/index.html') {
    res.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8' });
    res.end(PAGE);
    return;
  }

  res.writeHead(404).end('yok');
});

// A heartbeat keeps proxies from closing an idle SSE connection, and tells the
// page the feed went quiet -- a frozen radar and a live one look identical
// otherwise.
setInterval(() => {
  broadcast({ ...latest, stale: Date.now() - lastFeedAt > 3000 });
}, 2000);

server.listen(PORT, HOST, () => {
  console.log(`radar sunucusu ${HOST}:${PORT}`);
  if (HOST === '127.0.0.1') {
    console.log('sadece bu makineden erisilebilir (disari acmak icin tunel kullan)');
  } else {
    console.log('DIKKAT: aga acik dinleniyor -- guvenlik duvari kurali gerekli');
  }
  console.log(`feed token: ${FEED_TOKEN}`);
  if (VIEW_TOKEN) console.log(`izleyici token: ${VIEW_TOKEN}`);
});

const PAGE = `<!doctype html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>YTPAVLOV radar</title>
<style>
  :root {
    color-scheme: dark;
    --bg:#0b0a0f; --panel:#12111a; --line:#221f2e; --dim:#7d7891; --fg:#e9e7f2;
    --ct:#5b9bd5; --t:#d9a441; --bomb:#e5484d; --live:#7fc96b; --money:#8bc98b;
  }
  * { box-sizing:border-box; }
  body { margin:0; background:var(--bg); color:var(--fg);
         font:13px/1.45 "Segoe UI",system-ui,-apple-system,Roboto,sans-serif;
         display:flex; flex-direction:column; height:100vh; overflow:hidden; }

  header { display:flex; align-items:center; gap:14px; padding:0 14px;
           height:46px; background:var(--panel); border-bottom:1px solid var(--line);
           flex:0 0 auto; }
  .brand { font-weight:700; letter-spacing:.14em; font-size:12px; }
  .brand span { color:var(--bomb); }
  .sep { width:1px; height:18px; background:var(--line); }
  .stat { display:flex; align-items:center; gap:6px; color:var(--dim); font-size:12px; }
  .stat b { color:var(--fg); font-weight:600; }
  .dot { width:7px; height:7px; border-radius:50%; background:#524d63; }
  .dot.live { background:var(--live); box-shadow:0 0 6px var(--live); }

  .modes { display:flex; gap:2px; background:#1a1824; padding:2px; border-radius:5px; }
  .modes button { border:0; background:transparent; color:var(--dim); font:inherit;
                  font-size:11px; padding:3px 12px; border-radius:4px; cursor:pointer; }
  .modes button.on { background:#2b2740; color:var(--fg); }

  .bombbar { margin-left:auto; display:flex; align-items:center; gap:8px;
             font-variant-numeric:tabular-nums; font-size:12px; color:var(--dim); }
  .bombbar.hot { color:var(--bomb); }
  .bombbar b { font-size:15px; font-weight:700; }

  main { flex:1; display:flex; min-height:0; }
  #wrap { flex:1; position:relative; min-width:0; }
  canvas { position:absolute; inset:0; width:100%; height:100%; }
  canvas.grab { cursor:grab; } canvas.grabbing { cursor:grabbing; }

  .hint { position:absolute; left:12px; top:12px; display:flex; gap:6px; flex-wrap:wrap; }
  .chip { padding:3px 9px; font-size:11px; background:rgba(18,17,26,.85);
          border:1px solid var(--line); border-radius:4px; color:var(--dim); }

  aside { width:272px; flex:0 0 272px; border-left:1px solid var(--line);
          background:var(--panel); overflow-y:auto; padding:9px; }
  .teamhead { font-size:10px; letter-spacing:.12em; color:var(--dim);
              margin:11px 2px 6px; display:flex; justify-content:space-between; }
  .teamhead:first-child { margin-top:0; }
  .teamhead em { font-style:normal; color:var(--money); }

  .p { display:block; padding:6px 7px; border-radius:5px; margin-bottom:3px;
       text-decoration:none; color:inherit; border:1px solid transparent; }
  .p:hover { background:#191824; border-color:var(--line); }
  .p.dead { opacity:.32; }
  .prow { display:flex; align-items:baseline; gap:5px; }
  .pn { font-size:12px; overflow:hidden; text-overflow:ellipsis; white-space:nowrap;
        flex:1; min-width:0; }
  .ct .pn { color:var(--ct); } .t .pn { color:var(--t); }
  .php { font-size:11px; color:var(--dim); font-variant-numeric:tabular-nums; }
  .sub { display:flex; gap:6px; align-items:baseline; margin-top:2px; font-size:10px;
         color:var(--dim); }
  .sub .w { flex:1; overflow:hidden; text-overflow:ellipsis; white-space:nowrap; }
  /* CS2 ikonlari tek renk; brightness ile panel tonuna cekiliyor. */
  .wi { width:26px; height:12px; object-fit:contain; object-position:left center;
        flex:0 0 26px; filter:brightness(1.6); opacity:.85; }
  .sub .m { color:var(--money); font-variant-numeric:tabular-nums; }
  .bar { height:3px; background:#26232f; border-radius:2px; margin-top:4px;
         overflow:hidden; display:flex; }
  .bar i { display:block; height:100%; }
  .badges { display:flex; gap:3px; }
  .b { font-size:9px; padding:0 4px; border-radius:3px; letter-spacing:.04em;
       background:#2b2740; color:#cfc9df; }
  .b.red { background:var(--bomb); color:#fff; }
  .b.kit { background:#2f6f4f; color:#dff5e6; }
  .empty { color:var(--dim); font-size:12px; text-align:center; padding:20px 0; }
</style>
</head>
<body>
<header>
  <div class="brand">YTPAVLOV<span>.</span></div>
  <div class="sep"></div>
  <div class="stat"><span class="dot" id="dot"></span><span id="status">baglaniyor</span></div>
  <div class="stat">harita <b id="map">-</b></div>
  <div class="stat"><b id="count">0</b> oyuncu</div>
  <div class="modes">
    <button id="m2d" class="on">2B</button>
    <button id="m3d">3B</button>
  </div>
  <div class="modes">
    <button id="sDot" class="on">nokta</button>
    <button id="sChar">karakter</button>
  </div>
  <div class="modes">
    <button id="tName" class="on">isim</button>
    <button id="tCone" class="on">koni</button>
    <button id="tIcon" class="on">ikon</button>
  </div>
  <div class="bombbar" id="bombbar"></div>
</header>
<main>
  <div id="wrap">
    <canvas id="c"></canvas>
    <div class="hint" id="hint"></div>
  </div>
  <aside id="list"></aside>
</main>
<script>
// Overview sayilari, CS2'nin kendi radari icin kullandiklariyla ayni:
//   px = (world.x - posX) / scale
// maps/overviews.json VPK'dan uretiliyor ve asagidaki tablonun ustune biniyor.
const MAPS = {
  de_dust2:    { posX:-2476, posY: 3239, scale:4.4 },
  de_mirage:   { posX:-3230, posY: 1713, scale:5.0 },
  de_inferno:  { posX:-2087, posY: 3870, scale:4.9 },
  de_nuke:     { posX:-3453, posY: 2887, scale:7.0 },
  de_overpass: { posX:-4831, posY: 1781, scale:5.2 },
  de_vertigo:  { posX:-3168, posY: 1762, scale:4.0 },
  de_ancient:  { posX:-2953, posY: 2164, scale:5.0 },
  de_anubis:   { posX:-2796, posY: 3328, scale:5.22 },
  de_train:    { posX:-2308, posY: 2078, scale:4.082 },
};

// Item tanim indeksi -> okunabilir ad. DLL indeks gonderiyor cunku alan zaten
// uint16; her oyuncu icin string tasimak satir basina 30+ bayt daha olurdu.
const WEP = {
  1:'Deagle',2:'Dual Berettas',3:'Five-SeveN',4:'Glock-18',7:'AK-47',8:'AUG',
  9:'AWP',10:'FAMAS',11:'G3SG1',13:'Galil AR',14:'M249',16:'M4A4',17:'MAC-10',
  19:'P90',23:'MP5-SD',24:'UMP-45',25:'XM1014',26:'PP-Bizon',27:'MAG-7',
  28:'Negev',29:'Sawed-Off',30:'Tec-9',31:'Zeus x27',32:'P2000',33:'MP7',
  34:'MP9',35:'Nova',36:'P250',38:'SCAR-20',39:'SG 553',40:'SSG 08',
  41:'Bicak',42:'Bicak',43:'Flash',44:'HE',45:'Duman',46:'Molotov',
  47:'Decoy',48:'Yangin',49:'C4',59:'Bicak',60:'M4A1-S',61:'USP-S',
  63:'CZ75-Auto',64:'R8 Revolver',
  500:'Bayonet',503:'Bicak',505:'Flip',506:'Gut',507:'Karambit',508:'M9 Bayonet',
  509:'Huntsman',512:'Falchion',514:'Bowie',515:'Butterfly',516:'Shadow Daggers',
  517:'Paracord',518:'Survival',519:'Ursus',520:'Navaja',521:'Nomad',
  522:'Stiletto',523:'Talon',525:'Skeleton',526:'Kukri',
};

// bayrak bitleri -- radar_feed.cpp ile ayni sira
const F_ALIVE=1, F_LOCAL=2, F_BOMB=4, F_DEFUSING=8,
      F_HELMET=16, F_DEFUSER=32, F_SCOPED=64, F_FLASHED=128;

fetch('/maps/overviews.json')
  .then(r => r.ok ? r.json() : null)
  .then(m => { if (m) { Object.assign(MAPS, m); draw(); } })
  .catch(() => {});

// Silah ikonlari da ayni VPK'dan cikarilmis SVG'ler. Indeks -> dosya adi
// eslemesi araclar/radar_ikon.py tarafindan uretiliyor; burada elle ikinci bir
// kopya tutulsaydi ikisi zamanla ayrisirdi.
let WEPICON = {};
fetch('/icons/weapons.json')
  .then(r => r.ok ? r.json() : null)
  .then(m => { if (m) { WEPICON = m; render(); } })
  .catch(() => {});

function iconUrl(defIndex) {
  const f = WEPICON[String(defIndex)];
  return f ? '/icons/' + f + '.svg' : null;
}

const mapImages = {};
function mapImage(name) {
  if (!name) return null;
  if (!(name in mapImages)) {
    const im = new Image();
    im.onload = draw;
    im.onerror = () => {};
    im.src = '/maps/' + name + '.png';
    mapImages[name] = im;
  }
  return mapImages[name];
}

const c = document.getElementById('c');
const ctx = c.getContext('2d');
let state = { players: [], map: '' };

// 3B: egik ortografik goruntu. Perspektif yerine bu secildi cunku matematigi
// tam olarak dogrulanabiliyor -- canvas 2B zaten dogru perspektifle doku
// kaplayamaz, ve yanlis kurulmus bir perspektif sessizce carpik cizer.
let mode3d = false;
let spin = 0;            // dikey eksen etrafinda donus (radyan)
let tilt = 0.95;         // yatiklik; 0 = tepeden, ~1.4 = neredeyse yandan
let zoom = 1;

// Gorunum secenekleri. Hepsi cizime bakiyor, veriye degil -- kapatmak akisi
// durdurmuyor, sadece o katmani cizmiyor.
const opt = { shape:'nokta', name:true, cone:true, icon:true };

function setMode(on) {
  mode3d = on;
  document.getElementById('m2d').className = on ? '' : 'on';
  document.getElementById('m3d').className = on ? 'on' : '';
  c.className = on ? 'grab' : '';
  draw();
}
document.getElementById('m2d').onclick = () => setMode(false);
document.getElementById('m3d').onclick = () => setMode(true);

function setShape(s) {
  opt.shape = s;
  document.getElementById('sDot').className  = s === 'nokta' ? 'on' : '';
  document.getElementById('sChar').className = s === 'karakter' ? 'on' : '';
  draw();
}
document.getElementById('sDot').onclick  = () => setShape('nokta');
document.getElementById('sChar').onclick = () => setShape('karakter');

function toggle(id, key, after) {
  const el = document.getElementById(id);
  el.onclick = () => {
    opt[key] = !opt[key];
    el.className = opt[key] ? 'on' : '';
    if (after) after();
    draw();
  };
}
toggle('tName', 'name');
toggle('tCone', 'cone');
toggle('tIcon', 'icon', () => render());

// Oyuncuyu tepeden bakan bir insan silueti olarak cizer: omuz hatti + bas.
// Yon bilgisi zaten koni ile veriliyor, bu yuzden siluet sadece govde.
function drawFigure(g, px, py, col, ang, big) {
  const s = big ? 1.15 : 1;
  g.save();
  g.translate(px, py);
  g.rotate(ang);
  g.fillStyle = col;
  g.strokeStyle = 'rgba(0,0,0,.55)';
  g.lineWidth = 1;

  // govde: omuzlardan bele dogru daralan bir kapsul
  g.beginPath();
  g.ellipse(0, 0, 5.2*s, 3.4*s, 0, 0, 6.284);
  g.fill(); g.stroke();

  // kollar: yon tarafina uzanan iki kisa cizgi
  g.strokeStyle = col;
  g.lineWidth = 1.8*s;
  g.beginPath();
  g.moveTo(2*s, -3*s); g.lineTo(6.5*s, -1.5*s);
  g.moveTo(2*s,  3*s); g.lineTo(6.5*s,  1.5*s);
  g.stroke();

  // bas
  g.fillStyle = col;
  g.strokeStyle = 'rgba(0,0,0,.6)';
  g.lineWidth = 1;
  g.beginPath();
  g.arc(0.5*s, 0, 2.6*s, 0, 6.284);
  g.fill(); g.stroke();
  g.restore();
}

let drag = null;
c.addEventListener('mousedown', e => { if (mode3d) { drag = { x:e.clientX, y:e.clientY, s:spin, t:tilt }; c.className='grabbing'; } });
addEventListener('mouseup', () => { if (drag) { drag = null; c.className = mode3d ? 'grab' : ''; } });
addEventListener('mousemove', e => {
  if (!drag) return;
  spin = drag.s + (e.clientX - drag.x) * 0.006;
  tilt = Math.max(0.15, Math.min(1.45, drag.t + (e.clientY - drag.y) * 0.004));
  draw();
});
c.addEventListener('wheel', e => {
  if (!mode3d) return;
  e.preventDefault();
  zoom = Math.max(0.5, Math.min(3, zoom * (e.deltaY < 0 ? 1.1 : 0.9)));
  draw();
}, { passive:false });

function fit() {
  const r = c.parentElement.getBoundingClientRect();
  const dpr = window.devicePixelRatio || 1;
  c.width = r.width * dpr; c.height = r.height * dpr;
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  ctx.__dpr = dpr;
  draw();
}
addEventListener('resize', fit);

// Cok katli haritalarda hangi kat cizilecek. Referans once yerel oyuncu, o yoksa
// yasayanlarin ORTANCA yuksekligi -- ortalama degil, cunku asansor boslugundaki
// tek bir oyuncu butun haritayi alt kata cevirebilirdi.
function activeLayer(ov, players) {
  if (!ov || ov.lowerBelowZ === undefined) return { suffix:'', lower:false };
  const alive = players.filter(p => (p.f & F_ALIVE) !== 0);
  const me = alive.find(p => (p.f & F_LOCAL) !== 0);
  let z;
  if (me) z = me.z;
  else if (alive.length) {
    const zs = alive.map(p => p.z).sort((a, b) => a - b);
    z = zs[Math.floor(zs.length / 2)];
  } else return { suffix:'', lower:false };
  return z < ov.lowerBelowZ ? { suffix:'_lower', lower:true } : { suffix:'', lower:false };
}

// 1024'luk radar uzayindan ekrana. 2B'de birebir; 3B'de once dikey eksen
// etrafinda dondurulup sonra Y ekseninde cos(tilt) ile basiliyor.
function makeView(w, h) {
  const span = 1024;
  if (!mode3d) {
    const k = Math.min(w, h) / span;
    const ox = (w - span*k)/2, oy = (h - span*k)/2;
    return {
      span, k, flat:true,
      ground: (u, v) => [ox + u*k, oy + v*k],
      lift: 0,
    };
  }
  const k = Math.min(w, h) / span * 0.78 * zoom;
  const cx = w/2, cy = h/2;
  const cs = Math.cos(spin), sn = Math.sin(spin), ct = Math.cos(tilt);
  return {
    span, k, flat:false,
    ground: (u, v) => {
      const x = (u - span/2) * k, y = (v - span/2) * k;
      return [cx + x*cs - y*sn, cy + (x*sn + y*cs) * ct];
    },
    // Yukseklik ekranda yalniz dusey kayma; egiklik arttikca azaliyor.
    lift: Math.sin(tilt) * k,
  };
}

function draw() {
  const w = c.clientWidth, h = c.clientHeight;
  if (!w || !h) return;
  ctx.clearRect(0, 0, w, h);

  const ov = MAPS[state.map];
  const players = state.players || [];
  const hint = document.getElementById('hint');

  if (!ov) {
    hint.innerHTML = '';
    ctx.fillStyle = '#6f6a80'; ctx.font = '13px system-ui'; ctx.textAlign = 'center';
    ctx.fillText(state.map ? state.map + ' icin harita verisi yok' : 'harita bekleniyor', w/2, h/2);
    return;
  }

  const lay = activeLayer(ov, players);
  const chips = [];
  if (lay.lower) chips.push('alt kat');
  if (mode3d) chips.push('surukle: dondur / tekerlek: yakinlastir');
  hint.innerHTML = chips.map(t => '<span class="chip">' + t + '</span>').join('');

  const V = makeView(w, h);
  const span = V.span;
  const img = mapImage(state.map + lay.suffix);

  // --- zemin ---
  if (img && img.complete && img.naturalWidth) {
    if (V.flat) {
      const [x0, y0] = V.ground(0, 0);
      ctx.drawImage(img, x0, y0, span*V.k, span*V.k);
    } else {
      // Ayni donusum matrisi goruntuye de uygulaniyor, boylece zemin ile
      // oyuncular tek bir uzayda kaliyor.
      const cs = Math.cos(spin), sn = Math.sin(spin), ct = Math.cos(tilt);
      ctx.save();
      ctx.translate(w/2, h/2);
      ctx.transform(cs*V.k, sn*V.k*ct, -sn*V.k, cs*V.k*ct, 0, 0);
      ctx.globalAlpha = 0.95;
      ctx.drawImage(img, -span/2, -span/2, span, span);
      ctx.restore();
      ctx.globalAlpha = 1;
    }
  } else {
    ctx.strokeStyle = '#1c1a26'; ctx.lineWidth = 1;
    for (let i = 0; i <= 8; i++) {
      const a = V.ground(i/8*span, 0), b = V.ground(i/8*span, span);
      const d = V.ground(0, i/8*span), e = V.ground(span, i/8*span);
      ctx.beginPath(); ctx.moveTo(a[0],a[1]); ctx.lineTo(b[0],b[1]); ctx.stroke();
      ctx.beginPath(); ctx.moveTo(d[0],d[1]); ctx.lineTo(e[0],e[1]); ctx.stroke();
    }
  }

  const toU = (x) => (x - ov.posX) / ov.scale;
  const toV = (y) => (ov.posY - y) / ov.scale;

  // 3B'de yukseklik referansi: yasayanlarin en alcagi. Mutlak z harita basina
  // cok farkli (vertigo 11700 civari), o yuzden gorece alinmali.
  let z0 = 0;
  if (!V.flat) {
    const zs = players.filter(p => p.f & F_ALIVE).map(p => p.z);
    if (zs.length) z0 = Math.min.apply(null, zs);
  }
  const zScale = 1 / (ov.scale || 1);
  const proj = (x, y, z) => {
    const g = V.ground(toU(x), toV(y));
    if (V.flat) return [g[0], g[1], g[0], g[1]];
    const up = (z - z0) * zScale * V.lift;
    return [g[0], g[1] - up, g[0], g[1]];
  };

  // --- bomba ---
  const b = state.bomb;
  if (b && (b.s === 1 || b.s === 2)) {
    const [bx, by, gx, gy] = proj(b.x, b.y, b.z);
    if (!V.flat && by !== gy) {
      ctx.strokeStyle = 'rgba(229,72,77,.45)'; ctx.lineWidth = 1;
      ctx.beginPath(); ctx.moveTo(gx, gy); ctx.lineTo(bx, by); ctx.stroke();
    }
    if (b.s === 2) {
      const t = b.t > 0 ? b.t : 0;
      const rate = t > 10 ? 1000 : (t > 5 ? 500 : 250);
      ctx.globalAlpha = 0.45 + 0.55 * Math.abs(Math.sin(Date.now() / rate * Math.PI));
      ctx.strokeStyle = '#e5484d'; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.arc(bx, by, 11, 0, 6.284); ctx.stroke();
      ctx.globalAlpha = 1;
    }
    ctx.fillStyle = '#e5484d';
    ctx.beginPath(); ctx.arc(bx, by, 6, 0, 6.284); ctx.fill();
    ctx.fillStyle = '#fff'; ctx.font = 'bold 8px system-ui'; ctx.textAlign = 'center';
    ctx.fillText('C4', bx, by + 3);
  }

  // --- oyuncular ---
  // 3B'de arkadakiler once cizilsin diye ekran Y'sine gore siralaniyor.
  const order = players.slice();
  if (!V.flat) {
    order.sort((p, q) => proj(p.x,p.y,p.z)[1] - proj(q.x,q.y,q.z)[1]);
  }

  for (const p of order) {
    const [px, py, gx, gy] = proj(p.x, p.y, p.z);
    const alive = (p.f & F_ALIVE) !== 0, me = (p.f & F_LOCAL) !== 0;
    const col = p.tm === 3 ? '#5b9bd5' : '#d9a441';

    if (!alive) {
      ctx.globalAlpha = 0.3; ctx.strokeStyle = col; ctx.lineWidth = 1.5;
      ctx.beginPath();
      ctx.moveTo(px-3, py-3); ctx.lineTo(px+3, py+3);
      ctx.moveTo(px+3, py-3); ctx.lineTo(px-3, py+3);
      ctx.stroke(); ctx.globalAlpha = 1;
      continue;
    }

    // 3B: zeminden oyuncuya dikme, yuksekligi okunabilir kilar.
    if (!V.flat) {
      ctx.strokeStyle = col + '55'; ctx.lineWidth = 1;
      ctx.beginPath(); ctx.moveTo(gx, gy); ctx.lineTo(px, py); ctx.stroke();
      ctx.fillStyle = 'rgba(0,0,0,.35)';
      ctx.beginPath(); ctx.ellipse(gx, gy, 4, 4*Math.cos(tilt), 0, 0, 6.284); ctx.fill();
    }

    // Bakis konisi. Dunya acisi 0 = +x. Ekranda py dunya y'sinin TERSI yonde
    // buyudugu icin aci negatifleniyor; 3B'de bir de sahne donusu ekleniyor.
    const a = p.a * Math.PI / 180;
    const screenA = -a + (V.flat ? 0 : spin);

    if (opt.cone) {
      const len = V.flat ? 34 : 26, fov = 0.55;
      const grad = ctx.createRadialGradient(px, py, 0, px, py, len);
      grad.addColorStop(0, col + 'aa');
      grad.addColorStop(1, col + '00');
      ctx.fillStyle = grad;
      ctx.beginPath();
      ctx.moveTo(px, py);
      ctx.arc(px, py, len, screenA - fov, screenA + fov);
      ctx.closePath(); ctx.fill();
    }

    if (opt.shape === 'karakter') {
      drawFigure(ctx, px, py, col, screenA, me);
      if (me) {
        ctx.strokeStyle = '#ffffff'; ctx.lineWidth = 1.5;
        ctx.beginPath(); ctx.arc(px, py, 9, 0, 6.284); ctx.stroke();
      }
    } else {
      ctx.fillStyle = col;
      ctx.beginPath(); ctx.arc(px, py, me ? 5.5 : 4.5, 0, 6.284); ctx.fill();
      ctx.strokeStyle = me ? '#ffffff' : 'rgba(0,0,0,.55)';
      ctx.lineWidth = me ? 2 : 1;
      ctx.stroke();
    }

    // Bomba tasiyan / defuse eden: kirmizi halka. Defuse kiti olan CT: yesil.
    if ((p.f & F_BOMB) || (p.f & F_DEFUSING)) {
      ctx.strokeStyle = '#e5484d'; ctx.lineWidth = 1.5;
      ctx.beginPath(); ctx.arc(px, py, 8.5, 0, 6.284); ctx.stroke();
    } else if (p.f & F_DEFUSER) {
      ctx.strokeStyle = '#4fae7a'; ctx.lineWidth = 1.5;
      ctx.beginPath(); ctx.arc(px, py, 8.5, 0, 6.284); ctx.stroke();
    }

    // Flash yiyen beyaz hale, dubinli olan ince uzun cizgi.
    if (p.f & F_FLASHED) {
      ctx.strokeStyle = 'rgba(255,255,255,.85)'; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.arc(px, py, 11.5, 0, 6.284); ctx.stroke();
    }
    if (p.f & F_SCOPED) {
      ctx.strokeStyle = col; ctx.lineWidth = 1;
      ctx.beginPath();
      ctx.moveTo(px + Math.cos(screenA)*11, py + Math.sin(screenA)*11);
      ctx.lineTo(px + Math.cos(screenA)*30, py + Math.sin(screenA)*30);
      ctx.stroke();
    }

    const nm = opt.name ? (p.n || '') : '';
    if (nm) {
      const up = opt.shape === 'karakter' ? 14.5 : 10.5;
      ctx.font = '10px system-ui'; ctx.textAlign = 'center';
      ctx.fillStyle = 'rgba(0,0,0,.65)';
      ctx.fillText(nm, px + 1, py - up + 1);
      ctx.fillStyle = '#e9e7f2';
      ctx.fillText(nm, px, py - up);
    }
  }
  ctx.globalAlpha = 1;
}

function esc(s) {
  return String(s === undefined || s === null ? '' : s).replace(/[<>&"]/g,
    ch => ({ '<':'&lt;', '>':'&gt;', '&':'&amp;', '"':'&quot;' }[ch]));
}

function teamBlock(title, arr) {
  if (!arr.length) return '';
  const alive = arr.filter(p => (p.f & F_ALIVE) !== 0).length;
  const cash = arr.reduce((s, p) => s + (p.mn || 0), 0);
  let html = '<div class="teamhead"><span>' + title + '</span>' +
             '<span>' + alive + '/' + arr.length +
             ' &nbsp; <em>$' + cash + '</em></span></div>';

  for (const p of arr) {
    const live = (p.f & F_ALIVE) !== 0;
    const cls = (p.tm === 3 ? 'ct' : 't') + (live ? '' : ' dead');
    const hp = Math.max(0, Math.min(100, p.hp || 0));
    const ar = Math.max(0, Math.min(100, p.ar || 0));
    const hpcol = hp > 50 ? '#7fc96b' : (hp > 20 ? '#d9a441' : '#e5484d');

    const badges = [];
    if (p.f & F_BOMB)     badges.push('<span class="b red">C4</span>');
    if (p.f & F_DEFUSING) badges.push('<span class="b red">DEFUSE</span>');
    if (p.f & F_DEFUSER)  badges.push('<span class="b kit">KIT</span>');
    if (p.f & F_HELMET)   badges.push('<span class="b">KASK</span>');
    if (p.f & F_SCOPED)   badges.push('<span class="b">DURBUN</span>');
    if (p.f & F_FLASHED)  badges.push('<span class="b">FLASH</span>');

    const wep = WEP[p.w] || '';
    const ammo = (p.amx > 0) ? (' ' + p.am + '/' + p.rs) : '';

    // Steam profili yeni sekmede. noopener olmadan acilan sayfa window.opener
    // uzerinden bu sayfaya erisebiliyor.
    const known = p.id && p.id !== '0';
    const open = known ? ' href="https://steamcommunity.com/profiles/' + esc(p.id) +
                         '" target="_blank" rel="noopener noreferrer"' : '';

    // Ikon yuklenemezse satir ikonsuz kalsin, kirik gorsel simgesi cikmasin.
    const iu = opt.icon ? iconUrl(p.w) : null;
    const ico = iu ? '<img class="wi" src="' + iu + '" alt="" ' +
                     'onerror="this.style.display=&quot;none&quot;">' : '';

    html += '<a class="p ' + cls + '"' + open + '>' +
      '<div class="prow"><span class="pn">' + esc(p.n) + '</span>' +
        '<span class="php">' + (live ? hp : '-') + '</span></div>' +
      '<div class="sub">' + ico + '<span class="w">' + esc(wep + ammo) + '</span>' +
        '<span class="m">$' + (p.mn || 0) + '</span>' +
        '<span>' + (p.pg || 0) + 'ms</span></div>' +
      (badges.length ? '<div class="sub badges">' + badges.join('') + '</div>' : '') +
      '<div class="bar">' +
        '<i style="width:' + (live ? hp : 0) + '%;background:' + hpcol + '"></i>' +
        '<i style="width:' + (live ? Math.min(ar, 100 - hp) : 0) + '%;background:#4a7fb5"></i>' +
      '</div></a>';
  }
  return html;
}

function render() {
  const players = state.players || [];
  document.getElementById('map').textContent = state.map || '-';
  document.getElementById('count').textContent = players.length;

  const live = !state.stale;
  document.getElementById('dot').className = 'dot' + (live ? ' live' : '');
  document.getElementById('status').textContent = live ? 'canli' : 'veri gelmiyor';

  const bb = document.getElementById('bombbar');
  const b = state.bomb;
  if (b && b.s === 2) {
    const t = Math.max(0, b.t);
    bb.className = 'bombbar' + (t <= 10 ? ' hot' : '');
    bb.innerHTML = 'BOMBA <b>' + t.toFixed(1) + '</b>';
  } else if (b && b.s === 3) {
    bb.className = 'bombbar'; bb.textContent = 'bomba etkisiz birakildi';
  } else if (b && b.s === 4) {
    bb.className = 'bombbar hot'; bb.textContent = 'bomba patladi';
  } else {
    bb.className = 'bombbar'; bb.textContent = '';
  }

  const el = document.getElementById('list');
  el.innerHTML = players.length
    ? teamBlock('TERORIST', players.filter(p => p.tm === 2)) +
      teamBlock('KARSI TERORIST', players.filter(p => p.tm === 3))
    : '<div class="empty">oyuncu yok</div>';

  draw();
}

const es = new EventSource('/live' + location.search);
es.onmessage = (e) => { state = JSON.parse(e.data); render(); };
es.onerror = () => {
  document.getElementById('status').textContent = 'baglanti koptu';
  document.getElementById('dot').className = 'dot';
};

// Bomba nabzi icin surekli kare. Veri 10 Hz geliyor, cizim ondan bagimsiz --
// aksi halde nabiz saniyede 10 kez sicrardi.
(function loop() { draw(); requestAnimationFrame(loop); })();

fit();
</script>
</body>
</html>`;
