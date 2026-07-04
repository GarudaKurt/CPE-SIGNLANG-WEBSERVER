#include <WiFi.h>
#include <WebServer.h>
#include <HTTPClient.h>
// Web server
// ─── WiFi Credentials ────────────────────────────────────────────────────────
const char* ssid     = "GlobeAtHome_E5003";
const char* password = "CB6069C3";


// ─── Globals ─────────────────────────────────────────────────────────────────
WebServer server(80);

// ─── HTML Page ───────────────────────────────────────────────────────────────
const char HTML_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="tl">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32 Phrase Sender</title>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', sans-serif;
      background: #0f1117; color: #e2e8f0;
      min-height: 100vh; padding: 1rem;
    }
    .container { max-width: 600px; margin: 0 auto; padding-bottom: 2rem; }
    .header { display: flex; align-items: center; gap: 12px; margin-bottom: 1.5rem; }
    .api-icon {
      width: 44px; height: 44px; background: #0f6e56;
      border-radius: 12px; display: flex; align-items: center;
      justify-content: center; font-size: 24px; flex-shrink: 0;
    }
    h1 { font-size: 20px; font-weight: 600; }
    .subtitle { font-size: 13px; color: #64748b; margin-top: 3px; }
    .status-bar {
      display: flex; align-items: center; gap: 12px;
      background: #1e2230; border: 1px solid #2d3148;
      border-radius: 12px; padding: 1rem;
      margin-bottom: 1.5rem; font-size: 13px; flex-wrap: wrap;
    }
    .dot { width: 10px; height: 10px; border-radius: 50%; background: #888; flex-shrink: 0; }
    .dot.on  { background: #1d9e75; animation: pulse 2s infinite; }
    .dot.err { background: #e24b4a; }
    @keyframes pulse { 0%,100%{opacity:1} 50%{opacity:0.4} }
    #statusText { flex: 1; color: #94a3b8; min-width: 150px; }
    .section-label {
      font-size: 11px; font-weight: 700; letter-spacing: 0.08em;
      color: #475569; text-transform: uppercase; margin-bottom: 0.8rem; margin-top: 1.5rem;
    }
    .grid {
      display: grid; 
      grid-template-columns: repeat(auto-fit, minmax(120px, 1fr));
      gap: 10px; margin-bottom: 1.5rem;
    }
    @media (min-width: 480px) {
      .grid { grid-template-columns: repeat(auto-fit, minmax(130px, 1fr)); }
    }
    @media (min-width: 640px) {
      .grid { grid-template-columns: repeat(auto-fit, minmax(145px, 1fr)); }
    }
    .phrase-btn {
      background: #1e2230; border: 1px solid #2d3148; border-radius: 10px;
      padding: 0.75rem; font-size: 13px; color: #e2e8f0;
      cursor: pointer; text-align: center; transition: all 0.12s; line-height: 1.4;
      min-height: 50px; display: flex; align-items: center; justify-content: center;
      flex-wrap: wrap;
    }
    .phrase-btn:hover  { background: #252a3a; border-color: #3d4460; }
    .phrase-btn:active { transform: scale(0.95); }
    .phrase-btn.sent   { border-color: #1d9e75; background: #0d2e25; color: #5dcaa5; }
    .log-section { margin-bottom: 1.5rem; }
    .log-box {
      background: #0a0c12; border: 1px solid #1e2230; border-radius: 10px;
      padding: 1rem; min-height: 100px; max-height: 200px;
      overflow-y: auto; font-family: 'Courier New', monospace;
    }
    .log-entry {
      font-size: 12px; padding: 4px 0;
      border-bottom: 1px solid #1a1e2a; display: flex; gap: 10px;
    }
    .log-entry:last-child { border-bottom: none; }
    .log-time  { color: #475569; flex-shrink: 0; font-weight: 500; }
    .log-msg   { color: #e2e8f0; flex: 1; word-break: break-word; }
    .log-ok    { color: #1d9e75; flex-shrink: 0; font-weight: 600; }
    .log-err   { color: #e24b4a; flex-shrink: 0; font-weight: 600; }
    .log-empty { font-size: 13px; color: #475569; font-style: italic; padding: 0.5rem 0; }
    .actions { display: flex; gap: 8px; flex-wrap: wrap; margin-top: 1rem; }
    .btn {
      background: transparent; border: 1px solid #2d3148;
      border-radius: 8px; padding: 0.6rem 1rem;
      font-size: 13px; color: #94a3b8; cursor: pointer;
      flex: 1; min-width: 100px;
      transition: all 0.12s;
    }
    @media (min-width: 480px) {
      .btn { flex: initial; }
    }
    .btn:hover         { background: #1e2230; color: #e2e8f0; }
    .btn-check         { border-color: #0f6e56; color: #5dcaa5; }
    .btn-check:hover   { background: #0d2e25; }
    .btn:disabled      { opacity: 0.5; cursor: not-allowed; }
    .toast {
      position: fixed; bottom: 20px; left: 50%; right: 20px;
      transform: translateX(-50%) translateY(60px);
      background: #1d9e75; color: #fff; font-size: 13px; font-weight: 600;
      padding: 0.75rem 1.25rem; border-radius: 20px;
      transition: transform 0.25s ease; pointer-events: none;
      text-align: center; max-width: calc(100% - 40px);
    }
    @media (min-width: 480px) {
      .toast { right: auto; max-width: 100%; white-space: nowrap; }
    }
    .toast.err  { background: #a32d2d; }
    .toast.show { transform: translateX(-50%) translateY(0); }
  </style>
</head>
<body>
<div class="container">
  <div class="header">
    <div>
      <h1>ESP32 Phrase Sender</h1>
      <div class="subtitle">Sends phrases to API</div>
    </div>
  </div>

  <div class="status-bar">
    <div class="dot" id="dot"></div>
    <span id="statusText">Checking API status…</span>
  </div>

  <div class="section-label">Filipino Phrases</div>
  <div class="grid" id="grid"></div>

  <div class="log-section">
    <div class="section-label">Send Log</div>
    <div class="log-box" id="logBox">
      <span class="log-empty">No messages sent yet.</span>
    </div>
  </div>

  <div class="actions">
    <button class="btn btn-check" id="checkBtn" onclick="checkStatus()">🔄 Check Status</button>
    <button class="btn" onclick="clearLog()">🗑️ Clear Log</button>
  </div>
</div>

<div class="toast" id="toast"></div>

<script>
  const phrases = [
    "Kamusta!", "Hindi", "Ang pangalan ko ay si", "San ka nakatira?", "Siya ay si", "Kamusta ka?",
    "Naiintindihan ko", "Salamat", "Ayos lang", "Kyle", "Oo", "Regulus", "Ako",
  ];

  const logs = [];
  const grid    = document.getElementById("grid");
  const logBox  = document.getElementById("logBox");

  phrases.forEach((p, i) => {
    const btn = document.createElement("button");
    btn.className  = "phrase-btn";
    btn.textContent = p;
    btn.id = "pbtn-" + i;
    btn.onclick = () => sendPhrase(p, i);
    grid.appendChild(btn);
  });

  function sendPhrase(text, idx) {
    const btn = document.getElementById("pbtn-" + idx);
    fetch("/send?msg=" + encodeURIComponent(text))
      .then(r => r.text())
      .then(res => {
        const ok = res.includes("OK");
        addLog(text, ok ? "Sent ✓" : "Failed ✗", ok);
        showToast(ok ? "Sent: " + text : "API error", !ok);
        btn.classList.add("sent");
        setTimeout(() => btn.classList.remove("sent"), 1000);
      })
      .catch(() => { 
        addLog(text, "Error ✗", false); 
        showToast("Network error", true); 
      });
  }

  function addLog(msg, status, ok) {
    const t = new Date().toTimeString().slice(0, 8);
    logs.unshift({ t, msg, status, ok });
    renderLog();
  }

  function renderLog() {
    if (!logs.length) { 
      logBox.innerHTML = '<span class="log-empty">No messages sent yet.</span>'; 
      return; 
    }
    logBox.innerHTML = logs.slice(0, 40).map(l =>
      `<div class="log-entry">
        <span class="log-time">${l.t}</span>
        <span class="log-msg">${l.msg}</span>
        <span class="${l.ok ? 'log-ok' : 'log-err'}">${l.status}</span>
      </div>`
    ).join("");
  }

  function clearLog() { 
    logs.length = 0; 
    renderLog(); 
  }

  function checkStatus() {
    fetch("/status")
      .then(r => r.text())
      .then(res => {
        const connected = res.includes("CONNECTED");
        document.getElementById("dot").className = "dot" + (connected ? " on" : "");
        document.getElementById("statusText").textContent = connected
          ? "API connected" : "API not responding";
      })
      .catch(() => {
        document.getElementById("dot").className = "dot err";
        document.getElementById("statusText").textContent = "API unreachable";
      });
  }

  function showToast(msg, isErr = false) {
    const t = document.getElementById("toast");
    t.textContent = msg;
    t.className = "toast" + (isErr ? " err" : "") + " show";
    setTimeout(() => t.className = "toast" + (isErr ? " err" : ""), 2500);
  }

  checkStatus();
  setInterval(checkStatus, 5000);
</script>
</body>
</html>
)rawliteral";

// ─── HTTP Handlers ────────────────────────────────────────────────────────────

void handleRoot() {
  server.send(200, "text/html", HTML_PAGE);
}

void handleSend() {
  if (!server.hasArg("msg")) {
    server.send(400, "text/plain", "ERROR: No message");
    return;
  }

  String msg = server.arg("msg");

  Serial.println("Sending to API: " + msg);

  HTTPClient http;
  // kani ilisan
  http.begin("http://192.168.254.199:5000/api/transcript");
  http.addHeader("Content-Type", "application/json");

  String payload = "{\"description\":\"" + msg + "\"}";

  int httpResponseCode = http.POST(payload);

  if (httpResponseCode > 0) {
    String response = http.getString();
    Serial.println(response);

    server.send(200, "text/plain", "OK: Sent to API");
  } else {
    Serial.print("HTTP Error: ");
    Serial.println(httpResponseCode);

    server.send(500, "text/plain", "FAIL: API Error");
  }

  http.end();
}

void handleStatus() {
  HTTPClient http;
  http.begin("http://192.168.254.199:5000/api/transcript");

  int httpCode = http.GET();

  if (httpCode == 200) {
    server.send(200, "text/plain", "CONNECTED");
  } else {
    server.send(200, "text/plain", "DISCONNECTED");
  }

  http.end();
}

// ─── Setup ────────────────────────────────────────────────────────────────────

void setup() {
  Serial.begin(115200);

  Serial.println("ESP32 Phrase Sender initialized");

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  Serial.print("Open browser at: http://");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/send", handleSend);
  server.on("/status", handleStatus);

  server.begin();
  Serial.println("Web server started. Ready for requests.");
}

// ─── Loop ─────────────────────────────────────────────────────────────────────

void loop() {
  server.handleClient();
  delay(10);
}
