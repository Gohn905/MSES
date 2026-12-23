<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Dam dashboard</title>
<style>
body{font-family:system-ui,sans-serif;margin:0;padding:16px;background:#f4f5f7;color:#1c2025;max-width:1150px;margin-left:auto;margin-right:auto}
.layout{display:grid;grid-template-columns:1fr;gap:0 14px}
@media(min-width:900px){.layout{grid-template-columns:minmax(330px,1fr) minmax(380px,1.35fr);align-items:start}}
h1{font-size:20px;margin:0 0 12px}
.card{background:#fff;border-radius:12px;padding:14px;margin-bottom:12px;box-shadow:0 1px 3px #0002}
.nav{display:flex;gap:8px;margin-bottom:12px}
.tab{padding:8px 16px;border-radius:20px;background:#dde1e6;color:#1c2025;border:0;font-size:15px;cursor:pointer}
.tab.cur{background:#1c2025;color:#fff}
.big{font-size:34px;font-weight:600}
.bar{height:14px;background:#dde1e6;border-radius:7px;overflow:hidden}
.bar div{height:100%;background:#378add;width:0}
.row{display:flex;gap:10px;flex-wrap:wrap}
.row button{flex:1;min-width:120px;padding:16px;font-size:17px;border:0;border-radius:10px;background:#1c2025;color:#fff;cursor:pointer}
.row button.on{background:#1a7f4b}.row button.off{background:#b3261e}
.badge{display:inline-block;padding:4px 10px;border-radius:12px;background:#dde1e6;font-size:14px}
.badge.on{background:#1a7f4b;color:#fff}.badge.warn{background:#d9731f;color:#fff}
#cb{padding:8px 14px;border-radius:8px;border:0;background:#1c2025;color:#fff;font-size:15px;cursor:pointer;margin-left:8px}
#msg{min-height:22px;color:#b3261e}
canvas{width:100%;height:min(60vh,540px);min-height:320px;display:block;border-radius:10px;background:#eef1f5;touch-action:none;cursor:grab}
small{color:#5d6672}
.hud{display:flex;flex-wrap:wrap;gap:8px}
</style></head><body>
<h1>Dam dashboard</h1>
<div class="card"><span class="badge" id="cs">Demo (not connected)</span><button id="cb" onclick="toggleConn()">Connect ESP32 (USB)</button>
<div style="margin-top:6px"><small id="ch">Use Chrome or Edge on a PC. Plug the ESP32 in with its USB cable, click Connect, then choose its port.</small></div></div>
<div class="layout">
<div id="v1">
<div class="card"><div>Water level</div><div class="big" id="lv">--</div><div class="bar"><div id="bar"></div></div></div>
<div class="card"><div>Valve: <span class="badge" id="vs">--</span> &nbsp; Pump: <span class="badge" id="ps">--</span> &nbsp; <span class="badge" id="md">--</span></div>
<div style="margin-top:8px">Generator: <b id="mv">--</b> mV &nbsp; <b id="ma">--</b> mA</div>
<div style="margin-top:8px">River tank: <span class="badge" id="rv">--</span> <small id="rr"></small></div></div>
<div class="card">
<div class="row"><button class="on" onclick="c('pumpon')">Pump ON</button><button class="off" onclick="c('pumpoff')">Pump OFF</button></div><br>
<div class="row"><button class="on" onclick="c('valveopen')">Valve OPEN</button><button class="off" onclick="c('valveclose')">Valve CLOSE</button></div><br>
<div class="row"><button onclick="c('manual')">Manual valve</button><button onclick="c('auto')">Auto valve</button></div></div>
<div id="msg"></div>
</div>

<div id="v2">
<div class="card"><div class="hud"><span class="badge" id="b1">Level --</span><span class="badge" id="b2">Valve --</span><span class="badge" id="b3">Pump --</span><span class="badge" id="b4">Generator --</span><span class="badge" id="b5">River --</span></div></div>
<div class="card"><canvas id="cv"></canvas><small>Drag to rotate, scroll to zoom. The wheel turns when the generator makes voltage.</small></div>
</div>

</div>
<script>
var cv=document.getElementById('cv'),cx=cv.getContext('2d');
var yaw=-0.75,pitch=0.32,zoom=1,W=0,H=0;
var S={level:45,ok:true,valve:false,pump:false,auto:false,mv:0,ma:0,river:2000,rok:true,msg:'',demo:true};
var wA=0,wW=0,mode='demo',lastData=0,msgT=0,frameN=0,last=Date.now();
var E={};
['lv','bar','vs','ps','md','mv','ma','rv','rr','msg','b1','b2','b3','b4','b5','cs','cb','ch'].forEach(function(id){E[id]=document.getElementById(id)});
var OR=[232,135,58],GR=[138,145,156],GL=[120,170,230],BL=[55,138,221],GN=[26,160,90],RD=[200,60,50],WD=[176,141,87];
var TL=[29,158,117],WH=[236,236,230],SV=[185,190,198],PB=[30,90,170],RP=[205,35,35],BK=[35,35,38],CB=[40,55,150],CG=[40,190,110],BM=[120,200,255],PG=[170,230,190];
var FC=[[0,1,2,3],[4,5,6,7],[0,1,5,4],[3,2,6,7],[0,3,7,4],[1,2,6,5]];
var faces=[];
function fit(){
var r=cv.getBoundingClientRect(),d=window.devicePixelRatio||1;
if(Math.abs(r.width-W)>1||Math.abs(r.height-H)>1){W=r.width;H=r.height;cv.width=Math.round(W*d);cv.height=Math.round(H*d)}
cx.setTransform(d,0,0,d,0,0)}
function tr(X,Y,Z){
X-=30;Y-=250;
var c=Math.cos(yaw),s=Math.sin(yaw),x1=X*c+Z*s,z1=-X*s+Z*c;
var cp=Math.cos(pitch),sp=Math.sin(pitch);
return [x1,Y*cp+z1*sp,-Y*sp+z1*cp]}
function addFace(P,col,al){
var p0=P[0],p1=P[1],p2=P[2],zs=0;
var ux=p1[0]-p0[0],uy=p1[1]-p0[1],uz=p1[2]-p0[2],vx=p2[0]-p0[0],vy=p2[1]-p0[1],vz=p2[2]-p0[2];
var nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx,nl=Math.sqrt(nx*nx+ny*ny+nz*nz)||1;
var sh=0.55+0.45*Math.abs((nx*0.4+ny*0.75-nz*0.52)/nl);
P.forEach(function(q){zs+=q[2]});
faces.push({p:P,z:zs/P.length,
f:'rgba('+Math.round(col[0]*sh)+','+Math.round(col[1]*sh)+','+Math.round(col[2]*sh)+','+al+')',e:al>=1})}
function box(x,y,z,w,h,d,col,al,rz,px,py){
var a=w/2,b=h/2,c=d/2;
var V=[[-a,-b,-c],[a,-b,-c],[a,b,-c],[-a,b,-c],[-a,-b,c],[a,-b,c],[a,b,c],[-a,b,c]];
var cr=Math.cos(rz||0),sr=Math.sin(rz||0);
var P=V.map(function(v){
var X=v[0]+x,Y=v[1]+y,Z=v[2]+z;
if(rz){var dx=X-px,dy=Y-py;X=px+dx*cr-dy*sr;Y=py+dx*sr+dy*cr}
return tr(X,Y,Z)});
FC.forEach(function(f){addFace([P[f[0]],P[f[1]],P[f[2]],P[f[3]]],col,al)})}
function prism(x,y,z,r,len,ax,col,al,n){
var A=[],B=[],i,a,j;
function pt(a,l){var c=r*Math.cos(a),s=r*Math.sin(a);
if(ax==='y')return tr(x+c,y+l,z+s);
if(ax==='x')return tr(x+l,y+c,z+s);
return tr(x+c,y+s,z+l)}
for(i=0;i<n;i++){a=i*2*Math.PI/n;A.push(pt(a,-len/2));B.push(pt(a,len/2))}
for(i=0;i<n;i++){j=(i+1)%n;addFace([A[i],A[j],B[j],B[i]],col,al)}
addFace(A,col,al);addFace(B,col,al)}
function scene(t){
faces=[];
var lv=Math.max(0,Math.min(1,S.level/100)),uh=Math.max(1,lv*118),lh=S.rok?12+(1-lv)*55:6,wt=343+uh,i;
box(0,7.5,0,520,15,320,GR,1);
[[-235,-65],[-65,-65],[-235,65],[-65,65]].forEach(function(p){
box(p[0],175,p[1],12,320,12,WD,1);box(p[0],28,p[1],26,26,26,OR,1);box(p[0],322,p[1],26,26,26,OR,1)});
box(-150,339,0,180,8,150,OR,1);
box(-150,wt-uh/2,0,154,uh,134,BL,0.65);
box(-150,403,0,160,120,140,GL,0.16);
box(110,15+lh/2,0,256,lh,176,BL,0.4);
box(110,65,0,260,100,180,GL,0.16);
box(-62,115,0,6,200,180,OR,0.16);box(-62,275,0,6,120,180,OR,0.16);
box(-150,465,0,164,4,144,GL,0.3);
box(-150,471,0,46,2,22,PB,1);
box(-150,474,0,10,4,5,SV,1);
prism(-162,464,0,8,12,'y',SV,1,10);prism(-138,464,0,8,12,'y',SV,1,10);
prism(-162,457.5,0,6,1,'y',BK,1,10);prism(-138,457.5,0,6,1,'y',BK,1,10);
[-157,-153,-149,-145].forEach(function(px){box(px,471,13,1.5,1.5,6,SV,1)});
if(457-wt>2)box(-150,(457+wt)/2,0,3,457-wt,3,BM,0.3);
box(60,48,-60,14,60,1.5,RP,1);
for(i=0;i<5;i++)box(55.2+i*2.6,48,-59.1,1,52,0.4,SV,1);
box(60,81,-60,10,6,6,BK,1);
[57,60,63].forEach(function(px){box(px,89,-60,1.5,8,1.5,SV,1)});
var pcol=S.pump?PG:WH;
prism(5,26,60,11,45,'x',pcol,1,12);
prism(17,44,60,4,14,'y',pcol,1,8);
box(-10,26,80,2,2,22,BK,1);
var pc=S.valve?TL:GR,rc=S.pump?BL:GR;
box(-58.5,353,0,27,7,7,pc,1);box(-45,318,0,7,70,7,pc,1);box(6.5,251,0,47,7,7,pc,1);box(30,240,0,7,22,7,pc,1);
box(17,270,60,7,440,7,rc,1);box(-46.5,490,60,127,7,7,rc,1);box(-110,472,60,7,35,7,rc,1);
box(-45,255,0,20,22,20,WH,1);
prism(-45,274,0,4.5,18,'y',WH,1,8);
prism(-26,251,0,4.5,18,'x',WH,1,8);
box(-45,255,20,22,20,20,SV,1);
box(-45,255,20,16,14,26,S.valve?CG:CB,1);
box(-43,249,41,2,2,16,BK,1);box(-47,249,41,2,2,16,BK,1);
for(i=0;i<12;i++){var a=wA+i*Math.PI/6,px=45+42*Math.cos(a),py=175+42*Math.sin(a);box(px,py,0,16,3,40,OR,1,a+0.5,px,py)}
box(45,175,0,12,12,76,GR,1,wA,45,175);
[-20,20].forEach(function(z){box(45,175,z,92,4,4,OR,1,wA,45,175);box(45,175,z,92,4,4,OR,1,wA+Math.PI/2,45,175)});
box(45,175,68,30,30,40,S.mv>20?GN:GR,1);
if(S.valve)for(var k=0;k<3;k++){box(30,230-((t*90+k*15)%50),0,5,5,5,BL,1)}}
function draw(t){
fit();if(W<10||H<10)return;cx.clearRect(0,0,W,H);scene(t);
faces.sort(function(a,b){return b.z-a.z});
var base=Math.min(W,H)/800*zoom;
faces.forEach(function(f){
cx.beginPath();
f.p.forEach(function(p,i){var sc=base*1400/(1400+p[2]),X=W/2+p[0]*sc,Y=H/2-p[1]*sc;if(i)cx.lineTo(X,Y);else cx.moveTo(X,Y)});
cx.closePath();cx.fillStyle=f.f;cx.fill();
if(f.e){cx.strokeStyle='rgba(0,0,0,0.3)';cx.lineWidth=0.6;cx.stroke()}})}

function upd(){
var g=S.mv>20,sfx=S.demo?' (demo)':'';
E.lv.textContent=S.ok?S.level.toFixed(1)+' %':'SENSOR ERROR';
E.bar.style.width=(S.ok?S.level:0)+'%';
E.vs.textContent=S.valve?'OPEN':'CLOSED';E.vs.className='badge'+(S.valve?' on':'');
E.ps.textContent=S.pump?'ON':'OFF';E.ps.className='badge'+(S.pump?' on':'');
E.md.textContent=S.auto?'AUTO valve':'MANUAL valve';
E.mv.textContent=S.mv.toFixed(1);E.ma.textContent=S.ma.toFixed(2);
E.rv.textContent=S.rok?'OK':'LOW';E.rv.className='badge'+(S.rok?' on':' warn');E.rr.textContent='raw '+S.river;
E.msg.textContent=S.msg||'';
E.b1.textContent='Level '+(S.ok?S.level.toFixed(0)+'%':'ERROR')+sfx;
E.b2.textContent='Valve '+(S.valve?'OPEN':'CLOSED');E.b2.className='badge'+(S.valve?' on':'');
E.b3.textContent='Pump '+(S.pump?'ON':'OFF');E.b3.className='badge'+(S.pump?' on':'');
E.b4.textContent=(g?'GENERATING ':'Generator ')+S.mv.toFixed(0)+' mV';E.b4.className='badge'+(g?' on':'');
E.b5.textContent='River '+(S.rok?'OK':'LOW');E.b5.className='badge'+(S.rok?' on':' warn')}
function setConn(text){
var map={demo:'Demo (not connected)',serial:'Connected via USB',http:'Connected (ESP32 WiFi)'};
E.cs.textContent=text||map[mode];
E.cs.className='badge'+(mode==='demo'?'':' on');
E.cb.textContent=mode==='serial'?'Disconnect':'Connect ESP32 (USB)';
E.cb.style.display=mode==='http'?'none':'';
E.ch.style.display=mode==='demo'?'':'none'}
function apply(d){for(var k in d)S[k]=d[k];S.demo=false;lastData=Date.now();upd()}
var rbuf='';
function feed(t){
rbuf+=t;var i;
while((i=rbuf.indexOf('\n'))>=0){
var line=rbuf.slice(0,i).trim();rbuf=rbuf.slice(i+1);
if(line.charAt(0)==='{'){try{apply(JSON.parse(line))}catch(e){}}}}
var port=null,writer=null,reader=null;
async function connectSerial(){
if(!('serial' in navigator)){setConn('Web Serial needs Chrome or Edge on a PC');return}
try{
port=await navigator.serial.requestPort();
await port.open({baudRate:115200});
writer=port.writable.getWriter();
mode='serial';S.demo=false;setConn('Connected, waiting for data');
readLoop()
}catch(e){port=null;setConn(e.name==='NotFoundError'?'No port chosen':'Could not open the port (close the Arduino Serial Monitor)')}}
async function readLoop(){
var dec=new TextDecoder();
reader=port.readable.getReader();
try{
while(true){var r=await reader.read();if(r.done)break;feed(dec.decode(r.value,{stream:true}))}
}catch(e){}
try{reader.releaseLock()}catch(e){}
try{writer.releaseLock()}catch(e){}
try{await port.close()}catch(e){}
reader=null;writer=null;port=null;mode='demo';S.demo=true;setConn()}
function toggleConn(){
if(mode==='serial'){if(reader)reader.cancel()}else connectSerial()}
function c(x){
if(mode==='serial'){if(writer)writer.write(new TextEncoder().encode(x+'\n'))}
else if(mode==='http'){fetch('/cmd?x='+x).then(poll)}
else demoCmd(x)}
function say(t){S.msg=t;msgT=Date.now()}
function demoCmd(x){
if(x==='pumpon'){S.pump=true;S.valve=false;say('Pump ON (demo)')}
else if(x==='pumpoff'){S.pump=false;say('Pump OFF (demo)')}
else if(x==='valveopen'){if(S.pump)say('Stop the pump first');else if(S.auto)say('Switch to Manual valve first');else{S.valve=true;say('Valve OPEN (demo)')}}
else if(x==='valveclose'){if(S.auto)say('Switch to Manual valve first');else{S.valve=false;say('Valve CLOSED (demo)')}}
else if(x==='auto'){S.auto=true;say('Auto valve (demo)')}
else if(x==='manual'){S.auto=false;say('Manual valve (demo)')}
upd()}
function demoTick(dt){
if(mode!=='demo')return;
if(S.pump){S.level=Math.min(100,S.level+4*dt);if(S.level>=90){S.pump=false;say('Pump stopped: tank full (demo)')}}
else if(S.valve){S.level=Math.max(0,S.level-2*dt)}
if(S.auto&&!S.pump){if(!S.valve&&S.level>50)S.valve=true;else if(S.valve&&S.level<45)S.valve=false}
S.mv=(S.valve&&!S.pump)?Math.round(100+60*Math.sin(Date.now()/400)):0;S.ma=S.mv/22;
S.ok=true;S.rok=true;S.demo=true;
if(S.msg&&Date.now()-msgT>6000)S.msg=''}
function poll(){
if(mode!=='http')return;
fetch('/status').then(function(r){return r.json()}).then(apply).catch(function(){setConn('Connection lost')})}
function frame(now){
var dt=Math.min((Date.now()-last)/1000,0.1);last=Date.now();
var target=S.mv>20?Math.min(9,S.mv/35):0;
wW+=(target-wW)*Math.min(1,dt*3);wA-=wW*dt;
demoTick(dt);
if(++frameN%8===0)upd();
draw(Date.now()/1000);requestAnimationFrame(frame)}
var drag=null;
cv.addEventListener('pointerdown',function(e){drag=[e.clientX,e.clientY];cv.setPointerCapture(e.pointerId)});
cv.addEventListener('pointermove',function(e){if(!drag)return;
yaw+=(e.clientX-drag[0])*0.01;pitch=Math.max(-0.2,Math.min(1.3,pitch+(e.clientY-drag[1])*0.01));drag=[e.clientX,e.clientY]});
cv.addEventListener('pointerup',function(){drag=null});
cv.addEventListener('wheel',function(e){e.preventDefault();zoom=Math.max(0.5,Math.min(2.5,zoom*(1-e.deltaY*0.001)))},{passive:false});
setInterval(function(){
if(mode==='serial'&&lastData&&Date.now()-lastData>4000)setConn('Connected, no data (press reset on the ESP32)')},1000);
if(location.protocol==='http:'&&location.hostname!=='localhost'&&location.hostname!=='127.0.0.1'){mode='http';S.demo=false;setInterval(poll,1000);poll()}
setConn();upd();requestAnimationFrame(frame);
</script></body></html>
