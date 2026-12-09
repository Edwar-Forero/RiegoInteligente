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
    :root { --bg: #0f172a; --card: #1e293b; --text: #f8fafc; --muted: #94a3b8; --accent: #38bdf8; --ok: #22c55e; --warn: #f59e0b; --err: #ef4444; }
    * { box-sizing: border-box; font-family: system-ui, -apple-system, sans-serif; }
    body { margin: 0; padding: 16px; background: var(--bg); color: var(--text); }
    .wrap { max-width: 720px; margin: 0 auto; }
    h1 { font-size: 1.4rem; margin: 0 0 12px; color: var(--accent); }
    .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(155px, 1fr)); gap: 12px; margin-bottom: 14px; }
    .card { background: var(--card); border-radius: 12px; padding: 14px; border: 1px solid #334155; }
    .label { font-size: 0.8rem; color: var(--muted); margin-bottom: 4px; }
    .val { font-size: 1.5rem; font-weight: 700; }
    .sub { font-size: 0.78rem; color: var(--muted); margin-top: 4px; }
    .row { display: flex; gap: 8px; flex-wrap: wrap; margin-top: 8px; }
    button { border: 0; border-radius: 8px; padding: 10px 14px; font-weight: 600; cursor: pointer; background: #334155; color: var(--text); }
    button.active { background: var(--accent); color: #0f172a; }
    button.on { background: var(--ok); color: #052e16; }
    button.off { background: var(--err); color: #fff; }
    button:disabled { opacity: 0.45; cursor: not-allowed; }
    input[type=number] { width: 90px; padding: 8px; border-radius: 8px; border: 1px solid #475569; background: #0f172a; color: var(--text); }
    .alert { padding: 10px 12px; border-radius: 8px; margin-bottom: 12px; font-size: 0.9rem; display: none; }
    .alert.warn { background: #451a03; color: #fde68a; border: 1px solid var(--warn); display: block; }
    .alert.err { background: #450a0a; color: #fecaca; border: 1px solid var(--err); display: block; }
  </style>
</head>
<body>
<div class="wrap">
  <h1>Regador Inteligente — ESP32-S3</h1>
  <div id="alertBox" class="alert"></div>

  <div class="grid">
    <div class="card">
      <div class="label">Humedad del Suelo</div>
      <div class="val" id="soilPct">-- %</div>
      <div class="sub" id="soilRaw">RAW: --</div>
    </div>
    <div class="card">
      <div class="label">Temperatura</div>
      <div class="val" id="airTemp">-- C</div>
      <div class="sub" id="shtStatus">SHT31: --</div>
    </div>
    <div class="card">
      <div class="label">Humedad Ambiental</div>
      <div class="val" id="airHum">-- %</div>
      <div class="sub" id="uptime">Activo: -- s</div>
    </div>
    <div class="card">
      <div class="label">Estado de la Bomba</div>
      <div class="val" id="pumpState">--</div>
      <div class="sub" id="modeBadge">Modo: --</div>
    </div>
  </div>

  <div class="card" style="margin-bottom:14px;">
    <div class="label">Modo de Operación</div>
    <div class="row">
      <button id="btnAuto" onclick="setMode('AUTO')">Automático</button>
      <button id="btnManual" onclick="setMode('MANUAL')">Manual</button>
      <button id="btnOff" onclick="setMode('OFF')">Desactivado</button>
    </div>
    <div class="label" style="margin-top:14px;">Control Manual (con límite de seguridad)</div>
    <div class="row">
      <button id="btnPumpOn" class="on" onclick="setPump('ON')">Encender Bomba</button>
      <button id="btnPumpOff" class="off" onclick="setPump('OFF')">Apagar Bomba</button>
    </div>
  </div>

  <div class="card">
    <div class="label">Umbrales de Riego Automático (Histéresis)</div>
    <div class="row" style="align-items:center;">
      <label>Inicio (%): <input id="inStart" type="number" min="0" max="95" step="1"></label>
      <label>Parada (%): <input id="inStop" type="number" min="5" max="100" step="1"></label>
      <button class="active" onclick="saveThresholds()">Guardar</button>
    </div>
    <div class="sub" id="msgBox"></div>
  </div>
</div>

<script>
let thresholdsLoaded = false;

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

    let pText = 'APAGADA';
    if (!s.relayReady) pText = 'SIN POLARIDAD';
    else if (s.pumpRunning) pText = 'ENCENDIDA';
    else if (s.inCooldown) pText = 'EN ESPERA';
    else if (s.timedOut) pText = 'LÍMITE TIEMPO';
    document.getElementById('pumpState').textContent = pText;
    document.getElementById('modeBadge').textContent = 'Modo: ' + s.mode;

    document.getElementById('btnAuto').className = s.mode === 'AUTO' ? 'active' : '';
    document.getElementById('btnManual').className = s.mode === 'MANUAL' ? 'active' : '';
    document.getElementById('btnOff').className = s.mode === 'OFF' ? 'active' : '';
    document.getElementById('btnPumpOn').disabled = (s.mode !== 'MANUAL' || !s.relayReady || s.inCooldown);
    document.getElementById('btnPumpOff').disabled = (s.mode !== 'MANUAL');

    if (!thresholdsLoaded) {
      document.getElementById('inStart').value = s.startThreshold;
      document.getElementById('inStop').value = s.stopThreshold;
      thresholdsLoaded = true;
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

    char json[512];
    snprintf(json, sizeof(json),
             "{\"rawSoil\":%d,\"soilPercent\":%.1f,\"soilValid\":%s,"
             "\"airTempC\":%.2f,\"airHumidity\":%.2f,\"sht31Valid\":%s,"
             "\"mode\":\"%s\",\"pumpRunning\":%s,\"inCooldown\":%s,"
             "\"timedOut\":%s,\"relayReady\":%s,\"errorFlags\":%u,"
             "\"startThreshold\":%.1f,\"stopThreshold\":%.1f,\"uptimeMs\":%lu}",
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
