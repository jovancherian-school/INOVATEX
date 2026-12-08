// ESP32 + L298N Manual Wi-Fi Differential-Drive Controller
//
// Creates a WPA2-PSK Wi-Fi Access Point ("ESP-Controller") at http://192.168.4.1
// and serves a responsive web app to drive forward, backward, turn left/right,
// adjust drive speed & turn ratio live, and auto-stop on release or signal loss.
//
// Hardware pinout matches ../circuit_diagram.txt:
//   ENA -> GPIO 27 (Left PWM speed)   | IN1 -> GPIO 25 | IN2 -> GPIO 26
//   ENB -> GPIO 14 (Right PWM speed)  | IN3 -> GPIO 32 | IN4 -> GPIO 33
// IMPORTANT: Remove the ENA and ENB jumpers on the L298N for PWM speed control.

#include <Arduino.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <WiFi.h>

// ============================================================================
// Pin Mapping (matches ../circuit_diagram.txt)
// ============================================================================
constexpr uint8_t PIN_ENA = 27;  // Left motor enable / PWM
constexpr uint8_t PIN_IN1 = 25;  // Left motor direction 1
constexpr uint8_t PIN_IN2 = 26;  // Left motor direction 2

constexpr uint8_t PIN_ENB = 14;  // Right motor enable / PWM
constexpr uint8_t PIN_IN3 = 32;  // Right motor direction 1
constexpr uint8_t PIN_IN4 = 33;  // Right motor direction 2

// Set either flag to true if a motor spins backward when commanded forward (+).
constexpr bool LEFT_INVERT  = false;
constexpr bool RIGHT_INVERT = false;

// ============================================================================
// PWM & Safety Configuration
// ============================================================================
constexpr uint32_t PWM_FREQ_HZ  = 2000;  // 2 kHz suits L298N switching
constexpr uint8_t  PWM_RES_BITS = 8;     // 0..255 duty cycle
constexpr uint8_t  PWM_MAX_DUTY = 255;
constexpr uint8_t  PWM_CH_LEFT  = 0;     // Used only on ESP32 Arduino Core 2.x
constexpr uint8_t  PWM_CH_RIGHT = 1;

constexpr unsigned long COMMAND_TIMEOUT_MS = 450;  // Safety stop on signal loss

// ============================================================================
// SoftAP Network Configuration
// ============================================================================
constexpr char AP_SSID[] = "ESP-Controller";
constexpr char AP_PASS[] = "my_esp123";  // WPA2-PSK requires >= 8 characters
constexpr uint8_t AP_CHANNEL = 6;
constexpr uint8_t AP_MAX_CLIENTS = 4;
const IPAddress AP_IP(192, 168, 4, 1);
const IPAddress AP_GATEWAY(192, 168, 4, 1);
const IPAddress AP_SUBNET(255, 255, 255, 0);

constexpr uint16_t DNS_PORT = 53;
constexpr uint16_t HTTP_PORT = 80;

DNSServer dnsServer;
WebServer server(HTTP_PORT);

// ============================================================================
// Runtime State
// ============================================================================
int currentLeftPct = 0;
int currentRightPct = 0;
unsigned long lastCommandMs = 0;
bool watchdogTripped = false;

// ============================================================================
// Embedded Web App (PROGMEM)
// ============================================================================
const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<title>ESP Controller | Manual Drive</title>
<style>
@layer reset, base, components;

@layer reset {
  h1, h2, p { margin: 0; }
}

