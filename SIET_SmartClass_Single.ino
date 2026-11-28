/*
  SIET Smart Classroom - ESP32
  Libraries: "DHT sensor library" + "Adafruit Unified Sensor" (Library Manager).
  Board: ESP32 Dev Module. The dashboard is built into this sketch: just press Upload.
  Join Wi-Fi "SIET-SmartClass" (password siet1234), open http://192.168.4.1

  Wiring
    DHT22 data    GPIO4        MQ135 AO   GPIO34
    Flame DO      GPIO35 (LOW = flame)    PIR OUT   GPIO27
    LDR divider   GPIO32 (higher = brighter; LDR to 3V3, 10k to GND)
    Relay IN1 Fan 16, IN2 Buzzer 17, IN3 Pump 18, IN4 Bulb 19 (active-LOW boards)
*/
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <DHT.h>

const int RP[4] = {16, 17, 18, 19};
const float WATT[4] = {75, 5, 350, 40};           // rated watts, edit to match your load
const int PIN_GAS = 34, PIN_FLAME = 35, PIN_PIR = 27, PIN_LDR = 32;
const bool ACTIVE_LOW = true;

DHT dht(4, DHT22);
WebServer srv(80);
Preferences pf;

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>SIET Smart Classroom</title><link rel="icon" href="data:,">
<style>
:root{--bg:#e4e8f6;--hi:#fff;--lo:#bcc2dc;--ink:#2f3358;--mute:#7479a3;--a:#7b82ff;--ok:#2fbf8a;--warn:#ffa940;--bad:#ff5f73;--in:rgba(0,0,0,.06);--inh:rgba(255,255,255,.85)}
@media(prefers-color-scheme:dark){:root{--bg:#262a45;--hi:#30355a;--lo:#171a2e;--ink:#eceeff;--mute:#9fa4cf;--in:rgba(0,0,0,.25);--inh:rgba(255,255,255,.07)}}
*{box-sizing:border-box;margin:0;padding:0}
body{background:var(--bg);color:var(--ink);font:15px/1.4 "Nunito","Trebuchet MS",system-ui,sans-serif;padding:18px 14px 30px}
.clay{background:var(--bg);border-radius:30px;box-shadow:12px 12px 26px var(--lo),-10px -10px 22px var(--hi),inset -6px -6px 12px var(--in),inset 6px 6px 12px var(--inh)}
.pit{border-radius:18px;box-shadow:inset 6px 6px 12px var(--lo),inset -6px -6px 12px var(--hi)}
main{max-width:1100px;margin:auto;display:grid;gap:22px;grid-template-columns:repeat(12,minmax(0,1fr))}
main>*{padding:20px;min-width:0}
header{grid-column:1/-1;display:flex;align-items:center;gap:14px}
.logo{width:52px;height:52px;border-radius:50%;background:linear-gradient(145deg,#9aa0ff,#6a70ee);color:#fff;display:grid;place-items:center;font:800 20px Nunito,sans-serif;box-shadow:6px 6px 12px var(--lo),-4px -4px 10px var(--hi),inset -4px -4px 8px rgba(0,0,0,.18),inset 4px 4px 8px rgba(255,255,255,.4)}
h1{font:800 21px/1.1 Nunito,"Trebuchet MS",sans-serif}h2{font:800 16px Nunito,sans-serif;margin-bottom:14px;display:flex;justify-content:space-between;gap:8px;align-items:center}
.sub,h2 span{color:var(--mute);font-size:12px;font-weight:600}
.conn{margin-left:auto;text-align:right;font-weight:800}.dot{display:inline-block;width:11px;height:11px;border-radius:50%;background:var(--bad);margin-right:6px;box-shadow:inset -2px -2px 3px rgba(0,0,0,.25)}.live .dot{background:var(--ok)}
#alert{grid-column:1/-1;display:none;font-weight:800;background:linear-gradient(145deg,#ffe7c2,#ffd49a);color:#7a4400}#alert.fire{background:linear-gradient(145deg,#ff8a98,#ff5f73);color:#fff}#alert.show{display:block}
.room{grid-column:span 7}.stats{grid-column:span 5;display:grid;grid-template-columns:1fr 1fr;gap:16px;padding:0!important;background:none;box-shadow:none}
.stat{padding:16px;border-radius:26px;position:relative}.stat label{font-size:12px;font-weight:700;color:var(--mute)}
.stat .ic{position:absolute;right:12px;top:10px;font-size:22px}.val{font:800 28px Nunito,sans-serif;margin:2px 0;font-variant-numeric:tabular-nums}.val small{font-size:13px;color:var(--mute);margin-left:2px}
.tag{font-size:12px;font-weight:800;color:var(--ok)}.tag.w{color:var(--warn)}.tag.b{color:var(--bad)}.tag.i{color:var(--mute)}
.stat.alarm{background:linear-gradient(145deg,#ffd8dd,#ffc2ca)}.stat.alarm .val,.stat.alarm label{color:#7a1626}
svg{width:100%;display:block}
.dev{grid-column:1/-1}.relays{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:18px}
.relay{padding:16px;border-radius:26px;box-shadow:8px 8px 16px var(--lo),-6px -6px 14px var(--hi),inset -4px -4px 8px var(--in),inset 4px 4px 8px var(--inh)}
.relay.on{background:linear-gradient(145deg,#c9f5e1,#9fe6c4);color:#0e4b34}.relay.on .rule{color:#2c6e53}
.rt{display:flex;justify-content:space-between;align-items:center;font-weight:800;font-size:16px}.chip{font-size:11px;font-weight:800;padding:3px 10px;border-radius:99px;background:var(--bg);color:var(--mute);box-shadow:inset 2px 2px 4px var(--lo),inset -2px -2px 4px var(--hi)}
.on .chip{background:var(--ok);color:#fff;box-shadow:none}
.rule{font-size:12px;color:var(--mute);margin:6px 0 12px;min-height:34px}.w{font-size:12px}
.seg{display:flex;gap:6px;padding:5px;border-radius:99px;box-shadow:inset 4px 4px 8px var(--lo),inset -4px -4px 8px var(--hi)}
button{font:inherit;color:var(--ink);cursor:pointer;border:0}
.seg button{flex:1;padding:8px 0;border-radius:99px;background:none;font-weight:800;font-size:13px}.relay.on .seg button{color:#0e4b34}
.seg button[aria-pressed=true]{background:linear-gradient(145deg,#9aa0ff,#6a70ee);color:#fff;box-shadow:3px 3px 6px var(--lo),inset -2px -2px 4px rgba(0,0,0,.2),inset 2px 2px 4px rgba(255,255,255,.35)}
.btn{padding:11px 18px;border-radius:99px;font-weight:800;background:var(--bg);box-shadow:6px 6px 12px var(--lo),-5px -5px 10px var(--hi),inset -2px -2px 5px var(--in),inset 2px 2px 5px var(--inh);transition:.12s}
.btn:active{box-shadow:inset 4px 4px 8px var(--lo),inset -4px -4px 8px var(--hi);transform:scale(.98)}
.btn.p{background:linear-gradient(145deg,#9aa0ff,#6a70ee);color:#fff}.btn.on{background:linear-gradient(145deg,#ffb86b,#ff9a3c);color:#fff}
.row{display:flex;gap:10px;flex-wrap:wrap;align-items:center}
.half{grid-column:span 6}.third{grid-column:span 4}
input[type=text]{flex:1;min-width:0;font:inherit;font-size:16px;padding:12px 16px;border:0;border-radius:99px;background:var(--bg);color:var(--ink);box-shadow:inset 5px 5px 10px var(--lo),inset -5px -5px 10px var(--hi)}
input[type=range]{width:100%;height:14px;border-radius:99px;appearance:none;background:var(--bg);box-shadow:inset 3px 3px 6px var(--lo),inset -3px -3px 6px var(--hi)}
input[type=range]::-webkit-slider-thumb{appearance:none;width:28px;height:28px;border-radius:50%;background:linear-gradient(145deg,#9aa0ff,#6a70ee);box-shadow:3px 3px 7px var(--lo),inset -3px -3px 5px rgba(0,0,0,.2),inset 3px 3px 5px rgba(255,255,255,.4)}
input[type=range]::-moz-range-thumb{width:28px;height:28px;border:0;border-radius:50%;background:#7b82ff}
.sl{margin-bottom:16px}.sl div{display:flex;justify-content:space-between;font-weight:700;margin-bottom:8px;font-size:13px}
.chips{display:flex;flex-wrap:wrap;gap:8px;margin-top:12px}.chips .btn{padding:6px 12px;font-size:12px}
#reply{margin-top:12px;font-weight:800;min-height:20px}.hint{font-size:12px;color:var(--mute);margin-top:6px}
.big{font:800 34px Nunito,sans-serif;font-variant-numeric:tabular-nums}.bars{display:grid;gap:9px;margin-top:12px}
.bar{display:grid;grid-template-columns:78px 1fr 54px;gap:8px;align-items:center;font-size:12px;font-weight:700}.bar i{display:block;height:12px;border-radius:9px;box-shadow:inset 2px 2px 4px var(--lo),inset -2px -2px 4px var(--hi);overflow:hidden}.bar i b{display:block;height:100%;border-radius:9px;background:linear-gradient(90deg,#9aa0ff,#6a70ee);width:0;transition:width .5s}
canvas{width:100%;height:120px;display:block}
#log{list-style:none;max-height:200px;overflow:auto;font-size:13px}#log li{display:flex;gap:12px;padding:7px 4px}#log time{color:var(--mute);white-space:nowrap;font-weight:700}
@keyframes sp{to{transform:rotate(360deg)}}@keyframes fl{50%{transform:scaleY(1.2) scaleX(.9)}}@keyframes dr{to{transform:translateY(120px);opacity:0}}@keyframes rg{50%{opacity:.2}}
#fan{transform-origin:0 0}#fan.on{animation:sp .5s linear infinite}
#flame{display:none;transform-box:fill-box;transform-origin:50% 100%}#ppl{display:none}#ppl.on{display:block}#siren{display:none}#siren.on{display:block;animation:rg .5s infinite}#flame.on{display:block;animation:fl .35s infinite}#glow{opacity:0;transition:.4s}#glow.on{opacity:1}
.dr{display:none}.dr.on{display:block;animation:dr .8s linear infinite}
@media(prefers-reduced-motion:reduce){*{animation:none!important}}
@media(max-width:900px){.room,.stats,.half,.third{grid-column:1/-1}.relays{grid-template-columns:1fr 1fr}}@media(max-width:520px){.relays{grid-template-columns:1fr}}
button:focus-visible,input:focus-visible{outline:3px solid #7b82ff;outline-offset:2px}
</style></head><body>
<main>
<header class="clay"><div class="logo">S</div><div><h1>Shambhunath Institute</h1><div class="sub">Smart Classroom &middot; ESP32</div></div>
<div class="conn" id="conn"><span class="dot"></span><span id="ct">Connecting</span><div class="sub" id="meta">192.168.4.1</div></div></header>
<div id="alert" class="clay" role="alert"></div>

<section class="clay room"><h2>Live classroom <span id="occ2"></span></h2>
<svg viewBox="0 0 400 260" aria-label="Classroom status illustration" style="border-radius:22px;box-shadow:inset 0 0 0 0 #0000">
<defs>
<linearGradient id="wb" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#f4ecd6"/><stop offset="1" stop-color="#e3d6b4"/></linearGradient>
<linearGradient id="wl" x1="1" y1="0" x2="0" y2="0"><stop offset="0" stop-color="#e6dbbd"/><stop offset="1" stop-color="#c9bb97"/></linearGradient>
<linearGradient id="wr" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#e0d4b3"/><stop offset="1" stop-color="#bfb08a"/></linearGradient>
<linearGradient id="ce" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#d9d6cc"/><stop offset="1" stop-color="#fbfaf6"/></linearGradient>
<linearGradient id="fl" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#a98354"/><stop offset="1" stop-color="#7e5a38"/></linearGradient>
<linearGradient id="bd" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#34624f"/><stop offset="1" stop-color="#244a3b"/></linearGradient>
<linearGradient id="sk" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#8fcdf2"/><stop offset="1" stop-color="#e9f7ff"/></linearGradient>
<linearGradient id="dk" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#d9a06a"/><stop offset="1" stop-color="#b87c46"/></linearGradient>
<radialGradient id="g"><stop offset="0" stop-color="#ffe9a0" stop-opacity=".75"/><stop offset=".6" stop-color="#ffe9a0" stop-opacity=".25"/><stop offset="1" stop-color="#ffe9a0" stop-opacity="0"/></radialGradient>
<radialGradient id="fg"><stop offset="0" stop-color="#ff9a2e" stop-opacity=".7"/><stop offset="1" stop-color="#ff9a2e" stop-opacity="0"/></radialGradient>
</defs>
<rect width="400" height="260" fill="#d9d2c0"/>
<polygon points="0,0 400,0 330,40 70,40" fill="url(#ce)"/>
<polygon points="0,0 70,40 70,170 0,260" fill="url(#wl)"/><polygon points="400,0 330,40 330,170 400,260" fill="url(#wr)"/>
<rect x="70" y="40" width="260" height="130" fill="url(#wb)"/>
<polygon points="70,148 330,148 330,170 70,170" fill="#cf8a63"/><polygon points="70,148 70,170 0,260 0,226" fill="#b87650"/><polygon points="330,148 330,170 400,260 400,226" fill="#b87650"/>
<polygon points="0,260 70,170 330,170 400,260" fill="url(#fl)"/>
<path d="M70 170L0 260M122 170L80 260M174 170L160 260M226 170L240 260M278 170L320 260M330 170L400 260M63 179H337M54 190H346M43 204H357M30 222H370M14 242H386" stroke="#3a2412" stroke-opacity=".22" fill="none"/>
<polygon points="70,40 330,40 330,44 70,44" fill="#000" opacity=".06"/>
<rect x="128" y="62" width="144" height="62" rx="3" fill="#a8744a"/><rect x="133" y="67" width="134" height="52" fill="url(#bd)"/>
<text x="141" y="85" fill="#fff" fill-opacity=".85" font-size="10" font-family="'Comic Sans MS','Segoe Print',cursive">Smart Classroom</text>
<path d="M141 94h70M141 102h50M141 110h82" stroke="#fff" stroke-opacity=".5" stroke-width="1.6" stroke-linecap="round"/><rect x="130" y="123" width="140" height="4" rx="2" fill="#7e5230"/><rect x="150" y="121" width="9" height="2.5" rx="1" fill="#fff"/>
<circle cx="302" cy="76" r="11" fill="#fff" stroke="#3b3f55" stroke-width="2"/><path d="M302 76V69M302 76l5 3" stroke="#3b3f55" stroke-width="1.6" stroke-linecap="round"/>
<rect x="88" y="116" width="9" height="26" rx="3" fill="#e0453a"/><rect x="90" y="112" width="5" height="5" rx="1" fill="#333"/>
<polygon points="61.6,76 40.6,74.9 40.6,137.7 61.6,125.5" fill="url(#sk)" stroke="#fdfaf0" stroke-width="2.5"/><path d="M51 75.4V131.6" stroke="#fdfaf0" stroke-width="2"/>
<polygon points="31.5,74.4 10.5,73.3 10.5,155 31.5,142.9" fill="url(#sk)" stroke="#fdfaf0" stroke-width="2.5"/><path d="M21 73.9V149" stroke="#fdfaf0" stroke-width="2"/>
<polygon id="beam" points="61,126 41,138 175,250 215,205" fill="#fff6c8" opacity=".3"/><polygon points="31,143 10,155 110,258 160,225" fill="#fff6c8" opacity=".25"/>
<polygon points="347.5,192.5 372,224 372,53 347.5,59.5" fill="#8d5a37"/><polygon points="351,75 368,70 368,100 351,102" fill="#bfe3f7" opacity=".8"/><circle cx="352" cy="140" r="1.8" fill="#e8d9a0"/>
<rect x="289" y="150" width="22" height="20" rx="4" fill="#7b8294"/><ellipse cx="300" cy="150" rx="11" ry="3" fill="#565d6e"/>
<rect x="150" y="150" width="58" height="20" rx="2" fill="#a8744a"/><rect x="146" y="148" width="66" height="6" rx="2" fill="#c28a58"/>
<ellipse cx="200" cy="205" rx="130" ry="30" fill="#000" opacity=".06"/>
<g id="desks"></g>
<line x1="200" y1="0" x2="200" y2="25" stroke="#4a4f66" stroke-width="2.5"/>
<g transform="translate(200 27) scale(1 .3)"><g id="fan"><rect x="6" y="-5" width="60" height="10" rx="5" fill="#7a5238"/><rect x="6" y="-5" width="60" height="10" rx="5" fill="#7a5238" transform="rotate(90)"/><rect x="6" y="-5" width="60" height="10" rx="5" fill="#8a6044" transform="rotate(180)"/><rect x="6" y="-5" width="60" height="10" rx="5" fill="#8a6044" transform="rotate(270)"/></g></g>
<ellipse cx="200" cy="27" rx="10" ry="6" fill="#4a4f66"/><ellipse cx="200" cy="25" rx="6" ry="3" fill="#7a7f99"/>
<g id="bulb" fill="#e8eaf5" stroke="#9aa0b8"><rect x="84" y="18" width="42" height="5" rx="2.5"/><rect x="276" y="18" width="42" height="5" rx="2.5"/></g>
<circle cx="296" cy="34" r="4" fill="#c9ced6" stroke="#8a90a8"/>
<g id="ppl"><rect x="243" y="132" width="14" height="36" rx="7" fill="#6a70ee"/><circle cx="250" cy="125" r="8" fill="#f0c19a"/><path d="M242 123a8 8 0 0116 0z" fill="#3b2a22"/></g>
<rect id="haze" width="400" height="260" fill="#9aa86a" opacity="0" style="transition:opacity 1s"/>
<rect id="dim" width="400" height="260" fill="#0b1030" opacity="0" style="transition:opacity .8s"/>
<ellipse id="glow" cx="200" cy="130" rx="200" ry="120" fill="url(#g)"/>
<circle cx="300" cy="150" r="46" fill="url(#fg)" id="fglow" opacity="0"/>
<g id="flame"><path d="M300 150c-10-13-1-24 3-35 6 11 16 20 5 35z" fill="#ff9d2e"/><path d="M302 150c-4-6 0-11 1-16 3 5 7 9 1 16z" fill="#fff0a0"/></g>
<g id="siren"><circle cx="303" cy="52" r="14" fill="none" stroke="#ff5f73" stroke-width="2"/><circle cx="303" cy="52" r="21" fill="none" stroke="#ff5f73" stroke-width="2" opacity=".5"/></g>
<rect id="sbody" x="292" y="46" width="22" height="12" rx="4" fill="#9aa1ad" stroke="#6b7184"/>
<g fill="#3d9bff"><circle class="dr" cx="290" cy="38" r="2.5"/><circle class="dr" cx="298" cy="38" r="2.5" style="animation-delay:.25s"/><circle class="dr" cx="306" cy="38" r="2.5" style="animation-delay:.5s"/><circle class="dr" cx="314" cy="38" r="2.5" style="animation-delay:.15s"/><circle class="dr" cx="294" cy="38" r="2.5" style="animation-delay:.65s"/><circle class="dr" cx="310" cy="38" r="2.5" style="animation-delay:.4s"/></g>
</svg>
<div class="row" style="justify-content:space-around;font-weight:800;font-size:13px;margin-top:6px"><span id="lf">Fan OFF</span><span id="lb">Bulb OFF</span><span id="lz">Buzzer OFF</span><span id="lp">Pump OFF</span></div></section>

<div class="stats">
<div class="stat clay" id="sT"><span class="ic">🌡️</span><label>Temperature</label><div class="val"><span id="temp">--</span><small>&deg;C</small></div><div class="tag i" id="tT">Waiting</div></div>
<div class="stat clay"><span class="ic">💧</span><label>Humidity</label><div class="val"><span id="hum">--</span><small>%</small></div><div class="tag i" id="tH">Feels like --</div></div>
<div class="stat clay" id="sG"><span class="ic">🌫️</span><label>Air quality</label><div class="val"><span id="gas">--</span><small>raw</small></div><div class="tag i" id="tG">Waiting</div></div>
<div class="stat clay" id="sF"><span class="ic">🔥</span><label>Flame</label><div class="val" id="fl">--</div><div class="tag i" id="tF">Waiting</div></div>
<div class="stat clay"><span class="ic">☀️</span><label>Daylight</label><div class="val"><span id="lux">--</span><small>%</small></div><div class="tag i" id="tL">Waiting</div></div>
<div class="stat clay"><span class="ic">🧍</span><label>Occupancy</label><div class="val" id="oc">--</div><div class="tag i" id="tO">Waiting</div></div>
</div>

<section class="clay dev"><h2>Devices <span>Auto follows sensors, people and light</span></h2><div class="relays" id="relays"></div></section>

<section class="clay third"><h2>Class session <span id="ss">Not running</span></h2>
<p class="hint" style="margin:-6px 0 12px">Fan and light stay on for the whole lesson, then return to auto.</p>
<div class="row"><button class="btn p" data-s="40">40 min</button><button class="btn p" data-s="60">60 min</button><button class="btn" data-s="0">End</button></div>
<h2 style="margin:20px 0 8px">Buzzer</h2><div class="row"><button class="btn" id="mute">Mute temperature alarm</button></div><p class="hint">Fire alarm can never be muted.</p></section>

<section class="clay third"><h2>Energy <span>Estimated from relay run time</span></h2>
<div class="big"><span id="kwh">0.000</span> <small style="font-size:14px">kWh</small></div><div class="sub">Now <b id="watt">0</b> W &middot; about &#8377;<b id="cost">0.00</b></div>
<div class="bars" id="bars"></div><div class="row" style="margin-top:14px"><button class="btn" id="rst">Reset counter</button></div></section>

<section class="clay third"><h2>Limits <span>Saved on the ESP32</span></h2>
<div class="sl"><div><label for="tl">Alarm temperature</label><b id="tlv"></b></div><input type="range" id="tl" min="20" max="50"></div>
<div class="sl"><div><label for="gl">Fan gas level</label><b id="glv"></b></div><input type="range" id="gl" min="300" max="4000" step="50"></div>
<div class="sl"><div><label for="dk">Light on below</label><b id="dkv"></b></div><input type="range" id="dk" min="5" max="80"></div>
<div class="sl"><div><label for="em">Empty room off after</label><b id="emv"></b></div><input type="range" id="em" min="1" max="60"></div>
<div class="row"><button class="btn" id="allOff">All off</button><button class="btn" id="allAuto">All auto</button></div></section>

<section class="clay half"><h2>Trend <span>Temperature and daylight</span></h2><canvas id="sp"></canvas></section>
<section class="clay half"><h2>Voice command <select id="lang" style="border:0;background:var(--bg);color:var(--ink);font:inherit;border-radius:99px;padding:4px 10px;box-shadow:inset 3px 3px 6px var(--lo),inset -3px -3px 6px var(--hi)"><option value="en-IN">English</option><option value="hi-IN">हिन्दी</option></select></h2>
<div class="row"><input type="text" id="cmd" placeholder="Try: light on" autocomplete="off"><button class="btn p" id="mic">Speak</button><button class="btn" id="run">Run</button></div>
<div id="reply" aria-live="polite"></div><div class="hint" id="mh"></div><div class="chips" id="chips"></div></section>

<section class="clay dev"><h2>Activity <button class="btn" id="csv" style="padding:6px 14px;font-size:12px">Download log</button></h2><ul id="log"></ul></section>
</main>

<script>
'use strict';
const $=id=>document.getElementById(id),DEMO=location.protocol==='file:'||location.search.includes('demo');
const N=['Fan','Buzzer','Water pump','Bulb'],IC=['🌀','🔔','🚿','💡'],WT=[75,5,350,40],RATE=8;
let S=null,hist=[],online=false,edit={},LOG=[];
const RULES=[()=>'Runs on gas, or heat while people are in. Off when the room is empty.',()=>'Sounds at '+S.tempLimit+' °C or on fire.',()=>'Runs on fire. Manual run stops after 30 s.',()=>'Comes on when people are in and daylight is under '+S.dark+'%.'];
N.forEach((n,i)=>{const d=document.createElement('div');d.className='relay';d.id='r'+i;
 d.innerHTML='<div class="rt"><span>'+IC[i]+' '+n+'</span><span class="chip">OFF</span></div><div class="rule"></div><div class="seg">'+[['auto',0],['on',1],['off',2]].map(m=>'<button data-i="'+i+'" data-m="'+m[0]+'" data-n="'+m[1]+'" aria-pressed="false">'+m[0][0].toUpperCase()+m[0].slice(1)+'</button>').join('')+'</div>';
 $('relays').appendChild(d)});
$('relays').onclick=e=>{const b=e.target.closest('button');if(b)relay(b.dataset.i,b.dataset.m)};
N.forEach((n,i)=>{const b=document.createElement('div');b.className='bar';b.innerHTML='<span>'+n+'</span><i><b id="b'+i+'"></b></i><span id="w'+i+'">0 Wh</span>';$('bars').appendChild(b)});

async function api(u,m){
 if(DEMO)return demo(u);
 const c=new AbortController(),t=setTimeout(()=>c.abort(),3000);
 try{const r=await fetch(u,{method:m||'GET',signal:c.signal,cache:'no-store'});if(!r.ok)throw 0;return await r.json()}finally{clearTimeout(t)}
}
async function send(u){try{render(await api(u,'POST'));return true}catch(e){log('Command failed. Check the Wi-Fi link.');say('Command failed.',false);return false}}
async function relay(id,m){const ok=await send('/api/relay?id='+id+'&mode='+m);if(ok)log((id==='all'?'All devices':N[id])+' set to '+m);return ok}
async function poll(){try{render(await api('/api/status'))}catch(e){setOn(false)}setTimeout(poll,1000)}
function setOn(v){if(v!==online){online=v;log(v?'Connected to the classroom':'Connection lost')}$('conn').classList.toggle('live',v);$('ct').textContent=DEMO?'Preview':v?'Live':'Offline, retrying'}
const tag=(id,t,c)=>{$(id).textContent=t;$(id).className='tag '+(c||'')};
function feels(t,h){const f=t*1.8+32;return((0.5*(f+61+(f-68)*1.2+h*.094))-32)/1.8}
function render(d){
 const p=S;S=d;setOn(true);
 $('meta').textContent='Uptime '+Math.floor(d.uptime/3600)+'h '+Math.floor(d.uptime%3600/60)+'m · '+d.clients+' device(s)';
 $('temp').textContent=d.temp===null?'--':d.temp.toFixed(1);$('hum').textContent=d.hum===null?'--':Math.round(d.hum);$('gas').textContent=d.gas;$('lux').textContent=d.lux;
 if(d.temp===null){tag('tT','Sensor error','b');tag('tH','Sensor error','b')}else{
  tag('tT',d.tempAlarm?'Above limit':d.temp>30?'Warm':'Comfortable',d.tempAlarm?'b':d.temp>30?'w':'');
  const fl=feels(d.temp,d.hum);tag('tH','Feels like '+fl.toFixed(1)+' °C',fl>38?'b':fl>32?'w':'')}
 tag('tG',!d.gasReady?'Warming up':d.gasAlarm?'Gas high':d.gas>d.gasLimit*.7?'Getting stale':'Fresh',!d.gasReady?'i':d.gasAlarm?'b':d.gas>d.gasLimit*.7?'w':'');
 $('fl').textContent=d.fire?'FIRE':'Clear';tag('tF',d.fire?'Flame detected':'No flame',d.fire?'b':'');
 tag('tL',d.lux<d.dark?'Dark':d.lux<50?'Dim':'Bright',d.lux<d.dark?'w':'');
 $('oc').textContent=d.occ?'In use':'Empty';
 const ag=d.idle<60?'Motion just now':'No motion for '+Math.floor(d.idle/60)+' min';tag('tO',ag,d.occ?'':'i');$('occ2').textContent=d.occ?'People inside':'Empty room';
 $('sT').classList.toggle('alarm',d.tempAlarm);$('sG').classList.toggle('alarm',d.gasAlarm);$('sF').classList.toggle('alarm',d.fire);
 const a=$('alert'),msg=d.fire?'Fire detected. Pump and buzzer are on. Leave the room and call 101.':d.gasAlarm?'Air quality is poor. Open the windows. Fan is running.':d.tempAlarm?'Room temperature is above the limit.':'';
 if(a.textContent!==msg)a.textContent=msg;a.className='clay'+(msg?' show':'')+(d.fire?' fire':'');
 d.relay.forEach((on,i)=>{const e=$('r'+i);e.classList.toggle('on',!!on);e.querySelector('.chip').textContent=on?'ON':'OFF';e.querySelector('.rule').textContent=RULES[i]();
  e.querySelectorAll('button').forEach(b=>b.setAttribute('aria-pressed',String(+b.dataset.n===d.mode[i])));if(p&&p.relay[i]!==on)log(N[i]+(on?' turned on':' turned off'))});
 if(p){if(!p.fire&&d.fire)log('FIRE detected');if(p.fire&&!d.fire)log('Flame cleared');if(p.occ!==d.occ)log(d.occ?'People entered':'Room is empty. Auto devices off')}
 $('fan').classList.toggle('on',!!d.relay[0]);$('glow').classList.toggle('on',!!d.relay[3]);$('bulb').setAttribute('fill',d.relay[3]?'#fff3b0':'#e8eaf5');$('ppl').classList.toggle('on',d.occ);$('siren').classList.toggle('on',!!d.relay[1]);$('sbody').setAttribute('fill',d.relay[1]?'#ff5f73':'#9aa1ad');$('haze').setAttribute('opacity',d.gasAlarm?.3:0);$('fglow').setAttribute('opacity',d.fire?1:0);$('beam').setAttribute('opacity',(d.lux/100*.5).toFixed(2));$('dim').setAttribute('opacity',(d.relay[3]?Math.max(0,.45-d.lux/100)*.2:Math.max(0,.55-d.lux/100)*.75).toFixed(2));
 $('flame').classList.toggle('on',d.fire);document.querySelectorAll('.dr').forEach(e=>e.classList.toggle('on',!!d.relay[2]));
 ['Fan','Bulb','Buzzer','Pump'].forEach((n,k)=>$(['lf','lb','lz','lp'][k]).textContent=n+' '+(d.relay[[0,3,1,2][k]]?'ON':'OFF'));
 const wh=d.wh,tot=wh.reduce((a,b)=>a+b,0),now=d.relay.reduce((a,r,i)=>a+(r?WT[i]:0),0),mx=Math.max(...wh,1);
 $('kwh').textContent=(tot/1000).toFixed(3);$('watt').textContent=now;$('cost').textContent=(tot/1000*RATE).toFixed(2);
 wh.forEach((v,i)=>{$('b'+i).style.width=v/mx*100+'%';$('w'+i).textContent=Math.round(v)+' Wh'});
 $('ss').textContent=d.session>0?Math.ceil(d.session/60)+' min left':'Not running';
 $('mute').textContent=d.muted?'Unmute temperature alarm':'Mute temperature alarm';$('mute').classList.toggle('on',d.muted);
 [['tl',d.tempLimit,v=>v+' °C'],['gl',d.gasLimit,v=>v],['dk',d.dark,v=>v+' %'],['em',d.emptyMin,v=>v+' min']].forEach(([k,v,f])=>{if(!edit[k]){$(k).value=v;$(k+'v').textContent=f(v)}});
 const n=Date.now();if(d.temp!==null&&(!hist.length||n-hist[hist.length-1].t>=2000)){hist.push({t:n,v:d.temp,l:d.lux});if(hist.length>150)hist.shift()}draw();
}
function log(t){const li=document.createElement('li'),m=document.createElement('time'),s=document.createElement('span');m.textContent=new Date().toLocaleTimeString();s.textContent=t;li.append(m,s);$('log').prepend(li);LOG.push(m.textContent+','+t);while($('log').children.length>40)$('log').lastChild.remove()}
$('csv').onclick=()=>{const a=document.createElement('a');a.href=URL.createObjectURL(new Blob(['time,event\n'+LOG.join('\n')],{type:'text/csv'}));a.download='classroom-log.csv';a.click()};
function draw(){
 const c=$('sp'),r=devicePixelRatio||1,w=c.clientWidth,h=c.clientHeight;c.width=w*r;c.height=h*r;const x=c.getContext('2d');x.setTransform(r,0,0,r,0,0);if(hist.length<2)return;
 const cs=getComputedStyle(document.body),mu=cs.getPropertyValue('--mute'),T=hist.map(p=>p.v),lo=Math.floor(Math.min(...T,S.tempLimit)-2),hi=Math.ceil(Math.max(...T,S.tempLimit)+2);
 const X=i=>8+i/(hist.length-1)*(w-16),Y=v=>h-10-(v-lo)/(hi-lo)*(h-20);
 x.lineCap=x.lineJoin='round';x.lineWidth=4;
 x.strokeStyle='#ffc46b';x.beginPath();hist.forEach((p,i)=>{const y=h-10-p.l/100*(h-20);i?x.lineTo(X(i),y):x.moveTo(X(i),y)});x.stroke();
 x.setLineDash([6,8]);x.strokeStyle='#ff5f73';x.lineWidth=2;x.beginPath();x.moveTo(8,Y(S.tempLimit));x.lineTo(w-8,Y(S.tempLimit));x.stroke();x.setLineDash([]);
 x.strokeStyle='#6a70ee';x.lineWidth=4;x.beginPath();T.forEach((v,i)=>i?x.lineTo(X(i),Y(v)):x.moveTo(X(i),Y(v)));x.stroke();
 x.fillStyle=mu;x.font='700 11px system-ui';x.fillText(hi+'°',8,12);x.fillText(lo+'°',8,h-1);
}
[['tl','temp'],['gl','gas'],['dk','dark'],['em','empty']].forEach(([id,k])=>{
 $(id).oninput=e=>{edit[id]=1;$(id+'v').textContent=e.target.value+({tl:' °C',dk:' %',em:' min'}[id]||'')};
 $(id).onchange=async e=>{const ok=await send('/api/settings?'+k+'='+e.target.value);edit[id]=0;if(ok)log(k+' limit set to '+e.target.value)}});
$('allOff').onclick=()=>relay('all','off');$('allAuto').onclick=()=>relay('all','auto');
$('mute').onclick=async()=>{if(await send('/api/mute?on='+(S.muted?0:1)))log(S.muted?'Temperature alarm muted':'Temperature alarm unmuted')};
$('rst').onclick=async()=>{if(await send('/api/reset'))log('Energy counter reset')};
document.querySelectorAll('[data-s]').forEach(b=>b.onclick=async()=>{if(await send('/api/session?min='+b.dataset.s))log(+b.dataset.s?'Class session started: '+b.dataset.s+' min':'Class session ended')});

function say(t,sp=true){$('reply').textContent=t;if(sp&&window.speechSynthesis){speechSynthesis.cancel();speechSynthesis.speak(new SpeechSynthesisUtterance(t))}}
function parse(raw){
 const t=' '+raw.toLowerCase().replace(/[.,!?।]/g,' ').replace(/\s+/g,' ').trim()+' ',has=l=>l.split('|').some(w=>t.includes(' '+w+' '));
 if(has("don't|dont|do not|mat|nahi|मत|नहीं"))return{type:'ignore'};
 const num=(t.match(/\d+/)||[])[0];if(num&&has('temperature|temp|तापमान'))return{type:'temp',v:+num};
 if(has('status|report|स्थिति'))return{type:'status'};
 const off=has('off|stop|band|bandh|बंद|ऑफ'),on=has('on|start|chalu|chalao|jalao|चालू|चलाओ|जलाओ|ऑन'),auto=has('auto|automatic|ऑटो'),ids=[];
 if(has('fan|fans|pankha|पंखा|फैन'))ids.push(0);if(has('buzzer|alarm|siren|बजर|अलार्म'))ids.push(1);
 if(has('pump|water|motor|पंप|मोटर|पानी'))ids.push(2);if(has('light|lights|bulb|lamp|batti|बल्ब|लाइट|बत्ती'))ids.push(3);
 if(+auto+ +on+ +off!==1)return{type:'unknown'};const mode=auto?'auto':on?'on':'off';
 if(has('all|everything|sab|sabhi|सब|सभी')||(auto&&!ids.length))return{type:'relay',ids:['all'],mode};
 return ids.length?{type:'relay',ids,mode}:{type:'unknown'};
}
async function runCmd(text){
 if(!text.trim())return;const c=parse(text);log('Command: '+text);
 if(c.type==='ignore')return say('Okay, nothing changed.');if(c.type==='unknown')return say('Sorry, I did not understand. Try: fan on.');
 if(!S||!online)return say('The controller is offline.');
 if(c.type==='status')return say((S.temp===null?'Temperature sensor error. ':'Temperature '+S.temp+' degrees. Humidity '+Math.round(S.hum)+' percent. ')+(S.occ?'Room is in use. ':'Room is empty. ')+(S.fire?'Fire detected.':S.gasAlarm?'Air quality is poor.':'No fire or gas alert.'));
 if(c.type==='temp'){if(c.v<20||c.v>50)return say('Choose a temperature from 20 to 50.');if(await send('/api/settings?temp='+c.v))say('Alarm temperature set to '+c.v+' degrees.');return}
 for(const id of c.ids){if(S.fire&&c.mode!=='on'&&(id===1||id===2)){say('Fire detected. '+N[id]+' stays on for safety.');continue}
  if(await relay(id,c.mode))say((id==='all'?'All devices':N[id])+' '+(c.mode==='auto'?'set to auto.':'turned '+c.mode+'.'))}
}
$('run').onclick=()=>{runCmd($('cmd').value);$('cmd').value=''};$('cmd').onkeydown=e=>{if(e.key==='Enter')$('run').click()};
['Fan on','Light on','Light off','All off','All auto','Set temperature 32','Status'].forEach(t=>{const b=document.createElement('button');b.className='btn';b.textContent=t;b.onclick=()=>runCmd(t);$('chips').appendChild(b)});
const SR=window.SpeechRecognition||window.webkitSpeechRecognition;let rec=null;
$('mh').textContent=window.isSecureContext?'':'Speak needs https. On this local page, use your phone keyboard microphone and press Run.';
$('mic').onclick=()=>{if(rec)return rec.stop();if(!SR||!window.isSecureContext){$('mh').textContent='Voice is not available here. Use your keyboard microphone, then press Run.';return $('cmd').focus()}
 rec=new SR();rec.lang=$('lang').value;rec.onresult=e=>{const t=e.results[0][0].transcript;$('cmd').value=t;runCmd(t)};
 rec.onerror=()=>{$('mh').textContent='Could not hear a command. Check microphone permission.'};rec.onend=()=>{rec=null;$('mic').textContent='Speak'};$('mic').textContent='Listening';try{rec.start()}catch(e){rec.onend()}};

/* ---------- Preview simulation (only when opened as a file) ---------- */
const sim={temp:28.4,hum:56,gas:820,gasReady:true,fire:false,gasAlarm:false,tempAlarm:false,tempLimit:35,gasLimit:1800,dark:30,emptyMin:10,lux:62,occ:true,idle:5,muted:false,session:0,relay:[0,0,0,0],mode:[0,0,0,0],wh:[0,0,0,0],uptime:0,clients:1,heat:false,smoke:false,empty:false,night:false};
function demo(url){
 const u=new URL(url,'http://x'),q=u.searchParams,p=u.pathname;
 if(p==='/api/relay'){const id=q.get('id'),m={auto:0,on:1,off:2}[q.get('mode')];(id==='all'?[0,1,2,3]:[+id]).forEach(i=>{if(id==='all'&&m===1&&(i===1||i===2))return;sim.mode[i]=m})}
 if(p==='/api/settings'){if(q.has('temp'))sim.tempLimit=+q.get('temp');if(q.has('gas'))sim.gasLimit=+q.get('gas');if(q.has('dark'))sim.dark=+q.get('dark');if(q.has('empty'))sim.emptyMin=+q.get('empty')}
 if(p==='/api/mute')sim.muted=q.get('on')==='1';if(p==='/api/session')sim.session=+q.get('min')*60;if(p==='/api/reset')sim.wh=[0,0,0,0];
 if(p==='/api/status'){sim.uptime++;sim.temp=+((sim.heat?38:28.4)+Math.sin(sim.uptime/7)*.6).toFixed(1);sim.gas=Math.round((sim.smoke?2600:820)+Math.sin(sim.uptime/3)*40);sim.lux=sim.night?12:62;sim.occ=!sim.empty;sim.idle=sim.empty?sim.idle+1:5;if(sim.session>0)sim.session--;sim.relay.forEach((r,i)=>sim.wh[i]+=r?WT[i]/3600:0)}
 sim.tempAlarm=sim.temp>=sim.tempLimit;sim.gasAlarm=sim.gas>=sim.gasLimit;
 const a=[sim.gasAlarm||sim.session>0||(sim.occ&&sim.temp>=sim.tempLimit-3),(sim.tempAlarm&&!sim.muted)||sim.fire,sim.fire,sim.session>0||(sim.occ&&sim.lux<sim.dark)];
 sim.relay=sim.mode.map((m,i)=>sim.fire&&(i===1||i===2)?1:m===0?+a[i]:+(m===1));
 return Promise.resolve(JSON.parse(JSON.stringify(sim)));
}
if(DEMO){const b=document.createElement('div');b.className='clay';b.style.gridColumn='1/-1';b.innerHTML='<b>Preview mode</b> (simulated data) <span class="row" style="margin-top:8px"><button class="btn" data-k="fire">Fire</button><button class="btn" data-k="smoke">Gas</button><button class="btn" data-k="heat">Heat</button><button class="btn" data-k="empty">Empty room</button><button class="btn" data-k="night">Dark</button></span>';
 b.onclick=e=>{const k=e.target.dataset.k;if(k)sim[k]=!sim[k]};document.querySelector('main').insertBefore(b,$('alert'))}

(function(){let h='',st='';[.22,.5,.8].forEach((z,r)=>[-.62,0,.62].forEach((c,k)=>{
 const fy=172+z*80,half=130+.778*(fy-170),cx=200+c*half,w=half*.34,s=w/60,ty=fy-26*s,X=(v)=>(cx+v).toFixed(1),Y=(v)=>v.toFixed(1);
 h+='<ellipse cx="'+X(0)+'" cy="'+Y(fy+8*s)+'" rx="'+(w*.62).toFixed(1)+'" ry="'+(7*s).toFixed(1)+'" fill="#000" opacity=".16"/>'
  +'<path d="M'+X(-w*.45)+' '+Y(ty)+'V'+Y(fy)+'M'+X(w*.45)+' '+Y(ty)+'V'+Y(fy)+'" stroke="#4a5062" stroke-width="'+(2.4*s).toFixed(1)+'"/>'
  +'<polygon points="'+X(-w*.5)+','+Y(ty)+' '+X(w*.5)+','+Y(ty)+' '+X(w*.44)+','+Y(ty-11*s)+' '+X(-w*.44)+','+Y(ty-11*s)+'" fill="#e3b27c"/>'
  +'<rect x="'+X(-w*.5)+'" y="'+Y(ty)+'" width="'+w.toFixed(1)+'" height="'+(5*s).toFixed(1)+'" rx="'+s.toFixed(1)+'" fill="url(#dk)"/>'
  +'<rect x="'+X(-w*.4)+'" y="'+Y(fy+5*s)+'" width="'+(w*.8).toFixed(1)+'" height="'+(5*s).toFixed(1)+'" rx="'+s.toFixed(1)+'" fill="#8d5a37"/>'
  +'<path d="M'+X(-w*.32)+' '+Y(fy+10*s)+'v'+(10*s).toFixed(1)+'M'+X(w*.32)+' '+Y(fy+10*s)+'v'+(10*s).toFixed(1)+'" stroke="#4a5062" stroke-width="'+(2*s).toFixed(1)+'"/>';
 if((r+k)%2===0){const cl=['#ff8f7a','#7bd3a8','#ffc46b','#8fa0ff'][(r*3+k)%4];st+='<rect x="'+X(-8*s)+'" y="'+Y(ty-27*s)+'" width="'+(16*s).toFixed(1)+'" height="'+(22*s).toFixed(1)+'" rx="'+(7*s).toFixed(1)+'" fill="'+cl+'"/><circle cx="'+X(0)+'" cy="'+Y(ty-33*s)+'" r="'+(7*s).toFixed(1)+'" fill="#f0c19a"/><path d="M'+X(-7*s)+' '+Y(ty-34*s)+'a'+(7*s).toFixed(1)+' '+(7*s).toFixed(1)+' 0 0114 0z" fill="#2c2220"/>'}
}));$('desks').innerHTML=h;$('ppl').insertAdjacentHTML('beforeend',st)})();
addEventListener('resize',()=>{if(S)draw()});poll();
</script></body></html>

)rawliteral";

float temp = NAN, hum = NAN;
int gas = 0, lux = 0, dhtFail = 0;
bool fire = false, muted = false, rel[4] = {0, 0, 0, 0};
int tl = 35, gl = 1800, dk = 30, em = 10;          // saved limits
uint8_t mode[4] = {0, 0, 0, 0};                    // 0 auto, 1 on, 2 off
uint32_t lastMotion, pumpT = 0, sessEnd = 0;
double wh[4] = {0, 0, 0, 0};

bool isEmpty() { return millis() - lastMotion > (uint32_t)em * 60000UL; }

void compute() {
  bool sess = sessEnd && millis() < sessEnd;
  if (sessEnd && !sess) sessEnd = 0;
  bool occ = !isEmpty(), hasT = !isnan(temp);
  bool gasA = millis() > 20000 && gas >= gl;       // MQ135 warm-up
  bool tA = hasT && temp >= tl;
  bool a[4];
  a[0] = gasA || sess || (occ && hasT && temp >= tl - 3);
  a[1] = fire || (tA && !muted);
  a[2] = fire;
  a[3] = sess || (occ && lux < dk);
  if (mode[2] == 1 && millis() - pumpT > 30000) mode[2] = 2;   // manual pump stops after 30 s
  for (int i = 0; i < 4; i++) rel[i] = mode[i] == 0 ? a[i] : mode[i] == 1;
  if (fire) rel[1] = rel[2] = true;                // safety override
  for (int i = 0; i < 4; i++) digitalWrite(RP[i], rel[i] == ACTIVE_LOW ? LOW : HIGH);
}

void readSensors(bool dhtTick) {
  long g = 0;
  for (int i = 0; i < 8; i++) g += analogRead(PIN_GAS);
  gas = g / 8;
  lux = analogRead(PIN_LDR) * 100 / 4095;
  fire = digitalRead(PIN_FLAME) == LOW;
  if (digitalRead(PIN_PIR) == HIGH) lastMotion = millis();
  if (dhtTick) {
    float t = dht.readTemperature(), h = dht.readHumidity();
    if (isnan(t) || isnan(h)) { if (++dhtFail >= 5) temp = hum = NAN; }
    else { dhtFail = 0; temp = t; hum = h; }
  }
}

void sendStatus() {
  String s; s.reserve(520);
  s += "{\"temp\":"; s += isnan(temp) ? "null" : String(temp, 1);
  s += ",\"hum\":"; s += isnan(hum) ? "null" : String(hum, 0);
  s += ",\"gas\":" + String(gas) + ",\"gasReady\":" + (millis() > 20000 ? "true" : "false");
  s += ",\"lux\":" + String(lux) + ",\"fire\":" + (fire ? "true" : "false");
  s += ",\"gasAlarm\":" + String(millis() > 20000 && gas >= gl ? "true" : "false");
  s += ",\"tempAlarm\":" + String(!isnan(temp) && temp >= tl ? "true" : "false");
  s += ",\"tempLimit\":" + String(tl) + ",\"gasLimit\":" + String(gl) + ",\"dark\":" + String(dk) + ",\"emptyMin\":" + String(em);
  s += ",\"occ\":" + String(isEmpty() ? "false" : "true") + ",\"idle\":" + String((millis() - lastMotion) / 1000);
  s += ",\"muted\":" + String(muted ? "true" : "false");
  s += ",\"session\":" + String(sessEnd && millis() < sessEnd ? (sessEnd - millis()) / 1000 : 0);
  s += ",\"relay\":["; for (int i = 0; i < 4; i++) { s += rel[i] ? "1" : "0"; if (i < 3) s += ","; }
  s += "],\"mode\":["; for (int i = 0; i < 4; i++) { s += mode[i]; if (i < 3) s += ","; }
  s += "],\"wh\":["; for (int i = 0; i < 4; i++) { s += String(wh[i], 2); if (i < 3) s += ","; }
  s += "],\"uptime\":" + String(millis() / 1000) + ",\"clients\":" + String(WiFi.softAPgetStationNum()) + "}";
  srv.sendHeader("Cache-Control", "no-store");
  srv.send(200, "application/json", s);
}

void setMode(int i, int m) {
  if (i < 0 || i > 3) return;
  mode[i] = m;
  if (i == 2 && m == 1) pumpT = millis();
}

void setup() {
  for (int i = 0; i < 4; i++) { digitalWrite(RP[i], ACTIVE_LOW ? HIGH : LOW); pinMode(RP[i], OUTPUT); }
  pinMode(PIN_FLAME, INPUT); pinMode(PIN_PIR, INPUT);
  analogReadResolution(12);
  dht.begin();
  pf.begin("siet", false);
  tl = pf.getInt("tl", 35); gl = pf.getInt("gl", 1800); dk = pf.getInt("dk", 30); em = pf.getInt("em", 10);
  lastMotion = millis();
  WiFi.mode(WIFI_AP);
  WiFi.softAP("SIET-SmartClass", "siet1234");

  srv.on("/api/status", sendStatus);
  srv.on("/api/relay", HTTP_POST, []() {
    String id = srv.arg("id"), m = srv.arg("mode");
    int v = m == "on" ? 1 : m == "off" ? 2 : 0;
    if (id == "all") { for (int i = 0; i < 4; i++) if (!(v == 1 && (i == 1 || i == 2))) setMode(i, v); }
    else setMode(id.toInt(), v);
    compute(); sendStatus();
  });
  srv.on("/api/settings", HTTP_POST, []() {
    if (srv.hasArg("temp")) { tl = constrain(srv.arg("temp").toInt(), 20, 50); pf.putInt("tl", tl); }
    if (srv.hasArg("gas"))  { gl = constrain(srv.arg("gas").toInt(), 300, 4000); pf.putInt("gl", gl); }
    if (srv.hasArg("dark")) { dk = constrain(srv.arg("dark").toInt(), 5, 80); pf.putInt("dk", dk); }
    if (srv.hasArg("empty")){ em = constrain(srv.arg("empty").toInt(), 1, 60); pf.putInt("em", em); }
    compute(); sendStatus();
  });
  srv.on("/api/session", HTTP_POST, []() {
    int m = constrain(srv.arg("min").toInt(), 0, 240);
    sessEnd = m ? millis() + (uint32_t)m * 60000UL : 0;
    if (m) lastMotion = millis();
    compute(); sendStatus();
  });
  srv.on("/api/mute", HTTP_POST, []() { muted = srv.arg("on") == "1"; compute(); sendStatus(); });
  srv.on("/api/reset", HTTP_POST, []() { for (int i = 0; i < 4; i++) wh[i] = 0; sendStatus(); });
  srv.onNotFound([]() { srv.send_P(200, "text/html", INDEX_HTML); });
  srv.on("/", []() { srv.send_P(200, "text/html", INDEX_HTML); });
  srv.begin();
}

void loop() {
  srv.handleClient();
  static uint32_t t = 0, n = 0;
  if (millis() - t >= 1000) {
    double dt = (millis() - t) / 1000.0; t = millis(); n++;
    readSensors(n % 2 == 0);                       // DHT22 needs 2 s between reads
    if (fire && muted) muted = false;
    compute();
    for (int i = 0; i < 4; i++) if (rel[i]) wh[i] += WATT[i] * dt / 3600.0;
  }
}
