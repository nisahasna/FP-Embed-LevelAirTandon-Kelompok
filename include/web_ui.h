#pragma once

const char WEB_UI_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Level Air Tandon</title>
<style>
  :root {
    --bg: #0f172a;
    --card: #1e293b;
    --border: #334155;
    --text: #f1f5f9;
    --muted: #94a3b8;
    --accent: #38bdf8;
    --water-top: #38bdf8;
    --water-bot: #0369a1;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body {
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
    background: var(--bg);
    color: var(--text);
    line-height: 1.4;
    padding: 14px;
    max-width: 960px;
    margin: 0 auto;
  }
  header {
    display: flex;
    flex-wrap: wrap;
    justify-content: space-between;
    align-items: center;
    gap: 10px;
    margin-bottom: 14px;
    padding-bottom: 12px;
    border-bottom: 1px solid var(--border);
  }
  header h1 { font-size: 1.25rem; font-weight: 700; }
  .head-right {
    display: flex;
    flex-wrap: wrap;
    align-items: center;
    gap: 8px;
  }
  .badge {
    display: inline-flex;
    align-items: center;
    padding: 6px 11px;
    border-radius: 999px;
    font-size: 0.78rem;
    font-weight: 600;
    background: rgba(148,163,184,0.16);
    color: #cbd5e1;
    border: 1px solid rgba(148,163,184,0.35);
  }
  .badge.aktif {
    background: rgba(56,189,248,0.14);
    color: var(--accent);
    border-color: rgba(56,189,248,0.35);
  }
  .badge.offline {
    background: rgba(239,68,68,0.15);
    color: #fca5a5;
    border-color: rgba(239,68,68,0.4);
  }
  button {
    border: none;
    border-radius: 8px;
    padding: 7px 13px;
    font-size: 0.82rem;
    font-weight: 600;
    cursor: pointer;
    color: #fff;
  }
  button:disabled { opacity: 0.45; cursor: not-allowed; }
  .btn-start { background: #15803d; }
  .btn-stop { background: #b91c1c; }
  .grid {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(280px, 1fr));
    gap: 12px;
    margin-bottom: 12px;
  }
  .card {
    background: var(--card);
    border: 1px solid var(--border);
    border-radius: 14px;
    padding: 16px;
    margin-bottom: 12px;
  }
  .grid .card { margin-bottom: 0; }
  .card-title {
    font-size: 0.8rem;
    font-weight: 600;
    color: var(--muted);
    text-transform: uppercase;
    letter-spacing: 0.04em;
    margin-bottom: 12px;
  }
  .tank-wrap {
    display: flex;
    align-items: center;
    gap: 18px;
    flex-wrap: wrap;
    justify-content: center;
  }
  .tank {
    position: relative;
    width: 132px;
    height: 186px;
    border: 3px solid #64748b;
    border-radius: 12px 12px 18px 18px;
    background: #0b1220;
    overflow: hidden;
    flex-shrink: 0;
  }
  .tank-water {
    position: absolute;
    left: 0;
    right: 0;
    bottom: 0;
    height: 0%;
    background: linear-gradient(180deg, var(--water-top) 0%, var(--water-bot) 100%);
    transition: height 0.7s ease-in-out;
  }
  .tank-water::before {
    content: "";
    position: absolute;
    top: -6px;
    left: -10%;
    width: 120%;
    height: 12px;
    border-radius: 50%;
    background: rgba(125,211,252,0.55);
  }
  .tank-marks {
    position: absolute;
    inset: 0;
    pointer-events: none;
    display: flex;
    flex-direction: column;
    justify-content: space-between;
    padding: 8px 6px;
    font-size: 0.65rem;
    color: rgba(241,245,249,0.55);
  }
  .tank-marks span { border-top: 1px dashed rgba(255,255,255,0.18); padding-top: 1px; }
  .tank-marks span:first-child { border-top: none; }
  .tank-pct {
    position: absolute;
    inset: 0;
    display: flex;
    align-items: center;
    justify-content: center;
    font-size: 1.7rem;
    font-weight: 800;
    text-shadow: 0 2px 8px rgba(0,0,0,0.65);
  }
  .tank-metrics {
    flex: 1;
    min-width: 135px;
    display: flex;
    flex-direction: column;
    gap: 8px;
  }
  .metric-row {
    background: var(--bg);
    border: 1px solid #283548;
    border-radius: 10px;
    padding: 8px 12px;
  }
  .metric-row .lbl { font-size: 0.72rem; color: var(--muted); }
  .metric-row .val { font-size: 1.12rem; font-weight: 700; }
  .stats-grid {
    display: grid;
    grid-template-columns: repeat(2, 1fr);
    gap: 8px;
  }
  .stat-box {
    background: var(--bg);
    border: 1px solid #283548;
    border-radius: 10px;
    padding: 10px;
  }
  .stat-box .lbl { font-size: 0.72rem; color: var(--muted); }
  .stat-box .val { font-size: 0.98rem; font-weight: 700; margin-top: 2px; }
  .pings {
    display: flex;
    flex-wrap: wrap;
    gap: 6px;
    margin-top: 12px;
  }
  .ping-pill {
    font-size: 0.74rem;
    padding: 4px 8px;
    border-radius: 8px;
    background: var(--bg);
    border: 1px solid #283548;
  }
  .ping-pill.fail { color: #fca5a5; border-color: rgba(239,68,68,0.45); }
  .chart-wrap {
    width: 100%;
    height: 185px;
    background: var(--bg);
    border: 1px solid #283548;
    border-radius: 10px;
    padding: 8px;
  }
  .chart-wrap svg { width: 100%; height: 100%; display: block; }
  .form-grid {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(150px, 1fr));
    gap: 8px;
  }
  label {
    display: flex;
    flex-direction: column;
    gap: 4px;
    font-size: 0.75rem;
    color: var(--muted);
  }
  input {
    background: var(--bg);
    color: var(--text);
    border: 1px solid var(--border);
    border-radius: 8px;
    padding: 7px 10px;
    font-size: 0.86rem;
    width: 100%;
  }
  input:focus { outline: none; border-color: var(--accent); }
  .calc-result {
    margin-top: 12px;
    background: var(--bg);
    border: 1px solid rgba(56,189,248,0.35);
    border-radius: 12px;
    padding: 12px;
    display: grid;
    grid-template-columns: repeat(3, 1fr);
    gap: 10px;
    text-align: center;
  }
  .calc-result .big { font-size: 1.2rem; font-weight: 800; color: var(--accent); }
  .calc-result .sub { font-size: 0.72rem; color: var(--muted); }
</style>
</head>
<body>
  <header>
    <h1>Level Air Tandon</h1>
    <div class="head-right">
      <span class="badge" id="statusBadge">Standby</span>
      <button class="btn-start" id="btnStart" onclick="mulaiSiklus()">Mulai Siklus</button>
      <button class="btn-stop" id="btnStop" onclick="matikanSiklus()">Matikan Siklus</button>
    </div>
  </header>

  <div class="grid">
    <section class="card">
      <div class="card-title">Status Tandon</div>
      <div class="tank-wrap">
        <div class="tank">
          <div class="tank-water" id="tankWater"></div>
          <div class="tank-marks">
            <span>100%</span><span>75%</span><span>50%</span><span>25%</span><span>0%</span>
          </div>
          <div class="tank-pct" id="waterPct">--%</div>
        </div>
        <div class="tank-metrics">
          <div class="metric-row">
            <div class="lbl">Air</div>
            <div class="val" id="waterCm">-- cm</div>
          </div>
          <div class="metric-row">
            <div class="lbl">Jarak</div>
            <div class="val" id="distCm">-- cm</div>
          </div>
          <div class="metric-row">
            <div class="lbl">Tandon</div>
            <div class="val" id="tankHCm">100 cm</div>
          </div>
        </div>
      </div>
      <div class="pings" id="pingList"></div>
    </section>

    <section class="card">
      <div class="card-title">Telemetri</div>
      <div class="stats-grid">
        <div class="stat-box">
          <div class="lbl">Siklus</div>
          <div class="val" id="bootCount">#--</div>
        </div>
        <div class="stat-box">
          <div class="lbl">Bangun</div>
          <div class="val" id="wakeupReason">--</div>
        </div>
        <div class="stat-box">
          <div class="lbl">Ping Valid</div>
          <div class="val" id="validPing">-- / 5</div>
        </div>
        <div class="stat-box">
          <div class="lbl">Core</div>
          <div class="val" id="coreVer">--</div>
        </div>
        <div class="stat-box">
          <div class="lbl">Aktif</div>
          <div class="val" id="lastActive">-- ms</div>
        </div>
        <div class="stat-box">
          <div class="lbl">Light-Sleep</div>
          <div class="val" id="lastLight">-- ms</div>
        </div>
        <div class="stat-box" style="grid-column: span 2;">
          <div class="lbl">Deep-Sleep</div>
          <div class="val" id="deepSecVal">120 s</div>
        </div>
      </div>
    </section>
  </div>

  <section class="card">
    <div class="card-title">Riwayat Level Air (<span id="histCount">0</span>/30)</div>
    <div class="chart-wrap">
      <svg id="chartSvg" viewBox="0 0 640 175" preserveAspectRatio="none"></svg>
    </div>
  </section>

  <section class="card">
    <div class="card-title">Umur Baterai 2000 mAh</div>
    <div class="form-grid">
      <label>Kapasitas (mAh)<input type="number" id="cCap" value="2000" oninput="hitung()"></label>
      <label>I Aktif (mA)<input type="number" id="cIAct" value="40" step="0.5" oninput="hitung()"></label>
      <label>t Aktif (ms)<input type="number" id="cTAct" value="180" oninput="hitung()"></label>
      <label>I Light (mA)<input type="number" id="cILight" value="1.5" step="0.1" oninput="hitung()"></label>
      <label>t Light (ms)<input type="number" id="cTLight" value="240" oninput="hitung()"></label>
      <label>I WiFi (mA)<input type="number" id="cIWifi" value="120" step="1" oninput="hitung()"></label>
      <label>t WiFi (s)<input type="number" id="cTWifi" value="45" oninput="hitung()"></label>
      <label>I Deep (uA)<input type="number" id="cIDeep" value="150" step="1" oninput="hitung()"></label>
      <label>t Deep (s)<input type="number" id="cTDeep" value="120" oninput="hitung()"></label>
    </div>
    <div class="calc-result">
      <div>
        <div class="sub">I Rata-rata</div>
        <div class="big" id="resIAvg">-- mA</div>
      </div>
      <div>
        <div class="sub">Jam</div>
        <div class="big" id="resHours">--</div>
      </div>
      <div>
        <div class="sub">Hari</div>
        <div class="big" id="resDays">--</div>
      </div>
    </div>
  </section>

<script>
  let durasiTerisi = false;
  let sisaDetik = 0;
  let siklusAktif = false;
  let deepSec = 120;

  function tampilStatus() {
    const el = document.getElementById('statusBadge');
    if (siklusAktif) {
      el.className = 'badge aktif';
      el.textContent = 'Aktif • Sleep ' + sisaDetik + 's';
    } else {
      el.className = 'badge';
      el.textContent = 'Standby';
    }
    document.getElementById('btnStart').disabled = siklusAktif;
    document.getElementById('btnStop').disabled = !siklusAktif;
  }

  function gambarGrafik(history) {
    const svg = document.getElementById('chartSvg');
    document.getElementById('histCount').textContent = history.length;
    if (!history.length) {
      svg.innerHTML = '';
      return;
    }
    const W = 640, H = 175;
    const padL = 36, padR = 12, padT = 14, padB = 26;
    const plotW = W - padL - padR;
    const plotH = H - padT - padB;
    let out = '';

    for (let p = 0; p <= 100; p += 25) {
      const y = padT + plotH * (1 - p / 100);
      out += `<line x1="${padL}" y1="${y}" x2="${W - padR}" y2="${y}" stroke="#283548" stroke-dasharray="3,3" stroke-width="1"/>`;
      out += `<text x="${padL - 6}" y="${y + 4}" text-anchor="end" font-size="10" fill="#94a3b8">${p}%</text>`;
    }

    const pts = history.map((item, idx) => {
      const x = history.length === 1
        ? padL + plotW / 2
        : padL + (idx / (history.length - 1)) * plotW;
      const pct = Math.max(0, Math.min(100, item.valid > 0 ? item.pct : 0));
      const y = padT + plotH * (1 - pct / 100);
      return { x, y, item };
    });

    if (pts.length > 1) {
      const linePath = pts.map((p, i) => (i ? 'L' : 'M') + p.x.toFixed(1) + ',' + p.y.toFixed(1)).join(' ');
      const areaPath = linePath + ` L${pts[pts.length - 1].x.toFixed(1)},${padT + plotH} L${pts[0].x.toFixed(1)},${padT + plotH} Z`;
      out += `<defs><linearGradient id="ag" x1="0" y1="0" x2="0" y2="1"><stop offset="0%" stop-color="#38bdf8" stop-opacity="0.38"/><stop offset="100%" stop-color="#0284c7" stop-opacity="0.02"/></linearGradient></defs>`;
      out += `<path d="${areaPath}" fill="url(#ag)"/>`;
      out += `<path d="${linePath}" fill="none" stroke="#38bdf8" stroke-width="2.5" stroke-linejoin="round" stroke-linecap="round"/>`;
    }

    pts.forEach((p, i) => {
      const color = p.item.valid > 0 ? '#38bdf8' : '#ef4444';
      const title = `#${p.item.cycle}: ${p.item.valid > 0 ? p.item.pct.toFixed(1) + '%' : 'ERR'}`;
      out += `<circle cx="${p.x.toFixed(1)}" cy="${p.y.toFixed(1)}" r="4" fill="${color}" stroke="#0f172a" stroke-width="1.5"><title>${title}</title></circle>`;
      if (i === 0 || i === pts.length - 1 || (pts.length > 6 && i === Math.floor(pts.length / 2))) {
        out += `<text x="${p.x.toFixed(1)}" y="${H - 7}" text-anchor="middle" font-size="10" fill="#94a3b8">#${p.item.cycle}</text>`;
      }
    });

    svg.innerHTML = out;
  }

  function tampilData(d) {
    siklusAktif = d.autoCycle;
    sisaDetik = d.apRemainingSec;
    deepSec = d.deepSleepSec;
    tampilStatus();

    const valid = d.validSamples > 0;
    const pct = valid ? Math.max(0, Math.min(100, d.waterPercent)) : 0;
    document.getElementById('tankWater').style.height = pct.toFixed(1) + '%';
    document.getElementById('waterPct').textContent = valid ? pct.toFixed(1) + '%' : 'ERR';
    document.getElementById('waterCm').textContent = valid ? d.waterHeightCm.toFixed(2) + ' cm' : 'ERR';
    document.getElementById('distCm').textContent = valid ? d.distanceCm.toFixed(2) + ' cm' : 'ERR';
    document.getElementById('tankHCm').textContent = d.tankHeightCm.toFixed(0) + ' cm';

    document.getElementById('bootCount').textContent = '#' + d.bootCount;
    document.getElementById('wakeupReason').textContent = d.wakeupReason;
    document.getElementById('validPing').textContent = d.validSamples + ' / ' + d.sampleCount;
    document.getElementById('coreVer').textContent = d.coreVersion;
    document.getElementById('lastActive').textContent = d.activeMs + ' ms';
    document.getElementById('lastLight').textContent = d.lightSleepMs + ' ms';
    document.getElementById('deepSecVal').textContent = d.deepSleepSec + ' s';

    document.getElementById('pingList').innerHTML = d.lastPings.map((v, i) =>
      v > 0
        ? `<span class="ping-pill">P${i + 1}: ${v.toFixed(1)} cm</span>`
        : `<span class="ping-pill fail">P${i + 1}: ERR</span>`
    ).join('');

    if (!durasiTerisi) {
      document.getElementById('cTAct').value = d.activeMs > 0 ? d.activeMs : 180;
      document.getElementById('cTLight').value = d.lightSleepMs;
      document.getElementById('cTWifi').value = d.apTimeSec;
      document.getElementById('cTDeep').value = d.deepSleepSec;
      durasiTerisi = true;
      hitung();
    }

    gambarGrafik(d.history);
  }

  function hitung() {
    const cap = parseFloat(document.getElementById('cCap').value) || 0;
    const iAct = parseFloat(document.getElementById('cIAct').value) || 0;
    const tAct = (parseFloat(document.getElementById('cTAct').value) || 0) / 1000;
    const iLight = parseFloat(document.getElementById('cILight').value) || 0;
    const tLight = (parseFloat(document.getElementById('cTLight').value) || 0) / 1000;
    const iWifi = parseFloat(document.getElementById('cIWifi').value) || 0;
    const tWifi = parseFloat(document.getElementById('cTWifi').value) || 0;
    const iDeep = (parseFloat(document.getElementById('cIDeep').value) || 0) / 1000;
    const tDeep = parseFloat(document.getElementById('cTDeep').value) || 0;

    const totalT = tAct + tLight + tWifi + tDeep;
    if (totalT <= 0 || cap <= 0) return;

    const iAvg = (iAct * tAct + iLight * tLight + iWifi * tWifi + iDeep * tDeep) / totalT;
    const jam = iAvg > 0 ? cap / iAvg : 0;
    const hari = jam / 24;

    document.getElementById('resIAvg').textContent = iAvg.toFixed(3) + ' mA';
    document.getElementById('resHours').textContent = jam.toFixed(0);
    document.getElementById('resDays').textContent = hari.toFixed(1);
  }

  function ambilData() {
    fetch('/api/data', { cache: 'no-store' })
      .then(r => r.json())
      .then(tampilData)
      .catch(() => {
        const el = document.getElementById('statusBadge');
        el.className = 'badge offline';
        el.textContent = 'Deep-Sleep ' + deepSec + 's';
      });
  }

  function mulaiSiklus() {
    fetch('/api/start', { method: 'POST' })
      .then(r => r.json())
      .then(tampilData);
  }

  function matikanSiklus() {
    fetch('/api/stop', { method: 'POST' })
      .then(r => r.json())
      .then(tampilData);
  }

  setInterval(() => {
    if (siklusAktif && sisaDetik > 0) {
      sisaDetik--;
      tampilStatus();
    }
  }, 1000);

  hitung();
  ambilData();
  setInterval(ambilData, 3000);
</script>
</body>
</html>
)rawliteral";