@layer base {
  :root {
    color-scheme: light dark;
    --bg: #f3f5f8;
    --surface: #ffffff;
    --surface-2: #e6ebf2;
    --text: #111827;
    --muted: #4b5563;
    --border: #cbd5e1;
    --accent: #0f62fe;
    --accent-text: #ffffff;
    --danger: #b91c1c;
    --danger-text: #ffffff;
    --ok: #15803d;
    --target-size: 24px;
    --radius: 14px;
    font-family: system-ui, -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif;
  }

  @media (prefers-color-scheme: dark) {
    :root {
      --bg: #0f172a;
      --surface: #1e293b;
      --surface-2: #334155;
      --text: #f8fafc;
      --muted: #cbd5e1;
      --border: #475569;
      --accent: #3b82f6;
      --danger: #dc2626;
      --ok: #22c55e;
    }
  }

  @media (pointer: coarse) {
    :root { --target-size: 44px; }
  }

  body {
    margin: 0;
    min-block-size: 100dvh;
    background: var(--bg);
    color: var(--text);
    overflow-wrap: break-word;
    padding:
      max(0.75rem, env(safe-area-inset-top, 0px))
      max(0.75rem, env(safe-area-inset-right, 0px))
      max(1rem, env(safe-area-inset-bottom, 0px))
      max(0.75rem, env(safe-area-inset-left, 0px));
    display: flex;
    flex-direction: column;
    align-items: center;
    gap: 0.9rem;
  }

  :where(button, input) {
    min-block-size: var(--target-size);
    min-inline-size: var(--target-size);
    font: inherit;
  }

  :where(button, input):focus-visible {
    outline: 3px solid CanvasText;
    outline-offset: 3px;
  }
}

