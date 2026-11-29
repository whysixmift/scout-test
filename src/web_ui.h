#pragma once

#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>SENTINEL-MOTOR-TEST</title>
<style>
  :root {
    --bg: #0d1117;
    --panel: #161b22;
    --border: #30363d;
    --text: #e6edf3;
    --muted: #8b949e;
    --accent: #f0883e;
    --ok: #2ea043;
    --warn: #d29922;
    --danger: #da3633;
    --danger-hi: #f85149;
    --btn: #21262d;
  }
  * { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
  body {
    margin: 0;
    padding: 12px;
    background: var(--bg);
    color: var(--text);
    font-family: ui-monospace, SFMono-Regular, Menlo, Monaco, Consolas, monospace;
    font-size: 14px;
    line-height: 1.4;
  }
  .wrap { max-width: 960px; margin: 0 auto; }
  header {
    display: flex;
    flex-wrap: wrap;
    align-items: center;
    justify-content: space-between;
    gap: 10px;
    padding: 12px;
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 6px;
    margin-bottom: 12px;
  }
  .title { font-size: 16px; font-weight: 700; letter-spacing: 0.04em; color: var(--accent); }
  .sub { font-size: 11px; color: var(--muted); }
  .status-bar {
    display: flex;
    flex-wrap: wrap;
    gap: 8px;
    align-items: center;
  }
  .badge {
    padding: 4px 8px;
    border-radius: 4px;
    font-size: 12px;
    font-weight: 700;
    border: 1px solid var(--border);
    background: #0d1117;
  }
  .badge.ok { color: #3fb950; border-color: var(--ok); }
  .badge.warn { color: #e3b341; border-color: var(--warn); }
  .badge.err { color: var(--danger-hi); border-color: var(--danger); }

  .master-controls {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 10px;
    margin-bottom: 12px;
  }
  @media (max-width: 540px) {
    .master-controls { grid-template-columns: 1fr; }
  }
  button {
    font-family: inherit;
    font-size: 14px;
    font-weight: 700;
    padding: 12px 14px;
    border-radius: 6px;
    border: 1px solid var(--border);
    background: var(--btn);
    color: var(--text);
    cursor: pointer;
    touch-action: manipulation;
  }
  button:active { transform: translateY(1px); }
  button:disabled { opacity: 0.45; cursor: not-allowed; }
  .btn-enable { border-color: var(--ok); color: #3fb950; }
  .btn-enable.active { background: var(--ok); color: #fff; }
  .btn-estop {
    background: var(--danger);
    border-color: var(--danger-hi);
    color: #fff;
    font-size: 16px;
    letter-spacing: 0.06em;
  }
  .btn-estop:active { background: var(--danger-hi); }

  .grid {
    display: grid;
    grid-template-columns: repeat(2, 1fr);
    gap: 12px;
  }
  @media (max-width: 680px) {
    .grid { grid-template-columns: 1fr; }
  }
  .card {
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 6px;
    padding: 12px;
  }
  .card-head {
    display: flex;
    justify-content: space-between;
    align-items: center;
    margin-bottom: 10px;
    padding-bottom: 8px;
    border-bottom: 1px solid var(--border);
  }
  .motor-name { font-weight: 700; font-size: 15px; }
  .motor-meta { font-size: 11px; color: var(--muted); }
  .dir-row {
    display: grid;
    grid-template-columns: 1fr 1fr 1fr;
    gap: 8px;
    margin-bottom: 12px;
  }
  .btn-fwd.active { background: #1f6feb; border-color: #58a6ff; color: #fff; }
  .btn-rev.active { background: #9e6a03; border-color: #d29922; color: #fff; }
  .btn-stop.active { background: #30363d; border-color: #8b949e; }

  .pwm-row {
    display: flex;
    align-items: center;
    gap: 10px;
  }
  .pwm-row input[type=range] {
    flex: 1;
    height: 28px;
    accent-color: var(--accent);
  }
  .pwm-val {
    min-width: 74px;
    text-align: right;
    font-weight: 700;
    color: var(--accent);
  }
  footer {
    margin-top: 14px;
    padding: 10px 12px;
    background: var(--panel);
    border: 1px solid var(--border);
    border-radius: 6px;
    font-size: 11px;
    color: var(--muted);
  }
  footer strong { color: var(--text); }
</style>
</head>
<body>
<div class="wrap">
  <header>
    <div>
      <div class="title">SENTINEL-MOTOR-TEST</div>
      <div class="sub">AP: SENTINEL-MOTOR-TEST &bull; Fallback URL: http://192.168.4.1/</div>
    </div>
    <div class="status-bar">
      <span id="wsBadge" class="badge err">WS: DISCONNECTED</span>
      <span id="wdBadge" class="badge warn">WD: 500ms</span>
      <span id="drvBadge" class="badge err">DRIVERS: DISABLED</span>
    </div>
  </header>

  <div class="master-controls">
    <button id="btnEnable" class="btn-enable" onclick="toggleDrivers()">ENABLE DRIVERS (STBY=HIGH)</button>
    <button id="btnStopAll" class="btn-estop" onclick="stopAll()">STOP ALL (E-STOP)</button>
  </div>

  <div class="grid" id="motorGrid"></div>

  <footer>
    <div><strong>Safety:</strong> STBY (GPIO 14) starts LOW. Watchdog stops all motors within 500 ms if WebSocket disconnects or heartbeat stops. Never bypass physical E-stop circuitry.</div>
    <div><strong>Shared Direction Note:</strong> Driver #1 (Left: M1+M2) shares IN1/IN2 (GPIO 27/26). Driver #2 (Right: M3+M4) shares IN1/IN2 (GPIO 18/19). Reversing one motor on a side stops the opposite-direction sibling safely.</div>
  </footer>
</div>

<script>
const MOTORS = [
  { id: 0, name: "M1 (Front Left)",  side: "Left Driver #1 (PWM 25)" },
  { id: 1, name: "M2 (Rear Left)",   side: "Left Driver #1 (PWM 13)" },
  { id: 2, name: "M3 (Front Right)", side: "Right Driver #2 (PWM 21)" },
  { id: 3, name: "M4 (Rear Right)",  side: "Right Driver #2 (PWM 5)" }
];

const state = {
  en: 0,
  wd: 0,
  m: [
    { d: 0, p: 0 },
    { d: 0, p: 0 },
    { d: 0, p: 0 },
    { d: 0, p: 0 }
  ],
  sliderTarget: [128, 128, 128, 128]
};

let ws = null;
let hbTimer = null;
let reconnTimer = null;

function buildUI() {
  const grid = document.getElementById("motorGrid");
  grid.innerHTML = MOTORS.map(mt => `
    <div class="card" id="card-${mt.id}">
      <div class="card-head">
        <div>
          <div class="motor-name">${mt.name}</div>
          <div class="motor-meta">${mt.side}</div>
        </div>
        <span class="badge" id="mstate-${mt.id}">STOP</span>
      </div>
      <div class="dir-row">
        <button class="btn-fwd" id="fwd-${mt.id}" onclick="cmdMotor(${mt.id}, 1)">FORWARD</button>
        <button class="btn-rev" id="rev-${mt.id}" onclick="cmdMotor(${mt.id}, 2)">REVERSE</button>
        <button class="btn-stop" id="stp-${mt.id}" onclick="cmdMotor(${mt.id}, 0)">STOP</button>
      </div>
      <div class="pwm-row">
        <input type="range" min="0" max="255" value="${state.sliderTarget[mt.id]}" id="sld-${mt.id}" oninput="onSlider(${mt.id}, this.value)">
        <div class="pwm-val">PWM: <span id="pwm-${mt.id}">0</span></div>
      </div>
    </div>
  `).join("");
}

function connectWS() {
  if (ws && (ws.readyState === WebSocket.OPEN || ws.readyState === WebSocket.CONNECTING)) return;
  const host = location.hostname || "192.168.4.1";
  ws = new WebSocket("ws://" + host + ":81/");

  ws.onopen = () => {
    setWsBadge(true);
    if (hbTimer) clearInterval(hbTimer);
    hbTimer = setInterval(() => {
      if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send('{"cmd":"hb"}');
      }
    }, 200);
  };

  ws.onmessage = (ev) => {
    try {
      const data = JSON.parse(ev.data);
      if (typeof data.en === "number") {
        state.en = data.en;
        state.wd = data.wd || 0;
        if (Array.isArray(data.m)) state.m = data.m;
        renderState();
      }
    } catch (_) {}
  };

  ws.onclose = () => {
    setWsBadge(false);
    if (hbTimer) { clearInterval(hbTimer); hbTimer = null; }
    state.en = 0;
    state.m.forEach(x => { x.d = 0; x.p = 0; });
    renderState();
    if (!reconnTimer) {
      reconnTimer = setTimeout(() => {
        reconnTimer = null;
        connectWS();
      }, 1000);
    }
  };

  ws.onerror = () => {
    try { ws.close(); } catch (_) {}
  };
}

function sendJson(obj) {
  if (ws && ws.readyState === WebSocket.OPEN) {
    ws.send(JSON.stringify(obj));
  }
}

function toggleDrivers() {
  sendJson({ cmd: "enable", val: state.en ? 0 : 1 });
}

function stopAll() {
  sendJson({ cmd: "stop_all" });
}

function cmdMotor(id, dir) {
  const pwm = dir === 0 ? 0 : state.sliderTarget[id];
  sendJson({ cmd: "motor", id: id, dir: dir, pwm: pwm });
}

function onSlider(id, val) {
  const v = parseInt(val, 10) || 0;
  state.sliderTarget[id] = v;
  const cur = state.m[id];
  if (cur.d !== 0 && state.en) {
    document.getElementById("pwm-" + id).textContent = v;
    sendJson({ cmd: "motor", id: id, dir: cur.d, pwm: v });
  } else {
    document.getElementById("pwm-" + id).textContent = "0 (" + v + ")";
  }
}

function setWsBadge(connected) {
  const b = document.getElementById("wsBadge");
  b.textContent = connected ? "WS: CONNECTED" : "WS: DISCONNECTED";
  b.className = "badge " + (connected ? "ok" : "err");
}

function renderState() {
  const drv = document.getElementById("drvBadge");
  const btnEn = document.getElementById("btnEnable");
  const wd = document.getElementById("wdBadge");

  if (state.en) {
    drv.textContent = "DRIVERS: ENABLED";
    drv.className = "badge ok";
    btnEn.textContent = "DISABLE DRIVERS (STBY=LOW)";
    btnEn.className = "btn-enable active";
  } else {
    drv.textContent = "DRIVERS: DISABLED";
    drv.className = "badge err";
    btnEn.textContent = "ENABLE DRIVERS (STBY=HIGH)";
    btnEn.className = "btn-enable";
  }

  if (state.wd) {
    wd.textContent = "WD: TRIPPED";
    wd.className = "badge err";
  } else {
    wd.textContent = "WD: 500ms OK";
    wd.className = "badge ok";
  }

  for (let i = 0; i < 4; i++) {
    const m = state.m[i] || { d: 0, p: 0 };
    const lbl = document.getElementById("mstate-" + i);
    const fwd = document.getElementById("fwd-" + i);
    const rev = document.getElementById("rev-" + i);
    const stp = document.getElementById("stp-" + i);
    const pwmEl = document.getElementById("pwm-" + i);

    fwd.classList.toggle("active", m.d === 1);
    rev.classList.toggle("active", m.d === 2);
    stp.classList.toggle("active", m.d === 0);

    fwd.disabled = !state.en;
    rev.disabled = !state.en;

    if (m.d === 1) {
      lbl.textContent = "FWD";
      lbl.className = "badge ok";
      pwmEl.textContent = m.p;
    } else if (m.d === 2) {
      lbl.textContent = "REV";
      lbl.className = "badge warn";
      pwmEl.textContent = m.p;
    } else {
      lbl.textContent = "STOP";
      lbl.className = "badge";
      pwmEl.textContent = "0 (" + state.sliderTarget[i] + ")";
    }
  }
}

buildUI();
renderState();
connectWS();
</script>
</body>
</html>
)rawliteral";
