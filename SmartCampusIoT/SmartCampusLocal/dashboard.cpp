#include "dashboard.h"

const char DASHBOARD_HTML[] PROGMEM = R"CAMPUS_HTML(<!doctype html>
<html lang="tr">
<head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><meta name="theme-color" content="#10283d">
<title>Smart Campus | Çoklu Lavabo İzleme Paneli</title>
<style>
:root{color-scheme:light;--nav:#10283d;--ink:#183249;--muted:#63778a;--line:#dce5ec;--bg:#eef3f7;--card:#fff;--green:#087b57;--amber:#a65d08;--red:#ba3543;--gray:#718393;--accent:#147eae;--radius:16px;font-family:system-ui,-apple-system,BlinkMacSystemFont,'Segoe UI',sans-serif;font-synthesis:none}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font-size:15px;line-height:1.45}
header{background:var(--nav);color:white;padding:18px max(20px,calc((100% - 1240px)/2));border-bottom:4px solid #21a4ac}
.brand{display:flex;align-items:center;gap:12px}.mark{width:44px;height:44px;display:grid;place-items:center;background:#1b4960;border-radius:12px;color:#8ce4df;flex:none}
.eyebrow{text-transform:uppercase;letter-spacing:.12em;font-size:11px;font-weight:750;color:#a7c3d7}.brand h1{font-size:22px;line-height:1.15;margin:4px 0 0;letter-spacing:-.03em}
.headerline{display:flex;align-items:center;justify-content:space-between;gap:18px}.clock{text-align:right;color:#d1e1ed;font-variant-numeric:tabular-nums;font-size:13px}.clock strong{display:block;color:white;font-size:20px}
main{max-width:1280px;padding:22px 20px 36px;margin:auto}
.sectionhead{display:flex;justify-content:space-between;align-items:center;gap:12px;margin:0 0 14px;flex-wrap:wrap}.sectionhead h2{font-size:22px;margin:0 0 4px;letter-spacing:-.035em}.sub{color:var(--muted);font-size:13px;margin:0}
.pill{border-radius:999px;padding:6px 10px;background:#e9eef3;color:var(--gray);font-weight:700;font-size:12px;white-space:nowrap;display:inline-flex;gap:6px;align-items:center}
.dot{width:8px;height:8px;border-radius:50%;background:currentColor;display:inline-block}
.pill.good{background:#e2f4ed;color:var(--green)}.pill.warn{background:#fff0d9;color:var(--amber)}.pill.bad{background:#fbe6e8;color:var(--red)}
.toolbar{background:var(--card);border:1px solid var(--line);border-radius:var(--radius);padding:12px 16px;margin-bottom:16px;display:flex;flex-wrap:wrap;gap:12px;align-items:center;justify-content:space-between;box-shadow:0 2px 5px #152f4510}
.filters{display:flex;flex-wrap:wrap;gap:8px}
.fbtn{border:1px solid var(--line);background:#f8fafc;color:var(--ink);border-radius:999px;padding:7px 14px;font-size:12.5px;font-weight:700;cursor:pointer}
.fbtn.active{background:var(--nav);color:#fff;border-color:var(--nav)}
.cfg{display:flex;gap:8px;align-items:center;flex:1 1 280px;max-width:420px}
.cfg input{flex:1;font:12.5px ui-monospace,Consolas,monospace;padding:7px 10px;border:1px solid var(--line);border-radius:10px;color:var(--ink);background:#f8fafc}
.cfg button{background:var(--nav);color:#fff;border:0;border-radius:10px;padding:8px 14px;font-weight:700;font-size:12.5px;cursor:pointer;white-space:nowrap}
.summary{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px;margin-bottom:16px}
.tile,.card{background:var(--card);border:1px solid var(--line);border-radius:var(--radius);box-shadow:0 2px 5px #152f4510;min-width:0}
.tile{padding:16px}.tile .k{font-size:12px;color:var(--muted);font-weight:700}.tile strong{display:block;font-size:23px;line-height:1.2;margin:8px 0 4px;overflow-wrap:anywhere}.tile small{font-size:12px;color:var(--muted)}
.goodText{color:var(--green)}.warnText{color:var(--amber)}.badText{color:var(--red)}.mutedText{color:var(--gray)}
.stations{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:16px;margin-bottom:16px}
.card{padding:20px}.cardhead{display:flex;align-items:flex-start;justify-content:space-between;gap:10px;margin-bottom:14px}.cardhead h3{font-size:17px;margin:0;letter-spacing:-.02em}.cardhead .sub{margin-top:3px}
.catbadge{display:inline-block;font-size:11px;font-weight:700;padding:2px 8px;border-radius:6px;background:#eef4f8;color:var(--accent);margin-bottom:4px}
.levelbody{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1fr);gap:16px;align-items:center}
.gauge{width:100%;max-width:200px;margin:auto;display:block;--gauge:var(--gray)}.gauge .track{stroke:#e8eff3;fill:none;stroke-width:13}.gauge .arc{stroke:var(--gauge);fill:none;stroke-width:13;stroke-linecap:round;transition:stroke-dasharray .35s,stroke .35s}
.gauge text{fill:var(--ink);font-family:inherit}.gauge .big{font-size:38px;font-weight:800;letter-spacing:-2px}.gauge .small{font-size:11px;fill:var(--muted)}
.reading{border-top:1px solid var(--line);padding:8px 0;display:flex;align-items:center;justify-content:space-between;gap:8px}.reading:first-child{border:0;padding-top:0}
.reading span{color:var(--muted);font-size:13px}.reading strong{font-size:14.5px;font-variant-numeric:tabular-nums;text-align:right;overflow-wrap:anywhere}
.scale{margin-top:14px}.scalehead{display:flex;justify-content:space-between;gap:8px;font-size:13px;font-weight:700}
.bar{height:10px;border-radius:10px;background:#e8eff3;margin:8px 0 4px;overflow:hidden}.bar div{height:100%;width:0;background:var(--gray);border-radius:10px;transition:width .35s}
.ticks{display:flex;justify-content:space-between;font-size:11px;color:var(--muted)}
.alarm{border:1px solid var(--line);background:#f5f8fa;border-radius:12px;padding:10px 12px;margin:12px 0;display:flex;gap:10px;align-items:flex-start}
.alarm.good{background:#ecf8f2;border-color:#cfe9dc;color:var(--green)}.alarm.warn{background:#fff6e8;border-color:#f1dfbd;color:var(--amber)}.alarm.bad{background:#fff0f0;border-color:#f5d0d5;color:var(--red)}
.alarm b{display:block;margin-bottom:2px;font-size:13.5px}.alarm p{font-size:12px;margin:0;color:inherit}
.netgrid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:0 16px;border-top:1px solid var(--line);padding-top:8px;margin-top:8px}
.netgrid .reading{padding:6px 0}.netgrid .reading strong{font-size:12px}
.chartwrap{margin-top:12px;padding-top:10px;border-top:1px solid var(--line)}
.charthead{display:flex;justify-content:space-between;align-items:center;margin-bottom:6px;font-size:12px;font-weight:700;color:var(--muted)}
.chartbox svg{width:100%;height:110px;display:block}.chartbox text{font:11px system-ui;fill:var(--muted)}
.history{list-style:none;padding:0;margin:0}.history li{display:grid;grid-template-columns:78px 170px 1fr auto;gap:10px;align-items:center;padding:9px 0;border-top:1px solid var(--line);font-size:13px}
.history li:first-child{border-top:0}.history time{font-variant-numeric:tabular-nums;color:var(--muted)}.history .tag{font-weight:700;color:var(--accent);font-size:12px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.history .eventval{font-weight:700;font-variant-numeric:tabular-nums}
.empty{padding:18px;color:var(--muted);font-size:13.5px;text-align:center}.mono{font-family:ui-monospace,Consolas,monospace}
@media(max-width:960px){.stations{grid-template-columns:1fr}.summary{grid-template-columns:repeat(2,minmax(0,1fr))}}
@media(max-width:520px){.levelbody,.netgrid{grid-template-columns:1fr}.history li{grid-template-columns:68px 1fr auto}.history .tag{grid-column:1/-1}}
</style>
</head>
<body>
<header><div class="headerline"><div class="brand"><div class="mark" aria-hidden="true"><svg width="26" height="26" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7"><path d="M3 20V9l9-5 9 5v11M2 20h20M7 20v-6h4v6m4-8h3m-3 4h3M10 8h4"/></svg></div><div><div class="eyebrow">Çukurova Üniversitesi</div><h1>Smart Campus IoT</h1></div></div><div class="clock"><strong id="clock">--:--:--</strong><span id="date">--</span></div></div></header>
<main>
<div class="sectionhead"><div><h2>Çoklu Lavabo Sarf Malzeme İzleme Paneli</h2><p class="sub">Kampüs genelindeki tüm sabunluk ve tuvalet kağıdı ünitelerinin merkezi durumu</p></div><span class="pill" id="sysPill"><i class="dot"></i> Bağlanıyor</span></div>

<div class="toolbar">
  <div class="filters" id="filterBar">
    <button type="button" class="fbtn active" data-filter="all">Tümü (0)</button>
    <button type="button" class="fbtn" data-filter="soap">Sabunluklar (0)</button>
    <button type="button" class="fbtn" data-filter="paper">Tuvalet Kağıtları (0)</button>
    <button type="button" class="fbtn" data-filter="alarm">Kritik / Boş (0)</button>
  </div>
  <form class="cfg" id="cfgForm">
    <input id="apiUrl" placeholder="Sunucu adresi (boş = yerel)">
    <button type="submit">Kaydet</button>
  </form>
</div>

<section class="summary" aria-label="Sistem özeti">
  <div class="tile"><div class="k">GENEL DURUM</div><strong id="overall" class="mutedText">Bekleniyor</strong><small>Tüm kayıtlı üniteler</small></div>
  <div class="tile"><div class="k">AKTİF SEVİYE ALARMI</div><strong id="alarmCount">—</strong><small>Düşük / Kritik / Boş</small></div>
  <div class="tile"><div class="k">AKTİF DÜĞÜM</div><strong id="onlineCount">0 / 0</strong><small>Deep Sleep + Sabit IP</small></div>
  <div class="tile"><div class="k">ÜNİTE DAĞILIMI</div><strong id="distInfo">0 Sabun · 0 Kağıt</strong><small>Otomatik keşif (Auto-Discovery)</small></div>
</section>

<div class="stations" id="stations"><div class="card empty" id="emptyMsg">Henüz hiçbir ESP32 düğümünden veri gelmedi. Cihazlar uyandığında kartlar otomatik olarak burada görünecektir.</div></div>

<section class="card">
  <div class="cardhead"><div><h3>Birleşik Olay Geçmişi</h3><p class="sub">Tüm sabunluk ve tuvalet kağıdı ünitelerindeki durum değişimleri</p></div><span class="pill" id="eventCount">0 olay</span></div>
  <ul class="history" id="history"><li class="empty">Henüz olay kaydı yok.</li></ul>
</section>
</main>

<script>
'use strict';
const $=id=>document.getElementById(id), set=(id,v)=>{const el=$(id);if(el)el.textContent=v;};
const COLORS={good:'#087b57',warn:'#a65d08',bad:'#ba3543',muted:'#718393'};
const STORAGE_KEY='smart_campus_fleet_v1';
const pct=(d,f,e)=>Math.max(0,Math.min(100,Math.round((e-d)*100/(e-f))));

function normBase(v){
  v=(v||'').trim().replace(/\/+$/,'');
  if(!v||v==='.'||v==='/') return '';
  if(v.startsWith('/')) return v;
  if(!/^https?:\/\//i.test(v)) v='http://'+v;
  return v;
}

let savedApi='';
try{savedApi=localStorage.getItem(STORAGE_KEY)||'';}catch(_){}
let apiBase = normBase(savedApi);
$('apiUrl').value = apiBase;
let activeFilter = 'all';
const registry = new Map();

$('cfgForm').addEventListener('submit',e=>{
  e.preventDefault();
  apiBase=normBase($('apiUrl').value);
  $('apiUrl').value=apiBase;
  try{localStorage.setItem(STORAGE_KEY,apiBase);}catch(_){}
  refreshAll();
});

$('filterBar').addEventListener('click',e=>{
  const btn=e.target.closest('.fbtn');
  if(!btn)return;
  activeFilter=btn.dataset.filter;
  document.querySelectorAll('.fbtn').forEach(b=>b.classList.toggle('active',b===btn));
  applyFilters();
});

function clock(){const d=new Date();set('clock',d.toLocaleTimeString('tr-TR'));set('date',d.toLocaleDateString('tr-TR',{day:'numeric',month:'short',year:'numeric'}));}
clock();setInterval(clock,1000);

function setPill(el,text,cls=''){
  el.className='pill '+cls;el.replaceChildren();
  const dot=document.createElement('i');dot.className='dot';
  el.append(dot,document.createTextNode(' '+text));
}

let events=[];
function eventLog(n,key,text,val='—'){
  if(key===n.lastEventKey)return;
  n.lastEventKey=key;
  events.unshift({time:new Date().toLocaleTimeString('tr-TR'),tag:n.label,text,val});
  events=events.slice(0,30);
  set('eventCount',events.length+' olay');
  $('history').replaceChildren(...events.map(e=>{
    const li=document.createElement('li'),t=document.createElement('time'),tag=document.createElement('span'),msg=document.createElement('span'),v=document.createElement('span');
    t.textContent=e.time;tag.textContent=e.tag;tag.className='tag';tag.title=e.tag;msg.textContent=e.text;v.textContent=e.val;v.className='eventval';
    li.append(t,tag,msg,v);return li;
  }));
}

function createNodeCard(id, data){
  const emptyMsg=$('emptyMsg');
  if(emptyMsg) emptyMsg.remove();

  const cat = data.category === 'soap' ? 'soap' : 'paper';
  const card = document.createElement('section');
  card.className = 'card';
  card.innerHTML = `
    <div class="cardhead">
      <div>
        <span class="catbadge" data-el="badge"></span>
        <h3 data-el="title"></h3>
        <p class="sub" data-el="loc"></p>
      </div>
      <div style="display:flex;gap:6px;flex-wrap:wrap;justify-content:flex-end">
        <span class="pill" data-el="conn"><i class="dot"></i> Bekleniyor</span>
        <span class="pill" data-el="status"><i class="dot"></i> Ölçüm yok</span>
      </div>
    </div>
    <div class="levelbody">
      <svg class="gauge" data-el="gauge" viewBox="0 0 200 200" role="img">
        <circle class="track" cx="100" cy="100" r="81"/>
        <circle data-el="arc" class="arc" cx="100" cy="100" r="81" stroke-dasharray="0 509" transform="rotate(-90 100 100)"/>
        <text data-el="pct" x="100" y="104" text-anchor="middle" class="big">—</text>
        <text x="100" y="126" text-anchor="middle" class="small">DOLULUK ORANI</text>
      </svg>
      <div>
        <div class="reading"><span>Yüzdelik oran</span><strong data-el="pctText">—</strong></div>
        <div class="reading"><span>Sensör mesafesi</span><strong data-el="dist">—</strong></div>
        <div class="reading"><span>Çalışma modu</span><strong data-el="raw">—</strong></div>
        <div class="reading"><span>Son ölçüm</span><strong data-el="time">—</strong></div>
      </div>
    </div>
    <div class="scale">
      <div class="scalehead"><span>Doluluk Seviyesi</span><span data-el="scaleVal">—</span></div>
      <div class="bar"><div data-el="bar"></div></div>
      <div class="ticks"><span>%0</span><span>%25</span><span>%50</span><span>%75</span><span>%100</span></div>
    </div>
    <div class="alarm" data-el="alarm" role="status"><span class="dot" style="margin-top:6px"></span><div><b data-el="aTitle">Ölçüm bekleniyor</b><p data-el="aBody">Veri geldiğinde güncellenecek.</p></div></div>
    <div class="netgrid">
      <div class="reading"><span>Düğüm ID</span><strong class="mono" data-el="dev"></strong></div>
      <div class="reading"><span>Sabit IP</span><strong class="mono" data-el="ip">—</strong></div>
      <div class="reading"><span>Sinyal</span><strong data-el="rssi">—</strong></div>
      <div class="reading"><span>Telegram</span><strong data-el="tg">—</strong></div>
    </div>
    <div class="chartwrap">
      <div class="charthead"><span>Doluluk Trendi (Son 60 ölçüm)</span><span data-el="cCount">0 ölçüm</span></div>
      <div class="chartbox"><svg viewBox="0 0 420 140" preserveAspectRatio="none">
        <g stroke="#e0e8ee" stroke-width="1"><path d="M30 10H410M30 40H410M30 70H410M30 100H410M30 130H410"/></g>
        <g><text x="1" y="14">100</text><text x="8" y="44">75</text><text x="8" y="74">50</text><text x="8" y="104">25</text><text x="14" y="134">0</text></g>
        <path data-el="trend" fill="none" stroke="#147eae" stroke-width="2.5" vector-effect="non-scaling-stroke" stroke-linejoin="round"/>
        <circle data-el="dot" r="3" fill="#147eae" visibility="hidden"/>
      </svg></div>
    </div>`;

  $('stations').appendChild(card);

  const els = {};
  card.querySelectorAll('[data-el]').forEach(el => { els[el.dataset.el] = el; });
  els.badge.textContent = cat === 'soap' ? 'SIVI SABUNLUK' : 'TUVALET KAĞIDI';
  els.title.textContent = data.item || id;
  els.loc.textContent = data.location || 'Konum belirtilmedi';
  els.dev.textContent = id;

  const nodeObj = {
    id, card, els, category: cat, label: data.item || id,
    points: [], lastSeq: null, lastReceivedAt: null, lastEventKey: '',
    online: false, sev: -1, alarm: 0
  };
  registry.set(id, nodeObj);
  return nodeObj;
}

function plot(n, p){
  n.points.push(p); n.points = n.points.slice(-60);
  n.els.cCount.textContent = n.points.filter(x=>x!==null).length + ' ölçüm';
  let path='', open=false;
  const pos=(i,v)=>[30+i*380/59, 130-v*1.2];
  n.points.forEach((v,i)=>{
    if(v===null){open=false;return;}
    const [x,y]=pos(i+60-n.points.length, v);
    path+=(open?' L':' M')+x+' '+y; open=true;
  });
  n.els.trend.setAttribute('d', path);
  const last=n.points[n.points.length-1];
  if(last===null||last===undefined){ n.els.dot.setAttribute('visibility','hidden'); }
  else{
    const [x,y]=pos(59,last);
    n.els.dot.setAttribute('cx',x); n.els.dot.setAttribute('cy',y); n.els.dot.setAttribute('visibility','visible');
  }
}

function updateNode(id, data){
  const n = registry.get(id) || createNodeCard(id, data);
  n.category = data.category === 'soap' ? 'soap' : 'paper';
  n.label = (data.location ? data.location + ' · ' : '') + (data.item || id);

  n.els.badge.textContent = n.category === 'soap' ? 'SIVI SABUNLUK' : 'TUVALET KAĞIDI';
  n.els.title.textContent = data.item || id;
  n.els.loc.textContent = data.location || 'Konum belirtilmedi';
  n.els.dev.textContent = id;

  const defaultSleep = n.category === 'soap' ? 30 : 15;
  const sleepMin = Number.isFinite(data.sleep_minutes) ? data.sleep_minutes : defaultSleep;
  const ageMs = data.received_at ? (Date.now() - data.received_at) : 0;
  const overdue = ageMs > (sleepMin + 3) * 60 * 1000;

  n.online = !overdue;
  if(overdue) setPill(n.els.conn, 'Gecikti ('+Math.round(ageMs/60000)+' dk)', 'warn');
  else setPill(n.els.conn, 'Uyku ('+sleepMin+' dk)', 'good');

  const f=Number.isFinite(data.full_mm)?data.full_mm:70, e=Number.isFinite(data.empty_mm)?data.empty_mm:130, d=data.distance_mm;
  n.els.ip.textContent = data.ip || '—';
  n.els.time.textContent = data.received_at ? new Date(data.received_at).toLocaleTimeString('tr-TR') : new Date().toLocaleTimeString('tr-TR');
  n.els.rssi.textContent = Number.isFinite(data.rssi)&&data.rssi<0 ? data.rssi+' dBm' : '—';
  const ts={DISABLED:'Devre dışı',NOT_CHECKED:'Hazır',IDLE:'Beklemede',SENDING:'Gönderiliyor',OK:'Başarılı',RETRY:'Tekrar',ERROR:'Hata',DEMO:'Simülasyon'};
  n.els.tg.textContent = ts[data.telegram_state] || '—';

  const newSample = (data.sequence !== n.lastSeq) || (data.received_at !== n.lastReceivedAt);
  n.lastSeq = data.sequence;
  n.lastReceivedAt = data.received_at;

  const isDual = (data.sensor_type === 'dual_vl53l0x_xkc');
  const isLiquidBinary = (data.sensor_type === 'liquid_noncontact');
  const hasLiquidField = (typeof data.liquid_detected === 'boolean');
  const vlValid = (data.vl53l0x_valid !== false) && Number.isFinite(d) && d>=0 && e>f;
  const hasLiq = (data.liquid_valid !== false) && hasLiquidField;

  let valid = false;
  let detected = false;
  if(isDual){
    valid = (data.sensor_valid !== false) && (vlValid || hasLiq || Number.isFinite(data.level_percent));
    if(hasLiquidField) detected = data.liquid_detected;
  }else if(isLiquidBinary){
    valid = (data.sensor_valid !== false) && (hasLiquidField || Number.isFinite(data.level_percent));
    if(valid){
      detected = hasLiquidField ? data.liquid_detected : (data.level_percent > 0);
    }
  }else{
    valid = Number.isFinite(d) && d>=0 && data.sensor_valid!==false && e>f;
  }

  if(!valid){
    n.els.pct.textContent='—'; n.els.pctText.textContent='—'; n.els.scaleVal.textContent='—';
    n.els.gauge.style.setProperty('--gauge', COLORS.muted);
    n.els.arc.setAttribute('stroke-dasharray','0 509');
    n.els.bar.style.width='0%';
    n.els.dist.textContent='—'; n.els.raw.textContent='HATA';
    setPill(n.els.status,'Ölçüm hatası','warn');
    n.els.aTitle.textContent='Sensör verisi geçersiz';
    n.els.aBody.textContent = isDual
      ? 'VL53L0X ve XKC-Y25 sensör bağlantılarını kontrol edin.'
      : isLiquidBinary
        ? 'Temassız sıvı sensörü (XKC-Y25) bağlantısını kontrol edin.'
        : 'VL53L0X kablo ve görüş alanını kontrol edin.';
    n.els.alarm.className='alarm warn';
    n.sev=1; n.alarm=1;
    eventLog(n, 'ERR_'+data.sequence, 'Sensör ölçüm hatası', '—');
    if(newSample) plot(n,null);
    return;
  }

  let p = 0;
  if(isDual){
    if(Number.isFinite(data.level_percent)) p = data.level_percent;
    else if(vlValid && hasLiq){
      if(!detected) p = 0;
      else { const vp = pct(d,f,e); p = vp < 10 ? 10 : vp; }
    }else if(vlValid){
      p = pct(d,f,e);
    }else{
      p = detected ? 100 : 0;
    }
  }else if(isLiquidBinary){
    p = Number.isFinite(data.level_percent) ? data.level_percent : (detected ? 100 : 0);
  }else{
    p = pct(d,f,e);
  }
  const empty = isDual
    ? (data.status==='EMPTY' || (hasLiq && !detected) || (!hasLiq && vlValid && d>=e) || p<=0)
    : (isLiquidBinary ? (data.status==='EMPTY' || !detected) : (data.status==='EMPTY' || d>=e));
  const cls=empty||p<=5?'bad':p<=20?'warn':'good';
  const label=empty?'BOŞ':p<=5?'KRİTİK':p<=20?'DÜŞÜK':data.status==='FULL'?'DOLU':'NORMAL';
  n.sev=cls==='bad'?2:cls==='warn'?1:0;
  n.alarm=cls==='good'?0:1;

  const pctStr='%'+p;
  n.els.pct.textContent=pctStr; n.els.pctText.textContent=pctStr; n.els.scaleVal.textContent=pctStr;
  n.els.gauge.style.setProperty('--gauge', COLORS[cls]);
  n.els.arc.setAttribute('stroke-dasharray', p===0?'0 509':(p*509/100)+' 509');
  n.els.bar.style.width=p+'%';
  n.els.bar.style.background=COLORS[cls];

  if(isDual){
    const vlTxt = vlValid ? (d+' mm') : 'VL53L0X yok';
    const xkcTxt = hasLiq ? ('XKC: '+(detected?'Sıvı var':'Sıvı yok')) : 'XKC: —';
    n.els.dist.textContent = vlTxt + ' · ' + xkcTxt;
  }else if(isLiquidBinary){
    n.els.dist.textContent = detected ? 'Sıvı var · XKC-Y25' : 'Sıvı yok · XKC-Y25';
  }else{
    n.els.dist.textContent = d+' mm';
  }
  n.els.raw.textContent='Deep Sleep ('+sleepMin+' dk)';
  setPill(n.els.status, label, cls);

  n.els.aTitle.textContent = cls==='good' ? 'Seviye yeterli' : (empty ? 'Malzeme tükendi' : 'Yenileme gerekiyor');
  if(isDual && hasLiq && !detected){
    n.els.aBody.textContent = 'XKC-Y25 kritik düşük seviye doğruladı. Personel acil dolum yapmalı.';
  }else{
    n.els.aBody.textContent = cls==='good' ? 'Ünite kullanıma hazır.' : (empty ? 'Personel acil dolum/yenileme yapmalı.' : 'Seviye %20 altına düştü, yenileme planlanmalı.');
  }
  n.els.alarm.className = 'alarm ' + cls;

  eventLog(n, label+'_'+data.sequence, label==='BOŞ'?'Tükendi':label==='DOLU'?'Yenilendi':label==='KRİTİK'?'Kritik seviye':label==='DÜŞÜK'?'Düşük seviye':'Normal seviye', pctStr);
  if(newSample) plot(n,p);
}

function applyFilters(){
  const all = Array.from(registry.values());
  const soapCount = all.filter(n=>n.category==='soap').length;
  const paperCount = all.filter(n=>n.category==='paper').length;
  const alarmCount = all.filter(n=>n.alarm>0).length;

  document.querySelector('[data-filter="all"]').textContent = `Tümü (${all.length})`;
  document.querySelector('[data-filter="soap"]').textContent = `Sabunluklar (${soapCount})`;
  document.querySelector('[data-filter="paper"]').textContent = `Tuvalet Kağıtları (${paperCount})`;
  document.querySelector('[data-filter="alarm"]').textContent = `Kritik / Boş (${alarmCount})`;

  all.forEach(n=>{
    const show =
      activeFilter === 'all' ||
      (activeFilter === 'soap' && n.category === 'soap') ||
      (activeFilter === 'paper' && n.category === 'paper') ||
      (activeFilter === 'alarm' && n.alarm > 0);
    n.card.style.display = show ? '' : 'none';
  });
}

function updateSummary(){
  const all = Array.from(registry.values());
  const online = all.filter(n=>n.online).length;
  const alarms = all.reduce((a,n)=>a+n.alarm,0);
  const soapCount = all.filter(n=>n.category==='soap').length;
  const paperCount = all.filter(n=>n.category==='paper').length;
  const worst = all.length ? Math.max(...all.map(n=>n.sev)) : -1;

  set('onlineCount', online+' / '+all.length);
  set('alarmCount', all.length ? String(alarms) : '—');
  set('distInfo', `${soapCount} Sabun · ${paperCount} Kağıt`);

  if(all.length===0){setPill($('sysPill'),'Cihaz bekleniyor','warn');set('overall','Bekleniyor');$('overall').className='mutedText';}
  else if(worst>=2){setPill($('sysPill'),online+'/'+all.length+' aktif · Alarm var','bad');set('overall','Kritik');$('overall').className='badText';}
  else if(worst===1||online<all.length){setPill($('sysPill'),online+'/'+all.length+' aktif','warn');set('overall','Uyarı');$('overall').className='warnText';}
  else{setPill($('sysPill'),'Tüm üniteler normal','good');set('overall','Normal');$('overall').className='goodText';}
}

async function refreshAll(){
  const ctrl=new AbortController(),timer=setTimeout(()=>ctrl.abort(),3000);
  try{
    const r=await fetch(apiBase+'/api/state',{cache:'no-store',signal:ctrl.signal});
    if(!r.ok)throw Error('HTTP');
    const state=await r.json();
    const devices=state.devices || {};
    Object.entries(devices).forEach(([id,data])=>updateNode(id,data));
    applyFilters();
    updateSummary();
  }catch(_){
    setPill($('sysPill'),'Sunucu erişilemiyor','bad');
  }finally{clearTimeout(timer);}
}

refreshAll();
setInterval(refreshAll,5000);
</script>
</body></html>
)CAMPUS_HTML";