@layer components {
  .shell {
    inline-size: min(100%, 34rem);
    display: flex;
    flex-direction: column;
    gap: 0.9rem;
  }

  .card {
    background: var(--surface);
    border: 1px solid var(--border);
    border-radius: var(--radius);
    padding: 0.95rem 1rem;
  }

  .top-bar {
    display: flex;
    flex-wrap: wrap;
    align-items: center;
    justify-content: space-between;
    gap: 0.5rem 0.75rem;
  }

  h1 {
    font-size: clamp(1.2rem, 1rem + 1vw, 1.5rem);
    text-wrap: balance;
  }

  h2 {
    font-size: 0.95rem;
    text-transform: uppercase;
    letter-spacing: 0.04em;
    color: var(--muted);
    margin-block-end: 0.75rem;
    text-wrap: balance;
  }

  .badge {
    display: inline-flex;
    align-items: center;
    gap: 0.4rem;
    padding: 0.25rem 0.65rem;
    border-radius: 999px;
    border: 1px solid var(--border);
    background: var(--surface-2);
    font-size: 0.85rem;
    font-weight: 600;
  }

  .badge[data-state="online"] { border-color: var(--ok); }
  .badge[data-state="moving"] { border-color: var(--accent); }
  .badge[data-state="warn"]   { border-color: var(--danger); }

  .telemetry {
    margin-block-start: 0.75rem;
    display: grid;
    grid-template-columns: repeat(3, minmax(0, 1fr));
    gap: 0.5rem;
  }

  .metric {
    background: var(--surface-2);
    border-radius: 10px;
    padding: 0.5rem 0.6rem;
    text-align: center;
  }

  .metric-label {
    display: block;
    font-size: 0.75rem;
    color: var(--muted);
  }

  .metric-val {
    font-size: 1.05rem;
    font-weight: 700;
    font-variant-numeric: tabular-nums;
  }

  .status-line {
    margin-block-start: 0.65rem;
    font-size: 0.88rem;
    color: var(--muted);
    text-wrap: pretty;
  }

  .dpad {
    display: grid;
    grid-template-columns: repeat(3, minmax(0, 1fr));
    gap: 0.65rem;
    max-inline-size: 21rem;
    margin-inline: auto;
  }

  .drive-btn {
    min-block-size: 4.5rem;
    min-inline-size: 4.5rem;
    border-radius: 14px;
    border: 1px solid var(--border);
    background: var(--surface-2);
    color: var(--text);
    font-weight: 700;
    cursor: pointer;
    user-select: none;
    -webkit-user-select: none;
    touch-action: manipulation;
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    gap: 0.2rem;
    padding: 0.5rem;
    transition: box-shadow 120ms ease-out, scale 120ms ease-out, background-color 120ms ease-out;
  }

  .drive-btn svg {
    inline-size: 1.45rem;
    block-size: 1.45rem;
    fill: currentColor;
  }

  .drive-btn span { font-size: 0.82rem; }

  .drive-btn.up    { grid-column: 2; grid-row: 1; }
  .drive-btn.left  { grid-column: 1; grid-row: 2; }
  .drive-btn.stop  {
    grid-column: 2;
    grid-row: 2;
    background: var(--danger);
    color: var(--danger-text);
    border-color: transparent;
  }
  .drive-btn.right { grid-column: 3; grid-row: 2; }
  .drive-btn.down  { grid-column: 2; grid-row: 3; }

  .drive-btn:hover:not(:disabled) {
    box-shadow: 0 3px 10px rgb(0 0 0 / 0.18);
  }

  .drive-btn:active,
  .drive-btn.is-active {
    scale: 0.96;
  }

  .drive-btn:not(.stop).is-active {
    background: var(--accent);
    color: var(--accent-text);
    border-color: transparent;
  }

  @media (prefers-reduced-motion: reduce) {
    .drive-btn { transition: none; }
    .drive-btn:active,
    .drive-btn.is-active { scale: 1; }
  }

  .hint {
    margin-block-start: 0.75rem;
    text-align: center;
    font-size: 0.82rem;
    color: var(--muted);
    text-wrap: pretty;
  }

  .control-group + .control-group {
    margin-block-start: 0.9rem;
    padding-block-start: 0.9rem;
    border-block-start: 1px solid var(--border);
  }

  .slider-head {
    display: flex;
    justify-content: space-between;
    align-items: baseline;
    gap: 0.5rem;
    margin-block-end: 0.35rem;
    font-weight: 600;
    font-size: 0.92rem;
  }

  input[type="range"] {
    inline-size: 100%;
    accent-color: var(--accent);
    cursor: pointer;
  }

  .presets {
    display: flex;
    flex-wrap: wrap;
    gap: 0.45rem;
    margin-block-start: 0.55rem;
  }

  .preset-btn {
    flex: 1 1 auto;
    padding: 0.45rem 0.65rem;
    border-radius: 10px;
    border: 1px solid var(--border);
    background: var(--surface-2);
    color: var(--text);
    font-size: 0.84rem;
    font-weight: 600;
    cursor: pointer;
  }

  .preset-btn[aria-pressed="true"] {
    background: var(--accent);
    color: var(--accent-text);
    border-color: transparent;
  }
}
</style>
</head>
<body>
<div class="shell">
  <header class="card">
    <div class="top-bar">
      <h1>ESP Controller</h1>
      <span id="conn-badge" class="badge" data-state="online">AP Ready (192.168.4.1)</span>
    </div>
    <div class="telemetry">
      <div class="metric">
        <span class="metric-label">Left Motor</span>
        <span id="left-val" class="metric-val">0%</span>
      </div>
      <div class="metric">
        <span class="metric-label">Action</span>
        <span id="action-val" class="metric-val">STOP</span>
      </div>
      <div class="metric">
        <span class="metric-label">Right Motor</span>
        <span id="right-val" class="metric-val">0%</span>
      </div>
    </div>
    <p id="status-msg" class="status-line" role="status" aria-live="polite">
      Hold a direction button or Arrow/WASD keys to drive. Release to stop.
    </p>
  </header>

  <main class="shell">
    <section class="card" aria-labelledby="drive-heading">
      <h2 id="drive-heading">Drive Pad</h2>
      <div class="dpad">
        <button type="button" class="drive-btn up" data-dir="fwd" aria-label="Forward">
          <svg aria-hidden="true" viewBox="0 0 24 24"><path d="M12 4l-7 8h4.5v8h5v-8H19z"/></svg>
          <span>Forward</span>
        </button>

        <button type="button" class="drive-btn left" data-dir="left" aria-label="Turn Left">
          <svg aria-hidden="true" viewBox="0 0 24 24"><path d="M4 12l8-7v4.5h8v5h-8V19z"/></svg>
          <span>Left</span>
        </button>

        <button type="button" class="drive-btn stop" id="stop-btn" aria-label="Emergency Stop">
          <svg aria-hidden="true" viewBox="0 0 24 24"><path d="M6 6h12v12H6z"/></svg>
          <span>STOP</span>
        </button>

        <button type="button" class="drive-btn right" data-dir="right" aria-label="Turn Right">
          <svg aria-hidden="true" viewBox="0 0 24 24"><path d="M20 12l-8 7v-4.5H4v-5h8V5z"/></svg>
          <span>Right</span>
        </button>

        <button type="button" class="drive-btn down" data-dir="back" aria-label="Backward">
          <svg aria-hidden="true" viewBox="0 0 24 24"><path d="M12 20l7-8h-4.5V4h-5v8H5z"/></svg>
          <span>Backward</span>
        </button>
      </div>
      <p class="hint">Keys: W/A/S/D or Arrows to move, Space to stop. Auto-stops after 450 ms if disconnected.</p>
    </section>

    <section class="card" aria-labelledby="tuning-heading">
      <h2 id="tuning-heading">Speed &amp; Turn Tuning</h2>

      <div class="control-group">
        <div class="slider-head">
          <label for="drive-speed">Drive Speed</label>
          <span id="drive-speed-out">80%</span>
        </div>
        <input id="drive-speed" type="range" min="30" max="100" step="5" value="80">
      </div>

      <div class="control-group">
        <div class="slider-head">
          <label for="turn-inner">Turn Inner Wheel Ratio</label>
          <span id="turn-inner-out">-100% (Pivot)</span>
        </div>
        <input id="turn-inner" type="range" min="-100" max="50" step="5" value="-100">
        <div class="presets" role="group" aria-label="Turn style presets">
          <button type="button" class="preset-btn" data-ratio="-100" aria-pressed="true">Pivot -100%</button>
          <button type="button" class="preset-btn" data-ratio="-50" aria-pressed="false">Test -50%</button>
          <button type="button" class="preset-btn" data-ratio="0" aria-pressed="false">Swing 0%</button>
          <button type="button" class="preset-btn" data-ratio="35" aria-pressed="false">Arc +35%</button>
        </div>
      </div>
    </section>
  </main>
