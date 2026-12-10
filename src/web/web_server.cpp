#include "web_server.h"

#include <WiFi.h>
#include <WebServer.h>
#include "control/irrigation_logic.h"

namespace {

WebServer* server = nullptr;
SystemState* sharedState = nullptr;
char ipBuffer[20] = "0.0.0.0";
bool serverReady = false;

const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="es">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Regador Inteligente ESP32-S3</title>
  <style>
    :root {
      --bg1: #071318;
      --bg2: #0d1f24;
      --card: rgba(18, 35, 42, 0.88);
      --card-border: rgba(148, 163, 184, 0.18);
      --text: #f1f5f9;
      --muted: #94a3b8;
      --accent: #38bdf8;
      --leaf: #22c55e;
      --leaf-dark: #15803d;
      --warn: #f59e0b;
      --err: #ef4444;
    }
    * { box-sizing: border-box; font-family: system-ui, -apple-system, "Segoe UI", sans-serif; }
    body {
      margin: 0;
      padding: 18px 14px 32px;
      min-height: 100vh;
      background: radial-gradient(circle at top right, #11333b 0%, var(--bg2) 45%, var(--bg1) 100%);
      color: var(--text);
    }
    .wrap { max-width: 780px; margin: 0 auto; }
    .topbar {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 12px;
      margin-bottom: 14px;
      flex-wrap: wrap;
    }
    .brand { display: flex; align-items: center; gap: 10px; }
    .brand-dot {
      width: 12px; height: 12px; border-radius: 50%;
      background: var(--leaf);
      box-shadow: 0 0 12px var(--leaf);
    }
    h1 { font-size: 1.35rem; margin: 0; letter-spacing: -0.01em; color: #f8fafc; }
    .pill {
      font-size: 0.78rem; font-weight: 700; padding: 5px 12px; border-radius: 999px;
      background: rgba(56, 189, 248, 0.14); color: var(--accent);
      border: 1px solid rgba(56, 189, 248, 0.35);
    }
    .card {
      background: var(--card);
      backdrop-filter: blur(8px);
      border-radius: 16px;
      padding: 16px;
      border: 1px solid var(--card-border);
      box-shadow: 0 10px 25px rgba(0, 0, 0, 0.25);
    }
    .hero {
      display: grid;
      grid-template-columns: 165px 1fr;
      gap: 16px;
      align-items: center;
      margin-bottom: 14px;
      background: linear-gradient(135deg, rgba(16, 42, 48, 0.92), rgba(15, 29, 36, 0.95));
    }
    @media (max-width: 560px) {
      .hero { grid-template-columns: 1fr; text-align: center; }
      .hero-svg-box { margin: 0 auto; }
    }
    .hero-svg-box {
      width: 160px; height: 150px;
      border-radius: 14px;
      background: radial-gradient(circle at 50% 35%, rgba(56, 189, 248, 0.12), rgba(7, 19, 24, 0.65));
      border: 1px solid rgba(148, 163, 184, 0.15);
      display: flex; align-items: center; justify-content: center;
      overflow: hidden;
    }
    .plant-group { transform-origin: 80px 108px; transition: transform 0.6s ease; }
    .hero.watering .plant-group { animation: sway 2.2s ease-in-out infinite; }
    .hero.dry .plant-group { transform: rotate(-3deg) scale(0.97); }
    @keyframes sway {
      0%, 100% { transform: rotate(0deg); }
      50% { transform: rotate(2.5deg); }
    }
    .drops { opacity: 0; transition: opacity 0.3s ease; }
    .hero.watering .drops { opacity: 1; }
    .drop { animation: fall 0.9s linear infinite; }
    .drop.d2 { animation-delay: 0.3s; }
    .drop.d3 { animation-delay: 0.6s; }
    @keyframes fall {
      0% { transform: translateY(0); opacity: 0; }
      25% { opacity: 0.95; }
      85% { opacity: 0.9; }
      100% { transform: translateY(52px); opacity: 0; }
    }
    .ripple { opacity: 0; transform-origin: 80px 105px; }
    .hero.watering .ripple { animation: rippleAnim 1.1s ease-out infinite; }
    @keyframes rippleAnim {
      0% { transform: scale(0.6); opacity: 0.7; }
      100% { transform: scale(1.35); opacity: 0; }
    }
    .hero-title { font-size: 1.05rem; font-weight: 700; margin-bottom: 4px; }
    .hero-sub { font-size: 0.85rem; color: var(--muted); margin-bottom: 12px; }
    .bar-bg {
      position: relative;
      height: 14px;
      border-radius: 999px;
      background: rgba(15, 23, 42, 0.9);
      border: 1px solid rgba(148, 163, 184, 0.25);
      overflow: hidden;
    }
    .bar-fill {
      height: 100%;
      width: 0%;
      border-radius: 999px;
      background: linear-gradient(90deg, #f59e0b 0%, #22c55e 55%, #38bdf8 100%);
      transition: width 0.5s ease;
    }
    .bar-legend {
      display: flex;
      justify-content: space-between;
      font-size: 0.76rem;
      color: var(--muted);
      margin-top: 6px;
    }
    .grid {
      display: grid;
      grid-template-columns: repeat(auto-fit, minmax(160px, 1fr));
      gap: 12px;
      margin-bottom: 14px;
    }
    .metric-head { display: flex; align-items: center; justify-content: space-between; margin-bottom: 6px; }
    .label { font-size: 0.78rem; font-weight: 600; text-transform: uppercase; letter-spacing: 0.04em; color: var(--muted); }
    .val { font-size: 1.55rem; font-weight: 800; letter-spacing: -0.02em; }
    .sub { font-size: 0.78rem; color: var(--muted); margin-top: 5px; }
    .row { display: flex; gap: 8px; flex-wrap: wrap; margin-top: 10px; }
    button {
      border: 1px solid rgba(148, 163, 184, 0.2);
      border-radius: 10px;
      padding: 10px 14px;
      font-weight: 600;
      font-size: 0.88rem;
      cursor: pointer;
      background: rgba(30, 41, 59, 0.85);
      color: var(--text);
      transition: transform 0.1s ease, background 0.15s ease, border-color 0.15s ease;
    }
    button:hover:not(:disabled) { border-color: var(--accent); transform: translateY(-1px); }
    button:active:not(:disabled) { transform: translateY(0); }
    button.active {
      background: linear-gradient(135deg, #38bdf8, #0284c7);
      color: #04131c;
      border-color: transparent;
      box-shadow: 0 4px 14px rgba(56, 189, 248, 0.35);
    }
    button.on {
      background: linear-gradient(135deg, #4ade80, #16a34a);
      color: #042410;
      border-color: transparent;
    }
    button.off {
      background: linear-gradient(135deg, #f87171, #dc2626);
      color: #fff;
      border-color: transparent;
    }
    button:disabled { opacity: 0.4; cursor: not-allowed; }
    label { font-size: 0.86rem; color: #cbd5e1; display: flex; align-items: center; gap: 6px; }
    input[type=number] {
      width: 78px;
      padding: 8px 10px;
      border-radius: 10px;
      border: 1px solid rgba(148, 163, 184, 0.3);
      background: rgba(7, 19, 24, 0.85);
      color: var(--text);
      font-weight: 600;
    }
    .two-col { display: grid; grid-template-columns: 1fr 1fr; gap: 14px; }
    @media (max-width: 680px) { .two-col { grid-template-columns: 1fr; } }
    .alert {
      padding: 11px 14px;
      border-radius: 12px;
      margin-bottom: 14px;
      font-size: 0.88rem;
      font-weight: 500;
      display: none;
    }
    .alert.warn { background: rgba(120, 53, 15, 0.65); color: #fde68a; border: 1px solid rgba(245, 158, 11, 0.6); display: block; }
    .alert.err { background: rgba(127, 29, 29, 0.7); color: #fecaca; border: 1px solid rgba(239, 68, 68, 0.65); display: block; }
    .msg-toast { min-height: 18px; margin-top: 10px; color: var(--accent); font-weight: 600; }
  </style>
</head>
<body>
<div class="wrap">
  <div class="topbar">
    <div class="brand">
      <div class="brand-dot" id="liveDot"></div>
      <h1>Regador Inteligente</h1>
    </div>
    <span class="pill" id="modeBadge">Modo: --</span>
  </div>

  <div id="alertBox" class="alert"></div>

  <!-- Tarjeta visual con mata animada -->
  <div class="card hero" id="heroCard">
    <div class="hero-svg-box">
      <svg viewBox="0 0 160 150" width="156" height="146" aria-label="Estado visual de la planta">
        <!-- Boquilla de riego arriba -->
        <path d="M 18 22 L 72 22 Q 80 22 80 30 L 80 36" fill="none" stroke="#64748b" stroke-width="5" stroke-linecap="round"/>
        <rect x="74" y="34" width="12" height="6" rx="2" fill="#94a3b8"/>

        <!-- Gotas animadas cuando la bomba esta encendida -->
        <g class="drops">
          <path class="drop d1" d="M 80 42 C 77 47 77 50 80 51 C 83 50 83 47 80 42 Z" fill="#38bdf8"/>
          <path class="drop d2" d="M 71 46 C 68 51 68 54 71 55 C 74 54 74 51 71 46 Z" fill="#7dd3fc"/>
          <path class="drop d3" d="M 89 45 C 86 50 86 53 89 54 C 92 53 92 50 89 45 Z" fill="#38bdf8"/>
        </g>

        <!-- Planta (mata) -->
        <g class="plant-group">
          <path d="M 80 105 Q 80 80 80 62" fill="none" stroke="#16a34a" stroke-width="4.5" stroke-linecap="round"/>
          <path d="M 80 90 Q 62 84 54 68 Q 70 68 80 84 Z" fill="#22c55e"/>
          <path d="M 80 84 Q 98 76 108 62 Q 92 60 80 78 Z" fill="#4ade80"/>
          <path d="M 80 72 Q 66 58 64 44 Q 78 50 80 66 Z" fill="#4ade80"/>
          <path d="M 80 66 Q 92 52 96 42 Q 84 46 80 62 Z" fill="#22c55e"/>
        </g>

        <!-- Onda de agua sobre la tierra -->
        <ellipse class="ripple" cx="80" cy="105" rx="24" ry="5" fill="none" stroke="#38bdf8" stroke-width="2"/>

        <!-- Tierra -->
        <ellipse id="soilSvg" cx="80" cy="106" rx="33" ry="6" fill="#5c3d28"/>

        <!-- Matera de terracota -->
        <polygon points="46,106 114,106 104,142 56,142" fill="#c25929"/>
        <rect x="42" y="101" width="76" height="9" rx="3" fill="#d96b38"/>
      </svg>
    </div>
    <div>
      <div class="hero-title" id="heroTitle">Supervisando sustrato...</div>
      <div class="hero-sub" id="heroSub">Esperando lectura de sensores</div>
      <div class="bar-bg">
        <div class="bar-fill" id="soilBar"></div>
      </div>
      <div class="bar-legend">
        <span>0% Seco</span>
        <span id="threshRange">Meta: --% a --%</span>
        <span>100% Húmedo</span>
      </div>
    </div>
  </div>

  <!-- Tarjetas de datos -->
  <div class="grid">
    <div class="card">
      <div class="metric-head"><span class="label">Humedad Suelo</span></div>
      <div class="val" id="soilPct">-- %</div>
      <div class="sub" id="soilRaw">RAW: --</div>
    </div>
    <div class="card">
      <div class="metric-head"><span class="label">Temperatura</span></div>
      <div class="val" id="airTemp">-- C</div>
      <div class="sub" id="shtStatus">SHT31: --</div>
    </div>
    <div class="card">
      <div class="metric-head"><span class="label">Humedad Aire</span></div>
      <div class="val" id="airHum">-- %</div>
      <div class="sub" id="uptime">Activo: -- s</div>
    </div>
    <div class="card">
      <div class="metric-head"><span class="label">Bomba de Agua</span></div>
      <div class="val" id="pumpState">--</div>
      <div class="sub" id="pulseBadge">Pulso AUTO: -- s</div>
    </div>
  </div>

  <!-- Controles -->
  <div class="card" style="margin-bottom:14px;">
    <div class="label">Modo de Operación</div>
    <div class="row">
      <button id="btnAuto" onclick="setMode('AUTO')">Automático</button>
      <button id="btnManual" onclick="setMode('MANUAL')">Manual</button>
      <button id="btnOff" onclick="setMode('OFF')">Desactivado</button>
    </div>
    <div class="label" style="margin-top:16px;">Control Manual (límite seguro 20 s)</div>
    <div class="row">
      <button id="btnPumpOn" class="on" onclick="setPump('ON')">Encender Bomba</button>
      <button id="btnPumpOff" class="off" onclick="setPump('OFF')">Apagar Bomba</button>
    </div>
  </div>

  <div class="two-col">
    <div class="card">
      <div class="label">Umbrales Automático (Histéresis)</div>
      <div class="row" style="align-items:center;">
        <label>Inicio (%): <input id="inStart" type="number" min="0" max="95" step="1"></label>
        <label>Parada (%): <input id="inStop" type="number" min="5" max="100" step="1"></label>
        <button class="active" onclick="saveThresholds()">Guardar</button>
      </div>
      <div class="sub">Solo aplica en modo Automático.</div>
    </div>

    <div class="card">
      <div class="label">Dosis según Tamaño de Matera</div>
      <div class="row" style="align-items:center;">
        <button onclick="setPulse(4)">Pequeña (4 s)</button>
        <button onclick="setPulse(8)">Mediana (8 s)</button>
        <button onclick="setPulse(15)">Grande (15 s)</button>
      </div>
      <div class="row" style="align-items:center;">
        <label>Pulso (1–30 s): <input id="inPulse" type="number" min="1" max="30" step="1"></label>
        <button class="active" onclick="savePulse()">Aplicar</button>
      </div>
    </div>
  </div>

  <div class="sub msg-toast" id="msgBox"></div>
</div>

<script>
let thresholdsLoaded = false;
let pulseLoaded = false;

async function postForm(url, params) {
  const body = new URLSearchParams(params);
  const res = await fetch(url, { method: 'POST', body });
  const data = await res.json();
  document.getElementById('msgBox').textContent = data.message || '';
  refresh();
}

function setMode(mode) { postForm('/api/mode', { mode }); }
function setPump(state) { postForm('/api/pump', { state }); }
function saveThresholds() {
  const start = document.getElementById('inStart').value;
  const stop = document.getElementById('inStop').value;
  postForm('/api/thresholds', { start, stop });
}
function setPulse(sec) {
  document.getElementById('inPulse').value = sec;
  postForm('/api/pulse', { seconds: sec });
}
function savePulse() {
  const seconds = document.getElementById('inPulse').value;
  postForm('/api/pulse', { seconds });
}

async function refresh() {
  try {
    const res = await fetch('/api/status');
    const s = await res.json();

    document.getElementById('soilPct').textContent = s.soilValid ? s.soilPercent.toFixed(1) + ' %' : 'ERROR';
    document.getElementById('soilRaw').textContent = 'RAW: ' + s.rawSoil + (s.soilValid ? ' (OK)' : ' (Inválido)');
    document.getElementById('airTemp').textContent = s.sht31Valid ? s.airTempC.toFixed(1) + ' °C' : 'ERROR';
    document.getElementById('airHum').textContent = s.sht31Valid ? s.airHumidity.toFixed(1) + ' %' : 'ERROR';
    document.getElementById('shtStatus').textContent = s.sht31Valid ? 'SHT31: OK' : 'SHT31: Sin lectura';
    document.getElementById('uptime').textContent = 'Activo: ' + Math.floor(s.uptimeMs / 1000) + ' s';
    document.getElementById('pulseBadge').textContent = 'Pulso AUTO: ' + s.pulseSec + ' s';
    document.getElementById('threshRange').textContent = 'Meta: ' + s.startThreshold + '% a ' + s.stopThreshold + '%';

    let pText = 'APAGADA';
    if (!s.relayReady) pText = 'SIN POLARIDAD';
    else if (s.pumpRunning) pText = 'ENCENDIDA';
    else if (s.mode === 'AUTO' && s.inCooldown) pText = 'EN ESPERA';
    else if (s.timedOut) pText = 'LÍMITE TIEMPO';
    document.getElementById('pumpState').textContent = pText;
    document.getElementById('modeBadge').textContent = 'Modo: ' + s.mode;

    // Animacion visual de la mata
    const hero = document.getElementById('heroCard');
    const soilSvg = document.getElementById('soilSvg');
    const bar = document.getElementById('soilBar');
    const heroTitle = document.getElementById('heroTitle');
    const heroSub = document.getElementById('heroSub');
    const dot = document.getElementById('liveDot');

    const pct = s.soilValid ? Math.max(0, Math.min(100, s.soilPercent)) : 0;
    bar.style.width = pct.toFixed(1) + '%';

    hero.classList.remove('watering', 'dry');
    if (s.pumpRunning) {
      hero.classList.add('watering');
      soilSvg.setAttribute('fill', '#3b2618');
      heroTitle.textContent = 'Regando tu planta...';
      heroSub.textContent = 'Bomba activa • Humedad actual: ' + pct.toFixed(1) + '%';
      dot.style.background = '#38bdf8';
      dot.style.boxShadow = '0 0 12px #38bdf8';
    } else if (!s.soilValid) {
      soilSvg.setAttribute('fill', '#6b4c35');
      heroTitle.textContent = 'Sensor de suelo desconectado';
      heroSub.textContent = 'Revisa el cableado en GPIO 4 para habilitar riego automático.';
      dot.style.background = '#ef4444';
      dot.style.boxShadow = '0 0 12px #ef4444';
    } else if (pct < s.startThreshold) {
      hero.classList.add('dry');
      soilSvg.setAttribute('fill', '#9a6b44');
      heroTitle.textContent = 'Sustrato seco (' + pct.toFixed(1) + '%)';
      heroSub.textContent = s.mode === 'AUTO'
        ? (s.inCooldown ? 'Esperando 30 s para absorción antes del próximo pulso.' : 'Por debajo del umbral de inicio (' + s.startThreshold + '%).')
        : 'Cambia a modo Automático o usa Control Manual para regar.';
      dot.style.background = '#f59e0b';
      dot.style.boxShadow = '0 0 12px #f59e0b';
    } else {
      soilSvg.setAttribute('fill', '#4a321f');
      heroTitle.textContent = 'Planta hidratada (' + pct.toFixed(1) + '%)';
      heroSub.textContent = 'Humedad dentro del rango saludable.';
      dot.style.background = '#22c55e';
      dot.style.boxShadow = '0 0 12px #22c55e';
    }

    document.getElementById('btnAuto').className = s.mode === 'AUTO' ? 'active' : '';
    document.getElementById('btnManual').className = s.mode === 'MANUAL' ? 'active' : '';
    document.getElementById('btnOff').className = s.mode === 'OFF' ? 'active' : '';
    document.getElementById('btnPumpOn').disabled = (s.mode !== 'MANUAL' || !s.relayReady);
    document.getElementById('btnPumpOff').disabled = (s.mode !== 'MANUAL');

    if (!thresholdsLoaded) {
      document.getElementById('inStart').value = s.startThreshold;
      document.getElementById('inStop').value = s.stopThreshold;
      thresholdsLoaded = true;
    }
    if (!pulseLoaded) {
      document.getElementById('inPulse').value = s.pulseSec;
      pulseLoaded = true;
    }

    const alertBox = document.getElementById('alertBox');
    if (!s.relayReady) {
      alertBox.className = 'alert warn';
      alertBox.textContent = 'Relé pendiente de configurar RELAY_ACTIVE_LEVEL en config.h (bomba deshabilitada por seguridad).';
    } else if (!s.soilValid) {
      alertBox.className = 'alert err';
      alertBox.textContent = 'Lectura inválida del sensor de suelo: riego automático bloqueado.';
    } else if (s.timedOut) {
      alertBox.className = 'alert warn';
      alertBox.textContent = 'La bomba se detuvo al alcanzar el tiempo máximo continuo de seguridad.';
    } else {
      alertBox.className = 'alert';
      alertBox.textContent = '';
    }
  } catch (e) {}
}

refresh();
setInterval(refresh, 2000);
</script>
</body>
</html>
)rawliteral";

const char* modeToString(SystemMode mode) {
    switch (mode) {
        case SystemMode::AUTO:
            return "AUTO";
        case SystemMode::MANUAL:
            return "MANUAL";
        case SystemMode::OFF:
        default:
            return "OFF";
    }
}

void sendJsonMessage(int code, bool ok, const char* message) {
    char buf[160];
    snprintf(buf, sizeof(buf), "{\"ok\":%s,\"message\":\"%s\"}",
             ok ? "true" : "false", message);
    server->send(code, "application/json", buf);
}

void handleRoot() {
    server->send_P(200, "text/html", INDEX_HTML);
}

void handleGetStatus() {
    if (sharedState == nullptr) {
        sendJsonMessage(500, false, "Estado no inicializado");
        return;
    }

    char json[560];
    snprintf(json, sizeof(json),
             "{\"rawSoil\":%d,\"soilPercent\":%.1f,\"soilValid\":%s,"
             "\"airTempC\":%.2f,\"airHumidity\":%.2f,\"sht31Valid\":%s,"
             "\"mode\":\"%s\",\"pumpRunning\":%s,\"inCooldown\":%s,"
             "\"timedOut\":%s,\"relayReady\":%s,\"errorFlags\":%u,"
             "\"startThreshold\":%.1f,\"stopThreshold\":%.1f,\"pulseSec\":%lu,\"uptimeMs\":%lu}",
             sharedState->sensors.rawSoil,
             sharedState->sensors.soilPercent,
             sharedState->sensors.soilValid ? "true" : "false",
             sharedState->sensors.airTempC,
             sharedState->sensors.airHumidity,
             sharedState->sensors.sht31Valid ? "true" : "false",
             modeToString(sharedState->mode),
             sharedState->pump.isRunning ? "true" : "false",
             sharedState->pump.inCooldown ? "true" : "false",
             sharedState->pump.timedOut ? "true" : "false",
             sharedState->pump.relayReady ? "true" : "false",
             sharedState->errorFlags,
             sharedState->startThresholdPct,
             sharedState->stopThresholdPct,
             static_cast<unsigned long>(sharedState->maxPumpRuntimeMs / 1000UL),
             static_cast<unsigned long>(millis()));

    server->send(200, "application/json", json);
}

void handlePostMode() {
    if (sharedState == nullptr || !server->hasArg("mode")) {
        sendJsonMessage(400, false, "Falta parametro mode");
        return;
    }

    const String arg = server->arg("mode");
    if (arg == "AUTO") {
        setIrrigationMode(*sharedState, SystemMode::AUTO);
        sendJsonMessage(200, true, "Modo cambiado a AUTO");
    } else if (arg == "MANUAL") {
        setIrrigationMode(*sharedState, SystemMode::MANUAL);
        sendJsonMessage(200, true, "Modo cambiado a MANUAL");
    } else if (arg == "OFF") {
        setIrrigationMode(*sharedState, SystemMode::OFF);
        sendJsonMessage(200, true, "Modo cambiado a OFF");
    } else {
        sendJsonMessage(400, false, "Modo invalido");
    }
}

void handlePostPump() {
    if (sharedState == nullptr || !server->hasArg("state")) {
        sendJsonMessage(400, false, "Falta parametro state");
        return;
    }

    if (sharedState->mode != SystemMode::MANUAL) {
        sendJsonMessage(409, false, "Cambia a modo MANUAL primero");
        return;
    }

    const String arg = server->arg("state");
    if (arg == "ON") {
        if (setManualPumpCommand(*sharedState, true)) {
            sendJsonMessage(200, true, "Bomba encendida manualmente");
        } else {
            sendJsonMessage(409, false, "No se pudo encender (revisa polaridad o cooldown)");
        }
    } else if (arg == "OFF") {
        setManualPumpCommand(*sharedState, false);
        sendJsonMessage(200, true, "Bomba apagada");
    } else {
        sendJsonMessage(400, false, "Estado invalido");
    }
}

void handlePostThresholds() {
    if (sharedState == nullptr || !server->hasArg("start") || !server->hasArg("stop")) {
        sendJsonMessage(400, false, "Faltan parametros start/stop");
        return;
    }

    const float startPct = server->arg("start").toFloat();
    const float stopPct = server->arg("stop").toFloat();
    if (!updateIrrigationThresholds(*sharedState, startPct, stopPct)) {
        sendJsonMessage(400, false, "Umbrales invalidos (0 <= inicio, parada <= 100, diferencia >= 5%)");
        return;
    }

    sendJsonMessage(200, true, "Umbrales actualizados");
}

void handlePostPulse() {
    if (sharedState == nullptr || !server->hasArg("seconds")) {
        sendJsonMessage(400, false, "Falta parametro seconds");
        return;
    }

    const long sec = server->arg("seconds").toInt();
    if (sec < 1 || !updatePulseDurationSec(*sharedState, static_cast<uint32_t>(sec))) {
        sendJsonMessage(400, false, "Duracion invalida (permitido 1 a 30 s)");
        return;
    }

    char msg[64];
    snprintf(msg, sizeof(msg), "Pulso maximo ajustado a %ld s", sec);
    sendJsonMessage(200, true, msg);
}

} // namespace

bool initWebServer(SystemState& stateRef,
                   const char* apSsid,
                   const char* apPassword,
                   uint16_t port) {
    sharedState = &stateRef;

    WiFi.mode(WIFI_AP);
    if (!WiFi.softAP(apSsid, apPassword)) {
        Serial.println(F("[WEB] Error al iniciar Access Point Wi-Fi."));
        serverReady = false;
        return false;
    }

    const IPAddress apIp = WiFi.softAPIP();
    snprintf(ipBuffer, sizeof(ipBuffer), "%u.%u.%u.%u",
             apIp[0], apIp[1], apIp[2], apIp[3]);

    if (server == nullptr) {
        server = new WebServer(port);
    }

    server->on("/", HTTP_GET, handleRoot);
    server->on("/api/status", HTTP_GET, handleGetStatus);
    server->on("/api/mode", HTTP_POST, handlePostMode);
    server->on("/api/pump", HTTP_POST, handlePostPump);
    server->on("/api/thresholds", HTTP_POST, handlePostThresholds);
    server->on("/api/pulse", HTTP_POST, handlePostPulse);
    server->begin();

    serverReady = true;
    Serial.printf("[WEB] AP '%s' activo | Abrir http://%s\n", apSsid, ipBuffer);
    return true;
}

void handleWebServer() {
    if (serverReady && server != nullptr) {
        server->handleClient();
    }
}

const char* getWebServerIp() {
    return ipBuffer;
}
