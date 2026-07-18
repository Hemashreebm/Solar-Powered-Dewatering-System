// ============================================================
// simulation.js — SVG Animated System Simulation
// Mirrors real ESP32 state: solar → battery → ESP32 → pump
// ============================================================

'use strict';

const Sim = (() => {

  let built = false;
  let pumpSpin = null;

  const SVG_NS = 'http://www.w3.org/2000/svg';

  // ── Build SVG scene ─────────────────────────────────────────
  function buildScene() {
    if (built) return;
    built = true;

    const svg = document.getElementById('sim-svg');
    if (!svg) return;

    svg.innerHTML = `
      <defs>
        <linearGradient id="skyGrad" x1="0" y1="0" x2="0" y2="1">
          <stop offset="0%"  stop-color="#050d18"/>
          <stop offset="100%" stop-color="#0a1628"/>
        </linearGradient>
        <linearGradient id="waterGrad" x1="0" y1="0" x2="0" y2="1">
          <stop offset="0%"  stop-color="#22D3EE" stop-opacity="0.85"/>
          <stop offset="100%" stop-color="#0891b2" stop-opacity="0.95"/>
        </linearGradient>
        <radialGradient id="sunGlow" cx="50%" cy="50%" r="50%">
          <stop offset="0%"  stop-color="#FFD700" stop-opacity="0.8"/>
          <stop offset="100%" stop-color="#FFB020" stop-opacity="0"/>
        </radialGradient>
        <radialGradient id="sunCore" cx="50%" cy="50%" r="50%">
          <stop offset="0%"  stop-color="#FFEE55"/>
          <stop offset="100%" stop-color="#FFB020"/>
        </radialGradient>
        <clipPath id="tankClip"><rect x="80" y="100" width="160" height="260" rx="4"/></clipPath>
        <filter id="glow"><feGaussianBlur stdDeviation="3" result="blur"/><feMerge><feMergeNode in="blur"/><feMergeNode in="SourceGraphic"/></feMerge></filter>
      </defs>

      <!-- Background -->
      <rect width="1000" height="560" fill="url(#skyGrad)"/>

      <!-- ── SUN / MOON ── -->
      <circle id="sim-sun-glow" cx="860" cy="80" r="55" fill="url(#sunGlow)"/>
      <circle id="sim-sun"      cx="860" cy="80" r="28" fill="url(#sunCore)"/>
      <g id="sim-rays" stroke="#FFB020" stroke-width="2.5" stroke-linecap="round" opacity="0.7"></g>
      <circle id="sim-moon" cx="860" cy="80" r="22" fill="#B0CCE0" opacity="0"/>

      <!-- ── SOLAR PANEL ── -->
      <g transform="translate(730,130)">
        <rect x="-10" y="0" width="130" height="75" rx="5"
              fill="#0C2233" stroke="#22D3EE" stroke-opacity="0.5" stroke-width="1.5" transform="skewX(-6)"/>
        <g stroke="#062030" stroke-width="1.5">
          <line x1="0" y1="12" x2="100" y2="12" transform="skewX(-6)"/>
          <line x1="0" y1="30" x2="100" y2="30" transform="skewX(-6)"/>
          <line x1="0" y1="48" x2="100" y2="48" transform="skewX(-6)"/>
          <line x1="0" y1="66" x2="100" y2="66" transform="skewX(-6)"/>
          <line x1="33" y1="0" x2="33" y2="75" transform="skewX(-6)"/>
          <line x1="66" y1="0" x2="66" y2="75" transform="skewX(-6)"/>
        </g>
        <text x="40" y="-10" fill="#7A96B0" font-size="10" font-family="JetBrains Mono">SOLAR 6V 3W</text>
        <text id="sim-solar-v" x="40" y="88" text-anchor="middle" fill="#22D3EE" font-size="11" font-family="JetBrains Mono">--V</text>
      </g>

      <!-- Charge flow line -->
      <path id="sim-charge-line" d="M 780 205 Q 760 280 745 320"
            stroke="#FFB020" stroke-width="2" stroke-dasharray="6 5"
            fill="none" opacity="0.15"/>

      <!-- ── BATTERY ── -->
      <g transform="translate(695,320)">
        <rect x="0" y="0" width="80" height="44" rx="5" fill="#0D1420" stroke="#2a3a4a" stroke-width="1.5"/>
        <rect id="sim-batt-fill" x="2" y="2" width="0" height="40" rx="3" fill="#34D399"/>
        <rect x="80" y="14" width="5" height="16" rx="2" fill="#2a3a4a"/>
        <text id="sim-batt-pct-txt" x="40" y="27" text-anchor="middle" fill="#fff"
              font-size="11" font-family="JetBrains Mono" font-weight="700">--%</text>
        <text x="40" y="55" text-anchor="middle" fill="#7A96B0" font-size="9" font-family="JetBrains Mono">BATTERY</text>
        <text id="sim-batt-v-txt" x="40" y="66" text-anchor="middle" fill="#34D399" font-size="9" font-family="JetBrains Mono">--V</text>
      </g>

      <!-- Power line: battery → ESP32 -->
      <path d="M 695 342 H 540" stroke="#22D3EE" stroke-width="1.5"
            stroke-dasharray="6 5" fill="none" opacity="0.4"/>

      <!-- ── ESP32 BOARD ── -->
      <g transform="translate(430,305)">
        <rect x="0" y="0" width="110" height="70" rx="8" fill="#0D1420" stroke="#22D3EE" stroke-opacity="0.5"/>
        <text x="55" y="18" text-anchor="middle" fill="#22D3EE" font-size="11" font-family="JetBrains Mono">ESP32-S3</text>
        <!-- Mini OLED -->
        <rect x="10" y="26" width="90" height="34" rx="3" fill="#03080F" stroke="#1a2a3a"/>
        <text id="sim-oled-line1" x="55" y="40" text-anchor="middle" fill="#34D399" font-size="8" font-family="JetBrains Mono">LVL: --%</text>
        <text id="sim-oled-line2" x="55" y="52" text-anchor="middle" fill="#22D3EE" font-size="8" font-family="JetBrains Mono">PUMP: IDLE</text>
        <!-- LEDs -->
        <circle id="sim-led-g" cx="5"  cy="5" r="4" fill="#1a2a1a"/>
        <circle id="sim-led-r" cx="106" cy="5" r="4" fill="#2a1a1a"/>
      </g>

      <!-- ── ULTRASONIC PULSES ── -->
      <g id="sim-pulses" transform="translate(170,105)" opacity="0.8"></g>

      <!-- ── WATER TANK ── -->
      <g>
        <rect x="80" y="100" width="160" height="260" rx="4"
              fill="none" stroke="#4a6a7a" stroke-width="2" stroke-opacity="0.5"/>
        <g clip-path="url(#tankClip)">
          <rect id="sim-water" x="80" y="360" width="160" height="0" fill="url(#waterGrad)"/>
        </g>
        <!-- Float -->
        <circle id="sim-float" cx="225" cy="350" r="7" fill="#FFB020" stroke="#fff" stroke-opacity="0.3"/>
        <!-- Labels -->
        <text x="160" y="90"  text-anchor="middle" fill="#7A96B0" font-size="10" font-family="JetBrains Mono">SUMP TANK</text>
        <text id="sim-dist-lbl" x="160" y="382" text-anchor="middle" fill="#EAF2FA" font-size="12" font-family="JetBrains Mono" font-weight="700">--cm</text>
        <!-- Level marks -->
        <line x1="80" y1="152" x2="88" y2="152" stroke="#FB7185" stroke-width="1.5"/> <!-- 80% -->
        <text x="92" y="156" fill="#FB7185" font-size="8" font-family="JetBrains Mono">80%</text>
        <line x1="80" y1="308" x2="88" y2="308" stroke="#34D399" stroke-width="1.5"/> <!-- 20% -->
        <text x="92" y="312" fill="#34D399" font-size="8" font-family="JetBrains Mono">20%</text>
      </g>

      <!-- Signal line: ESP32 → sensor -->
      <path d="M 430 345 H 280" stroke="#7A96B0" stroke-width="1" stroke-dasharray="4 4" fill="none" opacity="0.5"/>

      <!-- ── RELAY ── -->
      <g transform="translate(280,305)">
        <rect x="0" y="0" width="55" height="30" rx="5" fill="#0D1420" stroke="#2a3a4a"/>
        <line id="sim-relay-flap" x1="8" y1="8" x2="26" y2="22" stroke="#FFB020" stroke-width="2.5" stroke-linecap="round"/>
        <circle cx="8" cy="22" r="3" fill="#4a6a7a"/>
        <circle cx="28" cy="22" r="3" fill="#4a6a7a"/>
        <text x="27" y="42" text-anchor="middle" fill="#7A96B0" font-size="9" font-family="JetBrains Mono">RELAY</text>
      </g>

      <!-- ── PUMP ── -->
      <g transform="translate(250,420)">
        <circle id="sim-pump-body" cx="20" cy="0" r="20" fill="#0D1420" stroke="#22D3EE" stroke-opacity="0.5"/>
        <g id="sim-pump-blades">
          <line x1="20" y1="-13" x2="20" y2="13" stroke="#22D3EE" stroke-width="3" stroke-linecap="round"/>
          <line x1="7"  y1="-7"  x2="33" y2="7"  stroke="#22D3EE" stroke-width="3" stroke-linecap="round"/>
          <line x1="7"  y1="7"   x2="33" y2="-7" stroke="#22D3EE" stroke-width="3" stroke-linecap="round"/>
        </g>
        <text x="20" y="34" text-anchor="middle" fill="#7A96B0" font-size="9" font-family="JetBrains Mono">PUMP</text>
        <!-- Outlet pipe -->
        <path d="M 40 0 H 700" stroke="#2a3a4a" stroke-width="10" fill="none" stroke-linecap="round"/>
        <path id="sim-flow-water" d="M 40 0 H 700" stroke="#22D3EE" stroke-width="4"
              fill="none" stroke-dasharray="12 16" opacity="0"/>
      </g>

      <!-- ── GSM TOWER ── -->
      <g transform="translate(560,380)">
        <line x1="0" y1="0" x2="0" y2="-55" stroke="#4a6a7a" stroke-width="2.5"/>
        <path d="M -14,-55 L 0,-75 L 14,-55" stroke="#22D3EE" stroke-width="2" fill="none"/>
        <path id="sim-gsm-wave1" d="M -20,-58 Q 0,-72 20,-58" stroke="#22D3EE22" stroke-width="1.5" fill="none"/>
        <path id="sim-gsm-wave2" d="M -28,-62 Q 0,-82 28,-62" stroke="#22D3EE22" stroke-width="1.5" fill="none"/>
        <text x="0" y="16" text-anchor="middle" fill="#7A96B0" font-size="9" font-family="JetBrains Mono">SIM800L</text>
        <text id="sim-signal-txt" x="0" y="27" text-anchor="middle" fill="#22D3EE" font-size="9" font-family="JetBrains Mono">-- bars</text>
      </g>

      <!-- SMS Toast -->
      <g id="sim-sms-toast" opacity="0" transform="translate(580,60)">
        <rect x="0" y="0" width="200" height="46" rx="8" fill="rgba(52,211,153,0.15)" stroke="#34D399" stroke-width="1"/>
        <text x="14" y="18" fill="#34D399" font-size="10" font-family="JetBrains Mono">💬 SMS SENT</text>
        <text id="sim-sms-text" x="14" y="34" fill="#34D399" font-size="9" font-family="JetBrains Mono">--</text>
      </g>
    `;

    // Build sun rays
    const raysG = document.getElementById('sim-rays');
    for (let i = 0; i < 8; i++) {
      const a = (i / 8) * Math.PI * 2;
      const l = document.createElementNS(SVG_NS, 'line');
      l.setAttribute('x1', 860 + Math.cos(a) * 34);
      l.setAttribute('y1', 80  + Math.sin(a) * 34);
      l.setAttribute('x2', 860 + Math.cos(a) * 46);
      l.setAttribute('y2', 80  + Math.sin(a) * 46);
      raysG.appendChild(l);
    }

    // Animate sun rays continuously
    animateSunRays();
    animateGsmWaves();
  }

  // ── Sun ray rotation via requestAnimationFrame ───────────────
  let sunAngle = 0;
  function animateSunRays() {
    const raysG = document.getElementById('sim-rays');
    if (!raysG) return;
    sunAngle += 0.2;
    raysG.setAttribute('transform', `rotate(${sunAngle} 860 80)`);
    requestAnimationFrame(animateSunRays);
  }

  // ── GSM wave pulse ───────────────────────────────────────────
  function animateGsmWaves() {
    const w1 = document.getElementById('sim-gsm-wave1');
    const w2 = document.getElementById('sim-gsm-wave2');
    if (!w1 || !w2) return;

    let step = 0;
    setInterval(() => {
      step = (step + 1) % 4;
      w1.setAttribute('stroke', step === 1 || step === 3 ? '#22D3EE88' : '#22D3EE22');
      w2.setAttribute('stroke', step === 2 || step === 3 ? '#22D3EE88' : '#22D3EE22');
    }, 500);
  }

  // ── Ultrasonic pulse animation ───────────────────────────────
  let pulseInterval = null;
  function startPulses() {
    if (pulseInterval) return;
    pulseInterval = setInterval(emitPulse, 1800);
  }

  function emitPulse() {
    const g = document.getElementById('sim-pulses');
    if (!g) return;
    const arc = document.createElementNS(SVG_NS, 'path');
    arc.setAttribute('d', 'M -24 0 Q 0 16 24 0');
    arc.setAttribute('stroke', '#22D3EE');
    arc.setAttribute('stroke-width', '2');
    arc.setAttribute('fill', 'none');
    arc.setAttribute('opacity', '1');
    g.appendChild(arc);

    let y = 0, opacity = 1;
    const tick = setInterval(() => {
      y += 5; opacity -= 0.05;
      arc.setAttribute('transform', `translate(0,${y})`);
      arc.setAttribute('opacity', Math.max(0, opacity));
      if (opacity <= 0) { clearInterval(tick); arc.remove(); }
    }, 30);
  }

  // ── SMS toast ────────────────────────────────────────────────
  let smsTimer = null;
  function showSmsToast(text) {
    const g  = document.getElementById('sim-sms-toast');
    const tg = document.getElementById('sim-sms-text');
    if (!g || !tg) return;
    tg.textContent = text.substring(0, 28);
    g.setAttribute('opacity', '1');
    clearTimeout(smsTimer);
    smsTimer = setTimeout(() => g.setAttribute('opacity', '0'), 3500);
  }

  // ── Flow line animation ──────────────────────────────────────
  let flowOffset = 0;
  let flowRunning = false;
  function animateFlow(on) {
    const el = document.getElementById('sim-flow-water');
    if (!el) return;
    if (!on) { el.setAttribute('opacity', '0'); flowRunning = false; return; }
    el.setAttribute('opacity', '0.9');
    flowRunning = true;
    (function tick() {
      if (!flowRunning) return;
      flowOffset -= 2;
      el.setAttribute('stroke-dashoffset', flowOffset);
      requestAnimationFrame(tick);
    })();
  }

  // ── Pump spin ────────────────────────────────────────────────
  let pumpAngle = 0;
  let pumpRunning = false;
  function animatePump(on) {
    pumpRunning = on;
    if (!on) return;
    const blades = document.getElementById('sim-pump-blades');
    (function tick() {
      if (!pumpRunning) return;
      pumpAngle += 6;
      if (blades) blades.setAttribute('transform', `rotate(${pumpAngle} 20 0)`);
      requestAnimationFrame(tick);
    })();
  }

  // ── Main state update ─────────────────────────────────────────
  function update(d) {
    if (!built) return;

    // Battery fill (width 0-76px out of 80px body)
    const battFill = document.getElementById('sim-batt-fill');
    if (battFill) {
      const w = Math.max(0, (d.batteryPct / 100) * 76);
      battFill.setAttribute('width', w);
      battFill.setAttribute('fill', d.batteryPct < 20 ? '#FB7185' : d.batteryPct < 50 ? '#FFB020' : '#34D399');
    }
    setSimEl('sim-batt-pct-txt', `${d.batteryPct}%`);
    setSimEl('sim-batt-v-txt',   `${parseFloat(d.batteryVoltage).toFixed(2)}V`);
    setSimEl('sim-solar-v',      d.solarVoltage > 0 ? `${parseFloat(d.solarVoltage).toFixed(1)}V` : '--V');

    // Charge flow line
    const chargeLine = document.getElementById('sim-charge-line');
    if (chargeLine) chargeLine.setAttribute('opacity', d.isCharging ? '0.8' : '0.1');

    // Water tank
    const waterEl = document.getElementById('sim-water');
    if (waterEl) {
      const h = (d.waterLevelPct / 100) * 260;
      waterEl.setAttribute('height', h);
      waterEl.setAttribute('y', 360 - h);
    }

    // Float position
    const floatEl = document.getElementById('sim-float');
    if (floatEl) {
      const cy = 352 - (d.waterLevelPct / 100) * 250;
      floatEl.setAttribute('cy', cy);
      floatEl.setAttribute('fill', d.floatTriggered ? '#FFB020' : '#4a6a7a');
    }

    // Distance label
    setSimEl('sim-dist-lbl', `${parseFloat(d.distanceCm).toFixed(0)}cm`);

    // Relay flap
    const flap = document.getElementById('sim-relay-flap');
    if (flap) {
      flap.setAttribute('stroke', d.relayOn ? '#34D399' : '#FFB020');
      flap.setAttribute('transform', d.relayOn ? 'rotate(-25 8 22)' : '');
    }

    // Pump
    const pump = document.getElementById('sim-pump-body');
    if (pump) pump.setAttribute('stroke', d.pumpOn ? '#34D399' : '#22D3EE');

    if (d.pumpOn && !pumpRunning) {
      pumpRunning = true;
      animatePump(true);
      animateFlow(true);
    } else if (!d.pumpOn && pumpRunning) {
      pumpRunning = false;
      animateFlow(false);
    }

    // LEDs
    const ledG = document.getElementById('sim-led-g');
    const ledR = document.getElementById('sim-led-r');
    if (ledG) ledG.setAttribute('fill', d.greenLed ? '#34D399' : '#1a2a1a');
    if (ledR) ledR.setAttribute('fill', d.redLed   ? '#FB7185' : '#2a1a1a');

    // OLED mini
    setSimEl('sim-oled-line1', `LVL: ${parseFloat(d.waterLevelPct).toFixed(0)}%`);
    setSimEl('sim-oled-line2', `PUMP: ${d.pumpOn ? 'RUN' : 'IDLE'}`);

    // Signal
    setSimEl('sim-signal-txt', `${d.signalBars}/5 bars`);

    // SMS toast when count changes
    if (d.lastSms && d.lastSms !== Sim._lastSms) {
      showSmsToast(d.lastSms);
      Sim._lastSms = d.lastSms;
    }
  }

  function setSimEl(id, val) {
    const el = document.getElementById(id);
    if (el) el.textContent = val;
  }

  // ── Public init ──────────────────────────────────────────────
  function init() {
    buildScene();
    startPulses();
  }

  // Persist last SMS for change detection
  Sim._lastSms = '';

  return { init, update, _lastSms: '' };
})();