</div>

<script>
(() => {
  const HEARTBEAT_MS = 150;

  const connBadge = document.getElementById("conn-badge");
  const leftVal = document.getElementById("left-val");
  const rightVal = document.getElementById("right-val");
  const actionVal = document.getElementById("action-val");
  const statusMsg = document.getElementById("status-msg");
  const speedSlider = document.getElementById("drive-speed");
  const speedOut = document.getElementById("drive-speed-out");
  const turnSlider = document.getElementById("turn-inner");
  const turnOut = document.getElementById("turn-inner-out");
  const stopBtn = document.getElementById("stop-btn");
  const dirButtons = Array.from(document.querySelectorAll(".drive-btn[data-dir]"));
  const presetButtons = Array.from(document.querySelectorAll(".preset-btn[data-ratio]"));

  let activeDir = null;
  let activePointerId = null;
  let heartbeatTimer = null;
  let cmdController = null;
  let commandSeq = 0;

  function describeRatio(ratio) {
    if (ratio === -100) return `${ratio}% (Pivot)`;
    if (ratio === -50) return `${ratio}% (Asymmetric)`;
    if (ratio === 0) return "0% (Swing)";
    if (ratio > 0) return `+${ratio}% (Arc)`;
    return `${ratio}%`;
  }

  function syncTuningUi() {
    speedOut.textContent = `${speedSlider.value}%`;
    const ratio = Number(turnSlider.value);
    turnOut.textContent = describeRatio(ratio);
    for (const btn of presetButtons) {
      btn.setAttribute("aria-pressed", String(Number(btn.dataset.ratio) === ratio));
    }
  }

  function computeMotorTargets(dir) {
    const speed = Number(speedSlider.value);
    const ratio = Number(turnSlider.value);
    const inner = Math.round((speed * ratio) / 100);

    switch (dir) {
      case "fwd":   return { l: speed, r: speed, label: "FORWARD" };
      case "back":  return { l: -speed, r: -speed, label: "BACKWARD" };
      case "left":  return { l: inner, r: speed, label: "LEFT" };
      case "right": return { l: speed, r: inner, label: "RIGHT" };
      default:      return { l: 0, r: 0, label: "STOP" };
    }
  }

  function formatPct(n) {
    return n > 0 ? `+${n}%` : `${n}%`;
  }

  function setUiState(l, r, label, state, message) {
    leftVal.textContent = formatPct(l);
    rightVal.textContent = formatPct(r);
    actionVal.textContent = label;
    connBadge.dataset.state = state;
    if (message) statusMsg.textContent = message;

    for (const btn of dirButtons) {
      btn.classList.toggle("is-active", btn.dataset.dir === activeDir);
    }
  }

  async function sendMotorCommand(l, r, label) {
    const seq = ++commandSeq;
    if (cmdController) cmdController.abort();
    cmdController = new AbortController();

    try {
      const res = await fetch(`/cmd?l=${l}&r=${r}`, {
        cache: "no-store",
        signal: cmdController.signal
      });
      if (!res.ok) throw new Error(`HTTP ${res.status}`);
      if (seq === commandSeq && activeDir !== null) {
        connBadge.textContent = "Driving";
        setUiState(l, r, label, "moving", `Commanding L ${formatPct(l)}, R ${formatPct(r)}.`);
      }
    } catch (err) {
      if (err.name === "AbortError") return;
      connBadge.textContent = "Link Lost";
      setUiState(0, 0, "STOP", "warn", "Connection interrupted. ESP32 watchdog stops motors automatically.");
    }
  }

  function sendCurrentDrive() {
    if (!activeDir) return;
    const { l, r, label } = computeMotorTargets(activeDir);
    setUiState(l, r, label, "moving");
    sendMotorCommand(l, r, label);
  }

  function startDrive(dir) {
    if (activeDir === dir && heartbeatTimer !== null) return;
    activeDir = dir;
    clearInterval(heartbeatTimer);
    sendCurrentDrive();
    heartbeatTimer = setInterval(sendCurrentDrive, HEARTBEAT_MS);
  }

  async function stopDrive(reason = "Stopped.") {
    activeDir = null;
    activePointerId = null;
    clearInterval(heartbeatTimer);
    heartbeatTimer = null;

    if (cmdController) {
      cmdController.abort();
      cmdController = null;
    }
    commandSeq++;

    setUiState(0, 0, "STOP", "online", reason);

    try {
      const res = await fetch("/stop", { cache: "no-store", keepalive: true });
      if (res.ok) {
        connBadge.textContent = "AP Ready (192.168.4.1)";
      }
    } catch {
      connBadge.textContent = "Link Lost";
      connBadge.dataset.state = "warn";
    }
  }

  for (const btn of dirButtons) {
    btn.addEventListener("pointerdown", (e) => {
      e.preventDefault();
      activePointerId = e.pointerId;
      if (btn.setPointerCapture) {
        try { btn.setPointerCapture(e.pointerId); } catch {}
      }
      startDrive(btn.dataset.dir);
    });

    const release = (e) => {
      if (activePointerId !== null && e.pointerId !== activePointerId) return;
      stopDrive();
    };
    btn.addEventListener("pointerup", release);
    btn.addEventListener("pointercancel", release);
    btn.addEventListener("lostpointercapture", release);
    btn.addEventListener("contextmenu", (e) => e.preventDefault());
  }

  stopBtn.addEventListener("click", () => stopDrive("Emergency stop pressed."));

  const keyToDir = {
    ArrowUp: "fwd", w: "fwd", W: "fwd",
    ArrowDown: "back", s: "back", S: "back",
    ArrowLeft: "left", a: "left", A: "left",
    ArrowRight: "right", d: "right", D: "right"
  };

  window.addEventListener("keydown", (e) => {
    if (e.code === "Space") {
      e.preventDefault();
      stopDrive("Emergency stop (Space).");
      return;
    }
    const dir = keyToDir[e.key];
    if (!dir || e.repeat) return;
    e.preventDefault();
    startDrive(dir);
  });

  window.addEventListener("keyup", (e) => {
    const dir = keyToDir[e.key];
    if (dir && activeDir === dir) stopDrive();
  });

  window.addEventListener("blur", () => { if (activeDir) stopDrive("Stopped (window lost focus)."); });
  document.addEventListener("visibilitychange", () => {
    if (document.hidden && activeDir) stopDrive("Stopped (tab hidden).");
  });

  speedSlider.addEventListener("input", () => {
    syncTuningUi();
    if (activeDir) sendCurrentDrive();
  });

  turnSlider.addEventListener("input", () => {
    syncTuningUi();
    if (activeDir) sendCurrentDrive();
  });

  for (const btn of presetButtons) {
    btn.addEventListener("click", () => {
      turnSlider.value = btn.dataset.ratio;
      syncTuningUi();
      if (activeDir) sendCurrentDrive();
    });
  }

  setInterval(async () => {
    if (activeDir !== null) return;
    try {
      const res = await fetch("/status", { cache: "no-store" });
      if (!res.ok) return;
      const data = await res.json();
      connBadge.textContent = `Connected (${data.stations} dev)`;
      connBadge.dataset.state = data.watchdog ? "warn" : "online";
      if (data.watchdog) {
        statusMsg.textContent = "Watchdog auto-stopped motors after signal drop.";
      }
    } catch {
      connBadge.textContent = "Disconnected";
      connBadge.dataset.state = "warn";
    }
  }, 2000);

  syncTuningUi();
})();
</script>
</body>
</html>)HTML";

