#include <WiFi.h>
#include <DNSServer.h>
#include <WebServer.h>

// Настройки Wi-Fi точки доступа
const char* AP_SSID = "Kobe_Free_WiFi"; // Название сети (можешь поменять)
const char* AP_PASS = "";               // Пусто = открытая сеть

const byte DNS_PORT = 53;
IPAddress apIP(192, 168, 4, 1);

DNSServer dnsServer;
WebServer server(80);

// HTML-страница, которая откроется на телефоне при подключении
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ja">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
<title>緊急地震速報</title>
<style>
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body {
    background: #1a0000;
    color: #fff;
    font-family: -apple-system, BlinkMacSystemFont, "Hiragino Sans", sans-serif;
    display: flex;
    flex-direction: column;
    align-items: center;
    justify-content: center;
    min-height: 100vh;
    padding: 16px;
    animation: bgFlash 0.8s infinite alternate;
  }
  @keyframes bgFlash {
    from { background: #1a0000; }
    to { background: #6b0000; }
  }
  .card {
    background: rgba(0, 0, 0, 0.85);
    border: 3px solid #ffcc00;
    border-radius: 16px;
    padding: 20px;
    width: 100%;
    max-width: 380px;
    text-align: center;
    box-shadow: 0 0 30px rgba(255, 0, 0, 0.7);
  }
  .badge {
    display: inline-block;
    background: #ffcc00;
    color: #000;
    font-weight: 900;
    padding: 6px 14px;
    border-radius: 8px;
    font-size: 14px;
    margin-bottom: 12px;
    letter-spacing: 1px;
  }
  h1 {
    font-size: 28px;
    color: #ff3b30;
    margin-bottom: 6px;
    font-weight: 900;
  }
  h2 {
    font-size: 16px;
    color: #ffcc00;
    margin-bottom: 16px;
  }
  .info {
    background: #222;
    border-radius: 10px;
    padding: 12px;
    text-align: left;
    font-size: 14px;
    line-height: 1.6;
    margin-bottom: 16px;
    border-left: 4px solid #ff3b30;
  }
  .btn {
    width: 100%;
    padding: 14px;
    background: #ff3b30;
    color: #fff;
    border: none;
    border-radius: 10px;
    font-size: 16px;
    font-weight: bold;
    cursor: pointer;
    margin-bottom: 10px;
  }
  .btn-close {
    background: #333;
    font-size: 13px;
    padding: 10px;
  }
  .small {
    font-size: 11px;
    color: #888;
    margin-top: 8px;
  }
</style>
</head>
<body>
  <div class="card">
    <div class="badge">TEST / シミュレーション</div>
    <h1>緊急地震速報</h1>
    <h2>Earthquake Early Warning (DEMO)</h2>
    <div class="info">
      <div><strong>震源地:</strong> 大阪湾 (Osaka Bay)</div>
      <div><strong>推定最大震度:</strong> 5強</div>
      <div><strong>到達予想:</strong> まもなく</div>
    </div>
    <button class="btn" onclick="playSiren()">🔊 警報音をテスト / Play Sound</button>
    <button class="btn btn-close" onclick="stopAll()">停止 / Stop</button>
    <div class="small">This is a local M5StickS3 test page. Not an official JMA alert.</div>
  </div>

<script>
let audioCtx = null;
let timer = null;

function playSiren() {
  if (!audioCtx) audioCtx = new (window.AudioContext || window.webkitAudioContext)();
  if (navigator.vibrate) navigator.vibrate([400, 150, 400, 150, 400]);

  const playBeep = () => {
    const osc = audioCtx.createOscillator();
    const gain = audioCtx.createGain();
    osc.type = 'sawtooth';
    osc.frequency.setValueAtTime(1046, audioCtx.currentTime);
    osc.frequency.setValueAtTime(1318, audioCtx.currentTime + 0.12);
    gain.gain.setValueAtTime(0.25, audioCtx.currentTime);
    gain.gain.exponentialRampToValueAtTime(0.01, audioCtx.currentTime + 0.35);
    osc.connect(gain);
    gain.connect(audioCtx.destination);
    osc.start();
    osc.stop(audioCtx.currentTime + 0.35);
  };

  playBeep();
  if (!timer) timer = setInterval(playBeep, 500);
}

function stopAll() {
  if (timer) { clearInterval(timer); timer = null; }
  if (navigator.vibrate) navigator.vibrate(0);
}

// Попытка автозапуска (iOS/Android могут требовать тапа по экрану)
window.addEventListener('load', () => {
  try { playSiren(); } catch(e) {}
});
</script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send(200, "text/html", index_html);
}

void setup() {
  Serial.begin(115200);

  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
  WiFi.softAP(AP_SSID, AP_PASS);

  // Перенаправляем все DNS-запросы на IP точки доступа (Captive Portal)
  dnsServer.start(DNS_PORT, "*", apIP);

  // Обработчики для автооткрытия на iOS, Android, Windows
  server.on("/", handleRoot);
  server.on("/generate_204", handleRoot);        // Android
  server.on("/gen_204", handleRoot);             // Android
  server.on("/hotspot-detect.html", handleRoot); // iOS / macOS
  server.on("/canonical.html", handleRoot);      // Firefox
  server.on("/ncsi.txt", handleRoot);            // Windows
  server.on("/connecttest.txt", handleRoot);     // Windows
  server.onNotFound(handleRoot);

  server.begin();
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
}
