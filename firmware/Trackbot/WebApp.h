// WebApp.h — the phone page Pip serves (single file, no internet needed).
// Full-screen phone app, LANDSCAPE ONLY (portrait shows 'turn your phone'). Left rail tabs: DRIVE (sticks, pet pad, manual, arm gestures) | MODES (+party) | FOCUS | VISION (ToF) | MUSIC | MORE (tuning, memory, debug)
// Protocol (WebSocket /ws):
//   phone -> Pip text:  j,lx,ly,ry (sticks -100..100) | m,<mode id> | g,<arm gesture> | v,<0/1 ToF viewer>
//                       t,<minutes> (focus timer, 0 = cancel) | k (party trick) | r (reset memory) | s (stop music)
//                       p,<key>,<value> (tuning) | e,<event id> (debug) | x,<perf id> (debug) | h (pet pad held, ~every 150 ms)
//   phone -> Pip binary: [0xA1, bass, mid, treble, beat, ...PCM u8 16 kHz mono]
//   Pip -> phone text:  {"m":[happy,energy,trust, happyCore,energyCore,trustCore],"mood":"..","mode":n,"zz":0/1,
//                        "log":"..","seq":n,"day":n,"focus":secondsLeft}
//   Pip -> phone binary: [1, 64 x uint16 LE mm]  (ToF grid)
// Mode ids = Mode enum in Brain.h. Event ids in the DEBUG list = Event enum in Brain.h.
#pragma once
#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"HTML(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
<meta name="theme-color" content="#15130f"><meta name="mobile-web-app-capable" content="yes"><meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent"><title>Pip</title>
<style>
:root{--bg:#15130f;--card:#1d1a16;--ink:#ece2cb;--dim:#8c8270;--line:#38322a;--acc:#f0b84a;--pink:#e8a0b8;--rail:64px}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent;-webkit-user-select:none;user-select:none}
html,body{margin:0;height:100%;background:var(--bg);overscroll-behavior:none}
body{position:fixed;inset:0;display:flex;color:var(--ink);font:15px Georgia,serif;
 background:radial-gradient(120% 90% at 50% 0%,#2a2620,#121110 70%);
 padding:env(safe-area-inset-top) env(safe-area-inset-right) env(safe-area-inset-bottom) env(safe-area-inset-left)}
button{font:inherit;color:var(--ink);background:var(--card);border:1px solid var(--line);border-radius:12px;padding:10px 14px;touch-action:manipulation}
button.on{background:var(--ink);color:#15130f;border-color:var(--ink)}
/* left rail */
nav{width:var(--rail);flex-shrink:0;display:flex;flex-direction:column;border-right:1px solid var(--line);background:#100f0dcc}
nav b{font-size:13px;letter-spacing:3px;text-align:center;padding:10px 0 4px;color:var(--ink)}
nav button{flex:1;border:0;border-radius:0;background:none;color:var(--dim);padding:2px 0;font-size:9px;letter-spacing:1px;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:3px}
nav button svg{width:21px;height:21px;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}
nav button.on{background:none;color:var(--ink);box-shadow:inset 3px 0 0 var(--acc)}
.app{flex:1;min-width:0;display:flex;flex-direction:column}
/* top strip: status + mood */
header{display:flex;align-items:center;gap:12px;padding:6px 14px 4px;height:58px;flex-shrink:0}
#st{font-size:11px;color:var(--dim);white-space:nowrap;width:88px}
#st::before{content:'';display:inline-block;width:7px;height:7px;border-radius:50%;background:var(--acc);margin-right:6px;vertical-align:1px}
.ring{width:46px;flex-shrink:0;font-size:0}.ring svg{width:100%;display:block}
.ring circle.v{transition:stroke-dasharray .5s}.ring rect{transition:all 1.5s}
.crit .ic{animation:fl .5s infinite alternate}@keyframes fl{to{opacity:.25}}
.moodtxt{flex:1;min-width:0;padding-left:4px}
#mood{font-size:15px;letter-spacing:3px;text-transform:uppercase}
#log{font-size:11.5px;color:var(--dim);white-space:nowrap;overflow:hidden;text-overflow:ellipsis;margin-top:2px}
#fs{padding:7px 11px;font-size:12px;flex-shrink:0}
/* pages */
main{flex:1;min-height:0;position:relative}
.page{position:absolute;inset:0;display:none;overflow-y:auto;-webkit-overflow-scrolling:touch;touch-action:pan-y;padding:6px 16px 14px}
.page.on{display:block}
.cols{display:grid;grid-template-columns:1fr 1fr;gap:18px;align-items:start}
h4{margin:10px 2px 8px;font-size:10.5px;letter-spacing:2.5px;color:var(--dim);font-weight:normal}
.chips{display:flex;gap:8px;overflow-x:auto;touch-action:pan-x;scrollbar-width:none}
.chips::-webkit-scrollbar{display:none}
.chips button{flex:0 0 auto;padding:7px 13px;border-radius:20px;font-size:13.5px}
.card{display:flex;flex-direction:column;align-items:flex-start;gap:3px;text-align:left;padding:12px 14px;border-radius:14px;width:100%}
.card b{font-size:15px}.card span{font-size:12px;color:var(--dim)}.card.on span{color:#3a342a}
#modes{display:grid;grid-template-columns:1fr 1fr;gap:10px}
.row{display:flex;align-items:center;gap:10px;margin:9px 2px}.row label{width:108px;font-size:12.5px;color:var(--dim)}.row input[type=range]{flex:1;accent-color:var(--acc)}
.row span{width:42px;text-align:right;font-size:12px;color:var(--dim)}
input[type=number]{font:inherit;background:var(--card);color:var(--ink);border:1px solid var(--line);border-radius:12px;padding:9px;width:80px}
.big{width:100%;padding:12px;font-size:14.5px;border-radius:14px;margin-top:8px}
/* drive */
#p_drive.on{display:flex;flex-direction:column;overflow:hidden;touch-action:none;padding:2px 12px 0}
.drivebar{display:flex;gap:8px;align-items:center}
#manual{flex:0 0 auto;border-radius:20px;padding:7px 13px;font-size:13.5px}
.drivebar .chips{flex:1}
.sticks{--P:min(30vw,calc(100dvh - 150px),230px);--S:min(11vw,72px);flex:1;min-height:0;display:flex;align-items:center;justify-content:space-between;padding:6px 3vw 18px}
.pad{width:var(--P);aspect-ratio:1;border:2px solid var(--line);border-radius:50%;position:relative;background:#1b191688;touch-action:none;flex-shrink:0}
.nub{width:42%;height:42%;border-radius:50%;background:var(--ink);opacity:.9;position:absolute;left:29%;top:29%;pointer-events:none;box-shadow:0 4px 14px #0008}
.vpad{width:calc(var(--P) * .44);border-radius:999px;aspect-ratio:auto;height:var(--P);margin-right:calc(var(--P) * .28)}
.vpad .nub{width:86%;height:auto;aspect-ratio:1;left:7%;top:calc(50% - 43% * .44)}
.vpad::before{content:"";position:absolute;left:50%;top:12%;bottom:12%;width:2px;margin-left:-1px;background:var(--line)}
.pad small{position:absolute;bottom:-17px;width:100%;text-align:center;color:var(--dim);font-size:9.5px;letter-spacing:2px}
#pet{width:var(--S);aspect-ratio:1;border-radius:50%;border:2px dashed var(--line);display:flex;align-items:center;justify-content:center;
 color:var(--dim);font-size:10px;letter-spacing:2px;touch-action:none;transition:all .2s;flex-shrink:0}
#pet.on{border-style:solid;border-color:var(--pink);color:var(--pink);background:#e8a0b81a;transform:scale(1.1)}
/* focus, vision, music */
#clock{font-size:clamp(44px,14vh,84px);text-align:center;letter-spacing:6px;margin-top:4vh}
.clockhint{text-align:center;color:var(--dim);font-size:11px;letter-spacing:2px}
#mins{display:grid;grid-template-columns:1fr 1fr;gap:8px}
#p_vision .cols{grid-template-columns:auto 1fr;align-items:center}
#grid{display:grid;grid-template-columns:repeat(8,1fr);gap:3px;width:calc(100dvh - 100px);max-width:52vw}
#grid div{aspect-ratio:1;border-radius:4px;font-size:9px;display:flex;align-items:center;justify-content:center;color:#000;background:#222}
.note{color:var(--dim);font-size:12px;line-height:1.5;margin-top:10px}
#drop{border:2px dashed var(--line);border-radius:16px;padding:7vh 14px;text-align:center;color:var(--dim)}
#drop.over{border-color:var(--ink);color:var(--ink)}
#mst{display:block;margin:4px 2px 8px;color:var(--dim);font-size:13px;min-height:1em}
details{border:1px solid var(--line);border-radius:14px;padding:2px 12px;margin-top:10px}
summary{padding:9px 0;color:var(--dim);font-size:11px;letter-spacing:2px}
#dbg{display:flex;flex-wrap:wrap;gap:6px;padding-bottom:10px}#dbg button{padding:7px 9px;font-size:12.5px}
/* portrait: ask to turn the phone (this controller is landscape only) */
#turn{display:none;position:fixed;inset:0;z-index:9;background:#121110;flex-direction:column;align-items:center;justify-content:center;gap:18px;text-align:center;color:var(--dim);padding:30px}
#turn svg{width:80px;height:80px;fill:none;stroke:var(--ink);stroke-width:1.6;stroke-linecap:round;stroke-linejoin:round;animation:rot 2.2s ease-in-out infinite}
@keyframes rot{0%,30%{transform:rotate(0)}60%,100%{transform:rotate(-90deg)}}
#turn b{color:var(--ink);font-size:18px;letter-spacing:3px}
@media (orientation:portrait){#turn{display:flex}}
</style></head><body>
<div id="turn"><svg viewBox="0 0 24 24"><rect x="7" y="2" width="10" height="20" rx="2"/><path d="M11 18h2"/></svg>
 <b>TURN YOUR PHONE</b><div>Pip's controller works sideways.</div><button id="fs2">Full screen + landscape</button></div>
<nav id="nav"><b>PIP</b>
 <button data-p="drive"><svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"/><circle cx="12" cy="12" r="3"/></svg>Drive</button>
 <button data-p="modes"><svg viewBox="0 0 24 24"><path d="M4 7h16M4 12h16M4 17h10"/></svg>Modes</button>
 <button data-p="focus"><svg viewBox="0 0 24 24"><circle cx="12" cy="13" r="8"/><path d="M12 9v4l3 2M9 3h6"/></svg>Focus</button>
 <button data-p="vision"><svg viewBox="0 0 24 24"><path d="M2 12s4-7 10-7 10 7 10 7-4 7-10 7S2 12 2 12z"/><circle cx="12" cy="12" r="3"/></svg>Vision</button>
 <button data-p="music"><svg viewBox="0 0 24 24"><path d="M9 18V5l11-2v13"/><circle cx="6" cy="18" r="3"/><circle cx="17" cy="16" r="3"/></svg>Music</button>
 <button data-p="more"><svg viewBox="0 0 24 24"><circle cx="5" cy="12" r="1.3"/><circle cx="12" cy="12" r="1.3"/><circle cx="19" cy="12" r="1.3"/></svg>More</button>
</nav>
<div class="app">
<header><span id="st">connecting…</span><div class="ring" id="rg0"></div><div class="ring" id="rg1"></div><div class="ring" id="rg2"></div>
 <div class="moodtxt"><div id="mood">—</div><div id="log"></div></div><button id="fs">⛶ Full screen</button></header>
<main>
 <section class="page" id="p_drive">
  <div class="drivebar"><button id="manual">Manual: OFF</button><div class="chips" id="arm"></div></div>
  <div class="sticks"><div class="pad" id="L"><div class="nub"></div><small>DRIVE</small></div>
   <div id="pet">PET ♥</div>
   <div class="pad vpad" id="R"><div class="nub"></div><small>FORK</small></div></div>
 </section>
 <section class="page" id="p_modes"><h4>WHAT PIP DOES ON HIS OWN</h4><div id="modes"></div>
  <button class="big" onclick="send('k')">Party trick</button></section>
 <section class="page" id="p_focus"><div class="cols">
  <div><div id="clock">--:--</div><div class="clockhint">PIP NAPS UNTIL IT ENDS</div></div>
  <div><h4>STUDY TIMER</h4><div id="mins"></div>
   <div class="row"><label>Custom (min)</label><input type="number" id="cmin" min="1" max="180" value="30"><button onclick="send('t,'+$('cmin').value)">Start</button></div>
   <button class="big" onclick="send('t,0')">Cancel timer</button></div></div></section>
 <section class="page" id="p_vision"><div class="cols"><div id="grid"></div>
  <div><button class="big" id="see">Show what Pip sees</button>
   <div class="note">Live 8×8 distance grid from the ToF sensor.<br>Warm = close, cool = far, numbers in mm.</div></div></div></section>
 <section class="page" id="p_music"><div class="cols">
  <div id="drop">♫<br><br>Tap to pick a song<br>(or drop one here)<input type="file" id="file" accept="audio/*" hidden></div>
  <div><h4>NOW PLAYING</h4><span id="mst"></span><div id="mvol"></div><button class="big" id="stop">Stop music</button></div></div></section>
 <section class="page" id="p_more"><div class="cols">
  <div><h4>TUNING</h4><div id="tune"></div></div>
  <div><h4>MEMORY</h4><div id="days" style="margin:0 2px 4px"></div><button class="big" id="reset">Reset Pip's memory</button>
   <details><summary>DEBUG · FAKE AN EVENT</summary><div id="dbg"></div></details></div></div></section>
</main>
</div>
<script>
const $=id=>document.getElementById(id);let ws,ok=false,mode=0,seeing=false;
function send(m){if(ok)ws.send(m)}
function conn(){ws=new WebSocket('ws://'+location.host+'/ws');ws.binaryType='arraybuffer';
 ws.onopen=()=>{ok=true;$('st').textContent='connected';send('v,'+(seeing?1:0))};
 ws.onclose=()=>{ok=false;$('st').textContent='reconnecting…';setTimeout(conn,1500)};
 ws.onmessage=e=>{if(typeof e.data=='string')state(JSON.parse(e.data));else tof(new DataView(e.data))}}
// ---- mood rings: outer ring = right now, inner fill = how his days have been ----
const R=[['HAPPINESS','#f2e6c9','<circle cx="-7" cy="-5" r="1.6"/><circle cx="7" cy="-5" r="1.6"/><path d="M-9 5Q0 15 9 5"/>'],
         ['ENERGY','#f0b84a','<path d="M3-14L-7 2H0L-3 14L7-2H0Z"/>'],
         ['TRUST','#e58a9a','<path d="M0 12C-16 0-9-12 0-4C9-12 16 0 0 12Z"/>']];
R.forEach((r,i)=>$('rg'+i).innerHTML=`<svg viewBox="-42 -42 84 84">
<circle r="36" fill="none" stroke="#3a352c" stroke-width="5"/>
<circle class="v" r="36" fill="none" stroke="${r[1]}" stroke-width="5" stroke-linecap="round" stroke-dasharray="0 999" transform="rotate(-90)"/>
<clipPath id="c${i}"><circle r="28"/></clipPath><circle r="29" fill="#1b1916" stroke="#4a4337"/>
<rect x="-29" y="29" width="58" height="0" fill="${r[1]}" opacity=".25" clip-path="url(#c${i})"/>
<g class="ic" fill="none" stroke="${r[1]}" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round">${r[2]}</g></svg>${r[0]}`);
let seq=-1;const fmt=s=>String(Math.floor(s/60)).padStart(2,'0')+':'+String(s%60).padStart(2,'0');
function state(d){const C=2*Math.PI*36;for(let i=0;i<3;i++){const el=$('rg'+i),v=d.m[i],c=d.m[i+3];
  el.querySelector('.v').setAttribute('stroke-dasharray',C*v/100+' '+C);
  const h=58*c/100,rc=el.querySelector('rect');rc.setAttribute('y',29-h);rc.setAttribute('height',h);el.classList.toggle('crit',v<15)}
 $('mood').textContent=d.mood;if(d.seq!=seq){seq=d.seq;$('log').textContent=d.log||''}
 mode=d.mode;document.querySelectorAll('#modes button').forEach(b=>b.classList.toggle('on',+b.dataset.m==mode));
 $('manual').textContent=mode==1?'Manual: ON':'Manual: OFF';$('manual').classList.toggle('on',mode==1);
 $('clock').textContent=d.focus>0?fmt(d.focus):'--:--';$('days').textContent='Day '+d.day+' with you';
 $('st').textContent=mode==5?'focus nap':d.zz?'asleep':'connected'}
// ---- pages (bottom tab bar) ----
function go(n){document.querySelectorAll('.page').forEach(p=>p.classList.toggle('on',p.id=='p_'+n));
 document.querySelectorAll('#nav button').forEach(x=>x.classList.toggle('on',x.dataset.p==n));try{localStorage.pipTab=n}catch(e){}}
document.querySelectorAll('#nav button').forEach(b=>b.onclick=()=>go(b.dataset.p));
let startTab='drive';try{startTab=localStorage.pipTab||'drive'}catch(e){}go(startTab);
// full screen (hides the browser bars); Android Chrome also: menu > Add to Home screen
function fullLand(){const d=document;if(d.fullscreenElement){d.exitFullscreen();return}
 d.documentElement.requestFullscreen({navigationUI:'hide'}).then(()=>screen.orientation&&screen.orientation.lock&&screen.orientation.lock('landscape').catch(()=>{})).catch(()=>{})}
$('fs').onclick=fullLand;$('fs2').onclick=fullLand;
if(window.PipApp){$('fs').style.display='none';document.getElementById('turn').remove()}   // inside the Android app: already full screen + landscape
document.addEventListener('fullscreenchange',()=>$('fs').classList.toggle('on',!!document.fullscreenElement));
function btns(box,list,pre){list.forEach(([n,v])=>{const b=document.createElement('button');b.textContent=n;b.dataset.m=v;b.onclick=()=>send(pre+v);$(box).append(b)})}
$('manual').onclick=()=>send('m,'+(mode==1?0:1));                       // manual override toggle
[['Free','Does his own thing: reacts, naps, plays',0],['Follow my hand','Tracks your hand with the ToF and follows it',2],['Wander','Explores the desk on his own',3],['Sleep','Lights out, snoring',4]].forEach(([n,d,v])=>{
 const b=document.createElement('button');b.className='card';b.dataset.m=v;b.innerHTML=`<b>${n}</b><span>${d}</span>`;b.onclick=()=>send('m,'+v);$('modes').append(b)});
btns('arm',[['Wave',1],['Nod',2],['Shrug',3],['Flex',4],['Show',5],['Droop',6],['Bump',7],['Bob',8],['High five',9]],'g,');
btns('mins',[['15 min',15],['25 min',25],['45 min',45],['60 min',60]],'t,');
btns('dbg',[['Pet',3],['Tap',4],['Overpet',5],['Hand',6],['Fast hand',7],['Hand lost',8],['Covered',9],['Peekaboo',10],['Fist bump',11],['Picked up',12],['Shaken',13],['Upside',14],['Knock',15],['Set down',16],['Edge',17],['Bump',18],['High five',23],['Morning',24]],'e,');
$('reset').onclick=()=>{if(confirm('Erase everything Pip remembers?'))send('r')};
// ---- sliders ----
function slider(box,n,k,a,b,v){const d=document.createElement('div');d.className='row';d.innerHTML=`<label>${n}</label><input type="range" min="${a}" max="${b}" step="${(b-a)/100}" value="${v}"><span>${v}</span>`;
 const i=d.querySelector('input');i.oninput=()=>{d.querySelector('span').textContent=(+i.value).toFixed(3);send('p,'+k+','+i.value)};$(box).append(d)}
slider('mvol','Music volume','mvol',0,1,.8);
[['Volume','vol',0,1,.6],['Glow','glow',0,1,.45],['Max speed','spd',.2,1,1],['Follow Kp turn','kpt',0,.6,.22],['Follow Kd turn','kdt',0,.4,.1],['Follow Kp dist','kpd',0,.01,.004]].forEach(a=>slider('tune',...a));
// ---- vision: what the ToF sensor sees (8x8, ~2 KB/s) ----
for(let i=0;i<64;i++)$('grid').append(document.createElement('div'));
$('see').onclick=()=>{seeing=!seeing;$('see').classList.toggle('on',seeing);$('see').textContent=seeing?'Stop':'Show what Pip sees';send('v,'+(seeing?1:0))};
function tof(v){if(v.getUint8(0)!=1)return;const c=$('grid').children;for(let i=0;i<64;i++){const d=v.getUint16(1+i*2,true);
  if(!d){c[i].style.background='#222';c[i].textContent='';continue}
  const t=Math.min(1,Math.sqrt(Math.max(0,d-40)/1500));c[i].style.background=`hsl(${30+200*t} ${85-45*t}% ${62-45*t}%)`;c[i].textContent=d<1000?d:''}}
// ---- joysticks ----
const J={lx:0,ly:0,ry:0};
function pad(el,cb,vert){const nub=el.querySelector('.nub');let id=null;const home=()=>{nub.style.left='';nub.style.top='';nub.style.transform=''};
 const mv=e=>{const r=el.getBoundingClientRect();let x=(e.clientX-r.left)/r.width*2-1,y=(e.clientY-r.top)/r.height*2-1;
  if(vert){x=0;y=Math.max(-1,Math.min(1,y));const travel=(r.height-nub.offsetHeight)/2;nub.style.transform=`translateY(${y*travel}px)`;cb(0,-y);return}   // fork: straight up/down only
  const m=Math.hypot(x,y);if(m>1){x/=m;y/=m}
  nub.style.left=(29+x*29)+'%';nub.style.top=(29+y*29)+'%';cb(x,-y)};
 el.onpointerdown=e=>{id=e.pointerId;el.setPointerCapture(id);mv(e)};
 el.onpointermove=e=>{if(e.pointerId==id)mv(e)};
 el.onpointerup=el.onpointercancel=e=>{if(e.pointerId!=id)return;id=null;home();cb(0,0)}}
pad($('L'),(x,y)=>{J.lx=x;J.ly=y});pad($('R'),(x,y)=>{J.ry=y},true);
let idle=0;setInterval(()=>{const z=!J.lx&&!J.ly&&!J.ry;if(z&&idle>3)return;idle=z?idle+1:0;
 send('j,'+Math.round(J.lx*100)+','+Math.round(J.ly*100)+','+Math.round(J.ry*100))},50);
// ---- music: decode on the phone, resample to 16 kHz mono 8-bit, stream in real time with beat features ----
let mt=null;
// pet pad: hold or rub to pet Pip (sends 'h' while your finger is on it)
{const p=$('pet');let pt=null;const on=e=>{e.preventDefault();if(pt)return;p.classList.add('on');send('h');pt=setInterval(()=>send('h'),150)};
 const off=()=>{clearInterval(pt);pt=null;p.classList.remove('on')};
 p.addEventListener('pointerdown',on);['pointerup','pointercancel','pointerleave'].forEach(n=>p.addEventListener(n,off))}
$('stop').onclick=()=>{clearInterval(mt);mt=null;send('s');$('mst').textContent=''};
const drop=$('drop');drop.onclick=()=>$('file').click();
drop.ondragover=e=>{e.preventDefault();drop.classList.add('over')};drop.ondragleave=()=>drop.classList.remove('over');
drop.ondrop=e=>{e.preventDefault();drop.classList.remove('over');if(e.dataTransfer.files[0])play(e.dataTransfer.files[0])};
$('file').onchange=e=>{if(e.target.files[0])play(e.target.files[0])};
async function play(f){clearInterval(mt);$('mst').textContent='decoding '+f.name+'…';
 const AC=window.AudioContext||window.webkitAudioContext,ab=await f.arrayBuffer(),src=await new AC().decodeAudioData(ab);
 const off=new OfflineAudioContext(1,Math.ceil(src.duration*16000),16000),bs=off.createBufferSource();bs.buffer=src;bs.connect(off.destination);bs.start();
 const pcm=(await off.startRendering()).getChannelData(0);let pos=0,lp=0,avg=.01,t0=performance.now();const N=1600;
 $('mst').textContent='playing '+f.name;
 mt=setInterval(()=>{const want=Math.floor((performance.now()-t0)*16)+6400;   // stay ~0.4 s ahead
  while(pos<want&&pos<pcm.length){const n=Math.min(N,pcm.length-pos),pkt=new Uint8Array(5+n);let bass=0,all=0;
   for(let i=0;i<n;i++){const s=pcm[pos+i];lp+=(s-lp)*.06;bass+=lp*lp;all+=s*s;pkt[5+i]=Math.max(0,Math.min(255,128+s*127))}
   bass=Math.sqrt(bass/n);all=Math.sqrt(all/n);const beat=bass>avg*1.35&&bass>.04;avg+=(bass-avg)*.08;
   pkt[0]=0xA1;pkt[1]=Math.min(255,bass*600);pkt[2]=Math.min(255,all*400);pkt[3]=Math.min(255,Math.max(0,all-bass)*600);pkt[4]=beat?1:0;
   if(ok)ws.send(pkt);pos+=n}
  if(pos>=pcm.length){clearInterval(mt);mt=null;$('mst').textContent='done'}},50)}
conn();
</script></body></html>)HTML";