// ============================================================================
// Motor Control Helpers
// ============================================================================
void initMotorPwm(uint8_t pin, uint8_t legacyChannel) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  (void)legacyChannel;
  ledcAttach(pin, PWM_FREQ_HZ, PWM_RES_BITS);
#else
  ledcSetup(legacyChannel, PWM_FREQ_HZ, PWM_RES_BITS);
  ledcAttachPin(pin, legacyChannel);
#endif
}

void writeMotorPwm(uint8_t pin, uint8_t legacyChannel, uint8_t duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  (void)legacyChannel;
  ledcWrite(pin, duty);
#else
  ledcWrite(legacyChannel, duty);
#endif
}

void applyMotorChannel(uint8_t pwmPin, uint8_t legacyChannel, uint8_t inA, uint8_t inB, int speedPct, bool invert) {
  int clamped = constrain(speedPct, -100, 100);
  if (invert) clamped = -clamped;

  if (clamped == 0) {
    digitalWrite(inA, LOW);
    digitalWrite(inB, LOW);
    writeMotorPwm(pwmPin, legacyChannel, 0);
    return;
  }

  const bool forward = clamped > 0;
  digitalWrite(inA, forward ? HIGH : LOW);
  digitalWrite(inB, forward ? LOW : HIGH);

  const uint8_t duty = static_cast<uint8_t>(map(abs(clamped), 0, 100, 0, PWM_MAX_DUTY));
  writeMotorPwm(pwmPin, legacyChannel, duty);
}

