#include "aidoser.h"

#include <ESPmDNS.h>
#include <math.h>

namespace {
constexpr char kIndexHtml[] PROGMEM = R"HTML(
<!doctype html>
<html>
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>AIDoser Standalone</title>
  <style>
    body { font-family: Arial, sans-serif; margin: 0; background: #f5f7fb; color: #1d2433; }
    .wrap { max-width: 980px; margin: 0 auto; padding: 16px; }
    h1 { margin: 0 0 8px; }
    .sub { margin: 0 0 16px; color: #586070; }
    .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(280px, 1fr)); gap: 14px; }
    .card { background: #fff; border-radius: 12px; padding: 16px; box-shadow: 0 2px 10px rgba(0,0,0,0.08); }
    .row { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
    .row3 { display: grid; grid-template-columns: repeat(3, 1fr); gap: 10px; }
    .row4 { display: grid; grid-template-columns: repeat(4, 1fr); gap: 10px; }
    label { font-size: 12px; color: #586070; display: block; margin-bottom: 4px; }
    input, select, button { width: 100%; box-sizing: border-box; padding: 10px; border-radius: 8px; border: 1px solid #cfd6e4; }
    button { cursor: pointer; font-weight: 600; }
    .btn { background: #1f6feb; color: white; border: none; }
    .btn-danger { background: #c62828; color: white; border: none; }
    .btn-warn { background: #ef6c00; color: white; border: none; }
    .status { font-size: 14px; white-space: pre-wrap; background: #0f172a; color: #d2f9d2; padding: 10px; border-radius: 8px; min-height: 72px; }
    .pill { display: inline-block; padding: 6px 10px; border-radius: 999px; font-size: 12px; font-weight: 700; background: #e9eef9; margin-right: 6px; margin-bottom: 6px; }
    .mono { font-family: Consolas, monospace; }
    @media (max-width: 700px) { .row, .row3, .row4 { grid-template-columns: 1fr; } }
  </style>
</head>
<body>
<div class="wrap">
  <h1>AIDoser Standalone Controller</h1>
  <p class="sub">Local control page served directly by the ESP32.</p>

  <div class="grid">
    <div class="card">
      <h3>Device Status</h3>
      <div id="pills"></div>
      <div class="status mono" id="statusBox">Loading...</div>
    </div>

    <div class="card">
      <h3>Wi-Fi Setup</h3>
      <div class="row">
        <div><label>Home Wi-Fi SSID</label><input id="wifiSsid" type="text" autocomplete="ssid"></div>
        <div><label>Home Wi-Fi Password</label><input id="wifiPassword" type="password" autocomplete="current-password"></div>
      </div>
      <div style="margin-top:10px" class="row">
        <div><button class="btn" onclick="saveWifi()">Save Wi-Fi / Connect</button></div>
        <div><button class="btn-danger" onclick="resetWifi()">Reset Saved Wi-Fi</button></div>
      </div>
      <div style="margin-top:10px;font-size:12px;color:#586070" id="wifiHint">First boot uses hotspot mode. After you save Wi-Fi, the ESP32 will try your home network first, with AP fallback if Wi-Fi fails.</div>
    </div>

    <div class="card">
      <h3>Dosing Mode</h3>
      <label>Mode</label>
      <select id="mode">
        <option value="1">Mode 1 • Kalk</option>
        <option value="2">Mode 2 • AFR (Pump 1)</option>
        <option value="3">Mode 3 • Kalk + AFR + Mg</option>
        <option value="4">Mode 4 • Alk + Calcium + Mg</option>
        <option value="5">Mode 5 • Kalk + Alk + Ca + Mg</option>
        <option value="6">Mode 6 • Kalk + CaCl2 + NaOH + Mg</option>
      </select>
      <div style="margin-top:10px"><button class="btn" onclick="saveMode()">Save Mode</button></div>
    </div>

    <div class="card">
      <h3>Schedule</h3>
      <div class="row">
        <div><label>Enabled</label><select id="schedEnabled"><option value="true">true</option><option value="false">false</option></select></div>
        <div><label>Every Minutes</label><input id="everyMin" type="number" min="1" max="240"></div>
      </div>
      <div class="row" style="margin-top:10px">
        <div><label>Start Time</label><select id="startHour"></select></div>
        <div><label>End Time</label><select id="endHour"></select></div>
      </div>
      <div style="margin-top:10px"><button class="btn" onclick="saveSchedule()">Save Schedule</button></div>
    </div>

    <div class="card">
      <h3>Dosing ml/day</h3>
      <div class="row4">
        <div><label>Kalk</label><input id="dose_kalk" type="number" step="0.1"></div>
        <div><label>AFR</label><input id="dose_afr" type="number" step="0.1"></div>
        <div><label>Mg</label><input id="dose_mg" type="number" step="0.1"></div>
        <div><label>TBD</label><input id="dose_tbd" type="number" step="0.1"></div>
      </div>
      <div class="row4" style="margin-top:10px">
        <div><label>Alk</label><input id="dose_alk" type="number" step="0.1"></div>
        <div><label>Ca</label><input id="dose_ca" type="number" step="0.1"></div>
        <div><label>CaCl2</label><input id="dose_cacl2" type="number" step="0.1"></div>
        <div><label>NaOH</label><input id="dose_naoh" type="number" step="0.1"></div>
      </div>
      <div style="margin-top:10px"><button class="btn" onclick="saveDosing()">Save Dosing</button></div>
    </div>

    <div class="card">
      <h3>Flow Calibration ml/min</h3>
      <div class="row4">
        <div><label>Pump 1</label><input id="flow_kalk" type="number" step="0.1"></div>
        <div><label>Pump 2</label><input id="flow_afr" type="number" step="0.1"></div>
        <div><label>Pump 3</label><input id="flow_mg" type="number" step="0.1"></div>
        <div><label>Pump 4</label><input id="flow_tbd" type="number" step="0.1"></div>
      </div>
      <div style="margin-top:10px"><button class="btn" onclick="saveFlow()">Save Flow</button></div>
    </div>

    <div class="card">
      <h3>Tank / Runtime</h3>
      <div class="row">
        <div><label>Tank Volume (L)</label><input id="tankVolumeL" type="number" step="0.1"></div>
        <div><label>Min Dose Sec</label><input id="minDoseSec" type="number" step="0.1"></div>
      </div>
      <div style="margin-top:10px"><button class="btn" onclick="saveRuntime()">Save Tank / Runtime</button></div>
    </div>

    <div class="card">
      <h3>Actions</h3>
      <div class="row3">
        <div><label>Pump</label><input id="actionPump" type="number" min="1" max="4" value="1"></div>
        <div><label>Live Dose (ml)</label><input id="actionMl" type="number" step="0.1" value="1"></div>
        <div><label>Calibrate (sec)</label><input id="actionSec" type="number" step="0.1" value="10"></div>
      </div>
      <div class="row3" style="margin-top:10px">
        <div><button class="btn" onclick="liveDose()">Run Live Dose</button></div>
        <div><button class="btn-warn" onclick="calibratePump()">Run Calibration</button></div>
        <div><button onclick="resetBuckets()">Reset Buckets</button></div>
      </div>
      <div style="margin-top:10px"><button class="btn-danger" onclick="toggleEmergency()">Toggle Emergency Stop</button></div>
    </div>
  </div>
</div>
<script>
async function api(path, method='GET', body=null) {
  const url = method === 'GET' ? (path + (path.includes('?') ? '&' : '?') + '_ts=' + Date.now()) : path;
  const res = await fetch(url, {
    method,
    cache: 'no-store',
    headers: {'Content-Type':'application/json', 'Cache-Control':'no-store'},
    body: body ? JSON.stringify(body) : null
  });
  const data = await res.json();
  if (!res.ok || data.ok === false) throw new Error(data.message || ('HTTP ' + res.status));
  return data;
}
function isEditing(id) {
  const el = document.getElementById(id);
  return !!el && document.activeElement === el;
}
function setVal(id, v) {
  const el = document.getElementById(id);
  if (!el) return;
  if (document.activeElement === el) return;
  el.value = String(v);
}
function pill(text) { return '<span class="pill">'+text+'</span>'; }
function populateHourDropdown(id) {
  const el = document.getElementById(id);
  if (!el) return;
  el.innerHTML = '';
  for (let h = 0; h < 24; h++) {
    const opt = document.createElement('option');
    opt.value = h;
    const hour12 = (h % 12) === 0 ? 12 : (h % 12);
    const ampm = h < 12 ? 'AM' : 'PM';
    opt.textContent = hour12 + ':00 ' + ampm;
    el.appendChild(opt);
  }
}
function tankRuntimeEditing() {
  return isEditing('tankVolumeL') || isEditing('minDoseSec');
}
let runtimeSaving = false;
let wifiFieldsInitialized = false;
async function loadAll() {
  const status = await api('/api/status');
  const s = status.settings;
  setVal('mode', s.mode);
  if (status.wifi) {
    if (!wifiFieldsInitialized) {
      setVal('wifiSsid', status.wifi.ssid || '');
      setVal('wifiPassword', '');
      wifiFieldsInitialized = true;
    }
    const hint = document.getElementById('wifiHint');
    if (hint) {
      const saved = status.wifi.configured ? ('Saved SSID: ' + (status.wifi.ssid || '(hidden)')) : 'No home Wi-Fi saved yet. Use hotspot mode for setup.';
      const pw = status.wifi.hasPassword ? 'yes' : 'no';
      hint.textContent = saved + ' Password saved: ' + pw + '. Current network mode: ' + status.networkMode + '. IP: ' + status.ip + (status.mdnsUrl ? (' • mDNS: ' + status.mdnsUrl) : '');
    }
  }
  setVal('schedEnabled', String(s.schedule.enabled));
  setVal('startHour', s.schedule.startHour);
  setVal('endHour', s.schedule.endHour);
  setVal('everyMin', s.schedule.everyMin);
  setVal('dose_kalk', s.dosing.kalk);
  setVal('dose_afr', s.dosing.afr);
  setVal('dose_mg', s.dosing.mg);
  setVal('dose_tbd', s.dosing.tbd);
  setVal('dose_alk', s.dosing.alk);
  setVal('dose_ca', s.dosing.ca);
  setVal('dose_cacl2', s.dosing.cacl2);
  setVal('dose_naoh', s.dosing.naoh);
  setVal('flow_kalk', s.flow.kalk);
  setVal('flow_afr', s.flow.afr);
  setVal('flow_mg', s.flow.mg);
  setVal('flow_tbd', s.flow.tbd);
  if (!tankRuntimeEditing()) {
    setVal('tankVolumeL', s.tankVolumeL);
    setVal('minDoseSec', s.minDoseSec);
  }
  document.getElementById('pills').innerHTML =
    pill(status.deviceName) +
    pill(status.modeLabel) +
    pill('Slots/day: ' + status.doseSlotsPerDay) +
    pill('Emergency: ' + status.emergencyStop);
  document.getElementById('statusBox').textContent =
    'Network: ' + status.networkMode + '\n' +
    'SSID: ' + status.activeSsid + '\n' +
    'IP: ' + status.ip + '\n' +
    'LAN URL: ' + (status.lanUrl || '(not connected)') + '\n' +
    'mDNS URL: ' + (status.mdnsUrl || '(not available)') + '\n' +
    'Mode: ' + status.modeLabel + '\n' +
    'Buckets: ' + JSON.stringify(status.buckets) + '\n' +
    'Per-dose sec: ' + JSON.stringify(status.perDoseSec) + '\n' +
    'Pump map: ' + JSON.stringify(status.modePumpMap);
}
function gv(id) { return document.getElementById(id).value; }
async function saveMode() {
  await api('/api/mode','POST',{mode:Number(gv('mode'))});
  await loadAll();
}
async function saveSchedule() {
  const rsp = await api('/api/schedule','POST',{
    enabled: gv('schedEnabled') === 'true',
    startHour: Number(gv('startHour')),
    endHour: Number(gv('endHour')),
    everyMin: Number(gv('everyMin'))
  });
  if (rsp.schedule) {
    setVal('schedEnabled', String(rsp.schedule.enabled));
    setVal('startHour', rsp.schedule.startHour);
    setVal('endHour', rsp.schedule.endHour);
    setVal('everyMin', rsp.schedule.everyMin);
    document.getElementById('statusBox').textContent =
      'Schedule saved\n' +
      'Enabled: ' + rsp.schedule.enabled + '\n' +
      'Start: ' + document.getElementById('startHour').options[document.getElementById('startHour').selectedIndex].text + '\n' +
      'End: ' + document.getElementById('endHour').options[document.getElementById('endHour').selectedIndex].text + '\n' +
      'Every: ' + rsp.schedule.everyMin + ' min';
  }
  await loadAll();
}
async function saveDosing() {
  await api('/api/dosing','POST',{
    kalk:Number(gv('dose_kalk')), afr:Number(gv('dose_afr')), mg:Number(gv('dose_mg')), tbd:Number(gv('dose_tbd')),
    alk:Number(gv('dose_alk')), ca:Number(gv('dose_ca')), cacl2:Number(gv('dose_cacl2')), naoh:Number(gv('dose_naoh'))
  });
  await loadAll();
}
async function saveFlow() {
  await api('/api/flow','POST',{
    kalk:Number(gv('flow_kalk')), afr:Number(gv('flow_afr')), mg:Number(gv('flow_mg')), tbd:Number(gv('flow_tbd'))
  });
  await loadAll();
}
async function saveRuntime() {
  runtimeSaving = true;
  try {
    const tankVolumeL = Number(gv('tankVolumeL'));
    const minDoseSec = Number(gv('minDoseSec'));
    if (!Number.isFinite(tankVolumeL) || !Number.isFinite(minDoseSec)) {
      throw new Error('Tank Volume and Min Dose Sec must be valid numbers');
    }
    const rsp = await api('/api/runtime','POST',{ tankVolumeL, minDoseSec });
    document.getElementById('statusBox').textContent = 'Runtime saved. tankVolumeL=' + rsp.tankVolumeL + ' minDoseSec=' + rsp.minDoseSec;
    await loadAll();
  } catch (err) {
    document.getElementById('statusBox').textContent = 'Save Runtime failed: ' + err.message;
    throw err;
  } finally {
    runtimeSaving = false;
  }
}
async function saveWifi() {
  console.log('saveWifi clicked');
  const ssid = gv('wifiSsid').trim();
  const password = gv('wifiPassword');
  wifiFieldsInitialized = true;
  console.log('posting /api/wifi ssid=', ssid, 'pass_len=', password.length);
  if (!ssid) throw new Error('Wi-Fi SSID is required');
  document.getElementById('statusBox').textContent = 'Saving Wi-Fi credentials...';
  try {
    const url = '/api/wifi?ssid=' + encodeURIComponent(ssid) + '&password=' + encodeURIComponent(password);
    const res = await fetch(url, {
      method: 'POST',
      cache: 'no-store',
      headers: {'Cache-Control':'no-store'}
    });
    const rsp = await res.json();
    if (!res.ok || rsp.ok === false) throw new Error(rsp.message || ('HTTP ' + res.status));
    const parts = [rsp.message || 'Wi-Fi saved.'];
    if (rsp.mdnsUrl) parts.push('After reboot, try: ' + rsp.mdnsUrl);
    parts.push('The AIDoser will now reboot and try your home Wi-Fi automatically at http://aidoser.local/');
    document.getElementById('statusBox').textContent = parts.join('\n');
    const hint = document.getElementById('wifiHint');
    if (hint) hint.textContent = parts.join(' ');
    if (rsp.mdnsUrl) {
      setTimeout(() => { window.location.href = rsp.mdnsUrl; }, 12000);
    }
  } catch (err) {
    document.getElementById('statusBox').textContent = 'Save Wi-Fi / Connect failed: ' + err.message;
    throw err;
  }
}
async function resetWifi() {
  wifiFieldsInitialized = false;
  document.getElementById('statusBox').textContent = 'Clearing saved Wi-Fi and rebooting to setup hotspot...';
  try {
    const rsp = await api('/api/reset-wifi','POST',{});
    document.getElementById('statusBox').textContent = rsp.message || 'Saved Wi-Fi cleared. Device is rebooting...';
  } catch (err) {
    document.getElementById('statusBox').textContent = 'Reset Wi-Fi failed: ' + err.message;
    throw err;
  }
}
async function liveDose() {
  await api('/api/live-dose','POST',{pump:Number(gv('actionPump')), ml:Number(gv('actionMl'))});
  await loadAll();
}
async function calibratePump() {
  await api('/api/calibrate','POST',{pump:Number(gv('actionPump')), durationSec:Number(gv('actionSec'))});
  await loadAll();
}
async function resetBuckets() { await api('/api/reset-buckets','POST',{}); await loadAll(); }
async function toggleEmergency() {
  const status = await api('/api/status');
  await api('/api/emergency-stop','POST',{enabled: !status.emergencyStop});
  await loadAll();
}
populateHourDropdown('startHour');
populateHourDropdown('endHour');
loadAll().catch(err => { document.getElementById('statusBox').textContent = err.message; });
setInterval(() => {
  if (runtimeSaving || tankRuntimeEditing()) return;
  loadAll().catch(()=>{});
}, 5000);
</script>
</body>
</html>
)HTML";
}  // namespace

AIDoser::AIDoser(const String& deviceName)
    : _deviceName(deviceName), _server(80) {}

void AIDoser::begin() {
  Serial.println();
  Serial.println("=== AIDoser standalone boot ===");

  loadAllFromPrefs();
  configurePins();
  rebuildScheduleSlots();
  primeDoseSlotsForToday();
  updatePumpSchedules();

  Serial.printf("Mode: %u (%s)\n", static_cast<unsigned>(_settings.mode), dosingModeLabel());
  Serial.printf("Tank volume: %.1f L\n", _settings.tankVolumeL);
  Serial.printf("Flow ml/min: kalk=%.2f afr=%.2f mg=%.2f tbd=%.2f\n",
                _settings.flow.kalk, _settings.flow.afr, _settings.flow.mg, _settings.flow.tbd);
}

void AIDoser::tick() {
  handleConfigPortal();

  const uint32_t nowMs = millis();
  if (_rebootPending && static_cast<int32_t>(nowMs - _rebootAtMs) >= 0) {
    ESP.restart();
  }
  if (nowMs - _lastScheduleTickMs >= 1000UL) {
    _lastScheduleTickMs = nowMs;
    addCurrentSlotToBuckets();
  }

  if (nowMs - _lastBucketProcessMs >= 1000UL) {
    _lastBucketProcessMs = nowMs;
    processBucketDosing();
  }
}

void AIDoser::startNetwork() {
  if (wifiConfigured() && connectToSavedWifi()) {
    ensureServerStarted();
    _configPortalActive = false;
    Serial.print("Connected to home Wi-Fi. IP: ");
    Serial.println(WiFi.localIP());
    Serial.print("Open: ");
    Serial.println(lanUrl());
    if (beginMdns()) {
      Serial.print("mDNS: ");
      Serial.println(mdnsUrl());
    }
    return;
  }
  startConfigPortal();
}

void AIDoser::startConfigPortal() {
  WiFi.disconnect(true, true);
  delay(100);
  WiFi.mode(WIFI_AP);
  delay(100);
  WiFi.softAP(_deviceName.c_str());
  ensureServerStarted();
  _configPortalActive = true;

  Serial.print("Standalone AP started. Connect to SSID: ");
  Serial.println(_deviceName);
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());
}

void AIDoser::stopConfigPortal() {
  if (!_configPortalActive) return;
  WiFi.softAPdisconnect(true);
  _configPortalActive = false;
}

bool AIDoser::configPortalActive() const {
  return _configPortalActive;
}

bool AIDoser::wifiConfigured() const {
  return _wifi.configured && _wifi.ssid.length() > 0;
}

void AIDoser::saveWifiCredentials(const String& ssid, const String& password) {
  Serial.println("=== saveWifiCredentials ===");

  _wifi.ssid = ssid;
  _wifi.password = password;
  _wifi.configured = true;

  Serial.print("IN-MEM: ssid='");
  Serial.print(_wifi.ssid);
  Serial.print("' pass_len=");
  Serial.print((unsigned)_wifi.password.length());
  Serial.print(" cfg=");
  Serial.println(_wifi.configured ? "true" : "false");

  saveWifiToPrefs();

  Preferences p;
  if (p.begin("wifi", true)) {
    String s = p.getString("ssid", "");
    String pw = p.getString("pass", "");
    bool cfg = p.getBool("cfg", false);

    Serial.print("VERIFY READ: ssid='");
    Serial.print(s);
    Serial.print("' pass_len=");
    Serial.print((unsigned)pw.length());
    Serial.print(" cfg=");
    Serial.println(cfg ? "true" : "false");

    p.end();
  } else {
    Serial.println("VERIFY READ FAILED");
  }
}

bool AIDoser::connectToSavedWifi(uint32_t timeoutMs) {
  if (!wifiConfigured()) return false;
  return connectToWifi(_wifi.ssid, _wifi.password, timeoutMs);
}

bool AIDoser::connectToWifi(const String& ssid, const String& password, uint32_t timeoutMs) {
  Serial.printf("Connecting to Wi-Fi SSID: %s\n", ssid.c_str());

  const bool keepApAlive = _configPortalActive;
  if (keepApAlive) {
    WiFi.mode(WIFI_AP_STA);
    WiFi.disconnect(false, true);
  } else {
    WiFi.disconnect(true, true);
    delay(100);
    WiFi.mode(WIFI_STA);
  }

  WiFi.begin(ssid.c_str(), password.c_str());

  const uint32_t start = millis();
  while (millis() - start < timeoutMs) {
    if (WiFi.status() == WL_CONNECTED) {
      beginMdns();
      Serial.print("Wi-Fi connected. IP: ");
      Serial.println(WiFi.localIP());
      Serial.print("Open: ");
      Serial.println(lanUrl());
      Serial.print("mDNS: ");
      Serial.println(mdnsUrl());
      return true;
    }
    delay(250);
  }

  Serial.printf("Wi-Fi connect failed. status=%d\n", static_cast<int>(WiFi.status()));
  return false;
}

void AIDoser::setEmergencyStop(bool enabled) {
  _settings.emergencyStop = enabled;
  if (enabled) {
    digitalWrite(_settings.pins.kalk, LOW);
    digitalWrite(_settings.pins.afr, LOW);
    digitalWrite(_settings.pins.mg, LOW);
    digitalWrite(_settings.pins.tbd, LOW);
  }
  saveRuntimeToPrefs();
}

bool AIDoser::emergencyStop() const {
  return _settings.emergencyStop;
}

void AIDoser::setDosingMode(DosingMode mode, const char* why) {
  if (mode < MODE_KALK_ONLY) mode = MODE_KALK_ONLY;
  if (mode > MODE_KALK_CACL2_NAOH_MG) mode = MODE_KALK_CACL2_NAOH_MG;
  if (_settings.mode == mode) return;

  _settings.mode = mode;
  saveModeToPrefs();
  clearPendingBuckets(why ? why : "mode changed");
  updatePumpSchedules();

  Serial.printf("Mode applied: %u (%s)\n", static_cast<unsigned>(_settings.mode), dosingModeLabel());
}

AIDoser::DosingMode AIDoser::dosingMode() const {
  return _settings.mode;
}

const char* AIDoser::dosingModeLabel() const {
  switch (_settings.mode) {
    case MODE_KALK_ONLY: return "Mode 1 • Kalk";
    case MODE_AFR_ONLY: return "Mode 2 • AFR (Pump 1)";
    case MODE_KALK_AFR_MG: return "Mode 3 • Kalk + AFR + Mg";
    case MODE_2PART_MG: return "Mode 4 • Alk + Calcium + Mg";
    case MODE_KALK_2PART_MG: return "Mode 5 • Kalk + 2-Part (Alk/Ca) + Mg";
    case MODE_KALK_CACL2_NAOH_MG: return "Mode 6 • Kalk + CaCl2 + NaOH + Mg";
    default: return "Mode 1 • Kalk";
  }
}

AIDoser::ModeCfg AIDoser::modeCfg() const {
  switch (_settings.mode) {
    case MODE_KALK_ONLY: return {"kalk", nullptr, nullptr, nullptr};
    case MODE_AFR_ONLY: return {"afr", nullptr, nullptr, nullptr};
    case MODE_KALK_AFR_MG: return {"kalk", "afr", "mg", nullptr};
    case MODE_2PART_MG: return {"alk", "ca", "mg", nullptr};
    case MODE_KALK_2PART_MG: return {"kalk", "alk", "ca", "mg"};
    case MODE_KALK_CACL2_NAOH_MG: return {"kalk", "cacl2", "naoh", "mg"};
    default: return {"kalk", nullptr, nullptr, nullptr};
  }
}

bool AIDoser::modeHasPump(int pumpIndex) const {
  ModeCfg cfg = modeCfg();
  switch (pumpIndex) {
    case 1: return cfg.keyP1 != nullptr;
    case 2: return cfg.keyP2 != nullptr;
    case 3: return cfg.keyP3 != nullptr;
    case 4: return cfg.keyP4 != nullptr;
    default: return false;
  }
}

AIDoser::DeviceSettings& AIDoser::settings() {
  return _settings;
}

const AIDoser::DeviceSettings& AIDoser::settings() const {
  return _settings;
}

void AIDoser::saveAllToPrefs() {
  saveModeToPrefs();
  saveDosingToPrefs();
  saveFlowToPrefs();
  saveBucketsToPrefs();
  saveScheduleToPrefs();
  saveTankToPrefs();
  saveRuntimeToPrefs();
  saveWifiToPrefs();
}

void AIDoser::loadAllFromPrefs() {
  initBucketPrefs();
  loadModeFromPrefs();
  loadDosingFromPrefs();
  loadFlowFromPrefs();
  loadBucketsFromPrefs();
  loadScheduleFromPrefs();
  loadTankFromPrefs();
  loadRuntimeFromPrefs();
  loadWifiFromPrefs();
}

void AIDoser::clearPendingBuckets(const char* why) {
  _settings.buckets = {};
  saveBucketsToPrefs();
  Serial.printf("Buckets cleared (%s)\n", why ? why : "");
}

void AIDoser::setDoseSchedule(bool enabled, int startHour, int endHour, int everyMin) {
  _settings.schedule.enabled = enabled;
  _settings.schedule.startHour = clampInt(startHour, 0, 23);
  _settings.schedule.endHour = clampInt(endHour, 0, 23);
  _settings.schedule.everyMin = clampInt(everyMin, 1, 240);
  saveScheduleToPrefs();
  rebuildScheduleSlots();
  _doseSlotsPrimed = false;
  primeDoseSlotsForToday();
  updatePumpSchedules();
}

void AIDoser::setTankVolumeL(float liters) {
  _settings.tankVolumeL = clampf(liters, 1.0f, 20000.0f);
  saveTankToPrefs();
}

void AIDoser::setMinDoseSec(float sec) {
  _settings.minDoseSec = clampf(sec, 0.1f, 60.0f);
  saveRuntimeToPrefs();
}

void AIDoser::setFlowMlPerMin(float kalk, float afr, float mg, float tbd) {
  _settings.flow.kalk = clampf(kalk, 1.0f, 5000.0f);
  _settings.flow.afr  = clampf(afr, 1.0f, 5000.0f);
  _settings.flow.mg   = clampf(mg, 1.0f, 5000.0f);
  _settings.flow.tbd  = clampf(tbd, 1.0f, 5000.0f);
  saveFlowToPrefs();
  updatePumpSchedules();
}

void AIDoser::setDosingMlPerDay(const DosingConfig& dosing) {
  _settings.dosing.ml_per_day_kalk  = clampf(dosing.ml_per_day_kalk, 0.0f, 10000.0f);
  _settings.dosing.ml_per_day_afr   = clampf(dosing.ml_per_day_afr, 0.0f, 10000.0f);
  _settings.dosing.ml_per_day_mg    = clampf(dosing.ml_per_day_mg, 0.0f, 10000.0f);
  _settings.dosing.ml_per_day_tbd   = clampf(dosing.ml_per_day_tbd, 0.0f, 10000.0f);
  _settings.dosing.ml_per_day_alk   = clampf(dosing.ml_per_day_alk, 0.0f, 10000.0f);
  _settings.dosing.ml_per_day_ca    = clampf(dosing.ml_per_day_ca, 0.0f, 10000.0f);
  _settings.dosing.ml_per_day_cacl2 = clampf(dosing.ml_per_day_cacl2, 0.0f, 10000.0f);
  _settings.dosing.ml_per_day_naoh  = clampf(dosing.ml_per_day_naoh, 0.0f, 10000.0f);
  saveDosingToPrefs();
  updatePumpSchedules();
}

void AIDoser::rebuildScheduleSlots() {
  if (!_settings.schedule.enabled) {
    _doseSlotsPerDay = 3;
    _doseHours[0] = 9; _doseMinutes[0] = 30;
    _doseHours[1] = 12; _doseMinutes[1] = 30;
    _doseHours[2] = 15; _doseMinutes[2] = 30;
    return;
  }

  const int startMin = clampInt(_settings.schedule.startHour, 0, 23) * 60;
  const int endMin = clampInt(_settings.schedule.endHour, 0, 23) * 60;
  const int everyMin = clampInt(_settings.schedule.everyMin, 1, 240);

  int windowLen = !scheduleWraps() ? (endMin - startMin) : ((24 * 60 - startMin) + endMin);
  if (windowLen <= 0) windowLen = 24 * 60;

  int slots = windowLen / everyMin;
  if (slots < 1) slots = 1;
  if (slots > MAX_DOSE_SLOTS) slots = MAX_DOSE_SLOTS;

  _doseSlotsPerDay = slots;
  for (int i = 0; i < _doseSlotsPerDay; ++i) {
    const int minuteOfDay = (startMin + i * everyMin) % (24 * 60);
    _doseHours[i] = minuteOfDay / 60;
    _doseMinutes[i] = minuteOfDay % 60;
  }
}

void AIDoser::primeDoseSlotsForToday() {
  tm t{};
  if (!getLocalTime(&t) || !isTimeValid(t)) {
    memset(_slotDone, 0, sizeof(_slotDone));
    return;
  }

  _lastDoseWindowDay = _settings.schedule.enabled ? windowStartYday(t) : t.tm_yday;
  memset(_slotDone, 0, sizeof(_slotDone));

  if (_settings.schedule.enabled) {
    const int idx = scheduleSlotIndex(t);
    if (idx >= 0) {
      for (int i = 0; i <= idx && i < _doseSlotsPerDay; ++i) {
        _slotDone[i] = true;
      }
    }
  } else {
    for (int i = 0; i < _doseSlotsPerDay; ++i) {
      const bool reached = (t.tm_hour > _doseHours[i]) ||
                           (t.tm_hour == _doseHours[i] && t.tm_min >= _doseMinutes[i]);
      _slotDone[i] = reached;
    }
  }

  _doseSlotsPrimed = true;
}

void AIDoser::updatePumpSchedules() {
  int activeSlots = _settings.schedule.enabled ? _doseSlotsPerDay : 3;
  if (activeSlots < 1) activeSlots = 1;

  _secPerDoseP1 = modeHasPump(1) ? ((planMlPerDayForPump(1) / max(0.001f, _settings.flow.kalk)) * 60.0f) / activeSlots : 0.0f;
  _secPerDoseP2 = modeHasPump(2) ? ((planMlPerDayForPump(2) / max(0.001f, _settings.flow.afr)) * 60.0f) / activeSlots : 0.0f;
  _secPerDoseP3 = modeHasPump(3) ? ((planMlPerDayForPump(3) / max(0.001f, _settings.flow.mg)) * 60.0f) / activeSlots : 0.0f;
  _secPerDoseP4 = modeHasPump(4) ? ((planMlPerDayForPump(4) / max(0.001f, _settings.flow.tbd)) * 60.0f) / activeSlots : 0.0f;

  Serial.printf("Schedules updated: P1=%.2fs P2=%.2fs P3=%.2fs P4=%.2fs (slots=%d)\n",
                _secPerDoseP1, _secPerDoseP2, _secPerDoseP3, _secPerDoseP4, activeSlots);
}

void AIDoser::addCurrentSlotToBuckets() {
  tm t{};
  if (!getLocalTime(&t) || !isTimeValid(t)) return;

  if (!_doseSlotsPrimed) primeDoseSlotsForToday();

  const int currentWindowDay = _settings.schedule.enabled ? windowStartYday(t) : t.tm_yday;
  if (currentWindowDay != _lastDoseWindowDay) {
    memset(_slotDone, 0, sizeof(_slotDone));
    _lastDoseWindowDay = currentWindowDay;
  }

  int slotIndex = -1;
  if (_settings.schedule.enabled) {
    slotIndex = scheduleSlotIndex(t);
  } else {
    for (int i = 0; i < _doseSlotsPerDay; ++i) {
      if (t.tm_hour == _doseHours[i] && t.tm_min == _doseMinutes[i]) {
        slotIndex = i;
        break;
      }
    }
  }

  if (slotIndex < 0 || slotIndex >= _doseSlotsPerDay) return;
  if (_slotDone[slotIndex]) return;

  float* b1 = bucketPtrForPump(1);
  float* b2 = bucketPtrForPump(2);
  float* b3 = bucketPtrForPump(3);
  float* b4 = bucketPtrForPump(4);

  if (b1) *b1 += planMlPerDayForPump(1) / _doseSlotsPerDay;
  if (b2) *b2 += planMlPerDayForPump(2) / _doseSlotsPerDay;
  if (b3) *b3 += planMlPerDayForPump(3) / _doseSlotsPerDay;
  if (b4) *b4 += planMlPerDayForPump(4) / _doseSlotsPerDay;

  _slotDone[slotIndex] = true;
  saveBucketsToPrefs();

  Serial.printf("Slot %d added to buckets: kalk=%.2f afr=%.2f mg=%.2f tbd=%.2f\n",
                slotIndex,
                _settings.buckets.kalk,
                _settings.buckets.afr,
                _settings.buckets.mg,
                _settings.buckets.tbd);
}

void AIDoser::processBucketDosing() {
  if (_settings.emergencyStop) return;

  constexpr float MAX_BURST_ML = 15.0f;
  constexpr float MIN_RUN_ML = 0.2f;

  for (int pump = 1; pump <= 4; ++pump) {
    float* bucket = bucketPtrForPump(pump);
    if (!bucket || *bucket < MIN_RUN_ML) continue;

    const float flow = getPumpFlowByIndex(pump);
    if (flow <= 0.0f) continue;

    const float doseNow = (*bucket > MAX_BURST_ML) ? MAX_BURST_ML : *bucket;
    const float sec = (doseNow / flow) * 60.0f;
    if (sec < _settings.minDoseSec) continue;

    const String pumpName = modeKeyForPump(pump);
    Serial.printf("BUCKET: Dosing %.2fml on pump %d (%s)\n", doseNow, pump, pumpName.c_str());
    if (doseAndLog(pump, pumpName.c_str(), doseNow, flow, "bucket")) {
      *bucket -= doseNow;
      if (*bucket < 0.0f) *bucket = 0.0f;
      saveBucketsToPrefs();
    }
  }
}

bool AIDoser::liveDoseMl(int pumpIndex, float ml, const char* source) {
  const float flow = getPumpFlowByIndex(pumpIndex);
  if (pumpToPin(pumpIndex) < 0 || flow <= 0.0f || ml <= 0.0f) return false;
  const String pumpName = modeKeyForPump(pumpIndex);
  return doseAndLog(pumpIndex, pumpName.c_str(), ml, flow, source ? source : "live");
}

bool AIDoser::calibratePumpSeconds(int pumpIndex, float sec, const char* source) {
  const int pin = pumpToPin(pumpIndex);
  if (pin < 0 || sec <= 0.0f) return false;
  if (runPumpSeconds(pin, sec)) {
    Serial.printf("CALIBRATE: pump=%d sec=%.2f source=%s\n", pumpIndex, sec, source ? source : "calibration");
    return true;
  }
  return false;
}

void AIDoser::configurePins() {
  pinMode(_settings.pins.kalk, OUTPUT);
  pinMode(_settings.pins.afr, OUTPUT);
  pinMode(_settings.pins.mg, OUTPUT);
  pinMode(_settings.pins.tbd, OUTPUT);

  digitalWrite(_settings.pins.kalk, LOW);
  digitalWrite(_settings.pins.afr, LOW);
  digitalWrite(_settings.pins.mg, LOW);
  digitalWrite(_settings.pins.tbd, LOW);
}

void AIDoser::handleConfigPortal() {
  static uint32_t lastRequestLogMs = 0;
  const uint32_t nowMs = millis();
  if (_server.client() && (nowMs - lastRequestLogMs >= 250)) {
    lastRequestLogMs = nowMs;
    Serial.println("handleConfigPortal: client connected");
  }
  _server.handleClient();
}

void AIDoser::ensureServerStarted() {
  if (!_routesRegistered) {
    registerRoutes();
    _routesRegistered = true;
  }
  _server.begin();
}

void AIDoser::registerRoutes() {
  _server.on("/", HTTP_GET, [this]() {
    _server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    _server.sendHeader("Pragma", "no-cache");
    _server.sendHeader("Expires", "0");
    _server.send_P(200, "text/html", kIndexHtml);
  });

  _server.on("/api/settings", HTTP_GET, [this]() {
    sendJson(200, buildSettingsJson());
  });

  _server.on("/api/status", HTTP_GET, [this]() {
    sendJson(200, buildStatusJson());
  });

  _server.on("/api/wifi", HTTP_POST, [this]() {
    Serial.println("=== /api/wifi HIT ===");
    Serial.print("HTTP Host: ");
    Serial.println(_server.hostHeader());
    Serial.print("ARGS: ");
    Serial.println(_server.args());
    for (uint8_t i = 0; i < _server.args(); ++i) {
      Serial.print("ARG[");
      Serial.print(i);
      Serial.print("] ");
      Serial.print(_server.argName(i));
      Serial.print("='");
      Serial.print(_server.arg(i));
      Serial.println("'");
    }

    String ssid = _server.arg("ssid");
    String password = _server.arg("password");

    Serial.print("INPUT: ssid='");
    Serial.print(ssid);
    Serial.print("' pass_len=");
    Serial.println((unsigned)password.length());

    if (ssid.length() == 0) {
      Serial.println("SSID EMPTY - rejecting");
      sendJson(400, buildApiResponse(false, "Wi-Fi SSID required"));
      return;
    }

    saveWifiCredentials(ssid, password);

    sendJson(200, buildApiResponse(true, "Saved. Rebooting..."));

    delay(1000);
    ESP.restart();
  });

  _server.on("/api/reset-wifi", HTTP_POST, [this]() {
    Preferences p;
    if (p.begin("wifi", false)) {
      p.clear();
      p.end();
    }
    sendJson(200, buildApiResponse(true, "Saved Wi-Fi cleared. Device is rebooting to setup hotspot..."));
    delay(500);
    ESP.restart();
  });

  _server.on("/api/mode", HTTP_POST, [this]() {
    JsonDocument doc;
    if (!parseJsonBody(doc)) return;
    setDosingMode(static_cast<DosingMode>(clampInt(doc["mode"] | 1, 1, 6)), "api mode change");
    sendJson(200, buildApiResponse(true, "Mode saved"));
  });

  _server.on("/api/schedule", HTTP_POST, [this]() {
    JsonDocument doc;
    if (!parseJsonBody(doc)) return;
    setDoseSchedule(doc["enabled"] | false, doc["startHour"] | 0, doc["endHour"] | 0, doc["everyMin"] | 60);
    JsonDocument resp;
    resp["ok"] = true;
    resp["message"] = "Schedule saved";
    JsonObject schedule = resp["schedule"].to<JsonObject>();
    schedule["enabled"] = _settings.schedule.enabled;
    schedule["startHour"] = _settings.schedule.startHour;
    schedule["endHour"] = _settings.schedule.endHour;
    schedule["everyMin"] = _settings.schedule.everyMin;
    String out;
    serializeJson(resp, out);
    sendJson(200, out);
  });

  _server.on("/api/dosing", HTTP_POST, [this]() {
    JsonDocument doc;
    if (!parseJsonBody(doc)) return;
    DosingConfig d = _settings.dosing;
    d.ml_per_day_kalk  = doc["kalk"]  | d.ml_per_day_kalk;
    d.ml_per_day_afr   = doc["afr"]   | d.ml_per_day_afr;
    d.ml_per_day_mg    = doc["mg"]    | d.ml_per_day_mg;
    d.ml_per_day_tbd   = doc["tbd"]   | d.ml_per_day_tbd;
    d.ml_per_day_alk   = doc["alk"]   | d.ml_per_day_alk;
    d.ml_per_day_ca    = doc["ca"]    | d.ml_per_day_ca;
    d.ml_per_day_cacl2 = doc["cacl2"] | d.ml_per_day_cacl2;
    d.ml_per_day_naoh  = doc["naoh"]  | d.ml_per_day_naoh;
    setDosingMlPerDay(d);
    sendJson(200, buildApiResponse(true, "Dosing saved"));
  });

  _server.on("/api/flow", HTTP_POST, [this]() {
    JsonDocument doc;
    if (!parseJsonBody(doc)) return;
    setFlowMlPerMin(doc["kalk"] | _settings.flow.kalk,
                    doc["afr"]  | _settings.flow.afr,
                    doc["mg"]   | _settings.flow.mg,
                    doc["tbd"]  | _settings.flow.tbd);
    sendJson(200, buildApiResponse(true, "Flow saved"));
  });

  _server.on("/api/runtime", HTTP_POST, [this]() {
    JsonDocument doc;
    if (!parseJsonBody(doc)) return;

    const float requestedTank = doc["tankVolumeL"].isNull() ? _settings.tankVolumeL : static_cast<float>(doc["tankVolumeL"].as<double>());
    const float requestedMinSec = doc["minDoseSec"].isNull() ? _settings.minDoseSec : static_cast<float>(doc["minDoseSec"].as<double>());

    Serial.printf("/api/runtime requested: tankVolumeL=%.3f minDoseSec=%.3f\n", requestedTank, requestedMinSec);
    setTankVolumeL(requestedTank);
    setMinDoseSec(requestedMinSec);
    Serial.printf("/api/runtime applied: tankVolumeL=%.3f minDoseSec=%.3f\n", _settings.tankVolumeL, _settings.minDoseSec);

    JsonDocument resp;
    resp["ok"] = true;
    resp["message"] = "Runtime saved";
    resp["tankVolumeL"] = _settings.tankVolumeL;
    resp["minDoseSec"] = _settings.minDoseSec;
    String out;
    serializeJson(resp, out);
    sendJson(200, out);
  });

  _server.on("/api/emergency-stop", HTTP_POST, [this]() {
    JsonDocument doc;
    if (!parseJsonBody(doc)) return;
    setEmergencyStop(doc["enabled"] | false);
    sendJson(200, buildApiResponse(true, _settings.emergencyStop ? "Emergency stop enabled" : "Emergency stop cleared"));
  });

  _server.on("/api/live-dose", HTTP_POST, [this]() {
    JsonDocument doc;
    if (!parseJsonBody(doc)) return;
    if (!liveDoseMl(doc["pump"] | 1, doc["ml"] | 0.0f, "api-live-dose")) {
      sendJson(400, buildApiResponse(false, "Live dose failed"));
      return;
    }
    sendJson(200, buildApiResponse(true, "Live dose complete"));
  });

  _server.on("/api/calibrate", HTTP_POST, [this]() {
    JsonDocument doc;
    if (!parseJsonBody(doc)) return;
    if (!calibratePumpSeconds(doc["pump"] | 1, doc["durationSec"] | 0.0f, "api-calibrate")) {
      sendJson(400, buildApiResponse(false, "Calibration failed"));
      return;
    }
    sendJson(200, buildApiResponse(true, "Calibration complete"));
  });

  _server.on("/api/reset-buckets", HTTP_POST, [this]() {
    clearPendingBuckets("api reset");
    sendJson(200, buildApiResponse(true, "Buckets reset"));
  });

_server.onNotFound([this]() {
  Serial.print("404 NOT FOUND: method=");
  Serial.print((_server.method() == HTTP_GET) ? "GET" :
               (_server.method() == HTTP_POST) ? "POST" : "OTHER");
  Serial.print(" uri=");
  Serial.println(_server.uri());
  Serial.print("404 host=");
  Serial.println(_server.hostHeader());
  Serial.print("404 args=");
  Serial.println(_server.args());
  if (_server.hasArg("plain")) {
    Serial.print("404 plain len=");
    Serial.println(_server.arg("plain").length());
  }

  sendJson(404, buildApiResponse(false, "Not found"));
});
}

String AIDoser::buildStatusJson() const {
  JsonDocument doc;
  doc["ok"] = true;
  doc["deviceName"] = _deviceName;
  doc["mode"] = static_cast<int>(_settings.mode);
  doc["modeLabel"] = dosingModeLabel();
  doc["modeSummary"] = modeSummaryText();
  doc["networkMode"] = (_configPortalActive || WiFi.status() != WL_CONNECTED) ? "AP" : "STA";
  doc["activeSsid"] = activeSsidString();
  doc["apSsid"] = _deviceName;
  doc["ip"] = localIpString();
  doc["lanUrl"] = lanUrl();
  doc["mdnsUrl"] = mdnsUrl();
  doc["emergencyStop"] = _settings.emergencyStop;
  doc["doseSlotsPerDay"] = _doseSlotsPerDay;

  JsonObject wifi = doc["wifi"].to<JsonObject>();
  wifi["configured"] = _wifi.configured;
  wifi["ssid"] = _wifi.ssid;
  wifi["hasPassword"] = _wifi.password.length() > 0;

  JsonObject buckets = doc["buckets"].to<JsonObject>();
  buckets["kalk"] = _settings.buckets.kalk;
  buckets["afr"] = _settings.buckets.afr;
  buckets["mg"] = _settings.buckets.mg;
  buckets["tbd"] = _settings.buckets.tbd;

  JsonObject perDoseSec = doc["perDoseSec"].to<JsonObject>();
  perDoseSec["pump1"] = _secPerDoseP1;
  perDoseSec["pump2"] = _secPerDoseP2;
  perDoseSec["pump3"] = _secPerDoseP3;
  perDoseSec["pump4"] = _secPerDoseP4;

  JsonObject pumpMap = doc["modePumpMap"].to<JsonObject>();
  pumpMap["pump1"] = modeKeyForPump(1);
  pumpMap["pump2"] = modeKeyForPump(2);
  pumpMap["pump3"] = modeKeyForPump(3);
  pumpMap["pump4"] = modeKeyForPump(4);

  JsonObject settings = doc["settings"].to<JsonObject>();
  settings["mode"] = static_cast<int>(_settings.mode);
  settings["tankVolumeL"] = _settings.tankVolumeL;
  settings["minDoseSec"] = _settings.minDoseSec;

  JsonObject schedule = settings["schedule"].to<JsonObject>();
  schedule["enabled"] = _settings.schedule.enabled;
  schedule["startHour"] = _settings.schedule.startHour;
  schedule["endHour"] = _settings.schedule.endHour;
  schedule["everyMin"] = _settings.schedule.everyMin;

  JsonObject dosing = settings["dosing"].to<JsonObject>();
  dosing["kalk"] = _settings.dosing.ml_per_day_kalk;
  dosing["afr"] = _settings.dosing.ml_per_day_afr;
  dosing["mg"] = _settings.dosing.ml_per_day_mg;
  dosing["tbd"] = _settings.dosing.ml_per_day_tbd;
  dosing["alk"] = _settings.dosing.ml_per_day_alk;
  dosing["ca"] = _settings.dosing.ml_per_day_ca;
  dosing["cacl2"] = _settings.dosing.ml_per_day_cacl2;
  dosing["naoh"] = _settings.dosing.ml_per_day_naoh;

  JsonObject flow = settings["flow"].to<JsonObject>();
  flow["kalk"] = _settings.flow.kalk;
  flow["afr"] = _settings.flow.afr;
  flow["mg"] = _settings.flow.mg;
  flow["tbd"] = _settings.flow.tbd;

  String out;
  serializeJson(doc, out);
  return out;
}

String AIDoser::buildSettingsJson() const {
  JsonDocument doc;
  doc["mode"] = static_cast<int>(_settings.mode);
  doc["modeLabel"] = dosingModeLabel();
  doc["tankVolumeL"] = _settings.tankVolumeL;
  doc["minDoseSec"] = _settings.minDoseSec;

  JsonObject schedule = doc["schedule"].to<JsonObject>();
  schedule["enabled"] = _settings.schedule.enabled;
  schedule["startHour"] = _settings.schedule.startHour;
  schedule["endHour"] = _settings.schedule.endHour;
  schedule["everyMin"] = _settings.schedule.everyMin;

  JsonObject dosing = doc["dosing"].to<JsonObject>();
  dosing["kalk"] = _settings.dosing.ml_per_day_kalk;
  dosing["afr"] = _settings.dosing.ml_per_day_afr;
  dosing["mg"] = _settings.dosing.ml_per_day_mg;
  dosing["tbd"] = _settings.dosing.ml_per_day_tbd;
  dosing["alk"] = _settings.dosing.ml_per_day_alk;
  dosing["ca"] = _settings.dosing.ml_per_day_ca;
  dosing["cacl2"] = _settings.dosing.ml_per_day_cacl2;
  dosing["naoh"] = _settings.dosing.ml_per_day_naoh;

  JsonObject flow = doc["flow"].to<JsonObject>();
  flow["kalk"] = _settings.flow.kalk;
  flow["afr"] = _settings.flow.afr;
  flow["mg"] = _settings.flow.mg;
  flow["tbd"] = _settings.flow.tbd;

  String out;
  serializeJson(doc, out);
  return out;
}

String AIDoser::buildApiResponse(bool ok, const String& message) const {
  JsonDocument doc;
  doc["ok"] = ok;
  doc["message"] = message;
  String out;
  serializeJson(doc, out);
  return out;
}

String AIDoser::modeKeyForPump(int pumpIndex) const {
  ModeCfg cfg = modeCfg();
  const char* key = nullptr;
  switch (pumpIndex) {
    case 1: key = cfg.keyP1; break;
    case 2: key = cfg.keyP2; break;
    case 3: key = cfg.keyP3; break;
    case 4: key = cfg.keyP4; break;
  }
  return key ? String(key) : String("unused");
}

String AIDoser::modeSummaryText() const {
  return String("P1=") + modeKeyForPump(1) + ", P2=" + modeKeyForPump(2) + ", P3=" + modeKeyForPump(3) + ", P4=" + modeKeyForPump(4);
}

bool AIDoser::beginMdns() {
  if (WiFi.status() != WL_CONNECTED) return false;
  MDNS.end();
  return MDNS.begin(_mdnsHost.c_str());
}

String AIDoser::mdnsUrl() const {
  if (WiFi.status() != WL_CONNECTED) return String("");
  return String("http://") + _mdnsHost + ".local/";
}

String AIDoser::lanUrl() const {
  if (WiFi.status() != WL_CONNECTED) return String("");
  return String("http://") + WiFi.localIP().toString() + "/";
}

String AIDoser::localIpString() const {
  if (WiFi.status() == WL_CONNECTED) return WiFi.localIP().toString();
  return WiFi.softAPIP().toString();
}

String AIDoser::activeSsidString() const {
  if (WiFi.status() == WL_CONNECTED) return WiFi.SSID();
  return _deviceName;
}

bool AIDoser::parseJsonBody(JsonDocument& doc) {
  const String raw = _server.arg("plain");
  if (raw.length() == 0) {
    sendJson(400, buildApiResponse(false, "Invalid JSON: empty body"));
    return false;
  }
  DeserializationError err = deserializeJson(doc, raw);
  if (err) {
    sendJson(400, buildApiResponse(false, String("Invalid JSON: ") + err.c_str()));
    return false;
  }
  return true;
}

void AIDoser::sendJson(int code, const String& body) {
  _server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
  _server.sendHeader("Pragma", "no-cache");
  _server.sendHeader("Expires", "0");
  _server.send(code, "application/json", body);
}

float AIDoser::clampf(float v, float lo, float hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

int AIDoser::clampInt(int v, int lo, int hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

bool AIDoser::isTimeValid(const tm& t) {
  return t.tm_year >= 123;
}

int AIDoser::nowSeconds() const {
  const time_t nowSec = time(nullptr);
  if (nowSec > 1700000000) return static_cast<int>(nowSec);
  return millis() / 1000;
}

int AIDoser::pumpToPin(int pumpIndex) const {
  switch (pumpIndex) {
    case 1: return _settings.pins.kalk;
    case 2: return _settings.pins.afr;
    case 3: return _settings.pins.mg;
    case 4: return _settings.pins.tbd;
    default: return -1;
  }
}

float AIDoser::getPumpFlowByIndex(int pumpIndex) const {
  switch (pumpIndex) {
    case 1: return _settings.flow.kalk;
    case 2: return _settings.flow.afr;
    case 3: return _settings.flow.mg;
    case 4: return _settings.flow.tbd;
    default: return 0.0f;
  }
}

float* AIDoser::bucketPtrForPump(int pumpIndex) {
  switch (pumpIndex) {
    case 1: return &_settings.buckets.kalk;
    case 2: return &_settings.buckets.afr;
    case 3: return &_settings.buckets.mg;
    case 4: return &_settings.buckets.tbd;
    default: return nullptr;
  }
}

float AIDoser::mlPerDayForKey(const char* key) const {
  if (!key) return 0.0f;
  if (strcmp(key, "kalk") == 0) return _settings.dosing.ml_per_day_kalk;
  if (strcmp(key, "afr") == 0) return _settings.dosing.ml_per_day_afr;
  if (strcmp(key, "mg") == 0) return _settings.dosing.ml_per_day_mg;
  if (strcmp(key, "tbd") == 0) return _settings.dosing.ml_per_day_tbd;
  if (strcmp(key, "alk") == 0) return _settings.dosing.ml_per_day_alk;
  if (strcmp(key, "ca") == 0) return _settings.dosing.ml_per_day_ca;
  if (strcmp(key, "cacl2") == 0) return _settings.dosing.ml_per_day_cacl2;
  if (strcmp(key, "naoh") == 0) return _settings.dosing.ml_per_day_naoh;
  return 0.0f;
}

float AIDoser::planMlPerDayForPump(int pumpIndex) const {
  ModeCfg cfg = modeCfg();
  switch (pumpIndex) {
    case 1: return mlPerDayForKey(cfg.keyP1);
    case 2: return mlPerDayForKey(cfg.keyP2);
    case 3: return mlPerDayForKey(cfg.keyP3);
    case 4: return mlPerDayForKey(cfg.keyP4);
    default: return 0.0f;
  }
}

float AIDoser::secPerDoseForPump(int pumpIndex) const {
  switch (pumpIndex) {
    case 1: return _secPerDoseP1;
    case 2: return _secPerDoseP2;
    case 3: return _secPerDoseP3;
    case 4: return _secPerDoseP4;
    default: return 0.0f;
  }
}

bool AIDoser::runPumpSeconds(int pin, float durationSec) {
  if (_settings.emergencyStop || pin < 0 || durationSec <= 0.0f) return false;

  Serial.printf("Pump pin %d ON for %.2f sec\n", pin, durationSec);
  digitalWrite(pin, HIGH);
  delay(static_cast<uint32_t>(durationSec * 1000.0f));
  digitalWrite(pin, LOW);
  Serial.printf("Pump pin %d OFF\n", pin);
  return true;
}

bool AIDoser::doseAndLog(int pumpIndex, const char* pumpName, float ml, float flowMlPerMin, const char* source) {
  const float sec = (ml / flowMlPerMin) * 60.0f;
  if (!runPumpSeconds(pumpToPin(pumpIndex), sec)) return false;

  Serial.printf("DOSE: pump=%d name=%s ml=%.2f sec=%.2f source=%s\n",
                pumpIndex,
                pumpName ? pumpName : "pump",
                ml,
                sec,
                source ? source : "unknown");
  return true;
}

bool AIDoser::scheduleWraps() const {
  return _settings.schedule.endHour <= _settings.schedule.startHour;
}

int AIDoser::scheduleSlotIndex(const tm& t) const {
  const int nowMin = t.tm_hour * 60 + t.tm_min;
  const int startMin = _settings.schedule.startHour * 60;
  const int endMin = _settings.schedule.endHour * 60;
  const int everyMin = clampInt(_settings.schedule.everyMin, 1, 240);

  int windowLen = 0;
  int offset = 0;

  if (!scheduleWraps()) {
    if (nowMin < startMin || nowMin >= endMin) return -1;
    windowLen = endMin - startMin;
    offset = nowMin - startMin;
  } else {
    windowLen = (24 * 60 - startMin) + endMin;
    if (nowMin >= startMin) offset = nowMin - startMin;
    else if (nowMin < endMin) offset = (24 * 60 - startMin) + nowMin;
    else return -1;
  }

  if (windowLen <= 0) return -1;
  int slots = windowLen / everyMin;
  if (slots <= 0) return -1;

  int idx = offset / everyMin;
  if (idx < 0) idx = 0;
  if (idx >= slots) idx = slots - 1;
  return idx;
}

int AIDoser::windowStartYday(const tm& t) const {
  if (!scheduleWraps()) return t.tm_yday;
  if (t.tm_hour < _settings.schedule.endHour) return t.tm_yday - 1;
  return t.tm_yday;
}

void AIDoser::saveModeToPrefs() {
  Preferences p;
  if (!p.begin("dosingMode", false)) return;
  p.putUChar("m", static_cast<uint8_t>(_settings.mode));
  p.end();
}

void AIDoser::loadModeFromPrefs() {
  Preferences p;
  if (!p.begin("dosingMode", true)) return;
  const uint8_t v = p.getUChar("m", static_cast<uint8_t>(_settings.mode));
  p.end();
  _settings.mode = static_cast<DosingMode>(clampInt(v, MODE_KALK_ONLY, MODE_KALK_CACL2_NAOH_MG));
}

void AIDoser::saveDosingToPrefs() {
  Preferences p;
  if (!p.begin("dosing", false)) return;
  p.putFloat("kalk", _settings.dosing.ml_per_day_kalk);
  p.putFloat("afr", _settings.dosing.ml_per_day_afr);
  p.putFloat("mg", _settings.dosing.ml_per_day_mg);
  p.putFloat("tbd", _settings.dosing.ml_per_day_tbd);
  p.putFloat("alk", _settings.dosing.ml_per_day_alk);
  p.putFloat("ca", _settings.dosing.ml_per_day_ca);
  p.putFloat("cacl2", _settings.dosing.ml_per_day_cacl2);
  p.putFloat("naoh", _settings.dosing.ml_per_day_naoh);
  p.end();
}

void AIDoser::loadDosingFromPrefs() {
  Preferences p;
  if (!p.begin("dosing", true)) return;
  _settings.dosing.ml_per_day_kalk  = p.getFloat("kalk", _settings.dosing.ml_per_day_kalk);
  _settings.dosing.ml_per_day_afr   = p.getFloat("afr", _settings.dosing.ml_per_day_afr);
  _settings.dosing.ml_per_day_mg    = p.getFloat("mg", _settings.dosing.ml_per_day_mg);
  _settings.dosing.ml_per_day_tbd   = p.getFloat("tbd", _settings.dosing.ml_per_day_tbd);
  _settings.dosing.ml_per_day_alk   = p.getFloat("alk", _settings.dosing.ml_per_day_alk);
  _settings.dosing.ml_per_day_ca    = p.getFloat("ca", _settings.dosing.ml_per_day_ca);
  _settings.dosing.ml_per_day_cacl2 = p.getFloat("cacl2", _settings.dosing.ml_per_day_cacl2);
  _settings.dosing.ml_per_day_naoh  = p.getFloat("naoh", _settings.dosing.ml_per_day_naoh);
  p.end();
}

void AIDoser::saveFlowToPrefs() {
  Preferences p;
  if (!p.begin("flow", false)) return;
  p.putFloat("fk", _settings.flow.kalk);
  p.putFloat("fa", _settings.flow.afr);
  p.putFloat("fm", _settings.flow.mg);
  p.putFloat("fx", _settings.flow.tbd);
  p.end();
}

void AIDoser::loadFlowFromPrefs() {
  Preferences p;
  if (!p.begin("flow", true)) return;
  _settings.flow.kalk = p.getFloat("fk", _settings.flow.kalk);
  _settings.flow.afr  = p.getFloat("fa", _settings.flow.afr);
  _settings.flow.mg   = p.getFloat("fm", _settings.flow.mg);
  _settings.flow.tbd  = p.getFloat("fx", _settings.flow.tbd);
  p.end();
}

void AIDoser::saveBucketsToPrefs() {
  Preferences p;
  if (!p.begin("doser-buckets", false)) return;
  p.putFloat("p_kalk", _settings.buckets.kalk);
  p.putFloat("p_afr", _settings.buckets.afr);
  p.putFloat("p_mg", _settings.buckets.mg);
  p.putFloat("p_tbd", _settings.buckets.tbd);
  p.end();
}

void AIDoser::loadBucketsFromPrefs() {
  Preferences p;
  if (!p.begin("doser-buckets", true)) return;
  _settings.buckets.kalk = p.getFloat("p_kalk", 0.0f);
  _settings.buckets.afr  = p.getFloat("p_afr", 0.0f);
  _settings.buckets.mg   = p.getFloat("p_mg", 0.0f);
  _settings.buckets.tbd  = p.getFloat("p_tbd", 0.0f);
  p.end();
}

void AIDoser::initBucketPrefs() {
  Preferences p;
  if (!p.begin("doser-buckets", false)) return;
  if (!p.isKey("p_kalk")) p.putFloat("p_kalk", 0.0f);
  if (!p.isKey("p_afr")) p.putFloat("p_afr", 0.0f);
  if (!p.isKey("p_mg")) p.putFloat("p_mg", 0.0f);
  if (!p.isKey("p_tbd")) p.putFloat("p_tbd", 0.0f);
  p.end();
}

void AIDoser::saveScheduleToPrefs() {
  Preferences p;
  if (!p.begin("dose-sched", false)) return;
  p.putBool("en", _settings.schedule.enabled);
  p.putInt("st", _settings.schedule.startHour);
  p.putInt("end", _settings.schedule.endHour);
  p.putInt("ev", _settings.schedule.everyMin);
  p.end();
}

void AIDoser::loadScheduleFromPrefs() {
  Preferences p;
  if (!p.begin("dose-sched", true)) return;
  _settings.schedule.enabled = p.getBool("en", _settings.schedule.enabled);
  _settings.schedule.startHour = p.getInt("st", _settings.schedule.startHour);
  _settings.schedule.endHour = p.getInt("end", _settings.schedule.endHour);
  _settings.schedule.everyMin = p.getInt("ev", _settings.schedule.everyMin);
  p.end();
}

void AIDoser::saveTankToPrefs() {
  Preferences p;
  if (!p.begin("tank", false)) return;
  p.putFloat("liters", _settings.tankVolumeL);
  p.end();
}

void AIDoser::loadTankFromPrefs() {
  Preferences p;
  if (!p.begin("tank", true)) return;
  _settings.tankVolumeL = p.getFloat("liters", _settings.tankVolumeL);
  p.end();
}

void AIDoser::saveRuntimeToPrefs() {
  Preferences p;
  if (!p.begin("runtime", false)) return;
  p.putBool("estop", _settings.emergencyStop);
  p.putFloat("minsec", _settings.minDoseSec);
  p.end();
}

void AIDoser::loadRuntimeFromPrefs() {
  Preferences p;
  if (!p.begin("runtime", true)) return;
  _settings.emergencyStop = p.getBool("estop", _settings.emergencyStop);
  _settings.minDoseSec = p.getFloat("minsec", _settings.minDoseSec);
  p.end();
}

void AIDoser::saveWifiToPrefs() {
  Serial.println("=== saveWifiToPrefs ===");

  Preferences p;
  if (!p.begin("wifi", false)) {
    Serial.println("NVS BEGIN FAILED");
    return;
  }

  p.putString("ssid", _wifi.ssid);
  p.putString("pass", _wifi.password);
  p.putBool("cfg", _wifi.configured);

  Serial.println("WRITE COMPLETE");

  p.end();
}

void AIDoser::loadWifiFromPrefs() {
  Serial.println("=== loadWifiFromPrefs ===");

  Preferences p;
  if (!p.begin("wifi", true)) {
    Serial.println("LOAD BEGIN FAILED");
    _wifi.ssid = "";
    _wifi.password = "";
    _wifi.configured = false;
    return;
  }

  _wifi.ssid = p.getString("ssid", "");
  _wifi.password = p.getString("pass", "");
  _wifi.configured = p.getBool("cfg", false) && _wifi.ssid.length() > 0;

  Serial.print("LOADED: ssid='");
  Serial.print(_wifi.ssid);
  Serial.print("' pass_len=");
  Serial.print((unsigned)_wifi.password.length());
  Serial.print(" cfg=");
  Serial.println(_wifi.configured ? "true" : "false");

  p.end();
}
