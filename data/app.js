// ============================================================
// app.js — Core Application: WebSocket, Navigation, Ticker
// ============================================================

'use strict';

// ── Global State ─────────────────────────────────────────────
const App = {
  ws: null,
  connected: false,
  data: {
    waterLevelPct: 0,
    distanceCm: 0,
    floatTriggered: false,
    sensorFault: false,
    batteryVoltage: 0,
    batteryPct: 0,
    isCharging: false,
    solarVoltage: 0,
    pumpOn: false,
    relayOn: false,
    manualMode: false,
    pumpTimedOut: false,
    simReady: false,
    signalQuality: 0,
    signalBars: 0,
    smsSentCount: 0,
    lastSms: '',
    greenLed: false,
    redLed: false,
    buzzerOn: false,
    uptime: 0,
    freeHeap: 0,
    smsPhoneNumber: ''
  },
  events: [],
  reconnectTimer: null,
  reconnectDelay: 2000
};

// ── WebSocket ─────────────────────────────────────────────────
function connectWS() {
  const host = (location.hostname && location.hostname !== 'localhost' && location.hostname !== '127.0.0.1') ? location.hostname : '192.168.4.1';
  const wsUrl = `ws://${host}/ws`;
  App.ws = new WebSocket(wsUrl);

  App.ws.onopen = () => {
    App.connected = true;
    App.reconnectDelay = 2000;
    setWsStatus(true);
    addEvent('info', 'WebSocket connected to ESP32');
  };

  App.ws.onmessage = (e) => {
    try {
      const msg = JSON.parse(e.data);
      if (msg.type === 'telemetry') {
        Object.assign(App.data, msg.data);
        updateAllUI();
      } else if (msg.type === 'event') {
        addEvent(msg.level, msg.msg);
      }
    } catch (err) {
      console.error('WS parse error:', err);
    }
  };

  App.ws.onclose = () => {
    App.connected = false;
    setWsStatus(false);
    // Reconnect with backoff
    App.reconnectDelay = Math.min(App.reconnectDelay * 1.5, 15000);
    App.reconnectTimer = setTimeout(connectWS, App.reconnectDelay);
  };

  App.ws.onerror = () => {
    App.connected = false;
    setWsStatus(false);
  };
}

function sendWs(obj) {
  if (App.ws && App.ws.readyState === WebSocket.OPEN) {
    App.ws.send(JSON.stringify(obj));
  }
}

// ── WS Status Indicator ───────────────────────────────────────
function setWsStatus(connected) {
  const dot  = document.getElementById('ws-dot');
  const text = document.getElementById('ws-text');
  dot.className = 'ws-dot ' + (connected ? 'connected' : 'disconnected');
  text.textContent = connected ? 'Live' : 'Offline';
}

// ── Navigation ────────────────────────────────────────────────
function initNav() {
  document.querySelectorAll('.nav-tab').forEach(tab => {
    tab.addEventListener('click', () => {
      const page = tab.dataset.page;
      switchPage(page);
    });
  });
}

function switchPage(name) {
  document.querySelectorAll('.nav-tab').forEach(t => t.classList.remove('active'));
  document.querySelectorAll('.page').forEach(p => p.classList.remove('active'));

  document.querySelector(`.nav-tab[data-page="${name}"]`)?.classList.add('active');
  document.getElementById(`page-${name}`)?.classList.add('active');

  // Page-specific init on first show
  if (name === 'simulation') Sim.init();
  if (name === 'circuit')    Circuit.init();
}

// ── Ticker ────────────────────────────────────────────────────
function updateTicker() {
  const d = App.data;
  const items = [
    ['SOLAR', d.solarVoltage > 0 ? `${d.solarVoltage.toFixed(1)}V` : '--'],
    ['BATTERY', `${d.batteryPct}%`],
    ['WATER', `${parseFloat(d.waterLevelPct).toFixed(1)}%`],
    ['DIST', `${parseFloat(d.distanceCm).toFixed(1)}cm`],
    ['PUMP', d.pumpOn ? 'RUNNING' : 'IDLE'],
    ['RELAY', d.relayOn ? 'ON' : 'OFF'],
    ['SIGNAL', `${d.signalBars}/5`],
    ['SMS', `${d.smsSentCount} sent`],
    ['UPTIME', formatUptime(d.uptime)]
  ];

  const html = Array(2).fill(items).flat()
    .map(([k, v]) => `<span class="ticker-item"><span class="ticker-dot"></span>${k} <b>${v}</b></span>`)
    .join('');

  document.getElementById('ticker-track').innerHTML = html;
}

// ── Master UI Update ──────────────────────────────────────────
function updateAllUI() {
  updateTicker();
  updateHomeCards();
  updateDashboard();
  updateLogsTable();
  Sim.update(App.data);
}