void setMotors(int leftPct, int rightPct) {
  currentLeftPct = constrain(leftPct, -100, 100);
  currentRightPct = constrain(rightPct, -100, 100);

  applyMotorChannel(PIN_ENA, PWM_CH_LEFT, PIN_IN1, PIN_IN2, currentLeftPct, LEFT_INVERT);
  applyMotorChannel(PIN_ENB, PWM_CH_RIGHT, PIN_IN3, PIN_IN4, currentRightPct, RIGHT_INVERT);

  lastCommandMs = millis();
  watchdogTripped = false;
}

void stopMotors(bool fromWatchdog = false) {
  currentLeftPct = 0;
  currentRightPct = 0;

  applyMotorChannel(PIN_ENA, PWM_CH_LEFT, PIN_IN1, PIN_IN2, 0, false);
  applyMotorChannel(PIN_ENB, PWM_CH_RIGHT, PIN_IN3, PIN_IN4, 0, false);

  watchdogTripped = fromWatchdog;
}

// ============================================================================
// HTTP Handlers
// ============================================================================
String buildStatusJson() {
  String json = "{";
  json += "\"l\":" + String(currentLeftPct);
  json += ",\"r\":" + String(currentRightPct);
  json += ",\"stations\":" + String(WiFi.softAPgetStationNum());
  json += ",\"watchdog\":" + String(watchdogTripped ? "true" : "false");
  json += ",\"uptimeMs\":" + String(millis());
  json += "}";
  return json;
}

