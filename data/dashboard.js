// ============================================================
// dashboard.js — Chart.js Gauges + Time-Series Charts
// ============================================================

'use strict';

const Dashboard = (() => {

  // ── History Buffers ─────────────────────────────────────────
  const HISTORY = 40;
  const timeLabels    = [];
  const waterHistory  = [];
  const battHistory   = [];
  const solarHistory  = [];
  const distHistory   = [];

  let waterGauge, battGauge, waterChart, battChart, solarChart;
  let initialized = false;

  // ── Chart.js defaults ───────────────────────────────────────
  Chart.defaults.color = '#7A96B0';
  Chart.defaults.font.family = "'JetBrains Mono', monospace";
  Chart.defaults.font.size   = 10;

  const gridColor = 'rgba(148,178,210,0.07)';

  function lineDataset(label, data, color) {
    return {
      label,
      data,
      borderColor: color,
      backgroundColor: color + '18',
      fill: true,
      tension: 0.4,
      pointRadius: 0,
      borderWidth: 2
    };
  }

  // ── Doughnut Gauge ──────────────────────────────────────────
  function createGauge(canvasId, color) {
    const ctx = document.getElementById(canvasId)?.getContext('2d');
    if (!ctx) return null;
    return new Chart(ctx, {
      type: 'doughnut',
      data: {
        datasets: [{
          data: [0, 100],
          backgroundColor: [color, 'rgba(255,255,255,0.05)'],
          borderWidth: 0,
          circumference: 240,
          rotation: 240
        }]
      },
      options: {
        responsive: true,
        maintainAspectRatio: true,
        cutout: '76%',
        animation: { duration: 600 },
        plugins: { legend: { display: false }, tooltip: { enabled: false } }
      }
    });
  }

  // ── Line chart ──────────────────────────────────────────────
  function createLineChart(canvasId, datasets, yMin, yMax, yLabel) {
    const ctx = document.getElementById(canvasId)?.getContext('2d');
    if (!ctx) return null;
    return new Chart(ctx, {
      type: 'line',
      data: { labels: timeLabels, datasets },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        animation: false,
        interaction: { mode: 'index', intersect: false },
        scales: {
          x: { display: false },
          y: {
            min: yMin, max: yMax,
            grid: { color: gridColor },
            ticks: { maxTicksLimit: 5 }
          }
        },
        plugins: { legend: { display: datasets.length > 1 } }
      }
    });
  }

  // ── Initialize all charts ───────────────────────────────────
  function init() {
    if (initialized) return;
    initialized = true;

    // Gauges
    waterGauge = createGauge('gauge-water', '#22D3EE');
    battGauge  = createGauge('gauge-batt',  '#34D399');

    // History charts
    waterChart = createLineChart('chart-water',
      [lineDataset('Water Level %', waterHistory, '#22D3EE')],
      0, 100, '%');

    battChart = createLineChart('chart-batt',
      [lineDataset('Battery %', battHistory, '#34D399')],
      0, 100, '%');

    solarChart = createLineChart('chart-multi',
      [
        lineDataset('Battery V', solarHistory, '#34D399'),
        lineDataset('Solar V',   distHistory,  '#FFB020')
      ],
      0, 7, 'V');
  }

  // ── Update gauge value ──────────────────────────────────────
  function updateGauge(chart, pct, color) {
    if (!chart) return;
    const v = Math.max(0, Math.min(100, pct));
    chart.data.datasets[0].data = [v, 100 - v];
    chart.data.datasets[0].backgroundColor[0] =
      color || (pct < 20 ? '#FB7185' : pct < 50 ? '#FFB020' : '#34D399');
    chart.update('none');
  }

  // ── Push to rolling history ─────────────────────────────────
  function pushHistory(arr, value) {
    arr.push(parseFloat(value) || 0);
    if (arr.length > HISTORY) arr.shift();
  }

  function updateCharts() {
    const now = new Date().toLocaleTimeString('en', { hour12: false });
    if (timeLabels.length >= HISTORY) timeLabels.shift();
    timeLabels.push(now);

    waterChart?.update('none');
    battChart?.update('none');
    solarChart?.update('none');
  }

  // ── Text values ─────────────────────────────────────────────
  function updateText(d) {
    // Gauge center labels
    setEl('gauge-water-val', `${parseFloat(d.waterLevelPct).toFixed(0)}%`);
    setEl('gauge-batt-val',  `${d.batteryPct}%`);

    // Stat table
    setEl('d-water-pct',   `${parseFloat(d.waterLevelPct).toFixed(1)}%`);
    setEl('d-dist',        `${parseFloat(d.distanceCm).toFixed(1)} cm`);
    setEl('d-float',       d.floatTriggered ? 'TRIGGERED' : 'CLEAR');
    setEl('d-fault',       d.sensorFault ? 'FAULT' : 'OK');
    setEl('d-batt-pct',   `${d.batteryPct}%`);
    setEl('d-batt-v',     `${parseFloat(d.batteryVoltage).toFixed(2)} V`);
    setEl('d-solar-v',    d.solarVoltage > 0 ? `${parseFloat(d.solarVoltage).toFixed(1)} V` : '--');
    setEl('d-charging',   d.isCharging ? 'CHARGING' : 'IDLE');
    setEl('d-pump',       d.pumpOn ? 'RUNNING' : 'IDLE');
    setEl('d-relay',      d.relayOn ? 'ENERGIZED' : 'DE-ENERGIZED');
    setEl('d-signal-q',  `${d.signalQuality} (${d.signalBars}/5)`);
    setEl('d-sms-count',  d.smsSentCount);
    setEl('d-uptime',     formatUptime(d.uptime));
    setEl('d-heap',      `${Math.round(d.freeHeap / 1024)} KB`);
    setEl('d-mode',       d.manualMode ? 'MANUAL' : 'AUTO');
  }

  // ── Public update ───────────────────────────────────────────
  function update(d) {
    if (!document.getElementById('page-dashboard')?.classList.contains('active')) return;

    // Lazy init (charts need canvas to be visible)
    if (!initialized) init();

    // Gauges
    updateGauge(waterGauge, d.waterLevelPct,
      d.waterLevelPct >= 80 ? '#FB7185' : d.waterLevelPct >= 60 ? '#FFB020' : '#22D3EE');
    updateGauge(battGauge, d.batteryPct);

    // Histories
    pushHistory(waterHistory, d.waterLevelPct);
    pushHistory(battHistory,  d.batteryPct);
    pushHistory(solarHistory, d.batteryVoltage);
    pushHistory(distHistory,  d.solarVoltage);
    updateCharts();

    // Text values
    updateText(d);
  }

  return { init, update };
})();
