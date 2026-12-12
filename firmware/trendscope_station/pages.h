#pragma once
// Páginas web servidas por el ESP32 (separadas del .ino para que el
// preprocesador de Arduino no rompa los raw strings).
#include <Arduino.h>

// ============================================================
// PÁGINAS WEB
// ============================================================
const char PANEL_HTML[] PROGMEM = R"tshtml(
<!DOCTYPE html>
<html lang="es"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>TrendScope Station · Panel</title>
<style>
:root{--bg:#f3f5f7;--card:#fff;--ink:#17202a;--muted:#5b6672;--line:#dde4ea;--accent:#0f766e;--danger:#b42318;--ok:#16794c;--warn:#b45309}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font-family:system-ui,Segoe UI,Roboto,Arial,sans-serif}
header{background:#111827;color:#fff;padding:18px}header h1{margin:0;font-size:22px}header p{margin:4px 0 0;color:#cbd5e1;font-size:14px}
.wrap{max-width:1150px;margin:0 auto;padding:0 16px}main{padding:16px 0 32px}
.toolbar{display:flex;flex-wrap:wrap;gap:8px;align-items:center;margin-bottom:14px}
button,.button{border:0;border-radius:10px;padding:9px 13px;font-weight:650;background:var(--accent);color:#fff;cursor:pointer;font-size:14px;text-decoration:none}
button.secondary,.button.secondary{background:#fff;color:var(--ink);border:1px solid var(--line)}button.danger{background:#fff;color:var(--danger);border:1px solid #f0b8b3}
.pill{display:inline-flex;align-items:center;gap:8px;background:#fff;border:1px solid var(--line);border-radius:999px;padding:7px 12px;font-size:13px;font-weight:650}
.dot{width:10px;height:10px;border-radius:50%;background:#94a3b8}.dot.on{background:var(--ok)}.dot.warn{background:var(--warn)}.dot.near{background:#dc2626}
.grid{display:grid;grid-template-columns:repeat(4,1fr);gap:12px}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:14px}
.label{font-size:12px;text-transform:uppercase;letter-spacing:.05em;color:var(--muted);font-weight:700}
.value{font-size:26px;font-weight:780;margin-top:6px}.sub{font-size:13px;color:var(--muted);margin-top:3px}
.wide{margin-top:12px}h2{font-size:17px;margin:0 0 4px}.hint{font-size:13px;color:var(--muted);margin:0 0 10px}
.tablewrap{overflow-x:auto}table{width:100%;border-collapse:collapse;font-size:14px;min-width:760px}
th,td{padding:9px;border-bottom:1px solid var(--line);text-align:left;white-space:nowrap}th{color:var(--muted);font-size:12px;text-transform:uppercase}
td.num{text-align:right;font-variant-numeric:tabular-nums}.empty{padding:18px;text-align:center;color:var(--muted)}
@media(max-width:820px){.grid{grid-template-columns:repeat(2,1fr)}}
</style></head><body>
<header><div class="wrap"><h1>TrendScope Station · Panel</h1>
<p>Qué variante frena, acerca y convence a la gente. Sin cámara: solo distancia y tiempo.</p></div></header>
<main class="wrap">
<div class="toolbar">
  <span class="pill"><span id="zoneDot" class="dot"></span><span id="zoneText">--</span></span>
  <span class="pill"><span id="screenDot" class="dot"></span><span id="screenText">Pantalla --</span></span>
  <button id="calBtn">Calibrar pasillo vacío</button>
  <button id="testBtn" class="secondary">Probar oferta</button>
  <a class="button secondary" href="/api/sessions.csv">Descargar CSV</a>
  <a class="button secondary" href="/pantalla" target="_blank">Abrir pantalla</a>
  <button id="resetBtn" class="danger">Reiniciar datos</button>
</div>
<section class="grid">
  <article class="card"><div class="label">Distancia</div><div id="dist" class="value">--</div><div id="distSub" class="sub">--</div></article>
  <article class="card"><div class="label">Sesión actual</div><div id="cur" class="value">--</div><div id="curSub" class="sub">--</div></article>
  <article class="card"><div class="label">Referencia (vacío)</div><div id="ref" class="value">--</div><div id="refSub" class="sub">Calibrar sin gente enfrente</div></article>
  <article class="card"><div class="label">Total de pasadas</div><div id="tot" class="value">0</div><div id="totSub" class="sub">--</div></article>
</section>
<section class="card wide">
  <h2>Sensor en vivo y calibración</h2>
  <p class="hint">Gris = lectura cruda · verde = filtrada (la que cuenta) · rojo = umbral de presencia · naranja = zona cerca. Si la línea verde cruza el rojo sin nadie enfrente, hay ruido: calibrá de nuevo o subí el margen.</p>
  <canvas id="live" style="width:100%;height:200px;display:block"></canvas>
  <p class="hint" id="liveInfo" style="margin-top:6px">--</p>
  <details style="margin-top:8px"><summary style="cursor:pointer;font-weight:650">Ajustes finos (se guardan en el ESP32)</summary>
  <div style="display:grid;grid-template-columns:repeat(4,1fr);gap:10px;margin-top:10px" id="tuneForm">
    <label class="sub">Lejos: más de (cm)<input type="number" id="t_farCm" min="80" max="400" style="width:100%"></label>
    <label class="sub">Cerca: menos de (cm)<input type="number" id="t_nearCm" min="30" max="250" style="width:100%"></label>
    <label class="sub">Margen bajo la referencia (cm)<input type="number" id="t_deltaCm" min="5" max="150" style="width:100%"></label>
    <label class="sub">Anti-ruido: presencia mínima (ms)<input type="number" id="t_enterMs" min="0" max="3000" step="100" style="width:100%"></label>
    <label class="sub">Se frenó: desde (ms)<input type="number" id="t_stopMs" min="1000" max="15000" step="500" style="width:100%"></label>
    <label class="sub">Oferta: cerca durante (ms)<input type="number" id="t_approachMs" min="500" max="6000" step="100" style="width:100%"></label>
    <label class="sub">Corte tolerado (ms)<input type="number" id="t_gapMs" min="300" max="5000" step="100" style="width:100%"></label>
    <div style="display:flex;gap:8px;align-items:end"><button id="tuneSave">Guardar</button><button id="tuneReset" class="secondary">Valores de fábrica</button></div>
  </div></details>
</section>
<section class="card wide">
  <h2>Experimento A/B/C</h2>
  <p class="hint">Tasas por variante al aire. Una pasada es alguien a menos de 3 m; se frenó = 3 s o más; se acercó = menos de 1,2 m por 1,5 s (dispara la oferta).</p>
  <div class="tablewrap"><table><thead><tr>
    <th>Variante</th><th>Al aire</th><th class="num">Pasadas</th><th class="num">Se frenaron</th><th class="num">% frenó</th>
    <th class="num">Permanencia prom.</th><th class="num">Se acercaron</th><th class="num">Ofertas</th><th class="num">👍 Me interesa</th><th class="num">👎 No interesado</th>
  </tr></thead><tbody id="vbody"></tbody></table></div>
</section>
<section class="card wide">
  <h2>Internet para la MSI (hotspot)</h2>
  <p class="hint">Para que la MSI tenga internet durante la prueba: prendé el hotspot del celular en <b>2,4 GHz</b> (en iPhone: "Maximizar compatibilidad"), cargalo acá y el ESP32 se reinicia conectado a él. Después conectá la MSI al mismo hotspot y abrí la dirección que aparece abajo (también sale por el Monitor Serie). La red propia <b>TrendScope-Station</b> sigue activa por si algo falla.</p>
  <div id="wifiState" class="pill" style="margin-bottom:10px">--</div>
  <div style="display:grid;grid-template-columns:2fr 2fr auto auto auto;gap:8px;align-items:end">
    <label class="sub">Red (nombre del hotspot)<input id="w_ssid" list="w_list" style="width:100%"><datalist id="w_list"></datalist></label>
    <label class="sub">Clave<input id="w_pass" type="password" style="width:100%"></label>
    <button id="wScan" class="secondary">Buscar redes</button>
    <button id="wSave">Guardar y reiniciar</button>
    <button id="wForget" class="danger">Olvidar</button>
  </div>
</section>
<section class="card wide">
  <h2>Piezas de la pantalla (flyers)</h2>
  <p class="hint">Un JPG 16:9 por variante (ideal 1920×1080, calidad ~80%, hasta <span id="maxKb">420</span> KB). Sin imagen, la pantalla muestra la diapositiva de texto. Dejá libre la franja de abajo.</p>
  <div id="imgs" style="display:grid;grid-template-columns:repeat(auto-fill,minmax(200px,1fr));gap:12px"></div>
  <p class="hint" id="fsInfo" style="margin-top:8px">--</p>
</section>
<section class="card wide">
  <h2>Sesiones recientes</h2>
  <p class="hint">Las últimas 30. Guardá el CSV antes de apagar: las sesiones viven en memoria (los totales por variante sí se guardan).</p>
  <div class="tablewrap"><table><thead><tr>
    <th>Hora</th><th>Qué hizo</th><th class="num">Duración</th><th class="num">Dist. mín.</th><th>Variante</th><th>Cupón</th><th>Voto</th>
  </tr></thead><tbody id="sbody"></tbody></table><div id="sempty" class="empty">Todavía no pasó nadie.</div></div>
</section>
<p class="hint" id="foot">--</p>
</main>
<script>
const $=id=>document.getElementById(id);
const fmtS=ms=>{if(!ms||ms<0)return'0 s';const s=Math.round(ms/1000);return s<60?s+' s':Math.floor(s/60)+' min '+String(s%60).padStart(2,'0')+' s'};
const fmtD=v=>(v===null||v===undefined||isNaN(v))?'--':Math.round(v)+' cm';
const pct=(a,b)=>b?Math.round(100*a/b)+'%':'--';
const esc=s=>String(s??'').replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
let pin=sessionStorage.getItem('pin')||'';
function askPin(){if(!pin){pin=prompt('PIN del panel')||'';sessionStorage.setItem('pin',pin)}return pin}
async function admin(path,msg){if(msg&&!confirm(msg))return;const p=askPin();const r=await fetch(path+(path.includes('?')?'&':'?')+'pin='+encodeURIComponent(p),{method:'POST'});
 if(r.status===403){alert('PIN incorrecto');pin='';sessionStorage.removeItem('pin')}refresh();loadSessions()}
$('calBtn').onclick=()=>admin('/api/calibrate','Sin nadie frente al sensor durante 5 segundos. ¿Calibrar?');
$('testBtn').onclick=()=>admin('/api/test-offer');
$('resetBtn').onclick=()=>admin('/api/reset','Se borran sesiones y totales. Descargá el CSV antes. ¿Continuar?');
const ZONES={cerca:['near','Alguien cerca'],media:['on','Alguien frenado/pasando'],lejos:['','Pasillo vacío'],sin_lectura:['warn','Sensor sin lectura']};
async function refresh(){try{
 const d=await (await fetch('/api/status',{cache:'no-store'})).json();
 const z=d.calibrating?['warn','Calibrando…']:(ZONES[d.zone]||['','--']);
 $('zoneDot').className='dot '+z[0];$('zoneText').textContent=z[1];
 $('screenDot').className='dot '+(d.screenAlive?'on':'warn');
 $('screenText').textContent=d.screenAlive?('Pantalla: variante '+d.variantKey):'Pantalla sin conectar';
 $('dist').textContent=fmtD(d.distanceCm);$('distSub').textContent='Zona: '+d.zone;
 $('cur').textContent=d.sessionActive?fmtS(d.sessionMs):'--';
 $('curSub').textContent=d.sessionActive?(d.sessionApproach?'Se acercó':(d.sessionMs>=3000?'Se frenó':'Pasando')):'Nadie';
 $('ref').textContent=fmtD(d.referenceCm);
 $('refSub').innerHTML=(d.calBlockedCm!==null&&d.calBlockedCm!==undefined)
  ?'<b style="color:#b42318">Calibración rechazada: algo tapa el sensor a '+Math.round(d.calBlockedCm)+' cm. Despejá el frente y recalibrá.</b>'
  :('Umbral: '+fmtD(d.thresholdCm)+(d.calOk?'':' · última calibración sin eco'));
 let tp=0,ts=0;const rows=d.variants.map(v=>{tp+=v.passes;ts+=v.stops;
  return '<tr><td><b>'+esc(v.key)+'</b> · '+esc(v.style)+'</td><td>'+fmtS(v.airtimeMs)+'</td><td class="num">'+v.passes+'</td><td class="num">'+v.stops+'</td><td class="num">'+pct(v.stops,v.passes)+
  '</td><td class="num">'+fmtS(v.stops?v.stopDwellMs/v.stops:0)+'</td><td class="num">'+v.approaches+'</td><td class="num">'+v.offers+'</td><td class="num">'+v.likes+'</td><td class="num">'+v.dislikes+'</td></tr>'});
 $('vbody').innerHTML=rows.join('');$('tot').textContent=tp;$('totSub').textContent=ts+' se frenaron ('+pct(ts,tp)+')';
 $('foot').textContent='ESP32 en '+d.ip+' · encendido hace '+fmtS(d.uptimeMs)+(d.clock?(' · hora '+d.clock):' · sin hora (abrí la pantalla)');
}catch(e){$('zoneText').textContent='Sin conexión con el ESP32'}}
async function loadSessions(){try{
 const s=await (await fetch('/api/sessions',{cache:'no-store'})).json();
 $('sempty').style.display=s.length?'none':'block';
 $('sbody').innerHTML=s.map(e=>'<tr><td>'+esc(e.clock||fmtS(e.startMs))+'</td><td>'+esc(e.kind)+'</td><td class="num">'+fmtS(e.durationMs)+'</td><td class="num">'+fmtD(e.minCm)+
  '</td><td>'+esc(e.variant)+'</td><td>'+esc(e.code||'')+'</td><td>'+(e.vote>0?'👍':e.vote<0?'👎':'')+'</td></tr>').join('');
}catch(e){}}
async function loadImages(){try{
 const d=await (await fetch('/api/images',{cache:'no-store'})).json();
 $('maxKb').textContent=Math.round(d.maxBytes/1024);
 $('fsInfo').textContent=d.fsOk?('Espacio usado: '+Math.round(d.usedBytes/1024)+' de '+Math.round(d.totalBytes/1024)+' KB'):'Memoria de archivos no disponible';
 $('imgs').innerHTML=d.images.map(im=>'<div style="border:1px solid var(--line);border-radius:12px;padding:10px">'+
  '<b>Variante '+esc(im.key)+'</b><div style="aspect-ratio:16/9;background:#e5e7eb;border-radius:8px;margin:8px 0;overflow:hidden">'+
  ((im.extUrl||im.url)?'<img src="'+esc(im.extUrl||im.url)+'" style="width:100%;height:100%;object-fit:cover" onerror="this.replaceWith(Object.assign(document.createElement(\'div\'),{className:\'empty\',textContent:\'No se pudo cargar la foto\'}))">':'<div class="empty">Sin imagen (usa texto)</div>')+'</div>'+
  '<div class="sub" style="margin-bottom:4px">'+(im.extUrl?'Usando <b>foto externa</b> (URL)':(im.url?'Usando foto guardada en el ESP32':'Sin foto'))+'</div>'+
  '<div style="display:flex;gap:6px;margin-bottom:6px"><input data-urlslot="'+esc(im.key)+'" value="'+esc(im.extUrl)+'" placeholder="https://… (foto por fuera del ESP32)" style="flex:1;min-width:0">'+
  '<button class="secondary" data-saveurl="'+esc(im.key)+'">Usar URL</button></div>'+
  '<input type="file" accept="image/jpeg" data-slot="'+esc(im.key)+'"> '+(im.url?'<button class="danger" data-del="'+esc(im.key)+'">Quitar</button> <span class="hint">'+Math.round(im.bytes/1024)+' KB</span>':'')+'</div>').join('');
 document.querySelectorAll('button[data-saveurl]').forEach(b=>b.onclick=async()=>{const k=b.dataset.saveurl;
  const u=document.querySelector('input[data-urlslot="'+k+'"]').value.trim();const p=askPin();
  const r=await fetch('/api/image-url?slot='+k+'&url='+encodeURIComponent(u)+'&pin='+encodeURIComponent(p),{method:'POST'});
  let msg='';try{msg=(await r.json()).error||''}catch(e){}
  if(r.status===403){alert('PIN incorrecto');pin='';sessionStorage.removeItem('pin');return}
  alert(r.ok?(u?'Listo: la publicidad '+k+' usa la foto externa. Recargá la pantalla.':'Listo: se quitó la URL de '+k+'.'):'No se pudo guardar: '+msg);loadImages()});
 document.querySelectorAll('input[data-slot]').forEach(inp=>inp.onchange=()=>uploadImage(inp.dataset.slot,inp.files[0]));
 document.querySelectorAll('button[data-del]').forEach(b=>b.onclick=()=>admin('/api/image-delete?slot='+b.dataset.del,'¿Quitar la imagen '+b.dataset.del+'?').then(loadImages));
}catch(e){}}
async function uploadImage(slot,file){if(!file)return;const p=askPin();const fd=new FormData();fd.append('file',file,slot.toLowerCase()+'.jpg');
 $('fsInfo').textContent='Subiendo '+slot+'…';
 const r=await fetch('/api/upload?slot='+slot+'&pin='+encodeURIComponent(p),{method:'POST',body:fd});
 let msg='';try{msg=(await r.json()).error||''}catch(e){}
 if(r.status===403){pin='';sessionStorage.removeItem('pin')}
 if(!r.ok)alert('No se pudo subir: '+(msg||('HTTP '+r.status)));loadImages()}
// ---------- Sensor en vivo ----------
async function drawLive(){try{
 const d=await (await fetch('/api/live',{cache:'no-store'})).json();
 const c=$('live'),ctx=c.getContext('2d'),w=c.clientWidth||900,h=200,dpr=window.devicePixelRatio||1;
 c.width=w*dpr;c.height=h*dpr;ctx.setTransform(dpr,0,0,dpr,0,0);ctx.clearRect(0,0,w,h);
 const max=Math.max(350,(d.reference||0)+30),y=v=>8+(1-v/max)*(h-24),n=Math.max(d.raw.length,2),x=i=>40+i*(w-50)/(n-1);
 ctx.font='11px system-ui';ctx.fillStyle='#64748b';
 for(const v of [0,100,200,300]){ctx.strokeStyle='#eef2f6';ctx.beginPath();ctx.moveTo(40,y(v));ctx.lineTo(w-10,y(v));ctx.stroke();ctx.fillText(v+' cm',2,y(v)+4)}
 const hline=(v,col,dash)=>{if(v===null||v===undefined)return;ctx.strokeStyle=col;ctx.setLineDash(dash);ctx.lineWidth=1.5;ctx.beginPath();ctx.moveTo(40,y(v));ctx.lineTo(w-10,y(v));ctx.stroke();ctx.setLineDash([])};
 hline(d.threshold,'#dc2626',[6,4]);hline(d.near,'#f59e0b',[3,3]);hline(d.reference,'#2563eb',[1,4]);
 const line=(arr,col,lw)=>{ctx.strokeStyle=col;ctx.lineWidth=lw;ctx.beginPath();let pen=false;
  arr.forEach((v,i)=>{if(v<0){pen=false;return}if(!pen){ctx.moveTo(x(i),y(v));pen=true}else ctx.lineTo(x(i),y(v))});ctx.stroke()};
 line(d.raw,'#cbd5e1',1.5);line(d.filt,'#0f766e',2.5);
 const valid=d.raw.filter(v=>v>=0),miss=d.raw.length-valid.length;
 let spread='--';if(valid.length>3){const m=[...valid].sort((a,b)=>a-b),med=m[m.length>>1];const dev=m.map(v=>Math.abs(v-med)).sort((a,b)=>a-b);spread=dev[dev.length>>1]+' cm'}
 $('liveInfo').textContent='Últimos 6 s · lecturas sin eco: '+miss+' de '+d.raw.length+' · variación típica: '+spread+(d.reference?' · referencia '+Math.round(d.reference)+' cm':' · sin calibrar');
}catch(e){}}
let tuneLoaded=false;
function fillTune(t){if(tuneLoaded||!t)return;for(const k in t){const el=$('t_'+k);if(el)el.value=t[k]}tuneLoaded=true}
$('tuneSave').onclick=async()=>{const p=askPin();const q=['farCm','nearCm','deltaCm','enterMs','stopMs','approachMs','gapMs'].map(k=>k+'='+encodeURIComponent($('t_'+k).value)).join('&');
 const r=await fetch('/api/tune?'+q+'&pin='+encodeURIComponent(p),{method:'POST'});if(r.status===403){alert('PIN incorrecto');pin='';sessionStorage.removeItem('pin');return}
 tuneLoaded=false;alert(r.ok?'Ajustes guardados':'No se pudo guardar')};
$('tuneReset').onclick=async()=>{if(!confirm('¿Volver a los valores de fábrica?'))return;await admin('/api/tune?reset=1');tuneLoaded=false};
// ---------- Wi-Fi / hotspot ----------
function showWifi(wf){if(!wf)return;const s=$('wifiState');
 if(wf.connected){s.innerHTML='<span class="dot on"></span> Conectado a <b>'+esc(wf.ssid)+'</b> · abrí desde la MSI: <a href="http://'+esc(wf.staIp)+'/pantalla">http://'+esc(wf.staIp)+'/pantalla</a> y <a href="http://'+esc(wf.staIp)+'/">panel</a>'}
 else if(wf.ssid){s.innerHTML='<span class="dot warn"></span> Guardado <b>'+esc(wf.ssid)+'</b> pero no conecta (¿clave? ¿2,4 GHz?). Solo red propia '+esc(wf.apSsid)+' ('+esc(wf.apIp)+')'}
 else{s.innerHTML='<span class="dot"></span> Sin hotspot: solo red propia '+esc(wf.apSsid)+' ('+esc(wf.apIp)+'). La MSI no tiene internet en este modo.'}
 if(!$('w_ssid').value&&wf.ssid)$('w_ssid').value=wf.ssid}
$('wScan').onclick=async()=>{$('wScan').textContent='Buscando…';try{const l=await (await fetch('/api/wifi-scan',{cache:'no-store'})).json();
 $('w_list').innerHTML=l.map(n=>'<option value="'+esc(n.ssid)+'">'+esc(n.ssid)+' ('+n.rssi+' dBm)</option>').join('');
 if(l.length&&!$('w_ssid').value)$('w_ssid').value=l[0].ssid;$('wScan').textContent='Buscar redes ('+l.length+')'}catch(e){$('wScan').textContent='Buscar redes'}};
$('wSave').onclick=async()=>{const ss=$('w_ssid').value.trim();if(!ss){alert('Escribí el nombre del hotspot');return}
 if(!confirm('El ESP32 se reinicia y se conecta a "'+ss+'". Después conectá la MSI a ese hotspot y abrí la dirección que muestra el Monitor Serie (o volvé a TrendScope-Station → http://192.168.4.1/ para verla). ¿Seguir?'))return;
 const p=askPin();const r=await fetch('/api/wifi?ssid='+encodeURIComponent(ss)+'&pass='+encodeURIComponent($('w_pass').value)+'&pin='+encodeURIComponent(p),{method:'POST'});
 if(r.status===403){alert('PIN incorrecto');pin='';sessionStorage.removeItem('pin');return}alert(r.ok?'Guardado. El ESP32 se reinicia en 2 s.':'No se pudo guardar')};
$('wForget').onclick=()=>admin('/api/wifi?forget=1','¿Olvidar el hotspot? El ESP32 se reinicia solo con su red propia.');
async function refreshExtras(){try{const d=await (await fetch('/api/status',{cache:'no-store'})).json();fillTune(d.tune);showWifi(d.wifi)}catch(e){}}
refresh();loadSessions();loadImages();refreshExtras();drawLive();
setInterval(refresh,700);setInterval(loadSessions,3000);setInterval(drawLive,1000);setInterval(refreshExtras,5000);
</script></body></html>
)tshtml";

const char SCREEN_HTML[] PROGMEM = R"tshtml(
<!DOCTYPE html>
<html lang="es"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>TrendScope Station</title>
<style>
*{box-sizing:border-box}html,body{margin:0;height:100%;overflow:hidden;font-family:system-ui,Segoe UI,Roboto,Arial,sans-serif;cursor:none}
#slide{position:absolute;inset:0;display:flex;flex-direction:column;justify-content:center;padding:6vw;transition:background .6s,color .6s}
#headline{font-size:clamp(40px,7.5vw,120px);font-weight:850;line-height:1.02;margin:0;letter-spacing:-.02em}
#sub{font-size:clamp(20px,3vw,46px);margin:2.2vh 0 0;opacity:.85}
#slide{background-size:cover;background-position:center}
#slide.img #headline,#slide.img #sub{display:none}
#cta{position:absolute;left:0;right:0;bottom:0;padding:3vh 6vw;display:flex;justify-content:space-between;gap:20px;font-size:clamp(16px,1.9vw,28px);font-weight:650}
#slide.img #cta{background:rgba(0,0,0,.62);color:#fff}
#overlay{position:absolute;inset:0;display:none;align-items:center;justify-content:center;gap:5vw;padding:5vw;background:#0b1220;color:#fff}
#overlay.show{display:flex;animation:pop .35s ease-out}
#overlay.hide{animation:fade .45s ease-in forwards}
@keyframes fade{to{opacity:0;transform:scale(.98)}}
#qrbox{transition:opacity .3s}
@keyframes pop{from{transform:scale(.96);opacity:0}to{transform:scale(1);opacity:1}}
#otext{max-width:52vw}#otitle{font-size:clamp(36px,5.5vw,90px);font-weight:850;margin:0;line-height:1.05}
#obody{font-size:clamp(18px,2.4vw,38px);margin:2.5vh 0;opacity:.9}
#ocode{display:inline-block;font-size:clamp(28px,4vw,64px);font-weight:850;letter-spacing:.2em;background:#facc15;color:#111827;padding:.15em .5em;border-radius:14px}
#ohint{font-size:clamp(14px,1.6vw,24px);opacity:.75;margin-top:2vh}
#qrbox{background:#fff;padding:2vh;border-radius:20px}canvas{display:block;width:min(38vh,30vw);height:min(38vh,30vw);image-rendering:pixelated}
#bar{position:absolute;left:0;bottom:0;height:8px;background:#facc15;width:0}
#thanks{position:absolute;inset:0;display:none;align-items:center;justify-content:center;font-size:clamp(40px,7vw,110px);font-weight:850;background:rgba(15,118,110,.95);color:#fff}
#thanks.show{display:flex}
#nudge{position:absolute;left:50%;top:7vh;transform:translateX(-50%) translateY(-30px);opacity:0;pointer-events:none;
 background:#facc15;color:#111827;font-weight:850;font-size:clamp(26px,3.6vw,56px);padding:.45em 1.1em;border-radius:999px;
 box-shadow:0 12px 40px rgba(0,0,0,.35);transition:opacity .35s,transform .35s;white-space:nowrap}
#nudge.show{opacity:1;transform:translateX(-50%) translateY(0);animation:pulse 1.6s ease-in-out infinite}
@keyframes pulse{0%,100%{box-shadow:0 12px 40px rgba(0,0,0,.35)}50%{box-shadow:0 12px 60px rgba(250,204,21,.65)}}
#status{position:absolute;top:12px;right:12px;width:12px;height:12px;border-radius:50%;background:#16a34a;opacity:.6}
#status.off{background:#dc2626;opacity:1}
#start{position:absolute;inset:0;display:flex;align-items:center;justify-content:center;flex-direction:column;gap:16px;background:#111827;color:#fff;cursor:pointer;font-size:24px;text-align:center}
#start small{font-size:16px;opacity:.7}
</style></head><body>
<div id="slide"><h1 id="headline">TrendScope Station</h1><p id="sub">Conectando…</p>
<div id="cta"><span>👋 Acercate a la pantalla: tenemos algo para vos</span><span>¿Te interesa? 👍 Me interesa · 👎 No estoy interesado</span></div></div>
<div id="overlay"><div id="otext"><h2 id="otitle"></h2><p id="obody"></p><div id="ocode"></div>
<div id="ohint">Escaneá el QR con la cámara del celular</div></div><div id="qrbox"><canvas id="qr" width="400" height="400"></canvas></div><div id="bar"></div></div>
<div id="thanks">¡Gracias por tu respuesta!</div>
<div id="nudge">👋 ¡Acercate! Tenemos un beneficio para vos</div>
<div id="status"></div>
<div id="start">Tocá para iniciar la pantalla<small>Pantalla completa. En Windows, desactivá la suspensión mientras dure la prueba.</small></div>
<script>
const $=id=>document.getElementById(id);
let cfg=null,order=[],pos=0,slideTimer=null,current=-1;
let offerSeq=null,voteSeq=null,offerShowing=false,offerUntil=0,offerTotal=20000,sentClock=false;
function shuffle(a){for(let i=a.length-1;i>0;i--){const j=Math.floor(Math.random()*(i+1));[a[i],a[j]]=[a[j],a[i]]}return a}
function show(i){current=i;const v=cfg.variants[i];const s=$('slide');s.style.backgroundColor=v.bg;s.style.color=v.fg;
 s.style.backgroundImage=v.image?'url("'+v.image+'")':'none';s.classList.toggle('img',!!v.image);
 $('headline').textContent=v.headline;$('sub').textContent=v.sub}
function preload(){cfg.variants.forEach(v=>{if(v.image){const im=new Image();im.onerror=()=>{v.image=''};im.src=v.image}})}
let present=false,presentSince=0;
// No cambia de publicidad mientras haya alguien enfrente (tope de 60 s por si el sensor queda trabado).
function next(){if(offerShowing)return;if(present&&Date.now()-presentSince<60000)return;if(pos>=order.length){order=shuffle(cfg.variants.map((_,i)=>i));pos=0}show(order[pos++])}
function drawQr(o){const c=$('qr'),ctx=c.getContext('2d');const n=o.size,q=4,cell=Math.floor(c.width/(n+2*q));const off=Math.floor((c.width-cell*n)/2);
 ctx.fillStyle='#fff';ctx.fillRect(0,0,c.width,c.height);ctx.fillStyle='#000';
 for(let y=0;y<n;y++){const row=o.rows[y];for(let x=0;x<n;x++)if(row[x]==='1')ctx.fillRect(off+x*cell,off+y*cell,cell,cell)}}
// El modal abre AL INSTANTE con el texto y el código que llegan en /api/screen; el QR se dibuja apenas llega.
// Dura cfg.offerMs completos desde que se ve (no "lo que le queda" en el ESP32).
function openOffer(variant,code,seq){const v=cfg.variants[variant];if(!v)return;
 $('otitle').textContent=v.offerTitle;$('obody').textContent=v.offerText;$('ocode').textContent=code;
 const c=$('qr');c.getContext('2d').clearRect(0,0,c.width,c.height);$('qrbox').style.opacity='.25';
 offerTotal=cfg.offerMs;offerUntil=Date.now()+cfg.offerMs;offerShowing=true;$('nudge').classList.remove('show');
 $('overlay').classList.remove('hide');$('overlay').classList.add('show');loadQr(seq,0)}
async function loadQr(seq,attempt){try{const ctl=new AbortController();const t=setTimeout(()=>ctl.abort(),3000);
 const o=await (await fetch('/api/offer',{cache:'no-store',signal:ctl.signal})).json();clearTimeout(t);
 if(o.seq!==seq||!o.size)throw new Error('qr');drawQr(o);$('qrbox').style.opacity='1'}
 catch(e){if(offerShowing&&attempt<5)setTimeout(()=>loadQr(seq,attempt+1),400)}}
function closeOffer(){if(!offerShowing)return;offerShowing=false;$('overlay').classList.add('hide');
 setTimeout(()=>{$('overlay').classList.remove('show','hide')},450);
 clearInterval(slideTimer);next();slideTimer=setInterval(next,cfg.rotationMs)}
function thanks(){$('thanks').classList.add('show');setTimeout(()=>$('thanks').classList.remove('show'),1600)}
async function poll(){try{
 let url='/api/screen?v='+current;if(!sentClock){url+='&t='+Math.floor(Date.now()/1000)+'&tz='+(-new Date().getTimezoneOffset())}
 const ctl=new AbortController();const to=setTimeout(()=>ctl.abort(),2000);
 const d=await (await fetch(url,{cache:'no-store',signal:ctl.signal})).json();clearTimeout(to);sentClock=true;$('status').className='';
 if(d.present&&!present)presentSince=Date.now();
 // Cuando la persona se va, la publicidad que miraba sigue un rato más (reinicia el ciclo de rotación).
 if(!d.present&&present){clearInterval(slideTimer);slideTimer=setInterval(next,cfg.rotationMs)}
 present=!!d.present;
 // Hay alguien enfrente pero todavía no en la zona cerca: invitarlo a acercarse.
 $('nudge').classList.toggle('show',present&&d.zone==='media'&&!offerShowing);
 if(offerSeq===null){offerSeq=d.offerSeq;voteSeq=d.voteSeq;return}
 if(d.offerSeq!==offerSeq){offerSeq=d.offerSeq;if(d.offerActive)openOffer(d.offerVariant,d.offerCode,d.offerSeq)}
 if(d.voteSeq!==voteSeq){voteSeq=d.voteSeq;if(!offerShowing)thanks()}
}catch(e){$('status').className='off'}}
function tick(){if(offerShowing){const left=offerUntil-Date.now();$('bar').style.width=Math.max(0,100*left/offerTotal)+'%';if(left<=0)closeOffer()}}
async function boot(){cfg=await (await fetch('/api/config',{cache:'no-store'})).json();preload();next();slideTimer=setInterval(next,cfg.rotationMs);
 // Consultas de a una: la próxima sale recién cuando llega la respuesta (antes se amontonaban
 // y la pantalla se enteraba de la promo varios segundos tarde).
 (async function loop(){for(;;){await poll();await new Promise(r=>setTimeout(r,200))}})();
 setInterval(tick,100)}
$('start').onclick=()=>{$('start').remove();
 // La pantalla completa no se espera: si el navegador no responde, la presentación arranca igual.
 try{const p=document.documentElement.requestFullscreen();if(p&&p.catch)p.catch(()=>{})}catch(e){}
 boot().catch(()=>setTimeout(()=>location.reload(),3000))};
</script></body></html>
)tshtml";

