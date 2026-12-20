#pragma once

const char WEB_UI_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Monitor Level Air Tandon</title>
<style>
  body {
    font-family: Arial, sans-serif;
    background: #f4f6f8;
    color: #222;
    margin: 0;
    padding: 14px;
  }
  .container {
    max-width: 720px;
    margin: 0 auto;
  }
  .card {
    background: #fff;
    border: 1px solid #d9dee3;
    border-radius: 8px;
    padding: 14px;
    margin-bottom: 12px;
  }
  h1 {
    font-size: 20px;
    margin: 0 0 4px 0;
  }
  h2 {
    font-size: 15px;
    margin: 0 0 10px 0;
    border-bottom: 1px solid #e5e7eb;
    padding-bottom: 6px;
  }
  .sub {
    font-size: 13px;
    color: #555;
    margin: 0 0 10px 0;
  }
  .status {
    display: inline-block;
    padding: 5px 10px;
    border-radius: 5px;
    font-size: 13px;
    font-weight: bold;
    background: #e5e7eb;
    color: #333;
  }
  .status.aktif {
    background: #d1fae5;
    color: #065f46;
  }
  .status.tidur {
    background: #fee2e2;
    color: #991b1b;
  }
  .btn-row {
    margin-top: 10px;
    display: flex;
    gap: 8px;
    flex-wrap: wrap;
  }
  button {
    border: none;
    border-radius: 6px;
    padding: 9px 14px;
    font-size: 14px;
    font-weight: bold;
    cursor: pointer;
    color: #fff;
  }
  .btn-start { background: #15803d; }
  .btn-stop { background: #b91c1c; }
  button:disabled { opacity: 0.5; cursor: not-allowed; }
  .bar-bg {
    width: 100%;
    height: 30px;
    background: #e5e7eb;
    border-radius: 6px;
    overflow: hidden;
    margin: 8px 0 10px 0;
  }
  .bar-fill {
    height: 100%;
    width: 0%;
    background: #0284c7;
    color: #fff;
    font-weight: bold;
    font-size: 14px;
    line-height: 30px;
    text-align: center;
    white-space: nowrap;
  }
  .row {
    display: flex;
    flex-wrap: wrap;
    gap: 10px;
    font-size: 14px;
  }
  .box {
    flex: 1;
    min-width: 140px;
    background: #f8fafc;
    border: 1px solid #e2e8f0;
    border-radius: 6px;
    padding: 8px 10px;
  }
  .box small {
    display: block;
    color: #666;
    font-size: 12px;
  }
  .box b {
    font-size: 15px;
  }
  table {
    width: 100%;
    border-collapse: collapse;
    font-size: 13px;
  }
  th, td {
    border: 1px solid #e2e8f0;
    padding: 6px 8px;
    text-align: center;
  }
  th {
    background: #f1f5f9;
  }
  .form-row {
    display: flex;
    flex-wrap: wrap;
    gap: 8px;
  }
  .form-row label {
    flex: 1;
    min-width: 150px;
    font-size: 12px;
    color: #444;
    display: flex;
    flex-direction: column;
    gap: 3px;
  }
  input {
    padding: 6px 8px;
    border: 1px solid #cbd5e1;
    border-radius: 5px;
    font-size: 13px;
  }
  .hasil {
    margin-top: 10px;
    padding: 10px;
    background: #eff6ff;
    border: 1px solid #bfdbfe;
    border-radius: 6px;
    font-size: 14px;
  }
  .pings {
    margin-top: 8px;
    font-size: 13px;
    color: #444;
  }
</style>
</head>
<body>
<div class="container">
  <div class="card">
    <h1>Level Air Tandon (ESP32)</h1>
    <p class="sub">WiFi Lokal: TandonAir-ESP32 &bull; HC-SR04 + Light-Sleep 60 ms + Deep-Sleep 120 detik</p>
    <div id="statusBadge" class="status">Memuat status...</div>
    <div class="btn-row">
      <button id="btnStart" class="btn-start" onclick="mulaiSiklus()">Mulai Siklus</button>
      <button id="btnStop" class="btn-stop" onclick="matikanSiklus()">Matikan Siklus</button>
    </div>
  </div>

  <div class="card">
    <h2>Level Air Saat Ini</h2>
    <div class="bar-bg">
      <div id="barFill" class="bar-fill">0%</div>
    </div>
    <div class="row">
      <div class="box"><small>Ketinggian Air</small><b id="airCm">-</b></div>
      <div class="box"><small>Jarak Sensor</small><b id="jarakCm">-</b></div>
      <div class="box"><small>Tinggi Tandon</small><b id="tinggiCm">100 cm</b></div>
      <div class="box"><small>Ping Valid</small><b id="pingValid">-</b></div>
    </div>
    <div class="pings" id="pingList">Hasil ping: -</div>
  </div>

  <div class="card">
    <h2>Data Sistem</h2>
    <div class="row">
      <div class="box"><small>Siklus ke-</small><b id="siklus">-</b></div>
      <div class="box"><small>Penyebab Bangun</small><b id="bangun">-</b></div>
      <div class="box"><small>Core ESP32</small><b id="coreVer">-</b></div>
      <div class="box"><small>Durasi Aktif</small><b id="durAktif">-</b></div>
      <div class="box"><small>Durasi Light-Sleep</small><b id="durLight">-</b></div>
      <div class="box"><small>Durasi Deep-Sleep</small><b id="durDeep">120 s</b></div>
    </div>
  </div>

  <div class="card">
    <h2>Riwayat Pengukuran (Memori RTC)</h2>
    <table>
      <thead>
        <tr>
          <th>Siklus</th>
          <th>Jarak (cm)</th>
          <th>Tinggi Air (cm)</th>
          <th>Level (%)</th>
          <th>Valid</th>
          <th>Aktif (ms)</th>
          <th>Light (ms)</th>
        </tr>
      </thead>
      <tbody id="tabelRiwayat">
        <tr><td colspan="7">Belum ada data</td></tr>
      </tbody>
    </table>
  </div>

  <div class="card">
    <h2>Hitung Umur Baterai 2000 mAh</h2>
    <div class="form-row">
      <label>Kapasitas Baterai (mAh)<input type="number" id="cCap" value="2000" oninput="hitung()"></label>
      <label>Arus Aktif (mA)<input type="number" id="cIAct" value="40" step="0.5" oninput="hitung()"></label>
      <label>Durasi Aktif (ms)<input type="number" id="cTAct" value="180" oninput="hitung()"></label>
      <label>Arus Light-Sleep (mA)<input type="number" id="cILight" value="1.5" step="0.1" oninput="hitung()"></label>
      <label>Durasi Light-Sleep (ms)<input type="number" id="cTLight" value="240" oninput="hitung()"></label>
      <label>Arus WiFi AP (mA)<input type="number" id="cIWifi" value="120" step="1" oninput="hitung()"></label>
      <label>Durasi WiFi AP (s)<input type="number" id="cTWifi" value="45" oninput="hitung()"></label>
      <label>Arus Deep-Sleep (uA)<input type="number" id="cIDeep" value="150" step="1" oninput="hitung()"></label>
      <label>Durasi Deep-Sleep (s)<input type="number" id="cTDeep" value="120" oninput="hitung()"></label>
    </div>
    <div class="hasil" id="hasilBaterai">
      Arus rata-rata: - mA | Estimasi umur: - jam (- hari)
    </div>
  </div>
</div>

<script>
  let durasiTerisi = false;
  let sisaDetik = 0;
  let siklusAktif = false;
  let deepSec = 120;

  function tampilStatus() {
    const el = document.getElementById("statusBadge");
    if (siklusAktif) {
      el.className = "status aktif";
      el.textContent = "Siklus Otomatis: AKTIF (Deep-Sleep dalam " + sisaDetik + " detik)";
    } else {
      el.className = "status";
      el.textContent = "Siklus Otomatis: MATI (Standby di WiFi)";
    }
    document.getElementById("btnStart").disabled = siklusAktif;
    document.getElementById("btnStop").disabled = !siklusAktif;
  }

  function tampilData(d) {
    siklusAktif = d.autoCycle;
    sisaDetik = d.apRemainingSec;
    deepSec = d.deepSleepSec;
    tampilStatus();

    const valid = d.validSamples > 0;
    const pct = valid ? Math.max(0, Math.min(100, d.waterPercent)) : 0;
    const fill = document.getElementById("barFill");
    fill.style.width = pct.toFixed(1) + "%";
    fill.textContent = valid ? pct.toFixed(1) + "%" : "Gagal";

    document.getElementById("airCm").textContent = valid ? d.waterHeightCm.toFixed(2) + " cm" : "Timeout";
    document.getElementById("jarakCm").textContent = valid ? d.distanceCm.toFixed(2) + " cm" : "Timeout";
    document.getElementById("tinggiCm").textContent = d.tankHeightCm.toFixed(0) + " cm";
    document.getElementById("pingValid").textContent = d.validSamples + " / " + d.sampleCount;

    document.getElementById("siklus").textContent = "#" + d.bootCount;
    document.getElementById("bangun").textContent = d.wakeupReason;
    document.getElementById("coreVer").textContent = d.coreVersion;
    document.getElementById("durAktif").textContent = d.activeMs + " ms";
    document.getElementById("durLight").textContent = d.lightSleepMs + " ms";
    document.getElementById("durDeep").textContent = d.deepSleepSec + " s";

    const pingText = d.lastPings.map((v, i) => "P" + (i + 1) + ": " + (v > 0 ? v.toFixed(1) + "cm" : "ERR")).join(" | ");
    document.getElementById("pingList").textContent = "Hasil ping: " + pingText;

    const tb = document.getElementById("tabelRiwayat");
    if (!d.history.length) {
      tb.innerHTML = '<tr><td colspan="7">Belum ada data</td></tr>';
    } else {
      const rows = d.history.slice().reverse().map(r =>
        "<tr>" +
        "<td>#" + r.cycle + "</td>" +
        "<td>" + (r.valid > 0 ? r.dist.toFixed(1) : "-") + "</td>" +
        "<td>" + (r.valid > 0 ? r.water.toFixed(1) : "-") + "</td>" +
        "<td>" + (r.valid > 0 ? r.pct.toFixed(1) + "%" : "ERR") + "</td>" +
        "<td>" + r.valid + "</td>" +
        "<td>" + r.act + "</td>" +
        "<td>" + r.lgt + "</td>" +
        "</tr>"
      ).join("");
      tb.innerHTML = rows;
    }

    if (!durasiTerisi) {
      document.getElementById("cTAct").value = d.activeMs > 0 ? d.activeMs : 180;
      document.getElementById("cTLight").value = d.lightSleepMs;
      document.getElementById("cTWifi").value = d.apTimeSec;
      document.getElementById("cTDeep").value = d.deepSleepSec;
      durasiTerisi = true;
      hitung();
    }
  }

  function hitung() {
    const cap = parseFloat(document.getElementById("cCap").value) || 0;
    const iAct = parseFloat(document.getElementById("cIAct").value) || 0;
    const tAct = (parseFloat(document.getElementById("cTAct").value) || 0) / 1000;
    const iLight = parseFloat(document.getElementById("cILight").value) || 0;
    const tLight = (parseFloat(document.getElementById("cTLight").value) || 0) / 1000;
    const iWifi = parseFloat(document.getElementById("cIWifi").value) || 0;
    const tWifi = parseFloat(document.getElementById("cTWifi").value) || 0;
    const iDeep = (parseFloat(document.getElementById("cIDeep").value) || 0) / 1000;
    const tDeep = parseFloat(document.getElementById("cTDeep").value) || 0;

    const totalT = tAct + tLight + tWifi + tDeep;
    if (totalT <= 0 || cap <= 0) return;

    const iAvg = (iAct * tAct + iLight * tLight + iWifi * tWifi + iDeep * tDeep) / totalT;
    const jam = iAvg > 0 ? cap / iAvg : 0;
    const hari = jam / 24;

    document.getElementById("hasilBaterai").textContent =
      "Arus rata-rata: " + iAvg.toFixed(3) + " mA | Estimasi umur: " +
      jam.toFixed(0) + " jam (" + hari.toFixed(1) + " hari)";
  }

  function ambilData() {
    fetch("/api/data", { cache: "no-store" })
      .then(r => r.json())
      .then(tampilData)
      .catch(() => {
        const el = document.getElementById("statusBadge");
        el.className = "status tidur";
        el.textContent = "ESP32 Sedang Deep-Sleep (" + deepSec + " detik)";
      });
  }

  function mulaiSiklus() {
    fetch("/api/start", { method: "POST" })
      .then(r => r.json())
      .then(tampilData);
  }

  function matikanSiklus() {
    fetch("/api/stop", { method: "POST" })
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
