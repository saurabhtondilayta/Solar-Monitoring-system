#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_INA219.h>

const char* ssid = "RushiS24";
const char* pass = "rushi123";

WebServer server(80);
Adafruit_INA219 ina219;

float voltage = 0;
float current_mA = 0;
float power_mW = 0;

String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Solar Dashboard</title>

<style>
:root{
  --bg:#0b1020;
  --panel:#111827;
  --panel2:#0f172a;
  --muted:#94a3b8;
  --accent:#38bdf8;
  --accent2:#22c55e;
  --warn:#f59e0b;
  --danger:#ef4444;
  --border:#1f2937;
}
*{box-sizing:border-box}
body{margin:0;font-family:Segoe UI,system-ui;background:var(--bg);color:#e5e7eb}

header{
  background:#0f172a;
  border-bottom:1px solid var(--border);
  padding:12px 16px;
  display:flex;align-items:center;justify-content:space-between;
}
.brand{font-weight:700;letter-spacing:.5px}
.nav{display:flex;gap:10px;flex-wrap:wrap}
.nav button{
  background:transparent;border:1px solid var(--border);color:#cbd5f5;
  padding:6px 10px;border-radius:8px;cursor:pointer
}
.nav button.active{background:var(--accent);color:#001018;border-color:transparent}

.container{padding:14px}
.section-title{margin:6px 0 10px 2px;color:#cbd5f5}

.cards{display:flex;flex-wrap:wrap;gap:10px}
.card{
  background:var(--panel);border:1px solid var(--border);
  border-radius:12px;padding:14px;min-width:180px;flex:1
}
.kpi{font-size:12px;color:var(--muted)}
.val{font-size:24px;color:var(--accent);margin-top:6px}

.row{display:flex;flex-wrap:wrap;gap:10px}
.panel{
  background:var(--panel);border:1px solid var(--border);
  border-radius:12px;padding:12px;flex:1;min-width:280px
}

.badge{font-size:11px;padding:3px 8px;border-radius:999px;margin-left:8px}
.badge.ok{background:#064e3b}
.badge.warn{background:#78350f}
.badge.bad{background:#7f1d1d}

.alert{
  margin:10px 0;padding:10px;border-radius:10px;text-align:center
}

canvas{
  width:100%;height:180px;background:#020617;border-radius:10px;border:1px solid var(--border)
}

/* views */
.view{display:none}
.view.active{display:block}
</style>
</head>

<body>

<header>
  <div class="brand">Solar Monitoring System</div>
  <div class="nav">
    <button class="active" onclick="showView('dashboard', this)">Dashboard</button>
    <button onclick="showView('realtime', this)">Real-time</button>
    <button onclick="showView('analysis', this)">Analysis</button>
    <button onclick="showView('locations', this)">Locations</button>
    <button onclick="showView('diagram', this)">Diagram</button>
    <button onclick="showView('contact', this)">Contact</button>
  </div>
</header>

<div class="container">

  <div id="alert" class="alert" style="background:#064e3b">Initializing...</div>

  <!-- DASHBOARD -->
  <div id="dashboard" class="view active">
    <div class="section-title">System Overview</div>
    <div class="cards">
      <div class="card">
        <div class="kpi">Voltage</div>
        <div class="val" id="v">--</div>
      </div>
      <div class="card">
        <div class="kpi">Current</div>
        <div class="val" id="c">--</div>
      </div>
      <div class="card">
        <div class="kpi">Power</div>
        <div class="val" id="p">--</div>
      </div>
    </div>

    <div class="section-title">Trend</div>
    <div class="panel">
      <canvas id="g"></canvas>
    </div>
  </div>

  <!-- REALTIME -->
  <div id="realtime" class="view">
    <div class="section-title">Real-time Status</div>
    <div class="row">
      <div class="panel">
        <div>Panel <span id="stateBadge" class="badge ok">normal</span></div>
        <div class="cards">
          <div class="card"><div class="kpi">Voltage</div><div class="val" id="rv">--</div></div>
          <div class="card"><div class="kpi">Current</div><div class="val" id="rc">--</div></div>
          <div class="card"><div class="kpi">Power</div><div class="val" id="rp">--</div></div>
        </div>
      </div>
    </div>
  </div>

  <!-- ANALYSIS -->
  <div id="analysis" class="view">
    <div class="section-title">Analysis</div>
    <div class="panel">
      <p style="color:#94a3b8">Basic analytics (peak, average).</p>
      <div class="cards">
        <div class="card"><div class="kpi">Peak Power</div><div class="val" id="peak">--</div></div>
        <div class="card"><div class="kpi">Average Power</div><div class="val" id="avg">--</div></div>
      </div>
    </div>
  </div>

  <!-- LOCATIONS -->
  <div id="locations" class="view">
    <div class="section-title">Locations</div>
    <div class="panel">
      <p style="color:#94a3b8">Main Building &gt; Panel (demo)</p>
      <div class="cards">
        <div class="card"><div class="kpi">Voltage</div><div class="val" id="lv">--</div></div>
        <div class="card"><div class="kpi">Current</div><div class="val" id="lc">--</div></div>
      </div>
    </div>
  </div>

  <!-- DIAGRAM -->
  <div id="diagram" class="view">
    <div class="section-title">Diagram</div>
    <div class="panel">
      <p style="color:#94a3b8">Simple flow: Source → INA219 → ESP32 → Web</p>
    </div>
  </div>

  <!-- CONTACT -->
  <div id="contact" class="view">
    <div class="section-title">Contact</div>
    <div class="panel">
      <p style="color:#94a3b8">Demo dashboard running on ESP32</p>
    </div>
  </div>

</div>

<script>
let data=[];

// nav switching
function showView(id, btn){
  document.querySelectorAll('.view').forEach(v=>v.classList.remove('active'));
  document.getElementById(id).classList.add('active');

  document.querySelectorAll('.nav button').forEach(b=>b.classList.remove('active'));
  btn.classList.add('active');
}

// graph (axes + grid + points)
function draw(){
  const c=document.getElementById('g');
  const ctx=c.getContext('2d');

  const W=c.width= c.clientWidth*devicePixelRatio;
  const H=c.height= c.clientHeight*devicePixelRatio;
  ctx.scale(devicePixelRatio, devicePixelRatio);

  ctx.clearRect(0,0,c.clientWidth,c.clientHeight);

  const pad=30, w=c.clientWidth-pad*2, h=c.clientHeight-pad*2;
  const max=Math.max(...data,1);

  // axes
  ctx.strokeStyle='#334155';
  ctx.beginPath();
  ctx.moveTo(pad,pad);
  ctx.lineTo(pad,c.clientHeight-pad);
  ctx.lineTo(c.clientWidth-pad,c.clientHeight-pad);
  ctx.stroke();

  // grid
  ctx.strokeStyle='#1e293b';
  for(let i=1;i<=5;i++){
    let y=pad+(h/5)*i;
    ctx.beginPath();ctx.moveTo(pad,y);ctx.lineTo(c.clientWidth-pad,y);ctx.stroke();
  }

  if(data.length<2) return;
  const step=w/(data.length-1);

  // line
  ctx.strokeStyle='#38bdf8'; ctx.lineWidth=2;
  ctx.beginPath();
  data.forEach((v,i)=>{
    let x=pad+i*step;
    let y=c.clientHeight-pad-(v/max*h);
    if(i==0) ctx.moveTo(x,y); else ctx.lineTo(x,y);
  });
  ctx.stroke();

  // points
  data.forEach((v,i)=>{
    let x=pad+i*step;
    let y=c.clientHeight-pad-(v/max*h);
    ctx.beginPath();ctx.arc(x,y,3,0,Math.PI*2);ctx.fillStyle='#38bdf8';ctx.fill();
  });
}

// alerts + badges
function updateAlert(v, c){
  const box=document.getElementById('alert');
  const badge=document.getElementById('stateBadge');

  if(c>2){
    box.style.background='#7f1d1d';
    box.textContent='High Load Detected';
    badge.className='badge bad'; badge.textContent='warning';
  }else if(c>0.5){
    box.style.background='#78350f';
    box.textContent='Moderate Load';
    badge.className='badge warn'; badge.textContent='warning';
  }else{
    box.style.background='#064e3b';
    box.textContent='System Normal';
    badge.className='badge ok'; badge.textContent='normal';
  }
}

// stats
function computeStats(){
  if(data.length==0) return;
  const peak=Math.max(...data);
  const avg=data.reduce((a,b)=>a+b,0)/data.length;
  document.getElementById('peak').textContent=peak.toFixed(2)+' W';
  document.getElementById('avg').textContent=avg.toFixed(2)+' W';
}

// fetch loop
async function load(){
  try{
    const r=await fetch('/data');
    const d=await r.json();

    const v=Number(d.voltage);
    const c=Number(d.current)/1000;
    const p=Number(d.power)/1000;

    // dashboard
    document.getElementById('v').textContent=v.toFixed(2)+' V';
    document.getElementById('c').textContent=c.toFixed(2)+' A';
    document.getElementById('p').textContent=p.toFixed(2)+' W';

    // realtime
    document.getElementById('rv').textContent=v.toFixed(2)+' V';
    document.getElementById('rc').textContent=c.toFixed(2)+' A';
    document.getElementById('rp').textContent=p.toFixed(2)+' W';

    // locations (demo mirrors)
    document.getElementById('lv').textContent=v.toFixed(2)+' V';
    document.getElementById('lc').textContent=c.toFixed(2)+' A';

    updateAlert(v,c);

    if(data.length>20) data.shift();
    data.push(p);

    draw();
    computeStats();
  }catch(e){}
}

setInterval(load,1000);
load();
</script>

</body>
</html>
)rawliteral";

void handleRoot(){ server.send(200,"text/html",html); }

void handleData(){
  String json="{";
  json += "\"voltage\":" + String(voltage) + ",";
  json += "\"current\":" + String(current_mA) + ",";
  json += "\"power\":" + String(power_mW);
  json += "}";
  server.send(200,"application/json",json);
}

void setup(){
  Serial.begin(115200);
  Wire.begin(21,22);

  if(!ina219.begin()){
    Serial.println("INA219 not found");
    while(1);
  }
  ina219.setCalibration_32V_2A();

  WiFi.begin(ssid,pass);
  while(WiFi.status()!=WL_CONNECTED){ delay(500); }

  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  server.on("/",handleRoot);
  server.on("/data",handleData);
  server.begin();
}

void loop(){
  voltage = ina219.getBusVoltage_V();
  current_mA = ina219.getCurrent_mA();
  power_mW   = ina219.getPower_mW();
  server.handleClient();
}