#pragma once

#include <Arduino.h>

// Single page web interface. Self-contained (no CDN) so that it also works
// on the fallback access point, without Internet access.
// The LED legend below must match the colour code defined in led.cpp.

static const char WEB_PAGE[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="fr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>MqttAirQSensor</title>
<style>
:root{
  --bg:#0a0f1c;--card:rgba(255,255,255,.045);--line:rgba(255,255,255,.09);
  --text:#e8ecf4;--muted:#8a94a8;--accent:#2dd4bf;--accent2:#38bdf8;
  --q1:#22c55e;--q2:#84cc16;--q3:#eab308;--q4:#f97316;--q5:#ef4444;
  --radius:18px;
}
*{box-sizing:border-box}
html,body{margin:0}
body{
  font:15px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,Ubuntu,sans-serif;color:var(--text);
  background:radial-gradient(1200px 600px at 10% -10%,rgba(45,212,191,.13),transparent 60%),
             radial-gradient(900px 500px at 110% 10%,rgba(56,189,248,.10),transparent 60%),var(--bg);
  min-height:100vh;
}
.wrap{max-width:1040px;margin:0 auto;padding:20px 16px 48px}
header{display:flex;align-items:center;gap:14px;flex-wrap:wrap}
.logo{width:42px;height:42px;border-radius:12px;display:grid;place-items:center;
  background:linear-gradient(135deg,var(--accent),var(--accent2));box-shadow:0 6px 24px rgba(45,212,191,.25)}
.logo svg{width:24px;height:24px}
h1{font-size:20px;margin:0;letter-spacing:.2px}
.sub{color:var(--muted);font-size:13px}
.pills{margin-left:auto;display:flex;gap:8px;flex-wrap:wrap}
.pill{display:flex;align-items:center;gap:7px;padding:6px 11px;border-radius:999px;background:var(--card);
  border:1px solid var(--line);font-size:13px;white-space:nowrap}
.dot{width:8px;height:8px;border-radius:50%;background:var(--muted)}
.dot.ok{background:var(--q1);box-shadow:0 0 8px var(--q1)}
.dot.warn{background:var(--q3)}.dot.bad{background:var(--q5)}
nav{display:flex;gap:6px;margin:22px 0 18px;padding:5px;background:var(--card);border:1px solid var(--line);
  border-radius:14px;overflow-x:auto}
nav button{flex:1;min-width:max-content;border:0;background:none;color:var(--muted);font:inherit;font-weight:600;
  padding:10px 14px;border-radius:10px;cursor:pointer;transition:.2s}
nav button.active{background:rgba(255,255,255,.09);color:var(--text)}
nav button:hover{color:var(--text)}
.tab{display:none}.tab.active{display:block;animation:fade .25s}
@keyframes fade{from{opacity:0;transform:translateY(4px)}to{opacity:1}}
.grid{display:grid;gap:16px}
.g-hero{grid-template-columns:minmax(260px,1fr) 2fr}
.g-4{grid-template-columns:repeat(2,1fr)}
.g-2{grid-template-columns:1fr 1fr}
@media(max-width:780px){.g-hero,.g-2{grid-template-columns:1fr}}
.grid>*{min-width:0}
@media(max-width:480px){.wrap{padding:14px 10px 40px}.card{padding:16px}.metric .v{font-size:28px}
  .pills{margin-left:0;width:100%}.gauge svg{width:160px;height:160px}}
.card{background:var(--card);border:1px solid var(--line);border-radius:var(--radius);padding:20px;
  backdrop-filter:blur(8px)}
.card h2{font-size:13px;text-transform:uppercase;letter-spacing:1.2px;color:var(--muted);margin:0 0 14px;font-weight:600}
.gauge{display:flex;flex-direction:column;align-items:center;text-align:center}
.gauge svg{width:190px;height:190px}
.gauge .big{font-size:52px;font-weight:700;fill:var(--text)}
.gauge .small{font-size:13px;fill:var(--muted)}
#aqiArc{transition:stroke-dasharray .8s,stroke .8s}
.aqi-label{font-size:22px;font-weight:700;margin-top:6px}
.note{color:var(--muted);font-size:13px;margin-top:6px}
.badge{display:inline-block;padding:3px 9px;border-radius:999px;font-size:12px;font-weight:600;margin-top:8px;
  background:rgba(34,211,238,.13);color:#67e8f9}
.metric{position:relative;overflow:hidden}
.metric .k{color:var(--muted);font-size:13px;display:flex;align-items:center;gap:8px}
.metric .v{font-size:34px;font-weight:700;margin:6px 0 2px;letter-spacing:-.5px}
.metric .v small{font-size:15px;color:var(--muted);font-weight:500;margin-left:4px}
.metric .d{font-size:13px;color:var(--muted)}
.bar{height:6px;border-radius:6px;background:rgba(255,255,255,.07);margin-top:12px;overflow:hidden}
.bar i{display:block;height:100%;width:0;border-radius:6px;transition:width .8s,background .8s}
.ico{width:18px;height:18px;opacity:.85}
.ledbox{display:flex;align-items:center;gap:18px;margin-bottom:16px}
.led{width:54px;height:54px;border-radius:50%;flex:none;position:relative;
  background:radial-gradient(circle at 35% 30%,#fff8,transparent 45%),var(--led,#555);
  box-shadow:0 0 var(--glow,22px) calc(var(--glow,22px)/6) var(--led,#555),inset 0 -6px 12px rgba(0,0,0,.35)}
.led.blink{animation:blink 2s steps(1) infinite}
.led.blinkfast{animation:blink .4s steps(1) infinite}
.led.pulse{animation:pulse 2s ease-in-out infinite}
@keyframes blink{50%{opacity:.12;box-shadow:none}}
@keyframes pulse{0%,100%{opacity:.3}50%{opacity:1}}
.ledtitle{font-size:18px;font-weight:700}
.led{filter:brightness(var(--lb,1));opacity:var(--lo,1);transition:filter .3s,opacity .3s,box-shadow .3s}
.bright{padding:12px 14px;border-radius:12px;background:rgba(0,0,0,.2);border:1px solid var(--line);margin-bottom:14px}
.bright .t{display:flex;align-items:center;justify-content:space-between;font-size:14px;font-weight:600}
.bright .t span{font-variant-numeric:tabular-nums;color:var(--accent)}
.bright .scl{display:flex;justify-content:space-between;font-size:11px;color:var(--muted)}
.rgbout{display:flex;gap:6px;margin-top:8px;font-size:12px;color:var(--muted);align-items:center;flex-wrap:wrap}
.rgbout i{font-style:normal;padding:2px 8px;border-radius:6px;background:rgba(255,255,255,.06);font-variant-numeric:tabular-nums}
.rgbout .sw{width:14px;height:14px;border-radius:4px;border:1px solid var(--line)}
.legend{list-style:none;margin:0;padding:0;display:grid;gap:4px}
.legend li{display:flex;align-items:center;gap:10px;padding:7px 10px;border-radius:10px;font-size:14px;
  border:1px solid transparent;transition:.3s}
.legend li.cur{background:rgba(255,255,255,.07);border-color:var(--line)}
.legend .sw{width:14px;height:14px;border-radius:50%;flex:none}
.legend .m{margin-left:auto;color:var(--muted);font-size:12px}
.legend-notes{margin-top:10px;font-size:13px;color:var(--muted)}
.scale{padding:10px 10px 4px;border-radius:10px;border:1px solid transparent;transition:.3s;margin-bottom:4px}
.scale.cur{background:rgba(255,255,255,.07);border-color:var(--line)}
.scale .t{display:flex;justify-content:space-between;font-size:14px;margin-bottom:8px}
.scale .t span{color:var(--muted);font-size:12px}
.grad{position:relative;height:12px;border-radius:12px;
  background:linear-gradient(90deg,#22c55e,#84cc16 25%,#eab308 50%,#f97316 75%,#ef4444)}
.grad b{position:absolute;top:50%;width:18px;height:18px;border-radius:50%;border:3px solid #fff;
  transform:translate(-50%,-50%);left:0;box-shadow:0 0 0 2px rgba(0,0,0,.35),0 2px 8px rgba(0,0,0,.5);
  transition:left .8s,background .8s;display:none}
.grad-l{display:flex;justify-content:space-between;font-size:11px;color:var(--muted);margin-top:6px}
.kv{display:grid;grid-template-columns:auto 1fr;gap:8px 14px;font-size:14px}
.kv dt{color:var(--muted)}.kv dd{margin:0;text-align:right;word-break:break-all}
form{display:grid;gap:14px}
label{display:grid;gap:6px;font-size:13px;color:var(--muted);font-weight:600}
input[type=text],input[type=password],input[type=number]{
  width:100%;padding:11px 13px;border-radius:11px;border:1px solid var(--line);background:rgba(0,0,0,.25);
  color:var(--text);font:inherit;outline:none;transition:.2s}
input:focus{border-color:var(--accent);box-shadow:0 0 0 3px rgba(45,212,191,.18)}
.row{display:grid;grid-template-columns:2fr 1fr;gap:12px}
.check{display:flex;align-items:center;gap:8px;font-weight:500}
.pw{position:relative}.pw input{padding-right:70px}
.pw button{position:absolute;right:6px;top:50%;transform:translateY(-50%);background:none;border:0;color:var(--accent);
  font:inherit;font-size:12px;font-weight:600;cursor:pointer;padding:6px}
.btn{border:0;border-radius:11px;padding:11px 18px;font:inherit;font-weight:700;cursor:pointer;color:#06231f;
  background:linear-gradient(135deg,var(--accent),var(--accent2));transition:.2s}
.btn:hover{filter:brightness(1.1)}.btn:disabled{opacity:.5;cursor:default}
.btn.ghost{background:rgba(255,255,255,.07);color:var(--text);border:1px solid var(--line)}
.btn.danger{background:rgba(239,68,68,.15);color:#fca5a5;border:1px solid rgba(239,68,68,.35)}
.actions{display:flex;gap:10px;flex-wrap:wrap}
.nets{display:grid;gap:6px;max-height:280px;overflow:auto;margin-top:12px}
.net{display:flex;align-items:center;gap:10px;padding:10px 12px;border-radius:11px;background:rgba(0,0,0,.2);
  border:1px solid var(--line);cursor:pointer;transition:.2s}
.net:hover{border-color:var(--accent)}
.net .n{flex:1;font-weight:600}.net .r{color:var(--muted);font-size:12px}
.sig{display:inline-flex;align-items:flex-end;gap:2px;height:14px}
.sig i{width:3px;background:rgba(255,255,255,.18);border-radius:1px}
.sig i.on{background:var(--accent)}
.hint{font-size:13px;color:var(--muted);margin:0}
code{background:rgba(255,255,255,.07);padding:2px 6px;border-radius:6px;font-size:12.5px}
pre{background:rgba(0,0,0,.3);border:1px solid var(--line);border-radius:12px;padding:12px;font-size:12.5px;
  overflow:auto;margin:0;color:#c7d2fe}
input[type=range]{width:100%;accent-color:var(--accent)}
#toast{position:fixed;left:50%;bottom:22px;transform:translateX(-50%) translateY(30px);opacity:0;
  background:#111827;border:1px solid var(--line);padding:12px 18px;border-radius:12px;font-weight:600;
  transition:.3s;pointer-events:none;max-width:90vw;box-shadow:0 10px 30px rgba(0,0,0,.4)}
#toast.show{opacity:1;transform:translateX(-50%)}
#toast.err{border-color:rgba(239,68,68,.6);color:#fca5a5}
#offline{display:none;margin-top:14px;padding:10px 14px;border-radius:12px;background:rgba(239,68,68,.12);
  border:1px solid rgba(239,68,68,.35);color:#fca5a5;font-size:14px}
.file{display:flex;align-items:center;gap:12px;flex-wrap:wrap;padding:14px;border:1px dashed rgba(255,255,255,.18);
  border-radius:12px;background:rgba(0,0,0,.18);margin:12px 0}
.file input{display:none}
.file .fn{font-size:13px;color:var(--muted);word-break:break-all}
.ota-bar{height:10px;border-radius:10px;background:rgba(255,255,255,.07);overflow:hidden;margin:12px 0 0;display:none}
.ota-bar i{display:block;height:100%;width:0;background:linear-gradient(90deg,var(--accent),var(--accent2));transition:width .2s}
.ota-msg{font-size:13px;min-height:18px;margin-top:8px}
.ota-msg.err{color:#fca5a5}.ota-msg.ok{color:#6ee7b7}
a{color:var(--accent)}
footer{text-align:center;color:var(--muted);font-size:12px;margin-top:28px}
@media(prefers-reduced-motion:reduce){*,*::before,*::after{animation:none!important;transition:none!important}}
</style>
</head>
<body>
<div class="wrap">
<header>
  <div class="logo"><svg viewBox="0 0 24 24" fill="none" stroke="#06231f" stroke-width="2.2" stroke-linecap="round">
    <path d="M3 8h10a3 3 0 1 0-3-3"/><path d="M3 12h15a3 3 0 1 1-3 3"/><path d="M3 16h7"/></svg></div>
  <div><h1>MqttAirQSensor</h1><div class="sub" id="hostname">—</div></div>
  <div class="pills">
    <div class="pill"><span class="dot" id="wifiDot"></span><span id="wifiPill">Wi-Fi</span></div>
    <div class="pill"><span class="dot" id="mqttDot"></span><span id="mqttPill">MQTT</span></div>
  </div>
</header>
<div id="offline">Appareil injoignable — nouvelle tentative…</div>

<nav>
  <button data-tab="dash" class="active">Tableau de bord</button>
  <button data-tab="wifi">Wi-Fi</button>
  <button data-tab="mqtt">MQTT</button>
  <button data-tab="device">Appareil</button>
</nav>

<!-- ============================ DASHBOARD ============================ -->
<section class="tab active" id="tab-dash">
  <div class="grid g-hero">
    <div class="card gauge">
      <h2>Qualité de l'air (IQA UBA)</h2>
      <svg viewBox="0 0 140 140">
        <circle cx="70" cy="70" r="56" fill="none" stroke="rgba(255,255,255,.07)" stroke-width="12"/>
        <circle id="aqiArc" cx="70" cy="70" r="56" fill="none" stroke="#555" stroke-width="12" stroke-linecap="round"
          stroke-dasharray="0 352" transform="rotate(-90 70 70)"/>
        <text x="70" y="78" text-anchor="middle" class="big" id="aqiNum">–</text>
        <text x="70" y="100" text-anchor="middle" class="small">sur 5</text>
      </svg>
      <div class="aqi-label" id="aqiLabel">En attente…</div>
      <div id="validity"></div>
      <div class="note" id="age"></div>
    </div>
    <div class="grid g-4">
      <div class="card metric">
        <div class="k"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M14 14.8V4a2 2 0 1 0-4 0v10.8a4 4 0 1 0 4 0Z"/></svg>Température</div>
        <div class="v"><span id="temp">–</span><small>°C</small></div>
        <div class="d" id="tempD">&nbsp;</div>
        <div class="bar"><i id="tempB"></i></div>
      </div>
      <div class="card metric">
        <div class="k"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M12 3s6 6.5 6 11a6 6 0 0 1-12 0c0-4.5 6-11 6-11Z"/></svg>Humidité</div>
        <div class="v"><span id="hum">–</span><small>%</small></div>
        <div class="d" id="humD">&nbsp;</div>
        <div class="bar"><i id="humB"></i></div>
      </div>
      <div class="card metric">
        <div class="k"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M17.5 19a4.5 4.5 0 1 0-1.4-8.8A6 6 0 1 0 6 16.5"/><path d="M7 19h10"/></svg>eCO₂</div>
        <div class="v"><span id="eco2">–</span><small>ppm</small></div>
        <div class="d" id="eco2D">&nbsp;</div>
        <div class="bar"><i id="eco2B"></i></div>
      </div>
      <div class="card metric">
        <div class="k"><svg class="ico" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="7" cy="14" r="3"/><circle cx="16" cy="8" r="3"/><circle cx="17" cy="17" r="2"/></svg>COV totaux (TVOC)</div>
        <div class="v"><span id="tvoc">–</span><small>ppb</small></div>
        <div class="d" id="tvocD">&nbsp;</div>
        <div class="bar"><i id="tvocB"></i></div>
      </div>
    </div>
  </div>

  <div class="grid g-2" style="margin-top:16px">
    <div class="card">
      <h2>Voyant LED</h2>
      <div class="ledbox">
        <div class="led" id="led"></div>
        <div><div class="ledtitle" id="ledLabel">—</div><div class="note" id="ledMode"></div></div>
      </div>
      <div class="bright">
        <div class="t">Luminosité<span id="briVal">–</span></div>
        <input type="range" id="bri" min="0" max="255" aria-label="Luminosité de la LED">
        <div class="scl"><span>Éteinte</span><span>Maximum</span></div>
        <div class="rgbout">Sortie réelle de la LED :<span class="sw" id="outSw"></span>
          <i id="outR">R –</i><i id="outG">V –</i><i id="outB">B –</i></div>
      </div>
      <div class="scale" id="scale">
        <div class="t">Qualité de l'air (dégradé continu)<span id="scoreTxt"></span></div>
        <div class="grad"><b id="cursor"></b></div>
        <div class="grad-l"><span>Excellent</span><span>Bon</span><span>Moyen</span><span>Médiocre</span><span>Malsain</span></div>
      </div>
      <ul class="legend" id="legend"></ul>
      <div class="legend-notes">
        La couleur glisse progressivement du vert au rouge selon l'eCO₂ et le TVOC (le moins bon des deux).<br>
        Couleur de qualité d'air <b>clignotante</b> : broker MQTT non connecté.<br>
        Bref <b>flash blanc</b> : publication MQTT.
      </div>
    </div>
    <div class="card">
      <h2>Connexions</h2>
      <dl class="kv">
        <dt>Réseau Wi-Fi</dt><dd id="cSsid">—</dd>
        <dt>Adresse IP</dt><dd id="cIp">—</dd>
        <dt>Signal</dt><dd id="cRssi">—</dd>
        <dt>Point d'accès</dt><dd id="cAp">—</dd>
        <dt>Broker MQTT</dt><dd id="cBroker">—</dd>
        <dt>État MQTT</dt><dd id="cMqtt">—</dd>
        <dt>Topic</dt><dd id="cTopic">—</dd>
        <dt>Dernière publication</dt><dd id="cPub">—</dd>
        <dt>Messages publiés</dt><dd id="cCount">—</dd>
        <dt>En marche depuis</dt><dd id="cUp">—</dd>
      </dl>
    </div>
  </div>
</section>

<!-- ============================ WIFI ============================ -->
<section class="tab" id="tab-wifi">
  <div class="grid g-2">
    <div class="card">
      <h2>Connexion au réseau</h2>
      <form id="wifiForm">
        <label>Nom du réseau (SSID)<input type="text" name="ssid" id="wSsid" maxlength="32" required autocomplete="off"></label>
        <label>Mot de passe
          <div class="pw"><input type="password" name="pass" id="wPass" maxlength="63" autocomplete="new-password">
          <button type="button" data-toggle="wPass">Afficher</button></div>
        </label>
        <p class="hint" id="wPassHint"></p>
        <div class="actions"><button class="btn" type="submit">Enregistrer et redémarrer</button></div>
      </form>
    </div>
    <div class="card">
      <h2>Réseaux disponibles</h2>
      <div class="actions"><button class="btn ghost" id="scanBtn" type="button">Rechercher les réseaux</button></div>
      <div class="nets" id="nets"></div>
    </div>
  </div>
  <div class="card" style="margin-top:16px">
    <h2>Point d'accès de secours</h2>
    <p class="hint">Si le réseau configuré est introuvable pendant 20 s, l'appareil crée le réseau
      <code id="apName">MqttAirQSensor-XXXX</code> (mot de passe <code>airquality</code>).
      Connectez-vous-y : cette page s'ouvre automatiquement (sinon <code>http://192.168.4.1</code>).
      L'appareil réessaie le réseau configuré toutes les 2 minutes tant que personne n'est connecté au point d'accès.</p>
  </div>
</section>

<!-- ============================ MQTT ============================ -->
<section class="tab" id="tab-mqtt">
  <div class="grid g-2">
    <div class="card">
      <h2>Broker MQTT</h2>
      <form id="mqttForm">
        <div class="row">
          <label>Adresse (IP ou nom)<input type="text" name="host" id="mHost" maxlength="95" placeholder="192.168.1.10" autocomplete="off"></label>
          <label>Port<input type="number" name="port" id="mPort" min="1" max="65535" value="1883"></label>
        </div>
        <label>Utilisateur<input type="text" name="user" id="mUser" maxlength="64" autocomplete="off"></label>
        <label>Mot de passe
          <div class="pw"><input type="password" name="pass" id="mPass" maxlength="64" autocomplete="new-password">
          <button type="button" data-toggle="mPass">Afficher</button></div>
        </label>
        <label class="check" id="mClearWrap"><input type="checkbox" name="clear_pass" value="1"> Supprimer le mot de passe enregistré</label>
        <label>Topic<input type="text" name="topic" id="mTopic" maxlength="128" autocomplete="off"></label>
        <label>Intervalle de publication (secondes)<input type="number" name="interval" id="mInterval" min="5" max="3600" value="30"></label>
        <p class="hint">Laissez l'adresse vide pour désactiver MQTT. Les modifications s'appliquent sans redémarrage.</p>
        <div class="actions"><button class="btn" type="submit">Enregistrer</button></div>
      </form>
    </div>
    <div class="card">
      <h2>Message publié</h2>
      <p class="hint" style="margin-bottom:10px">Publié en JSON sur le topic configuré :</p>
<pre id="payload">{
  "timestamp": "2026-01-01T12:00:00Z",
  "eco2": 450,
  "tvoc": 38,
  "aqi": 1,
  "humidity": 45.2,
  "temperature": 21.4,
  "rssi": -61,
  "validity": 0
}</pre>
      <p class="hint" style="margin-top:10px"><code>validity</code> : 0 normal, 1 préchauffage, 2 démarrage initial, 3 invalide.</p>
    </div>
  </div>
</section>

<!-- ============================ DEVICE ============================ -->
<section class="tab" id="tab-device">
  <div class="grid g-2">
    <div class="card">
      <h2>Informations</h2>
      <dl class="kv">
        <dt>Firmware</dt><dd id="iVer">—</dd>
        <dt>Compilé le</dt><dd id="iBuilt">—</dd>
        <dt>Partition active</dt><dd id="iPart">—</dd>
        <dt>Identifiant</dt><dd id="iId">—</dd>
        <dt>Nom d'hôte</dt><dd id="iHost">—</dd>
        <dt>Capteur AHT21</dt><dd id="iAht">—</dd>
        <dt>Capteur ENS160</dt><dd id="iEns">—</dd>
        <dt>Mémoire libre</dt><dd id="iHeap">—</dd>
      </dl>
    </div>
    <div class="card">
      <h2>Mise à jour du firmware (OTA)</h2>
      <p class="hint">Choisir le fichier <code>MqttAirQSensor-vX.Y.Z-firmware.bin</code> d'une
        <a href="https://github.com/AlexandreLuce/MqttAirQSensor/releases/latest" target="_blank" rel="noopener">release</a>
        (pas le fichier <code>factory</code>). Les réglages sont conservés.</p>
      <div class="file">
        <label class="btn ghost" for="otaFile">Choisir un fichier…</label>
        <input type="file" id="otaFile" accept=".bin,application/octet-stream">
        <span class="fn" id="otaName">Aucun fichier sélectionné</span>
      </div>
      <div class="actions"><button class="btn" id="otaBtn" type="button" disabled>Installer la mise à jour</button></div>
      <div class="ota-bar" id="otaBarWrap"><i id="otaBar"></i></div>
      <div class="ota-msg" id="otaMsg"></div>
      <p class="hint" style="margin-top:8px">En cas de plantage au démarrage, l'appareil revient automatiquement à la version précédente.</p>
    </div>
  </div>
  <div class="card" style="margin-top:16px">
    <h2>Maintenance</h2>
    <div class="actions">
      <button class="btn ghost" id="restartBtn" type="button">Redémarrer</button>
      <button class="btn danger" id="resetBtn" type="button">Réinitialiser tous les réglages</button>
    </div>
  </div>
</section>

<footer>MqttAirQSensor · ENS160 + AHT21</footer>
</div>
<div id="toast"></div>

<script>
const $=id=>document.getElementById(id);
const LEGEND=[
  ["warmup","#22d3ee","Préchauffage du capteur","fixe"],
  ["boot","#f1f5f9","Démarrage / attente de mesure","fixe"],
  ["wifi","#3b82f6","Connexion au Wi-Fi","clignote"],
  ["ap","#a855f7","Point d'accès de configuration","respire"],
  ["error","#ef4444","Erreur capteur","clignote vite"],
  ["update","#f1f5f9","Mise à jour du firmware","clignote vite"]
];
const COLORS=Object.fromEntries(LEGEND.map(l=>[l[0],l[1]]));
const MODES={solid:"Fixe",blink:"Clignotement lent",blinkfast:"Clignotement rapide",pulse:"Respiration"};
const AQI_TXT=["Inconnu","Excellent","Bon","Moyen","Médiocre","Malsain"];
const AQI_COL=["#64748b","#22c55e","#84cc16","#eab308","#f97316","#ef4444"];
const VALIDITY=["","Préchauffage (≈3 min)","Démarrage initial (≈1 h)","Mesure invalide"];
/* same gradient as the LED (score 1..5), with screen-friendly colours */
const GRAD=[[34,197,94],[132,204,22],[234,179,8],[249,115,22],[239,68,68]];
function gradColor(s){
  const x=Math.min(4,Math.max(0,s-1)),i=Math.min(3,Math.floor(x)),f=x-i;
  return "rgb("+GRAD[i].map((c,k)=>Math.round(c+(GRAD[i+1][k]-c)*f)).join(",")+")";
}

$("legend").innerHTML=LEGEND.map(l=>`<li data-code="${l[0]}"><span class="sw" style="background:${l[1]};box-shadow:0 0 8px ${l[1]}"></span>${l[2]}<span class="m">${l[3]}</span></li>`).join("");

/* tabs */
function showTab(name){
  const b=document.querySelector(`nav button[data-tab="${name}"]`);if(!b)return;
  document.querySelectorAll("nav button").forEach(x=>x.classList.toggle("active",x===b));
  document.querySelectorAll(".tab").forEach(t=>t.classList.toggle("active",t.id==="tab-"+name));
  if(name==="wifi"&&!$("nets").children.length)scan();
}
document.querySelectorAll("nav button").forEach(b=>b.onclick=()=>{history.replaceState(null,"","#"+b.dataset.tab);showTab(b.dataset.tab);});
window.addEventListener("hashchange",()=>showTab(location.hash.slice(1)));
document.querySelectorAll("[data-toggle]").forEach(b=>b.onclick=()=>{
  const i=$(b.dataset.toggle);const s=i.type==="password";i.type=s?"text":"password";b.textContent=s?"Masquer":"Afficher";
});

let toastT;
function toast(msg,err){const t=$("toast");t.textContent=msg;t.className="show"+(err?" err":"");
  clearTimeout(toastT);toastT=setTimeout(()=>t.className=err?"err":"",4500);}

async function post(url,data,quiet){
  try{
    const r=await fetch(url,{method:"POST",body:new URLSearchParams(data)});
    const j=await r.json();if(!quiet||!j.ok)toast(j.message,!j.ok);return j.ok;
  }catch(e){toast("Erreur de communication avec l'appareil",true);return false;}
}

function fmtDur(s){
  if(s<60)return s+" s";if(s<3600)return Math.floor(s/60)+" min "+(s%60)+" s";
  const h=Math.floor(s/3600);if(h<48)return h+" h "+Math.floor(s%3600/60)+" min";return Math.floor(h/24)+" j "+(h%24)+" h";
}
function level(v,th){let i=0;while(i<th.length&&v>=th[i])i++;return i+1;}
function setBar(id,pct,col){const b=$(id);b.style.width=Math.max(3,Math.min(100,pct))+"%";b.style.background=col;}
function rssiTxt(r){return r>-55?"Excellent":r>-67?"Bon":r>-75?"Moyen":"Faible";}

function render(s){
  const d=s.device,w=s.wifi,m=s.mqtt,se=s.sensors,l=s.led;
  $("hostname").textContent=d.hostname+".local";
  /* pills */
  $("wifiDot").className="dot "+(w.connected?"ok":w.connecting?"warn":"bad");
  $("wifiPill").textContent=w.connected?w.ssid:w.ap?"Point d'accès":w.connecting?"Connexion…":"Hors ligne";
  $("mqttDot").className="dot "+(!m.enabled?"":m.connected?"ok":"bad");
  $("mqttPill").textContent="MQTT · "+m.state;

  /* AQI */
  const q=se.has_data?se.aqi:0;
  $("aqiNum").textContent=q||"–";
  $("aqiArc").setAttribute("stroke-dasharray",(q/5*351.9)+" 352");
  $("aqiArc").setAttribute("stroke",AQI_COL[q]);
  $("aqiLabel").textContent=se.has_data?AQI_TXT[q]:(se.ens_ok?"En attente…":"Capteur ENS160 absent");
  $("aqiLabel").style.color=AQI_COL[q];
  $("validity").innerHTML=se.has_data&&se.validity?`<span class="badge">${VALIDITY[se.validity]}</span>`:"";
  $("age").textContent=se.age!==undefined?"Mesure il y a "+fmtDur(se.age):"";

  /* metrics */
  if(se.temperature!==undefined){
    const t=se.temperature,h=se.humidity;
    $("temp").textContent=t.toFixed(1);
    $("tempD").textContent=t<17?"Frais":t<19?"Un peu frais":t<=24?"Confortable":t<=27?"Chaud":"Très chaud";
    setBar("tempB",(t-10)/25*100,t<17?"#38bdf8":t<=24?"#22c55e":t<=27?"#f97316":"#ef4444");
    $("hum").textContent=h.toFixed(1);
    $("humD").textContent=h<30?"Très sec":h<40?"Sec":h<=60?"Confortable":h<=70?"Humide":"Très humide";
    setBar("humB",h,h<30||h>70?"#f97316":h<40||h>60?"#eab308":"#22c55e");
  }else{["temp","hum"].forEach(k=>$(k).textContent="–");$("tempD").textContent=se.aht_ok?"":"Capteur AHT21 absent";}
  if(se.has_data){
    const e=level(se.eco2,[600,800,1000,1500]),v=level(se.tvoc,[65,220,660,2200]);
    $("eco2").textContent=se.eco2;$("eco2D").textContent=AQI_TXT[e];setBar("eco2B",(se.eco2-400)/1600*100,AQI_COL[e]);
    $("tvoc").textContent=se.tvoc;$("tvocD").textContent=AQI_TXT[v];setBar("tvocB",Math.log10(se.tvoc+1)/Math.log10(3000)*100,AQI_COL[v]);
  }

  /* LED */
  const isAqi=l.code.startsWith("aqi");
  const led=$("led");led.className="led "+l.mode;
  led.style.setProperty("--led",isAqi?gradColor(l.score):(COLORS[l.code]||l.color));
  if(!briEditing){$("bri").value=l.brightness;showBrightness(l.brightness);}
  const o=l.output;$("outR").textContent="R "+o[0];$("outG").textContent="V "+o[1];$("outB").textContent="B "+o[2];
  $("outSw").style.background=`rgb(${o.map(c=>Math.min(255,Math.round(c*255/Math.max(1,l.brightness)))).join(",")})`;
  $("outSw").style.opacity=o.some(c=>c>0)?1:.2;
  $("ledLabel").textContent=l.label;
  $("ledMode").textContent=(l.brightness===0?"LED éteinte (luminosité 0) · ":"")+(MODES[l.mode]||"");
  document.querySelectorAll("#legend li").forEach(li=>li.classList.toggle("cur",li.dataset.code===l.code));
  $("scale").classList.toggle("cur",isAqi);
  const cur=$("cursor");
  if(l.score!==undefined){
    cur.style.display="block";cur.style.left=((l.score-1)/4*100)+"%";cur.style.background=gradColor(l.score);
    $("scoreTxt").textContent="indice "+l.score.toFixed(1)+" / 5";
  }else{cur.style.display="none";$("scoreTxt").textContent="";}

  /* connections */
  $("cSsid").textContent=w.configured?w.ssid+(w.connected?"":" (non connecté)"):"Non configuré";
  $("cIp").textContent=w.ip||"—";
  $("cRssi").textContent=w.rssi!==undefined?w.rssi+" dBm · "+rssiTxt(w.rssi):"—";
  $("cAp").textContent=w.ap?`${w.ap_ssid} · ${w.ap_ip} · ${w.ap_clients} client(s)`:"Inactif";
  $("cBroker").textContent=m.enabled?m.host+":"+m.port:"Désactivé";
  $("cMqtt").textContent=m.state;
  $("cTopic").textContent=m.topic;
  $("cPub").textContent=m.last_publish!==undefined?"il y a "+fmtDur(m.last_publish):"—";
  $("cCount").textContent=m.count;
  $("cUp").textContent=fmtDur(d.uptime);

  /* device */
  $("iVer").textContent=d.version;$("iId").textContent=d.id;$("iHost").textContent=d.hostname;
  $("iAht").textContent=se.aht_ok?"OK":"Non détecté";$("iEns").textContent=se.ens_ok?"OK":"Non détecté";
  $("iHeap").textContent=Math.round(d.heap/1024)+" Ko";
  $("iBuilt").textContent=d.built||"—";
  $("iPart").textContent=(d.partition||"—")+(d.ota_pending?" · en validation":"");
  lastPartition=d.partition;
  otaFollow(d);
}

let otaBusy=false;
let lastPartition=null; /* running partition, as last reported */
let otaWatch=null;      /* partition of a new firmware waiting for its validation */
async function refresh(){
  if(otaBusy)return;
  try{
    const r=await fetch("/api/status",{cache:"no-store"});render(await r.json());$("offline").style.display="none";
  }catch(e){$("offline").style.display="block";}
}

async function loadConfig(){
  try{
    const c=await (await fetch("/api/config",{cache:"no-store"})).json();
    $("wSsid").value=c.wifi_ssid;
    $("wPass").placeholder=c.wifi_pass_set?"•••••••• (inchangé)":"";
    $("wPassHint").textContent=c.wifi_pass_set?"Laissez le mot de passe vide pour conserver celui enregistré.":"";
    $("mHost").value=c.mqtt_host;$("mPort").value=c.mqtt_port;$("mUser").value=c.mqtt_user;
    $("mPass").placeholder=c.mqtt_pass_set?"•••••••• (inchangé)":"";
    $("mClearWrap").style.display=c.mqtt_pass_set?"flex":"none";
    $("mTopic").value=c.mqtt_topic;$("mTopic").placeholder=c.mqtt_default_topic+" (par défaut)";
    $("mInterval").value=c.interval;
    $("bri").value=c.led_brightness;showBrightness(c.led_brightness);
    $("apName").textContent=c.ap_ssid;
  }catch(e){}
}

/* wifi */
let scanTimer;
async function scan(){
  $("scanBtn").disabled=true;$("scanBtn").textContent="Recherche…";
  try{
    const j=await (await fetch("/api/scan",{cache:"no-store"})).json();
    if(j.scanning){clearTimeout(scanTimer);scanTimer=setTimeout(scan,1500);return;}
    const n=j.networks.sort((a,b)=>b.rssi-a.rssi);
    $("nets").innerHTML=n.length?n.map(x=>{
      const bars=x.rssi>-55?4:x.rssi>-67?3:x.rssi>-75?2:1;
      return `<div class="net" data-ssid="${encodeURIComponent(x.ssid)}"><span class="sig">${[1,2,3,4].map(i=>`<i class="${i<=bars?"on":""}" style="height:${i*3+2}px"></i>`).join("")}</span><span class="n"></span><span class="r">${x.secure?"🔒 ":""}${x.rssi} dBm</span></div>`;
    }).join(""):'<p class="hint">Aucun réseau trouvé.</p>';
    document.querySelectorAll(".net").forEach(el=>{
      const ssid=decodeURIComponent(el.dataset.ssid);el.querySelector(".n").textContent=ssid;
      el.onclick=()=>{$("wSsid").value=ssid;$("wPass").value="";$("wPass").focus();};
    });
  }catch(e){toast("Échec de la recherche",true);}
  $("scanBtn").disabled=false;$("scanBtn").textContent="Rechercher les réseaux";
}
$("scanBtn").onclick=scan;

$("wifiForm").onsubmit=async e=>{
  e.preventDefault();
  if(!confirm("L'appareil va redémarrer pour rejoindre « "+$("wSsid").value+" ». Continuer ?"))return;
  if(await post("/api/wifi",new FormData(e.target)))
    toast("Redémarrage… Reconnectez-vous à votre réseau puis ouvrez http://"+$("hostname").textContent);
};
$("mqttForm").onsubmit=async e=>{
  e.preventDefault();
  if(await post("/api/mqtt",new FormData(e.target))){$("mPass").value="";loadConfig();refresh();}
};

/* LED brightness: the virtual LED follows the slider immediately */
let briT,briEditing=false;
function showBrightness(b){
  b=+b;
  $("briVal").textContent=b===0?"Éteinte":b+" / 255 · "+Math.max(1,Math.round(b/2.55))+" %";
  const led=$("led");
  led.style.setProperty("--lb",b===0?0.15:(0.7+0.3*Math.sqrt(b/255)).toFixed(2));
  led.style.setProperty("--lo",b===0?0.35:1);
  led.style.setProperty("--glow",b===0?"0px":Math.round(4+26*Math.sqrt(b/255))+"px");
}
$("bri").oninput=e=>{
  briEditing=true;showBrightness(e.target.value);clearTimeout(briT);
  briT=setTimeout(async()=>{await post("/api/device",{led_brightness:e.target.value},true);briEditing=false;refresh();},300);
};
/* firmware update */
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
function otaStatus(msg,kind){const m=$("otaMsg");m.textContent=msg;m.className="ota-msg"+(kind?" "+kind:"");}
function otaProgress(p){$("otaBarWrap").style.display="block";$("otaBar").style.width=p+"%";}
function otaHideBar(){$("otaBarWrap").style.display="none";}
function otaLock(on){otaBusy=on;$("otaBtn").disabled=on||!$("otaFile").files.length;$("otaFile").disabled=on;}
function otaClearFile(){$("otaFile").value="";$("otaName").textContent="Aucun fichier sélectionné";}
function otaFollow(d){
  if(!otaWatch||otaBusy)return;
  if(d.partition!==otaWatch){
    otaWatch=null;otaHideBar();
    otaStatus(`Le nouveau firmware s'est arrêté avant sa validation : retour automatique à la version ${d.version} (${d.partition}).`,"err");
  }else if(!d.ota_pending){
    otaWatch=null;
    otaStatus(`Mise à jour validée : version ${d.version} (${d.partition}).`,"ok");
  }
}
$("otaFile").onchange=()=>{
  const f=$("otaFile").files[0];
  $("otaName").textContent=f?`${f.name} · ${Math.round(f.size/1024)} Ko`:"Aucun fichier sélectionné";
  $("otaBtn").disabled=!f;otaStatus("");otaHideBar();otaWatch=null;
};
/* same checks as the device, to answer before sending the file */
async function checkImage(f){
  if(f.size<4096||f.size>0x640000)return "Taille inattendue pour un firmware.";
  const v=new DataView(await f.slice(0,64).arrayBuffer());
  if(v.getUint8(0)!==0xE9)return "Ce fichier n'est pas un firmware ESP32.";
  if(v.getUint16(12,true)!==9)return "Firmware prévu pour une autre puce que l'ESP32-S3.";
  if(v.getUint32(32,true)!==0xABCD5432)return "Image complète (factory) ou bootloader : choisir le fichier firmware.bin.";
  return "";
}
async function waitReboot(prevPart){
  const t0=Date.now();await sleep(5000);
  while(Date.now()-t0<120000){
    try{
      const s=await (await fetch("/api/status",{cache:"no-store"})).json();
      if(s.device.uptime<180){
        const d=s.device;
        otaClearFile();otaLock(false);
        if(d.partition===prevPart){
          /* an OTA image always goes to the other partition: back here means rollback */
          otaHideBar();
          otaStatus(`Le nouveau firmware n'a pas démarré correctement : retour automatique à la version ${d.version} (${d.partition}).`,"err");
        }else if(d.ota_pending){
          otaWatch=d.partition;
          otaStatus(`Mise à jour installée : version ${d.version} (${d.partition}). Validation automatique après 30 s de fonctionnement…`);
        }else{
          otaStatus(`Mise à jour réussie : version ${d.version} (${d.partition}).`,"ok");
        }
        render(s);
        return;
      }
    }catch(e){}
    await sleep(2000);
  }
  otaLock(false);otaStatus("L'appareil ne répond pas encore : rechargez la page dans un instant.","err");
}
$("otaBtn").onclick=async()=>{
  const f=$("otaFile").files[0];if(!f)return;
  const err=await checkImage(f);if(err){otaStatus(err,"err");return;}
  if(!confirm(`Installer ${f.name} ? L'appareil redémarrera à la fin.`))return;
  const prevPart=lastPartition;otaWatch=null;
  const fd=new FormData();fd.append("firmware",f,f.name);
  const x=new XMLHttpRequest();x.open("POST","/api/update");
  x.upload.onprogress=e=>{if(e.lengthComputable){const p=e.loaded/e.total*100;otaProgress(p);otaStatus(`Envoi… ${Math.round(p)} %`);}};
  x.onload=()=>{
    let j={};try{j=JSON.parse(x.responseText);}catch(e){}
    if(x.status===200&&j.ok){otaProgress(100);otaStatus("Installée. Redémarrage de l'appareil…");waitReboot(prevPart);}
    else{otaLock(false);otaHideBar();otaStatus(j.message||"Échec de la mise à jour.","err");}
  };
  x.onerror=()=>{otaLock(false);otaHideBar();otaStatus("Connexion interrompue pendant l'envoi.","err");};
  otaLock(true);otaProgress(0);otaStatus("Envoi…");x.send(fd);
};
$("restartBtn").onclick=()=>{if(confirm("Redémarrer l'appareil ?"))post("/api/restart",{});};
$("resetBtn").onclick=()=>{if(confirm("Effacer les réglages Wi-Fi et MQTT ? L'appareil redémarrera en point d'accès."))post("/api/reset",{});};

loadConfig();refresh();setInterval(refresh,3000);
if(location.hash)showTab(location.hash.slice(1));
</script>
</body>
</html>
)rawliteral";