// ── Home Page Cards ───────────────────────────────────────────
function updateHomeCards() {
  const d = App.data;

  // Water
  setEl('h-water-pct', `${parseFloat(d.waterLevelPct).toFixed(1)}%`);
  setEl('h-dist', `${parseFloat(d.distanceCm).toFixed(1)} cm`);
  setBar('h-water-bar', d.waterLevelPct,
    d.waterLevelPct >= 80 ? 'red' : d.waterLevelPct >= 60 ? 'yellow' : 'cyan');

  // Battery
  setEl('h-batt-pct', `${d.batteryPct}%`);
  setEl('h-batt-v', `${parseFloat(d.batteryVoltage).toFixed(2)}V`);
  setBar('h-batt-bar', d.batteryPct,
    d.batteryPct <= 20 ? 'red' : d.batteryPct <= 40 ? 'yellow' : 'green');

  // Pump
  setPill('h-pump', d.pumpOn, 'RUNNING', 'IDLE');
  setPill('h-relay', d.relayOn, 'ENERGIZED', 'OFF');
  setPill('h-float', d.floatTriggered, 'TRIGGERED', 'CLEAR');
  setPill('h-charge', d.isCharging, 'CHARGING', 'IDLE');

  // Signal bars
  renderSignalBars('h-signal', d.signalBars);

  // Uptime
  setEl('h-uptime', formatUptime(d.uptime));
  setEl('h-sms', d.smsSentCount);
  setEl('h-heap', `${Math.round(d.freeHeap / 1024)} KB`);

  // Solar
  setEl('h-solar', d.solarVoltage > 0 ? `${parseFloat(d.solarVoltage).toFixed(1)}V` : '--');

  // Mode
  setPill('h-mode', !d.manualMode, 'AUTO', 'MANUAL');

  // LEDs
  setEl('h-led-green', d.greenLed ? '🟢 ON' : '⚫ OFF');
  setEl('h-led-red',   d.redLed   ? '🔴 ON' : '⚫ OFF');

  // Sync Phone Number Input
  const phoneInput = document.getElementById('set-phone');
  if (phoneInput && document.activeElement !== phoneInput && d.smsPhoneNumber) {
    phoneInput.value = d.smsPhoneNumber;
  }
}

// ── Dashboard Charts ──────────────────────────────────────────
function updateDashboard() {
  // Delegated to dashboard.js
  if (typeof Dashboard !== 'undefined') Dashboard.update(App.data);
}

// ── Logs ──────────────────────────────────────────────────────
function addEvent(level, msg) {
  App.events.unshift({ level, msg, ts: Date.now() });
  if (App.events.length > 100) App.events.pop();
  updateLogsTable();
}

function updateLogsTable() {
  const tbody = document.getElementById('log-tbody');
  if (!tbody) return;

  const rows = App.events.slice(0, 50).map(e => {
    const t = new Date(e.ts).toLocaleTimeString();
    const cls = e.level === 'error' ? 'log-row-error' : e.level === 'warn' ? 'log-row-warn' : 'log-row-info';
    return `<tr class="${cls}"><td>${t}</td><td style="text-transform:uppercase">${e.level}</td><td>${e.msg}</td></tr>`;
  }).join('');

  tbody.innerHTML = rows || '<tr><td colspan="3" style="color:var(--text-dim);text-align:center;padding:16px">No events yet</td></tr>';
}

// ── SMS Log ───────────────────────────────────────────────────
function updateSmsLog() {
  const el = document.getElementById('sms-last');
  if (el) el.textContent = App.data.lastSms || '—';
  const ct = document.getElementById('sms-count');
  if (ct) ct.textContent = App.data.smsSentCount;
}

// ── DOM Helpers ───────────────────────────────────────────────
function setEl(id, val) {
  const el = document.getElementById(id);
  if (el) el.textContent = val;
}

function setBar(id, pct, color) {
  const el = document.getElementById(id);
  if (!el) return;
  el.style.width = `${Math.max(0, Math.min(100, pct))}%`;
  el.className = `progress-bar ${color}`;
}

function setPill(id, active, onText, offText) {
  const el = document.getElementById(id);
  if (!el) return;
  el.className = `pill ${active ? 'pill-on' : 'pill-off'}`;
  el.innerHTML = `<span class="led" style="background:${active ? 'var(--green)' : 'var(--red)'}"></span>${active ? onText : offText}`;
}

function renderSignalBars(id, bars) {
  const el = document.getElementById(id);
  if (!el) return;
  el.innerHTML = Array.from({length:5}, (_,i) =>
    `<div class="signal-bar${i<bars?' active':''}" style="height:${6+i*3}px"></div>`
  ).join('');
}

function formatUptime(s) {
  const h = Math.floor(s / 3600);
  const m = Math.floor((s % 3600) / 60);
  const ss = s % 60;
  return `${String(h).padStart(2,'0')}:${String(m).padStart(2,'0')}:${String(ss).padStart(2,'0')}`;
}

// ── Control Buttons ───────────────────────────────────────────
function initControls() {
  document.getElementById('btn-pump-on')?.addEventListener('click', () => {
    sendWs({type:'control', action:'pumpOn'});
  });
  document.getElementById('btn-pump-off')?.addEventListener('click', () => {
    sendWs({type:'control', action:'pumpOff'});
  });
  document.getElementById('btn-auto')?.addEventListener('click', () => {
    sendWs({type:'control', action:'setAuto'});
  });
  document.getElementById('btn-manual')?.addEventListener('click', () => {
    sendWs({type:'control', action:'setManual'});
  });
  document.getElementById('btn-save-phone')?.addEventListener('click', () => {
    const val = document.getElementById('set-phone')?.value;
    if (val) {
      sendWs({type:'config', phone:val});
      addEvent('info', `Requested phone number update: ${val}`);
    }
  });
}

// ── Boot ──────────────────────────────────────────────────────
document.addEventListener('DOMContentLoaded', () => {
  initNav();
  initControls();
  switchPage('home');
  setWsStatus(false);
  connectWS();
});
