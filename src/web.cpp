#include "web.h"
#include "storage.h"
#include "controller.h"
#include <LittleFS.h>
#include <ArduinoJson.h>   
#include <cmath>          
#include <ESP8266WebServer.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="ru"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Vent control</title>
<style>
:root{font-family:system-ui,Arial;background:#f7f7f8;color:#111}
body{margin:0;padding:12px;box-sizing:border-box}
.container{max-width:720px;margin:auto}
.header{display:flex;justify-content:space-between;align-items:center}
.h1{font-size:1.1rem}
.card{background:#fff;padding:12px;margin-top:12px;border-radius:10px;box-shadow:0 1px 3px rgba(0,0,0,0.08)}
.row{display:flex;gap:8px;flex-wrap:wrap}
.field{flex:1 1 150px;min-width:120px}
.button{padding:10px;border-radius:8px;border:none;background:#0a84ff;color:white;font-weight:600}
.small{font-size:0.85rem;color:#666}
.switch{display:inline-block;padding:8px;border-radius:8px;background:#eee}
.select, input {width:100%;padding:8px;border-radius:6px;border:1px solid #ddd}
label{display:block;font-size:0.85rem;margin:6px 0}
.footer{font-size:0.8rem;color:#888;margin-top:10px}
.status-pill{display:inline-block;padding:6px 10px;border-radius:999px;background:#eee;margin-left:8px}
</style>
</head><body>
<div class="container">
  <div class="header">
    <div class="h1">Вентиляция — настройки</div>
    <div><span id="relay" class="status-pill">…</span></div>
  </div>

  <div class="card">
    <label>Режим</label>
    <select id="mode" class="select">
      <option value="0">Manual</option>
      <option value="1">Schedule</option>
      <option value="2">Sun</option>
      <option value="3">Humidity</option>
    </select>
    <div style="margin-top:8px" class="small">Текущее состояние: <span id="hum">—</span></div>
  </div>

  <form id="cfgForm">
    <div class="card">
      <label>Device name<input id="deviceName" name="deviceName" class="select"></label>
      <label>Relay active low<select id="relayActiveLow" name="relayActiveLow" class="select"><option value="1">LOW</option><option value="0">HIGH</option></select></label>
      <fieldset style="border:none;padding:0;margin:0">
        <legend class="small">Manual</legend>
        <label>Turn on now<select id="manualOn" name="manualOn" class="select"><option value="1">Yes</option><option value="0">No</option></select></label>
      </fieldset>
    </div>

    <div class="card">
      <legend class="small">Schedule</legend>
      <div class="row">
        <div class="field"><label>ON hour<input type="number" id="onH" name="onH" class="select" min=0 max=23></label></div>
        <div class="field"><label>ON min<input type="number" id="onM" name="onM" class="select" min=0 max=59></label></div>
        <div class="field"><label>OFF hour<input type="number" id="offH" name="offH" class="select" min=0 max=23></label></div>
        <div class="field"><label>OFF min<input type="number" id="offM" name="offM" class="select" min=0 max=59></label></div>
      </div>
    </div>

    <div class="card">
      <legend class="small">Sun</legend>
      <div class="row">
        <div class="field"><label>Latitude<input step="0.0001" id="lat" name="lat" class="select"></label></div>
        <div class="field"><label>Longitude<input step="0.0001" id="lon" name="lon" class="select"></label></div>
        <div class="field"><label>TZ offset (min)<input type="number" id="tz" name="tz" class="select"></label></div>
      </div>
      <div class="row" style="margin-top:6px">
        <div class="field"><label>On offset (min)<input type="number" id="sunOnOffs" name="sunOnOffs" class="select"></label></div>
        <div class="field"><label>Off offset (min)<input type="number" id="sunOffOffs" name="sunOffOffs" class="select"></label></div>
      </div>
    </div>

    <div class="card">
      <legend class="small">Humidity</legend>
      <div class="row">
        <div class="field"><label>Turn ON ≥ (%)<input type="number" step="0.1" id="hOn" name="hOn" class="select"></label></div>
        <div class="field"><label>Turn OFF ≤ (%)<input type="number" step="0.1" id="hOff" name="hOff" class="select"></label></div>
      </div>
      <div class="row" style="margin-top:6px">
        <div class="field"><label>Min ON, min<input type="number" id="minOnMin" name="minOnMin" class="select"></label></div>
        <div class="field"><label>Min OFF, min<input type="number" id="minOffMin" name="minOffMin" class="select"></label></div>
      </div>
    </div>

    <div style="display:flex;gap:8px;margin-top:8px">
      <button type="button" id="saveBtn" class="button">Сохранить</button>
      <button type="button" id="rebootBtn" class="button" style="background:#ff3b30">Перезагрузить</button>
    </div>
  </form>

  <div class="footer">Страница мобильная, оптимизирована для телефона.</div>
</div>

<script>
async function apiGET(path){ let r=await fetch(path); return r.json(); }
async function apiPOST(path, body){
  let opts={method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)};
  let r=await fetch(path,opts); return r.json();
}

async function load(){
  let s = await apiGET('/status');
  document.getElementById('relay').textContent = s.relayOn ? 'ВКЛ' : 'ВЫКЛ';
  document.getElementById('hum').textContent = (s.humidity===null? '—' : s.humidity.toFixed(1)+'%') + ' · ' + ['MANUAL','SCHEDULE','SUN','HUMIDITY'][s.cfg.mode];

  // fill form fields
  const c = s.cfg;
  document.getElementById('deviceName').value = c.deviceName;
  document.getElementById('relayActiveLow').value = c.relayActiveLow?1:0;
  document.getElementById('mode').value = c.mode;
  document.getElementById('manualOn').value = c.manualOn?1:0;
  document.getElementById('onH').value = c.onH;
  document.getElementById('onM').value = c.onM;
  document.getElementById('offH').value = c.offH;
  document.getElementById('offM').value = c.offM;
  document.getElementById('lat').value = c.lat;
  document.getElementById('lon').value = c.lon;
  document.getElementById('tz').value = c.tz;
  document.getElementById('sunOnOffs').value = c.sunOnOffs;
  document.getElementById('sunOffOffs').value = c.sunOffOffs;
  document.getElementById('hOn').value = c.hOn;
  document.getElementById('hOff').value = c.hOff;
  document.getElementById('minOnMin').value = c.minOnMin;
  document.getElementById('minOffMin').value = c.minOffMin;
}

document.getElementById('saveBtn').addEventListener('click', async ()=>{
  const body = {
    deviceName: document.getElementById('deviceName').value,
    relayActiveLow: document.getElementById('relayActiveLow').value,
    mode: parseInt(document.getElementById('mode').value),
    manualOn: document.getElementById('manualOn').value,
    onH: parseInt(document.getElementById('onH').value),
    onM: parseInt(document.getElementById('onM').value),
    offH: parseInt(document.getElementById('offH').value),
    offM: parseInt(document.getElementById('offM').value),
    lat: parseFloat(document.getElementById('lat').value),
    lon: parseFloat(document.getElementById('lon').value),
    tz: parseInt(document.getElementById('tz').value),
    sunOnOffs: parseInt(document.getElementById('sunOnOffs').value),
    sunOffOffs: parseInt(document.getElementById('sunOffOffs').value),
    hOn: parseFloat(document.getElementById('hOn').value),
    hOff: parseFloat(document.getElementById('hOff').value),
    minOnMin: parseInt(document.getElementById('minOnMin').value),
    minOffMin: parseInt(document.getElementById('minOffMin').value)
  };
  await apiPOST('/save', body);
  setTimeout(load, 500);
});

document.getElementById('rebootBtn').addEventListener('click', async ()=>{
  await fetch('/reboot');
  alert('Rebooting...');
});

setInterval(load, 5000);
load();
</script>
</body></html>
)rawliteral";

static ESP8266WebServer *srv = nullptr;
static Config *cfgPtr = nullptr;

void handleIndex(){
  if(srv) srv->send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleStatus(){
  StaticJsonDocument<1024> doc;
  doc["relayOn"] = controller_relayState();
  float h = controller_lastHumidity();
  if(std::isnan(h)) doc["humidity"] = nullptr;
  else doc["humidity"] = h;

  JsonObject c = doc.createNestedObject("cfg");
  c["deviceName"] = cfgPtr->deviceName;
  c["mode"] = (int)cfgPtr->mode;
  c["manualOn"] = cfgPtr->manualOn;
  c["onH"] = cfgPtr->schedOnHour;
  c["onM"] = cfgPtr->schedOnMin;
  c["offH"] = cfgPtr->schedOffHour;
  c["offM"] = cfgPtr->schedOffMin;
  c["lat"] = cfgPtr->latitude;
  c["lon"] = cfgPtr->longitude;
  c["tz"] = cfgPtr->tzOffsetMin;
  c["sunOnOffs"] = cfgPtr->sunOnOffsetMin;
  c["sunOffOffs"] = cfgPtr->sunOffOffsetMin;
  c["hOn"] = cfgPtr->humidityOn;
  c["hOff"]= cfgPtr->humidityOff;
  c["minOnMin"] = (int)(cfgPtr->minOnMs / 60000UL);
  c["minOffMin"] = (int)(cfgPtr->minOffMs / 60000UL);
  c["relayActiveLow"] = cfgPtr->relayActiveLow?1:0;

  String out;
  serializeJson(doc, out);
  srv->send(200, "application/json", out);
}

void handleSave(){
  if(!srv) return;
  if(!srv->hasArg("plain") || srv->arg("plain").length()==0){
    srv->send(400, "text/plain", "no body");
    return;
  }

  StaticJsonDocument<1024> doc;
  auto err = deserializeJson(doc, srv->arg("plain"));
  if(err){
    srv->send(400, "text/plain", "json parse error");
    return;
  }

  Config &c = *cfgPtr;
  if(doc.containsKey("deviceName")) c.deviceName = String((const char*)doc["deviceName"]);
  if(doc.containsKey("relayActiveLow")) c.relayActiveLow = doc["relayActiveLow"] ? true:false;
  if(doc.containsKey("mode")) c.mode = (Mode)(int)doc["mode"];
  if(doc.containsKey("manualOn")) c.manualOn = doc["manualOn"]?true:false;

  if(doc.containsKey("onH")) c.schedOnHour = (int)doc["onH"];
  if(doc.containsKey("onM")) c.schedOnMin  = (int)doc["onM"];
  if(doc.containsKey("offH")) c.schedOffHour = (int)doc["offH"];
  if(doc.containsKey("offM")) c.schedOffMin  = (int)doc["offM"];

  if(doc.containsKey("lat")) c.latitude = (double)doc["lat"];
  if(doc.containsKey("lon")) c.longitude = (double)doc["lon"];
  if(doc.containsKey("tz")) c.tzOffsetMin = (int)doc["tz"];
  if(doc.containsKey("sunOnOffs")) c.sunOnOffsetMin = (int)doc["sunOnOffs"];
  if(doc.containsKey("sunOffOffs")) c.sunOffOffsetMin = (int)doc["sunOffOffs"];

  if(doc.containsKey("hOn")) c.humidityOn = (float)doc["hOn"];
  if(doc.containsKey("hOff")) c.humidityOff = (float)doc["hOff"];
  if(doc.containsKey("minOnMin")) c.minOnMs = (uint32_t)doc["minOnMin"]*60000UL;
  if(doc.containsKey("minOffMin")) c.minOffMs = (uint32_t)doc["minOffMin"]*60000UL;

  saveConfig(c);

  StaticJsonDocument<128> outDoc;
  outDoc["ok"] = true;
  String out; serializeJson(outDoc, out);
  srv->send(200, "application/json", out);
}

void handleReboot(){
  if(srv) srv->send(200, "text/plain", "reboot");
  delay(200);
  ESP.restart();
}

void web_begin(ESP8266WebServer &server, Config &cfg){
  srv = &server;
  cfgPtr = &cfg;
  server.on("/", HTTP_GET, handleIndex);
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/save", HTTP_POST, handleSave);
  server.on("/reboot", HTTP_GET, handleReboot);
  server.begin();
}
