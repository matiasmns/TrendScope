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
:root{--b:#f4f3ef;--i:#1d232a;--m:#5b636c;--l:#e1ded6;--a:#0f6b63;--a2:#e3f1ee;--t:#ecebe5;--bad:#b42318}
*{box-sizing:border-box}[hidden]{display:none!important}
body{margin:0;background:var(--b);color:var(--i);font:15px/1.45 system-ui,"Segoe UI",Roboto,Arial,sans-serif}
.wrap{max-width:1150px;margin:0 auto;padding:0 16px}
header{background:#fff;border-bottom:1px solid var(--l)}header .wrap{display:flex;justify-content:space-between;align-items:center;gap:12px;padding:12px 16px}
h1{margin:0;font-size:19px}header p,#hClock,.hint,label,.meta,footer,.lg{color:var(--m);font-size:13px}header p{margin:2px 0 0}#hClock{white-space:nowrap}
main{padding:14px 0 32px}section{margin-top:14px}h2{font-size:17px;margin:0 0 2px}.hint{margin:0 0 10px}
.card,.st,.ad,details.cfg{background:#fff;border:1px solid var(--l);border-radius:14px;padding:12px 14px}
button,.btn{display:inline-flex;align-items:center;justify-content:center;min-height:40px;border:1px solid var(--a);border-radius:10px;padding:0 14px;font:inherit;font-size:14px;font-weight:600;background:var(--a);color:#fff;cursor:pointer;text-decoration:none}
.s2{background:#fff;color:var(--i);border-color:var(--l)}.dg{background:#fff;color:var(--bad);border-color:#ecb9b3}.dg.x{background:var(--bad);color:#fff}
:focus-visible{outline:3px solid #7fb8b1;outline-offset:2px}
input{width:100%;min-height:40px;border:1px solid #cfccc4;border-radius:8px;padding:0 10px;font:inherit}input[type=file]{padding:8px}
label{display:flex;flex-direction:column;gap:4px}.row{display:flex;flex-wrap:wrap;gap:8px;align-items:center}
#off{background:#fdecea;border:1px solid #f0b8b3;color:var(--bad);border-radius:12px;padding:10px 14px;margin-bottom:12px;font-weight:600}.stale .live{opacity:.5}
.status{display:grid;grid-template-columns:repeat(4,1fr);gap:10px}.st{min-width:0;padding:10px 12px}
.st b{display:block;font-size:11px;letter-spacing:.06em;text-transform:uppercase;color:var(--m)}
.st div{display:flex;align-items:center;gap:7px;font-weight:700;margin-top:3px}
.st small,.adt small{display:block;color:var(--m);font-size:12.5px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.dot{flex:none;width:10px;height:10px;border-radius:50%;background:#a5acb4}.ok .dot{background:#1a7f4b}.warn .dot{background:#a8590a}.bad .dot{background:var(--bad)}.bad div{color:var(--bad)}.near .dot{background:var(--a);box-shadow:0 0 0 3px var(--a2)}
.actions{margin-top:10px}
#win{border-left:5px solid var(--a);margin:0 0 12px}#win h3{margin:4px 0 2px;font-size:18px}#win p{margin:0}#win.no{border-left-color:#c9c5bb}
.ads{display:grid;grid-template-columns:repeat(auto-fill,minmax(290px,1fr));gap:12px}.ad.best{border-color:var(--a);box-shadow:inset 0 0 0 1px var(--a)}
.adh{display:flex;gap:10px;align-items:flex-start}.adt{flex:1;min-width:0}.adt b{display:block;line-height:1.25}
.key{flex:none;width:32px;height:32px;border-radius:8px;background:var(--i);color:#fff;display:grid;place-items:center;font-weight:800}
.tag,.k{display:inline-block;font-size:11.5px;font-weight:700;border-radius:999px;padding:2px 8px;background:var(--t);color:var(--m);white-space:nowrap;margin:0 0 3px 3px}
.tag.best{background:var(--a);color:#fff}.tag.on,.k2{background:var(--a2);color:var(--a)}.tag.few{background:#fbefdc;color:#8a4a08}.k1{background:#e6eefb;color:#234d8f}.k{margin:0}
.meta{margin:8px 0 6px}.meta b{color:var(--i)}
.bar{display:grid;grid-template-columns:112px 1fr 62px;gap:8px;align-items:center;padding:4px 0;font-size:13px}
.bar i{height:10px;background:var(--t);border-radius:6px;overflow:hidden}.bar s{display:block;height:100%;background:var(--a)}.few .bar s{background:#9fb9b5}
.bar em{font-style:normal;font-weight:700;line-height:1.1;text-align:right}.bar small{display:block;font-weight:400;font-size:11.5px;color:var(--m)}
.two{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1fr);gap:14px;margin-top:14px}.two section{margin:0}
.tw{overflow-x:auto}table{width:100%;min-width:470px;border-collapse:collapse;font-size:14px}th,td{padding:8px;border-bottom:1px solid var(--l);text-align:left;white-space:nowrap}
th{color:var(--m);font-size:11.5px;text-transform:uppercase}.n{text-align:right}
.empty{padding:16px;text-align:center;color:var(--m)}canvas{width:100%;height:200px;display:block}
.lg{display:flex;flex-wrap:wrap;gap:2px 14px;margin-bottom:6px}.lg i{display:inline-block;width:16px;border-top:3px solid;vertical-align:middle;margin-right:5px}
details.cfg{margin-top:10px;padding:0 14px}summary{cursor:pointer;font-weight:650;min-height:48px;display:flex;align-items:center;gap:8px}
summary:before{content:"▸";color:var(--m)}[open]>summary:before{content:"▾"}summary::-webkit-details-marker{display:none}
.body{padding:12px 0 14px;border-top:1px solid var(--l)}
.kv{display:grid;grid-template-columns:repeat(4,1fr);gap:8px;margin-bottom:10px}.kv div{background:var(--b);border-radius:10px;padding:8px 10px;font-size:12.5px;color:var(--m)}.kv b{display:block;color:var(--i);font-size:17px}
.form{display:grid;grid-template-columns:repeat(auto-fill,minmax(180px,1fr));gap:10px;align-items:end}.form .row{grid-column:1/-1}
.msg{border-radius:10px;padding:8px 12px;margin:0 0 10px;background:var(--t)}.msg.bad{background:#fdecea;color:var(--bad)}.msg.warn{background:#fbefdc;color:#7a4107}.msg.ok{background:var(--a2);color:var(--a)}
.wf{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin:10px 0}
.imgs{display:grid;grid-template-columns:repeat(auto-fill,minmax(210px,1fr));gap:12px}.img{border:1px solid var(--l);border-radius:12px;padding:10px}
.ph{aspect-ratio:16/9;background:var(--t);border-radius:8px;margin:8px 0;overflow:hidden;display:grid;place-items:center}.ph img{width:100%;height:100%;object-fit:cover}
.img .row{flex-wrap:nowrap;margin-bottom:8px}.img .row input{flex:1;min-width:0}
.dz{border:1px dashed #e3a49c;background:#fff8f6;border-radius:12px;padding:12px;margin-top:12px}.dz p{margin:0 0 8px}
footer{margin-top:18px}
@media(max-width:900px){.two{grid-template-columns:minmax(0,1fr)}.kv{grid-template-columns:1fr 1fr}}
@media(max-width:600px){.wrap,header .wrap{padding:0 12px}header .wrap{padding:10px 12px}.status{grid-template-columns:1fr 1fr;gap:8px}.ads,.wf{grid-template-columns:1fr}.bar{grid-template-columns:100px 1fr 56px}canvas{height:170px}header p{display:none}.st small{white-space:normal}.actions>*{flex:1 1 auto}}
</style></head><body>
<header><div class="wrap"><div><h1>TrendScope Station</h1><p>Panel del local · qué publicidad frena y acerca a la gente. Sin cámara: solo distancia y tiempo.</p></div><span id="hClock">--</span></div></header>
<main class="wrap">
<div id="off" role="status" hidden>Sin conexión con el ESP32. ¿Estás en la red TrendScope-Station (o el hotspot)? ¿La placa tiene corriente? Lo de abajo puede estar viejo.</div>
<div class="status live" id="stat"></div>
<div class="row actions"><a class="btn" href="/pantalla" target="_blank">Abrir pantalla</a><button id="testBtn" class="s2">Probar oferta</button><a class="btn s2" href="/api/sessions.csv">Descargar CSV</a></div>
<section class="live">
<h2>¿Qué publicidad funciona mejor?</h2>
<p class="hint">Sobre la gente que pasó a menos de 3 m. Se frenó = 3 s o más · se acercó = a menos de 1,2 m (dispara la oferta). Con pocas pasadas, las diferencias pueden ser azar.</p>
<p id="tot" class="hint" style="font-weight:600;color:var(--i)">--</p>
<div id="win" class="card no">Cargando…</div>
<div id="ads" class="ads"></div>
</section>
<div class="two">
<section class="card">
<h2>Sensor en vivo</h2>
<div class="lg"><span><i style="color:#b9c0c8"></i>cruda</span><span><i style="color:#0f6b63"></i>filtrada (la que cuenta)</span><span><i style="color:#c0362c;border-style:dashed"></i>umbral</span><span><i style="color:#c27a0a;border-style:dashed"></i>zona cerca</span><span><i style="color:#2f5fb3;border-style:dotted"></i>referencia</span></div>
<canvas id="live" aria-label="Distancia medida en los últimos 6 segundos"></canvas>
<p class="hint" id="liveInfo" style="margin:6px 0 0">--</p>
</section>
<section class="card">
<h2>Sesiones recientes</h2>
<p class="hint">Las últimas 30. Viven en memoria: bajá el CSV antes de apagar.</p>
<div class="tw"><table><thead><tr><th>Hora</th><th>Qué hizo</th><th class="n">Duración</th><th class="n">Dist. mín.</th><th>Publ.</th><th>Cupón</th><th>Voto</th></tr></thead><tbody id="sbody"></tbody></table>
<div id="sempty" class="empty">Todavía no pasó nadie.</div></div>
</section>
</div>
<section>
<h2>Configuración</h2>
<p class="hint">Cosas que se tocan poco. Las acciones piden el PIN del panel.</p>
<details class="cfg"><summary>Calibración y sensor</summary><div class="body">
<p class="hint">Con el pasillo vacío: el sensor mide 5 s el fondo y lo usa de referencia. Si la línea verde cruza el umbral sin nadie, hay ruido: recalibrá o subí el margen.</p>
<div id="calMsg"></div>
<div class="kv"><div>Referencia (vacío)<b id="cRef">--</b></div><div>Umbral de presencia<b id="cThr">--</b></div><div>Ruido medido<b id="cNoise">--</b></div><div>Lectura cruda ahora<b id="cRaw">--</b></div></div>
<button id="calBtn">Calibrar pasillo vacío</button>
<details><summary>Ajustes finos (se guardan en el ESP32)</summary>
<div class="form">
<label>Lejos: más de (cm)<input type="number" id="t_farCm" min="80" max="400"></label>
<label>Cerca: menos de (cm)<input type="number" id="t_nearCm" min="30" max="250"></label>
<label>Margen bajo la referencia (cm)<input type="number" id="t_deltaCm" min="5" max="150"></label>
<label>Anti-ruido: presencia mínima (ms)<input type="number" id="t_enterMs" min="0" max="3000" step="100"></label>
<label>Se frenó: desde (ms)<input type="number" id="t_stopMs" min="1000" max="15000" step="500"></label>
<label>Oferta: cerca durante (ms)<input type="number" id="t_approachMs" min="500" max="6000" step="100"></label>
<label>Corte tolerado (ms)<input type="number" id="t_gapMs" min="300" max="5000" step="100"></label>
<div class="row"><button id="tuneSave">Guardar</button><button id="tuneReset" class="s2">Valores de fábrica</button></div>
</div></details>
</div></details>
<details class="cfg"><summary>Internet para la MSI (hotspot)</summary><div class="body">
<p class="hint">Hotspot del celular en <b>2,4 GHz</b> (iPhone: "Maximizar compatibilidad"). Al guardar, el ESP32 se reinicia conectado: pasá la MSI a ese hotspot y abrí la dirección de abajo. La red <b>TrendScope-Station</b> sigue activa.</p>
<div id="wifiState" class="msg">--</div>
<div class="wf"><label>Red (nombre del hotspot)<input id="w_ssid" list="w_list" autocomplete="off"><datalist id="w_list"></datalist></label>
<label>Clave<input id="w_pass" type="password" autocomplete="off"></label></div>
<div class="row"><button id="wScan" class="s2">Buscar redes</button><button id="wSave">Guardar y reiniciar</button><button id="wForget" class="dg">Olvidar hotspot</button></div>
</div></details>
<details class="cfg"><summary>Fotos de las publicidades</summary><div class="body">
<p class="hint">Un JPG 16:9 por publicidad (ideal 1920×1080, calidad ~80%, hasta <span id="maxKb">420</span> KB) o la URL de una foto externa (tiene prioridad). Sin foto, la pantalla muestra la diapositiva de texto. Dejá libre la franja de abajo.</p>
<div id="imgs" class="imgs"></div>
<p class="hint" id="fsInfo" style="margin:10px 0 0">--</p>
</div></details>
<details class="cfg"><summary>Datos: CSV y reiniciar</summary><div class="body">
<a class="btn" href="/api/sessions.csv">Descargar CSV</a>
<div class="dz"><p><b>Reiniciar datos</b> borra sesiones y totales. No se puede deshacer: bajá el CSV antes.</p><button id="resetBtn" class="dg x">Reiniciar datos</button></div>
</div></details>
</section>
<footer id="foot">--</footer>
</main>
<script>
const $=id=>document.getElementById(id),MIN=10,D=document,E=encodeURIComponent,T=(id,v)=>$(id).textContent=v;
const fmtS=ms=>{if(!ms||ms<0)return'0 s';const s=Math.round(ms/1000);if(s<60)return s+' s';const m=Math.floor(s/60);return m<60?m+' min '+String(s%60).padStart(2,'0')+' s':Math.floor(m/60)+' h '+String(m%60).padStart(2,'0')+' min'};
const nn=v=>v===null||v===undefined||isNaN(v),fmtD=v=>nn(v)?'--':Math.round(v)+' cm';
const pct=(a,b)=>b?Math.round(100*a/b)+'%':'--',rt=(a,b)=>b?a/b:0;
const esc=s=>String(s??'').replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const get=async u=>{const o={cache:'no-store'};if(window.AbortSignal&&AbortSignal.timeout)o.signal=AbortSignal.timeout(5000);return (await fetch(u,o)).json()};
const html=(id,h)=>{const e=$(id);if(e._h!==h){e._h=h;e.innerHTML=h}};
const loop=(fn,ms)=>{const t=async()=>{await fn();setTimeout(t,ms)};t()};
let pin=sessionStorage.getItem('pin')||'',cfg=null,fails=0,lastWifi='';
function askPin(){if(!pin){pin=prompt('PIN del panel')||'';sessionStorage.setItem('pin',pin)}return pin}
function badPin(){alert('PIN incorrecto');pin='';sessionStorage.removeItem('pin')}
async function admin(path,msg){if(msg&&!confirm(msg))return;const p=askPin();const r=await fetch(path+(path.includes('?')?'&':'?')+'pin='+E(p),{method:'POST'});
 if(r.status===403)badPin();refresh();loadSessions()}
$('calBtn').onclick=()=>admin('/api/calibrate','Sin nadie frente al sensor durante 5 segundos. ¿Calibrar?');
$('testBtn').onclick=()=>admin('/api/test-offer');
$('resetBtn').onclick=()=>admin('/api/reset','Se borran sesiones y totales. Descargá el CSV antes. ¿Continuar?');
const title=k=>{const v=cfg&&cfg.variants.find(x=>x.key===k);return v?v.headline:''};
const st=(n,c,v,s)=>'<div class="st '+c+'"><b>'+n+'</b><div><i class="dot"></i>'+esc(v)+'</div><small>'+esc(s||' ')+'</small></div>';
const bar=(l,a,b)=>'<div class="bar"><span>'+l+'</span><i><s style="width:'+(b?Math.min(100,100*a/b):0)+'%"></s></i><em>'+pct(a,b)+'<small>'+a+' de '+b+'</small></em></div>';
async function refresh(){let d;try{d=await get('/api/status');fails=0}catch(e){if(++fails>=2){$('off').hidden=false;D.body.classList.add('stale')}return}
 $('off').hidden=true;D.body.classList.remove('stale');
 if(!cfg)get('/api/config').then(c=>cfg=c).catch(()=>{});
 const blk=!nn(d.calBlockedCm),w=d.wifi||{},S=[];
 S.push(st('Sensor',...(d.calibrating?['warn','Calibrando…','No te pongas enfrente']:d.zone==='sin_lectura'?['bad','Sin lectura','Revisá cables y alimentación']:
  blk?['bad','Calibración rechazada','Algo tapa el sensor a '+fmtD(d.calBlockedCm)]:nn(d.referenceCm)?['warn','Sin calibrar','Calibrá con el pasillo vacío']:
  [d.calOk?'ok':'warn','Funciona',d.calOk?'Fondo a '+fmtD(d.referenceCm):'Última calibración sin eco'])));
 S.push(st('Pantalla',d.screenAlive?'ok':'warn',d.screenAlive?'Mostrando '+d.variantKey:'Sin conectar',d.screenAlive?title(d.variantKey):'Abrila en la MSI, en primer plano'));
 S.push(d.sessionActive?st('Enfrente ahora',d.sessionApproach?'near':'ok',(d.sessionApproach?'Se acercó':d.sessionMs>=((d.tune&&d.tune.stopMs)||3000)?'Se frenó':'Pasando')+' · '+fmtS(d.sessionMs),nn(d.distanceCm)?'':'A '+fmtD(d.distanceCm))
  :st('Enfrente ahora','','Nadie',d.zone==='lejos'?'Pasillo vacío':''));
 S.push(st('Internet',w.connected?'ok':w.ssid?'warn':'',w.connected?'Hotspot':w.ssid?'No conecta':'Solo red propia',w.connected?w.ssid+' · '+w.staIp:w.ssid?w.ssid+' (¿clave? ¿2,4 GHz?)':'La MSI no tiene internet'));
 html('stat',S.join(''));
 T('cRef',fmtD(d.referenceCm));T('cThr',fmtD(d.thresholdCm));
 T('cNoise',nn(d.noiseCm)?'--':'±'+Math.round(d.noiseCm)+' cm');T('cRaw',fmtD(d.rawCm));
 html('calMsg',blk?'<p class="msg bad"><b>Calibración rechazada:</b> algo tapa el sensor a '+fmtD(d.calBlockedCm)+'. Despejá el frente y recalibrá.</p>':d.calibrating?'<p class="msg warn">Calibrando… no te pongas enfrente.</p>':!d.calOk&&!nn(d.referenceCm)?'<p class="msg warn">La última calibración no tuvo eco: sigue la referencia anterior.</p>':'');
 renderAds(d);fillTune(d.tune);
 const ws=JSON.stringify(w);if(ws!==lastWifi){lastWifi=ws;showWifi(d.wifi)}
 T('hClock',d.clock||'sin hora');
 T('foot','ESP32 en '+d.ip+' · encendido hace '+fmtS(d.uptimeMs)+(d.clock?' · hora '+d.clock:' · sin hora (abrí la pantalla)'));
}
function renderAds(d){
 const vs=d.variants.filter(v=>v.key!=='—'),no=d.variants.find(v=>v.key==='—'),sc=v=>rt(v.approaches,v.passes),ok=vs.filter(v=>v.passes>=MIN);let tp=0,ts=0,ta=0,best=null;
 vs.forEach(v=>{tp+=v.passes;ts+=v.stops;ta+=v.approaches});
 if(ok.length>=2){best=ok.reduce((a,b)=>sc(b)>sc(a)||(sc(b)===sc(a)&&rt(b.stops,b.passes)>rt(a.stops,a.passes))?b:a);if(!sc(best))best=null}
 html('tot',tp+' pasadas en total · '+pct(ts,tp)+' se frenó · '+pct(ta,tp)+' se acercó'+(no&&no.passes?' · '+no.passes+' con la pantalla apagada (no cuentan)':''));
 if(best){let a=0,p=0;ok.forEach(v=>{if(v!==best){a+=v.approaches;p+=v.passes}});const avg=rt(a,p),df=Math.round(100*(sc(best)-avg));
  $('win').className='card';
  html('win','<span class="tag best" style="margin:0">Va ganando</span><h3>Publicidad '+esc(best.key)+' · '+esc(title(best.key)||best.style)+'</h3><p>Se acercó el <b>'+pct(best.approaches,best.passes)+'</b> de los que pasaron ('+best.approaches+' de '+best.passes+')'+(df>0?', '+df+' puntos más que el promedio del resto ('+Math.round(100*avg)+'%).':', parejo con el resto.')+(best.passes<30?' Todavía es una tendencia: conviene juntar más pasadas.':'')+'</p>')}
 else{$('win').className='card no';html('win','<b>Todavía no hay ganadora.</b> Hacen falta al menos '+MIN+' pasadas en 2 publicidades para comparar.')}
 html('ads',vs.map(v=>{const few=v.passes<MIN,on=d.screenAlive&&d.variantKey===v.key;
  return '<article class="ad'+(v===best?' best':'')+(few?' few':'')+'"><div class="adh"><span class="key">'+esc(v.key)+'</span><div class="adt"><b>'+esc(title(v.key)||v.style)+'</b><small>'+esc(v.style)+'</small></div><div>'+
  (v===best?'<span class="tag best">Mejor</span>':'')+(on?'<span class="tag on">En pantalla</span>':'')+(few?'<span class="tag few">Pocos datos</span>':'')+'</div></div>'+
  '<div class="meta"><b>'+v.passes+' pasadas</b> · '+fmtS(v.airtimeMs)+' al aire'+(v.stops?' · frenadas de '+fmtS(v.stopDwellMs/v.stops)+' prom.':'')+'</div>'+
  bar('Se frenó',v.stops,v.passes)+bar('Se acercó',v.approaches,v.passes)+bar('Recibió oferta',v.offers,v.passes)+bar('👍 de los votos',v.likes,v.likes+v.dislikes)+'</article>'}).join(''))}
const KC={'se frenó':'k1','se acercó':'k2'};
async function loadSessions(){try{const s=await get('/api/sessions');
 $('sempty').style.display=s.length?'none':'block';
 html('sbody',s.map(e=>'<tr><td>'+esc(e.clock||fmtS(e.startMs))+'</td><td><span class="k '+(KC[e.kind]||'')+'">'+esc(e.kind)+'</span></td><td class="n">'+fmtS(e.durationMs)+'</td><td class="n">'+fmtD(e.minCm)+
  '</td><td>'+esc(e.variant)+'</td><td>'+esc(e.code||'')+'</td><td>'+(e.vote>0?'👍':e.vote<0?'👎':'')+'</td></tr>').join(''))}catch(e){}}
async function loadImages(){try{const d=await get('/api/images');
 T('maxKb',Math.round(d.maxBytes/1024));
 T('fsInfo',d.fsOk?'Espacio usado: '+Math.round(d.usedBytes/1024)+' de '+Math.round(d.totalBytes/1024)+' KB':'Memoria de archivos no disponible');
 $('imgs').innerHTML=d.images.map(im=>{const k=esc(im.key);return '<div class="img"><b>Publicidad '+k+'</b> <small class="hint">'+esc(title(im.key))+'</small><div class="ph">'+
  (im.extUrl||im.url?'<img alt="" src="'+esc(im.extUrl||im.url)+'" onerror="this.outerHTML=\'<div class=empty>No se pudo cargar la foto</div>\'">':'<div class="empty">Sin foto (usa texto)</div>')+'</div>'+
  '<p class="hint">'+(im.extUrl?'Usando <b>foto externa</b> (URL)':im.url?'Usando foto guardada en el ESP32 · '+Math.round(im.bytes/1024)+' KB':'Sin foto')+'</p>'+
  '<div class="row"><input data-urlslot="'+k+'" value="'+esc(im.extUrl)+'" placeholder="https://… (foto externa)" aria-label="URL de la foto '+k+'"><button class="s2" data-saveurl="'+k+'">Usar URL</button></div>'+
  '<label>Subir JPG<input type="file" accept="image/jpeg" data-slot="'+k+'"></label>'+(im.url?'<button class="dg" style="margin-top:8px" data-del="'+k+'">Quitar foto guardada</button>':'')+'</div>'}).join('');
 D.querySelectorAll('button[data-saveurl]').forEach(b=>b.onclick=async()=>{const k=b.dataset.saveurl;
  const u=D.querySelector('input[data-urlslot="'+k+'"]').value.trim();const p=askPin();
  const r=await fetch('/api/image-url?slot='+k+'&url='+E(u)+'&pin='+E(p),{method:'POST'});
  let msg='';try{msg=(await r.json()).error||''}catch(e){}
  if(r.status===403){badPin();return}
  alert(r.ok?(u?'Listo: la publicidad '+k+' usa la foto externa. Recargá la pantalla.':'Listo: se quitó la URL de '+k+'.'):'No se pudo guardar: '+msg);loadImages()});
 D.querySelectorAll('input[data-slot]').forEach(inp=>inp.onchange=()=>uploadImage(inp.dataset.slot,inp.files[0]));
 D.querySelectorAll('button[data-del]').forEach(b=>b.onclick=()=>admin('/api/image-delete?slot='+b.dataset.del,'¿Quitar la imagen '+b.dataset.del+'?').then(loadImages));
}catch(e){T('fsInfo','No se pudieron leer las fotos (¿sin conexión?)')}}
async function uploadImage(slot,file){if(!file)return;const p=askPin();const fd=new FormData();fd.append('file',file,slot.toLowerCase()+'.jpg');
 T('fsInfo','Subiendo '+slot+'…');
 const r=await fetch('/api/upload?slot='+slot+'&pin='+E(p),{method:'POST',body:fd});
 let msg='';try{msg=(await r.json()).error||''}catch(e){}
 if(r.status===403){pin='';sessionStorage.removeItem('pin')}
 if(!r.ok)alert('No se pudo subir: '+(msg||'HTTP '+r.status));loadImages()}
async function drawLive(){try{const d=await get('/api/live');
 const c=$('live'),ctx=c.getContext('2d'),w=c.clientWidth||900,h=c.clientHeight||200,dpr=window.devicePixelRatio||1;
 c.width=w*dpr;c.height=h*dpr;ctx.setTransform(dpr,0,0,dpr,0,0);ctx.clearRect(0,0,w,h);
 const max=Math.max(350,(d.reference||0)+30),y=v=>8+(1-v/max)*(h-24),n=Math.max(d.raw.length,2),x=i=>44+i*(w-52)/(n-1);
 const ln=(v,col,dash,lw)=>{if(nn(v))return;ctx.strokeStyle=col;ctx.setLineDash(dash);ctx.lineWidth=lw;ctx.beginPath();ctx.moveTo(44,y(v));ctx.lineTo(w-8,y(v));ctx.stroke();ctx.setLineDash([])};
 ctx.font='11px system-ui';ctx.fillStyle='#5b636c';
 for(const v of [0,100,200,300]){ln(v,'#efede8',[],1);ctx.fillText(v+' cm',2,y(v)+4)}
 ln(d.threshold,'#c0362c',[6,4],1.5);ln(d.near,'#c27a0a',[3,3],1.5);ln(d.reference,'#2f5fb3',[1,4],1.5);
 const line=(arr,col,lw)=>{ctx.strokeStyle=col;ctx.lineWidth=lw;ctx.beginPath();let pen=false;
  arr.forEach((v,i)=>{if(v<0){pen=false;return}if(!pen){ctx.moveTo(x(i),y(v));pen=true}else ctx.lineTo(x(i),y(v))});ctx.stroke()};
 line(d.raw,'#b9c0c8',1.5);line(d.filt,'#0f6b63',2.5);
 const valid=d.raw.filter(v=>v>=0),miss=d.raw.length-valid.length;
 let spread='--';if(valid.length>3){const m=[...valid].sort((a,b)=>a-b),med=m[m.length>>1];const dev=m.map(v=>Math.abs(v-med)).sort((a,b)=>a-b);spread=dev[dev.length>>1]+' cm'}
 T('liveInfo','Últimos 6 s · lecturas sin eco: '+miss+' de '+d.raw.length+' · variación típica: '+spread+(d.reference?' · referencia '+Math.round(d.reference)+' cm':' · sin calibrar'));
}catch(e){T('liveInfo','Sin datos del sensor en vivo')}}
let tuneLoaded=false;
function fillTune(t){if(tuneLoaded||!t)return;for(const k in t){const el=$('t_'+k);if(el)el.value=t[k]}tuneLoaded=true}
$('tuneSave').onclick=async()=>{const p=askPin();const q=['farCm','nearCm','deltaCm','enterMs','stopMs','approachMs','gapMs'].map(k=>k+'='+E($('t_'+k).value)).join('&');
 const r=await fetch('/api/tune?'+q+'&pin='+E(p),{method:'POST'});if(r.status===403){badPin();return}
 tuneLoaded=false;alert(r.ok?'Ajustes guardados':'No se pudo guardar')};
$('tuneReset').onclick=async()=>{if(!confirm('¿Volver a los valores de fábrica?'))return;await admin('/api/tune?reset=1');tuneLoaded=false};
function showWifi(wf){if(!wf)return;const s=$('wifiState'),ap=' '+esc(wf.apSsid)+' ('+esc(wf.apIp)+')',u='http://'+esc(wf.staIp);
 s.className='msg '+(wf.connected?'ok':wf.ssid?'warn':'');
 s.innerHTML=wf.connected?'Conectado a <b>'+esc(wf.ssid)+'</b>. Desde la MSI abrí <a href="'+u+'/pantalla">'+u+'/pantalla</a> y el <a href="'+u+'/">panel</a>.'
  :wf.ssid?'Guardado <b>'+esc(wf.ssid)+'</b> pero no conecta (¿clave? ¿2,4 GHz?). Solo red propia'+ap+'.':'Sin hotspot: solo red propia'+ap+'. La MSI no tiene internet en este modo.';
 if(!$('w_ssid').value&&wf.ssid)$('w_ssid').value=wf.ssid}
$('wScan').onclick=async()=>{T('wScan','Buscando…');try{const l=await (await fetch('/api/wifi-scan',{cache:'no-store'})).json();
 $('w_list').innerHTML=l.map(n=>'<option value="'+esc(n.ssid)+'">'+esc(n.ssid)+' ('+n.rssi+' dBm)</option>').join('');
 if(l.length&&!$('w_ssid').value)$('w_ssid').value=l[0].ssid;T('wScan','Buscar redes ('+l.length+')')}catch(e){T('wScan','Buscar redes')}};
$('wSave').onclick=async()=>{const ss=$('w_ssid').value.trim();if(!ss){alert('Escribí el nombre del hotspot');return}
 if(!confirm('El ESP32 se reinicia y se conecta a "'+ss+'". Después conectá la MSI a ese hotspot y abrí la dirección que muestra el Monitor Serie (o volvé a TrendScope-Station → http://192.168.4.1/ para verla). ¿Seguir?'))return;
 const p=askPin();const r=await fetch('/api/wifi?ssid='+E(ss)+'&pass='+E($('w_pass').value)+'&pin='+E(p),{method:'POST'});
 if(r.status===403){badPin();return}alert(r.ok?'Guardado. El ESP32 se reinicia en 2 s.':'No se pudo guardar')};
$('wForget').onclick=()=>admin('/api/wifi?forget=1','¿Olvidar el hotspot? El ESP32 se reinicia solo con su red propia.');
get('/api/config').then(c=>{cfg=c;loadImages()}).catch(loadImages);
loop(refresh,700);loop(loadSessions,3000);loop(drawLive,1000);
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

