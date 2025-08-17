// src/web.cpp
#include "web.h"
#include "storage.h"
#include "controller.h"
#include <LittleFS.h>
#include <ArduinoJson.h>
#include <cmath>
#include <ESP8266WebServer.h>

static ESP8266WebServer *srv = nullptr;
static Config *cfgPtr = nullptr;
static int s_relayPin = -1;
static int s_dhtPin = -1;

const char INDEX_HTML_TEMPLATE[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="ru">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes">
<title>Вентиляция — настройки</title>
<style>
/* Reset / base */
*{box-sizing:border-box}
html,body{height:100%;margin:0;padding:0;-webkit-font-smoothing:antialiased}
body {
  padding: env(safe-area-inset-top) 16px calc(env(safe-area-inset-bottom) + 16px) env(safe-area-inset-left);
  font-family: -apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,"Helvetica Neue",Arial;
  background: var(--bg-color);   /* <-- вот это добавляем */
  color: var(--text-color);      /* <-- текст тоже подстраивается под тему */
}


/* Theme variables */
:root {
  --bg-color: #f3f5f7;
  --card-bg: #fff;
  --text-color: #0b1220;
  --text-secondary: #6b7280;
  --border-color: #e6e9ef;
  --slider-bg: #e6e9ef;
  --slider-thumb: #fff;
  --btn-primary: linear-gradient(180deg,#0a84ff,#0066f0);
  --btn-primary-shadow: 0 6px 12px rgba(10,132,255,0.18);
  --status-on-bg: #e6f7ff;
  --status-on-border: #bae7ff;
  --status-on-text: #1890ff;
  --status-off-bg: #fff7e6;
  --status-off-border: #ffd591;
  --status-off-text: #fa8c16;
  --status-dot-on: #1890ff;
  --status-dot-off: #d9d9d9;
  --footer-color: #9aa4b2;
  --humidity-low: #3b82f6;
  --humidity-medium: #10b981;
  --humidity-high: #f59e0b;
  --humidity-critical: #ef4444;
}

[data-theme="dark"] {
  --bg-color: #0b0c0e;
  --card-bg: #0f1113;
  --text-color: #e6eef8;
  --text-secondary: #9aa4b2;
  --border-color: rgba(255,255,255,0.06);
  --slider-bg: rgba(255,255,255,0.12);
  --slider-thumb: #1a1a1a;
  --btn-primary: linear-gradient(180deg,#0c6cff,#004fe0);
  --btn-primary-shadow: 0 6px 12px rgba(12,132,255,0.24);
  --status-on-bg: #0a2747;
  --status-on-border: #1a4d7d;
  --status-on-text: #4da6ff;
  --status-off-bg: #251a0b;
  --status-off-border: #7d4d1a;
  --status-off-text: #ffaa4d;
  --status-dot-on: #4da6ff;
  --status-dot-off: #5c5c5c;
  --footer-color: #7b8796;
  --humidity-low: #60a5fa;
  --humidity-medium: #34d399;
  --humidity-high: #fbbf24;
  --humidity-critical: #f87171;
}

/* Container */
.container{max-width:820px;margin:0 auto;}

/* Header */
.header{display:flex;justify-content:space-between;align-items:center;padding:6px 0;gap:12px;flex-wrap:wrap}
.title{font-weight:600;font-size:18px;flex:1}
.small{font-size:13px;color:var(--text-secondary)}

/* Card */
.card{background:var(--card-bg);border-radius:14px;padding:14px;margin-top:12px;box-shadow:0 6px 20px rgba(12,13,14,0.06);overflow:hidden;transition:opacity 0.3s}
.meta{font-size:12px;color:var(--text-secondary);margin-top:8px}
.hidden{display:none !important}

/* Layout helpers */
.row{display:grid;grid-template-columns:repeat(auto-fill,minmax(140px,1fr));gap:10px}
.field{min-width:0}
.label{display:block;font-size:13px;color:var(--text-secondary);margin-bottom:8px}

/* Inputs */
.select, input[type="number"], input[type="text"]{
  width:100%;padding:10px;border-radius:10px;border:1px solid var(--border-color);font-size:15px;background:transparent;
  -webkit-appearance:none;appearance:none;color:var(--text-color);
}
input::-webkit-outer-spin-button,input::-webkit-inner-spin-button{-webkit-appearance:none;margin:0}

/* Time picker */
.time-control {
  display:grid;grid-template-columns:30px 1fr 30px;align-items:center;
  border:1px solid var(--border-color);border-radius:10px;overflow:hidden;
}
.time-btn {
  width:30px;height:30px;border-radius:8px;background:var(--card-bg);
  border:none;font-weight:bold;cursor:pointer;flex-shrink:0;
  display:flex;align-items:center;justify-content:center;
  color:var(--text-color);
}
.time-btn:active { background:var(--border-color); }
.time-input {
  text-align:center;font-size:15px;
  border:none;background:transparent;outline:none;
  padding:8px 0;color:var(--text-color);
}

/* Switch */
.switch {
  position:relative;display:inline-block;width:44px;height:24px;margin-bottom:8px;
}
.switch input { opacity:0;width:0;height:0; }
.slider {
  position:absolute;cursor:pointer;top:0;left:0;right:0;bottom:0;
  background-color:var(--slider-bg);transition:.4s;border-radius:24px;
}
.slider:before {
  position:absolute;content:"";height:18px;width:18px;left:3px;bottom:3px;
  background-color:var(--slider-thumb);transition:.4s;border-radius:50%;
}
input:checked + .slider { background-color:#2196F3; }
input:checked + .slider:before { transform:translateX(20px); }
input:disabled + .slider { opacity:0.5; cursor:not-allowed; }

/* Buttons */
.btn{padding:10px 14px;border-radius:12px;border:0;background:var(--btn-primary);color:#fff;font-weight:600;box-shadow:var(--btn-primary-shadow)}
.btn-secondary{background:transparent;border:1px solid var(--border-color);color:var(--text-color);padding:10px 14px;border-radius:12px}

/* Status pill */
.status-indicator {
  display:inline-flex;align-items:center;gap:6px;padding:6px 10px;
  border-radius:999px;background:var(--status-off-bg);border:1px solid var(--status-off-border);
  font-weight:600;transition:all 0.3s;
}
.status-indicator.on { 
  background:var(--status-on-bg); 
  border-color:var(--status-on-border); 
  color:var(--status-on-text); 
}
.status-dot {
  width:10px;height:10px;border-radius:50%;
  background:var(--status-dot-off);transition:background 0.3s;
}
.status-dot.on { background:var(--status-dot-on); }

/* Humidity indicator */
.humidity-card {
  display:grid;grid-template-columns:1fr auto;align-items:center;gap:16px;
}
.humidity-value {
  font-size:24px;font-weight:bold;text-align:center;
  transition:color 0.3s;
}
.humidity-bar {
  height:8px;border-radius:4px;overflow:hidden;background:var(--border-color);width:100%;
}
.humidity-bar-fill {
  height:100%;border-radius:4px;transition:all 0.5s ease;
}
.humidity-label {
  font-size:12px;color:var(--text-secondary);text-align:center;
  margin-top:4px;
}

/* Footer */
.footer{font-size:12px;color:var(--footer-color);text-align:center;margin-top:10px}

/* Ensure inputs don't overflow their parent */
.card .field { min-width:0; }
.card .field .select, .card .field input { max-width:100%; box-sizing:border-box; }

/* Prevent occasional iOS text zoom on inputs when font-size < 16px (we use 15px but it's ok) */
input,select,button { font-size:16px; }

/* Smaller screens tweak */
@media (max-width:420px) {
  .title { font-size:16px }
  .card { padding:12px }
  .btn { padding:10px }
}
</style>
</head>
<body>
<div class="container">
  <div class="header">
    <div class="title">Вентиляция — настройки</div>
    <div style="display:flex;align-items:center;gap:12px">
      <button id="themeToggle" class="btn-secondary" style="width:36px;height:36px;padding:0;border-radius:50%;display:flex;align-items:center;justify-content:center">
        <span id="themeIcon">🌙</span>
      </button>
      <div style="text-align:right;min-width:140px">
        <label class="switch" title="Ручное управление (только в режиме 'Ручной')">
          <input type="checkbox" id="relayToggle">
          <span class="slider"></span>
        </label>
        <div class="status-indicator" id="statusIndicator">
          <span class="status-dot"></span>
          <span id="relayState">…</span>
        </div>
        <div class="small" id="pins">Пины: —</div>
      </div>
    </div>
  </div>

  <!-- Новая плашка с влажностью -->
  <div class="card">
    <label class="label">Текущая влажность</label>
    <div class="humidity-card">
      <div>
        <div class="humidity-value" id="humidityValue">—</div>
        <div class="humidity-bar">
          <div class="humidity-bar-fill" id="humidityBar"></div>
        </div>
        <div class="humidity-label" id="humidityLabel">Нет данных</div>
      </div>
      <div style="text-align:center">
        <div style="font-size:14px;color:var(--text-secondary);margin-bottom:4px">Пороги</div>
        <div style="font-weight:bold;font-size:16px" id="humidityThresholds">—</div>
      </div>
    </div>
  </div>

  <div class="card">
    <label class="label">Режим работы</label>
    <select id="mode" class="select">
      <option value="0">Ручной</option>
      <option value="1">По расписанию</option>
      <option value="2">По солнцу (рассвет/закат)</option>
      <option value="3">По влажности</option>
    </select>
    <div class="meta" id="status">—</div>
  </div>

  <div class="card">
    <label class="label">Имя устройства</label>
    <input id="deviceNameIn" class="select" />
    <div style="display:grid;grid-template-columns:1fr;gap:10px;margin-top:10px">
      <div>
        <label class="label">Активный уровень реле</label>
        <select id="relayActiveLow" class="select">
          <option value="1">LOW — включение при LOW</option>
          <option value="0">HIGH — включение при HIGH</option>
        </select>
      </div>
    </div>
  </div>

  <div class="card" data-modes="1">
    <label class="label">Расписание</label>
    <div class="row">
      <div class="field">
        <div class="label">Включить</div>
        <div class="time-control">
          <button class="time-btn dec" data-target="onH">−</button>
          <input id="onH" type="number" min="0" max="23" class="time-input" />
          <button class="time-btn inc" data-target="onH">+</button>
        </div>
      </div>
      <div class="field">
        <div class="label">Выключить</div>
        <div class="time-control">
          <button class="time-btn dec" data-target="offH">−</button>
          <input id="offH" type="number" min="0" max="23" class="time-input" />
          <button class="time-btn inc" data-target="offH">+</button>
        </div>
      </div>
    </div>
    <div class="row" style="margin-top:8px">
      <div class="field">
        <div class="label">Минуты</div>
        <div class="time-control">
          <button class="time-btn dec" data-target="onM">−</button>
          <input id="onM" type="number" min="0" max="59" class="time-input" />
          <button class="time-btn inc" data-target="onM">+</button>
        </div>
      </div>
      <div class="field">
        <div class="label">Минуты</div>
        <div class="time-control">
          <button class="time-btn dec" data-target="offM">−</button>
          <input id="offM" type="number" min="0" max="59" class="time-input" />
          <button class="time-btn inc" data-target="offM">+</button>
        </div>
      </div>
    </div>
  </div>

  <div class="card" data-modes="2">
    <label class="label">Sun — координаты</label>
    <div class="row">
      <div class="field">
        <input id="lat" step="0.0001" class="select" placeholder="Широта" />
      </div>
      <div class="field">
        <input id="lon" step="0.0001" class="select" placeholder="Долгота" />
      </div>
      <div style="width:160px">
        <input id="tz" type="number" class="select" placeholder="Смещение UTC (мин)" />
      </div>
    </div>
    <div class="row" style="margin-top:8px">
      <div class="field">
        <div class="label">ON смещение (мин)</div>
        <div class="time-control">
          <button class="time-btn dec" data-target="sunOnOffs">−</button>
          <input id="sunOnOffs" type="number" class="time-input" min="-120" max="120" />
          <button class="time-btn inc" data-target="sunOnOffs">+</button>
        </div>
      </div>
      <div class="field">
        <div class="label">OFF смещение (мин)</div>
        <div class="time-control">
          <button class="time-btn dec" data-target="sunOffOffs">−</button>
          <input id="sunOffOffs" type="number" class="time-input" min="-120" max="120" />
          <button class="time-btn inc" data-target="sunOffOffs">+</button>
        </div>
      </div>
    </div>
  </div>

  <div class="card" data-modes="3">
    <label class="label">Влажность — пороги (%)</label>
    <div class="row">
      <div class="field">
        <div class="label">Включать ≥</div>
        <div class="time-control">
          <button class="time-btn dec" data-target="hOn">−</button>
          <input id="hOn" type="number" step="0.1" class="time-input" min="0" max="100" />
          <button class="time-btn inc" data-target="hOn">+</button>
        </div>
      </div>
      <div class="field">
        <div class="label">Выключать ≤</div>
        <div class="time-control">
          <button class="time-btn dec" data-target="hOff">−</button>
          <input id="hOff" type="number" step="0.1" class="time-input" min="0" max="100" />
          <button class="time-btn inc" data-target="hOff">+</button>
        </div>
      </div>
    </div>
    <label class="label" style="margin-top:10px">Инерционность (мин)</label>
    <div class="row" style="margin-top:6px">
      <div class="field">
        <div class="label">Мин. ВКЛ</div>
        <div class="time-control">
          <button class="time-btn dec" data-target="minOnMin">−</button>
          <input id="minOnMin" type="number" class="time-input" min="1" max="120" />
          <button class="time-btn inc" data-target="minOnMin">+</button>
        </div>
      </div>
      <div class="field">
        <div class="label">Мин. ВЫКЛ</div>
        <div class="time-control">
          <button class="time-btn dec" data-target="minOffMin">−</button>
          <input id="minOffMin" type="number" class="time-input" min="1" max="120" />
          <button class="time-btn inc" data-target="minOffMin">+</button>
        </div>
      </div>
    </div>
  </div>

  <div style="display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:12px">
    <button id="saveBtn" class="btn">Сохранить</button>
    <button id="rebootBtn" class="btn btn-secondary">Перезагрузить</button>
  </div>

  <div class="footer">Интерфейс оптимизирован для телефона. Все изменения сохраняются в config (LittleFS).</div>
</div>

<script>
  var initialConfig = /*REPLACE_WITH_CONFIG*/;

  // Theme initialization must happen before any other JS
  (function() {
    // Check for saved theme preference or system preference
    const savedTheme = localStorage.getItem('theme') || 'system';
    const systemPrefersDark = window.matchMedia('(prefers-color-scheme: dark)').matches;
    
    // Set initial theme
    if (savedTheme === 'dark' || (savedTheme === 'system' && systemPrefersDark)) {
      document.documentElement.setAttribute('data-theme', 'dark');
      document.getElementById('themeIcon').textContent = '☀️';
    } else {
      document.documentElement.setAttribute('data-theme', 'light');
      document.getElementById('themeIcon').textContent = '🌙';
    }
  })();

  const $ = id => document.getElementById(id);

  async function apiGET(p){
    let r = await fetch(p); 
    if(!r.ok) throw new Error(`API error: ${r.status}`);
    return r.json();
  }

  async function apiPOST(p,b){
    let r = await fetch(p,{
      method:'POST',
      headers:{'Content-Type':'application/json'},
      body:JSON.stringify(b)
    }); 
    if(!r.ok) throw new Error(`API error: ${r.status}`);
    return r.json();
  }

  function updateVisibleCards(mode) {
    document.querySelectorAll('.card[data-modes]').forEach(card => {
      const modes = card.dataset.modes.split(',').map(Number);
      card.style.display = modes.includes(mode) ? 'block' : 'none';
      card.style.opacity = modes.includes(mode) ? '1' : '0.4';
    });
  }

  function setupTimeControls() {
    document.querySelectorAll('.time-btn').forEach(btn => {
      btn.addEventListener('click', function() {
        const targetId = this.dataset.target;
        const input = $(targetId);
        
        let value = parseInt(input.value) || 0;
        const step = input.step ? parseFloat(input.step) : 1;
        const min = input.min ? parseFloat(input.min) : 0;
        const max = input.max ? parseFloat(input.max) : 59;
        
        if (this.classList.contains('dec')) value -= step;
        else value += step;
        
        // Циклическое изменение значений
        if (value < min) value = max;
        if (value > max) value = min;
        
        input.value = value.toFixed(input.step ? 1 : 0);
        input.dispatchEvent(new Event('change'));
      });
    });
  }

  function toggleTheme() {
    const currentTheme = localStorage.getItem('theme') || 'system';
    const systemPrefersDark = window.matchMedia('(prefers-color-scheme: dark)').matches;
    
    if (currentTheme === 'dark' || (currentTheme === 'system' && systemPrefersDark)) {
      // Switch to light
      document.documentElement.setAttribute('data-theme', 'light');
      localStorage.setItem('theme', 'light');
      $('themeIcon').textContent = '🌙';
    } else {
      // Switch to dark
      document.documentElement.setAttribute('data-theme', 'dark');
      localStorage.setItem('theme', 'dark');
      $('themeIcon').textContent = '☀️';
    }
  }

  function populateConfig(config) {
    // Заполняем все поля из конфигурации
    $('deviceNameIn').value = config.deviceName || 'ventilation';
    $('mode').value = config.mode;
    $('relayActiveLow').value = config.relayActiveLow ? '1' : '0';
    
    // Настройка времени
    $('onH').value = config.onH;
    $('onM').value = config.onM;
    $('offH').value = config.offH;
    $('offM').value = config.offM;
    
    // Настройки солнца
    $('lat').value = config.lat;
    $('lon').value = config.lon;
    $('tz').value = config.tz;
    $('sunOnOffs').value = config.sunOnOffs;
    $('sunOffOffs').value = config.sunOffOffs;
    
    // Настройки влажности
    $('hOn').value = config.hOn;
    $('hOff').value = config.hOff;
    $('minOnMin').value = config.minOnMin;
    $('minOffMin').value = config.minOffMin;
    
    // Обновляем пороги на плашке влажности
    updateHumidityThresholds(config.hOn, config.hOff);
    
    // Обновляем видимость карточек
    updateVisibleCards(config.mode);
  }
  
  function updateHumidityThresholds(hOn, hOff) {
    $('humidityThresholds').textContent = `${hOn}% / ${hOff}%`;
  }

  function updateHumidityDisplay(humidity, cfg) {
    const humidityValue = $('humidityValue');
    const humidityBar = $('humidityBar');
    const humidityLabel = $('humidityLabel');
    
    if (isNaN(humidity) || humidity < 0) {
      humidityValue.textContent = '—';
      humidityBar.style.width = '0%';
      humidityLabel.textContent = 'Нет данных';
      humidityValue.style.color = 'var(--text-secondary)';
      return;
    }
    
    // Обновляем значение
    humidityValue.textContent = humidity.toFixed(1) + '%';
    
    // Обновляем цвет в зависимости от уровня
    let color;
    if (humidity < 40) {
      color = 'var(--humidity-low)';
      humidityLabel.textContent = 'Низкая';
    } else if (humidity < 70) {
      color = 'var(--humidity-medium)';
      humidityLabel.textContent = 'Нормальная';
    } else if (humidity < 85) {
      color = 'var(--humidity-high)';
      humidityLabel.textContent = 'Высокая';
    } else {
      color = 'var(--humidity-critical)';
      humidityLabel.textContent = 'Критическая!';
    }
    
    humidityValue.style.color = color;
    humidityBar.style.backgroundColor = color;
    
    // Обновляем прогресс-бар
    humidityBar.style.width = Math.min(humidity, 100) + '%';
    
    // Обновляем пороги
    updateHumidityThresholds(cfg.hOn, cfg.hOff);
  }

  async function loadDynamicData(){
    try {
      let s = await apiGET('/status');
      
      // Обновляем динамические данные
      const humidityText = s.humidity === null ? '—' : s.humidity.toFixed(1) + '%';
      const modeNames = ['Ручной', 'По расписанию', 'По солнцу', 'По влажности'];
      $('status').textContent = `${humidityText} · ${modeNames[s.cfg.mode]}`;
      
      // Обновляем плашку влажности
      updateHumidityDisplay(s.humidity, s.cfg);
      
      // Статус реле
      const isRelayOn = s.relayOn;
      const isManualMode = s.cfg.mode === 0;
      
      $('relayToggle').checked = isRelayOn && isManualMode;
      $('relayToggle').disabled = !isManualMode;
      
      const statusIndicator = $('statusIndicator');
      statusIndicator.className = 'status-indicator';
      statusIndicator.classList.add(isRelayOn ? 'on' : 'off');
      
      const relayState = $('relayState');
      relayState.textContent = isRelayOn ? 'ВКЛ' : 'ВЫКЛ';
      relayState.className = isRelayOn ? 'on' : 'off';
      
      const statusDot = document.querySelector('.status-dot');
      statusDot.className = 'status-dot';
      statusDot.classList.add(isRelayOn ? 'on' : 'off');
      
      // Пины
      $('pins').textContent = `Реле: ${s.relayPin} · Датчик: ${s.dhtPin}`;
    } catch(e) {
      console.error('load error', e);
      $('status').textContent = 'Ошибка загрузки данных';
      
      // Также обновляем плашку влажности при ошибке
      updateHumidityDisplay(NaN, initialConfig);
    }
  }

  // Обработчик изменения режима
  $('mode').addEventListener('change', function() {
    const mode = parseInt(this.value);
    updateVisibleCards(mode);
    
    // Если переключились не в ручной режим, отключаем toggle
    if (mode !== 0) {
      $('relayToggle').disabled = true;
    } else {
      $('relayToggle').disabled = false;
    }
  });

  // Обработчик toggle реле
  $('relayToggle').addEventListener('change', async () => {
    const isChecked = $('relayToggle').checked;
    
    // Если не в ручном режиме, автоматически переключаем режим
    if (parseInt($('mode').value) !== 0) {
      $('mode').value = 0;
      updateVisibleCards(0);
    }
    
    try {
      await apiPOST('/save', { 
        mode: 0,
        manualOn: isChecked ? 1 : 0 
      });
      // Не обновляем сразу, дадим серверу обработать
      setTimeout(loadDynamicData, 300);
    } catch(e) {
      console.error('toggle error', e);
      alert('Не удалось изменить состояние реле');
      // Возвращаем предыдущее состояние
      $('relayToggle').checked = !isChecked;
    }
  });

  $('saveBtn').addEventListener('click', async ()=>{
    const b = {
      deviceName: $('deviceNameIn').value.trim() || 'ventilation',
      relayActiveLow: $('relayActiveLow').value == '1' ? 1 : 0,
      mode: parseInt($('mode').value),
      manualOn: $('relayToggle').checked ? 1 : 0,
      onH: parseInt($('onH').value) || 0, 
      onM: parseInt($('onM').value) || 0,
      offH: parseInt($('offH').value) || 0, 
      offM: parseInt($('offM').value) || 0,
      lat: parseFloat($('lat').value) || 0, 
      lon: parseFloat($('lon').value) || 0,
      tz: parseInt($('tz').value) || 0, 
      sunOnOffs: parseInt($('sunOnOffs').value) || 0, 
      sunOffOffs: parseInt($('sunOffOffs').value) || 0,
      hOn: parseFloat($('hOn').value) || 0, 
      hOff: parseFloat($('hOff').value) || 0,
      minOnMin: parseInt($('minOnMin').value) || 0, 
      minOffMin: parseInt($('minOffMin').value) || 0
    };
    
    try {
      await apiPOST('/save', b);
      setTimeout(loadDynamicData, 300);
    } catch(e) {
      console.error('save error', e);
      alert('Ошибка сохранения настроек');
    }
  });

  $('rebootBtn').addEventListener('click', async ()=>{
    if (confirm('Вы уверены, что хотите перезагрузить устройство?')) {
      try {
        await fetch('/reboot');
        alert('Устройство перезагружается...');
      } catch(e) {
        console.error(e);
      }
    }
  });

  // Инициализация
  document.addEventListener('DOMContentLoaded', () => {
    // Theme toggle
    $('themeToggle').addEventListener('click', toggleTheme);
    
    // Заполняем конфигурацию из встроенных данных
    populateConfig(initialConfig);
    
    setupTimeControls();
    loadDynamicData();
    setInterval(loadDynamicData, 5000);
  });
</script>
</body>
</html>
)rawliteral";

void handleIndex() {
  if (!srv || !cfgPtr) return;
  
  // Создаем JSON только с конфигурацией (без динамических данных)
  StaticJsonDocument<1024> doc;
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
  c["hOff"] = cfgPtr->humidityOff;
  c["minOnMin"] = (int)(cfgPtr->minOnMs / 60000UL);
  c["minOffMin"] = (int)(cfgPtr->minOffMs / 60000UL);
  c["relayActiveLow"] = cfgPtr->relayActiveLow ? 1 : 0;

  String configJson;
  serializeJson(doc["cfg"], configJson);  // Только объект cfg

  // Копируем шаблон из PROGMEM в RAM
  String html = FPSTR(INDEX_HTML_TEMPLATE);
  
  // Заменяем маркер на JSON конфигурации
  html.replace("/*REPLACE_WITH_CONFIG*/", configJson);
  
  srv->send(200, "text/html; charset=utf-8", html);
}

// Остальные функции без изменений
void handleStatus(){
  if(!srv || !cfgPtr) return;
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
  c["hOff"] = cfgPtr->humidityOff;
  c["minOnMin"] = (int)(cfgPtr->minOnMs / 60000UL);
  c["minOffMin"] = (int)(cfgPtr->minOffMs / 60000UL);
  c["relayActiveLow"] = cfgPtr->relayActiveLow?1:0;

  doc["relayPin"] = s_relayPin;
  doc["dhtPin"] = s_dhtPin;

  String out; serializeJson(doc, out);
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
  if(err){ srv->send(400, "text/plain", "json parse error"); return; }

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
  StaticJsonDocument<128> out; out["ok"]=true; String outS; serializeJson(out,outS);
  srv->send(200,"application/json",outS);
}

void handleReboot(){ if(srv) srv->send(200,"text/plain","reboot"); delay(200); ESP.restart(); }

void web_begin(ESP8266WebServer &server, Config &cfg, uint8_t relayPin, uint8_t dhtPin){
  srv = &server; cfgPtr = &cfg; s_relayPin = relayPin; s_dhtPin = dhtPin;
  server.on("/", HTTP_GET, handleIndex);
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/save", HTTP_POST, handleSave);
  server.on("/reboot", HTTP_GET, handleReboot);
  server.begin();
}