void sendNoStoreHeaders() {
  server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
  server.sendHeader("Pragma", "no-cache");
}

void handleRoot() {
  sendNoStoreHeaders();
  server.send_P(200, "text/html; charset=utf-8", INDEX_HTML);
}

void handleCommand() {
  sendNoStoreHeaders();
  if (!server.hasArg("l") || !server.hasArg("r")) {
    server.send(400, "application/json", "{\"error\":\"Missing l or r parameter\"}");
    return;
  }

  const int leftPct = server.arg("l").toInt();
  const int rightPct = server.arg("r").toInt();
  setMotors(leftPct, rightPct);

  server.send(200, "application/json", buildStatusJson());
}

void handleStop() {
  sendNoStoreHeaders();
  stopMotors(false);
  server.send(200, "application/json", buildStatusJson());
}

void handleStatus() {
  sendNoStoreHeaders();
  server.send(200, "application/json", buildStatusJson());
}

void handleNotFound() {
  if (server.uri() == "/favicon.ico") {
    server.send(204, "text/plain", "");
    return;
  }
  // Redirect captive-portal checks and unknown paths to the controller root.
  server.sendHeader("Location", "http://192.168.4.1/", true);
  server.send(302, "text/plain", "");
}

// ============================================================================
// Arduino Setup & Loop
// ============================================================================
void setup() {
  Serial.begin(115200);

  pinMode(PIN_IN1, OUTPUT);
  pinMode(PIN_IN2, OUTPUT);
  pinMode(PIN_IN3, OUTPUT);
  pinMode(PIN_IN4, OUTPUT);

  initMotorPwm(PIN_ENA, PWM_CH_LEFT);
  initMotorPwm(PIN_ENB, PWM_CH_RIGHT);
  stopMotors(false);

  WiFi.mode(WIFI_AP);
  WiFi.setSleep(false);
  WiFi.softAPConfig(AP_IP, AP_GATEWAY, AP_SUBNET);

  const bool apStarted = WiFi.softAP(AP_SSID, AP_PASS, AP_CHANNEL, false, AP_MAX_CLIENTS);
  Serial.println();
  Serial.print("SoftAP start: ");
  Serial.println(apStarted ? "OK" : "FAILED");
  Serial.print("SSID: ");
  Serial.println(AP_SSID);
  Serial.print("Open in browser: http://");
  Serial.println(WiFi.softAPIP());

  dnsServer.start(DNS_PORT, "*", AP_IP);

  server.on("/", HTTP_GET, handleRoot);
  server.on("/cmd", HTTP_GET, handleCommand);
  server.on("/stop", HTTP_GET, handleStop);
  server.on("/status", HTTP_GET, handleStatus);
  server.onNotFound(handleNotFound);
  server.begin();
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();

  const bool isMoving = (currentLeftPct != 0 || currentRightPct != 0);
  if (isMoving) {
    const bool timedOut = (millis() - lastCommandMs) > COMMAND_TIMEOUT_MS;
    const bool noClient = (WiFi.softAPgetStationNum() == 0);
    if (timedOut || noClient) {
      stopMotors(timedOut);
      if (timedOut) {
        Serial.println("Safety watchdog: command timeout, motors stopped.");
      }
    }
  }
}
