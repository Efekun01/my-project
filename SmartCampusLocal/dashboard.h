#pragma once
#include <Arduino.h>
static const char DASHBOARD_HTML[] PROGMEM = R"CAMPUS_HTML(<!doctype html>
<html lang="tr">
<head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover"><meta name="theme-color" content="#10283d">
<title>Smart Campus | Lavabo İzleme Paneli</title>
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
.cfg{background:var(--card);border:1px solid var(--line);border-radius:var(--radius);padding:12px 16px;margin-bottom:16px;display:flex;flex-wrap:wrap;gap:10px;align-items:end;box-shadow:0 2px 5px #152f4510}
.cfg label{display:flex;flex-direction:column;gap:4px;font-size:12px;font-weight:700;color:var(--muted);flex:1 1 240px}
.cfg input{font:13px ui-monospace,Consolas,monospace;padding:8px 10px;border:1px solid var(--line);border-radius:10px;color:var(--ink);background:#f8fafc}
.cfg button{background:var(--nav);color:#fff;border:0;border-radius:10px;padding:9px 16px;font-weight:700;font-size:13px;cursor:pointer}
.cfg button:hover{background:#1b4960}
.summary{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px;margin-bottom:16px}
.tile,.card{background:var(--card);border:1px solid var(--line);border-radius:var(--radius);box-shadow:0 2px 5px #152f4510;min-width:0}
.tile{padding:16px}.tile .k{font-size:12px;color:var(--muted);font-weight:700}.tile strong{display:block;font-size:23px;line-height:1.2;margin:8px 0 4px;overflow-wrap:anywhere}.tile small{font-size:12px;color:var(--muted)}
.goodText{color:var(--green)}.warnText{color:var(--amber)}.badText{color:var(--red)}.mutedText{color:var(--gray)}
.stations{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:16px;margin-bottom:16px}
.card{padding:20px}.cardhead{display:flex;align-items:flex-start;justify-content:space-between;gap:10px;margin-bottom:14px}.cardhead h3{font-size:17px;margin:0;letter-spacing:-.02em}.cardhead .sub{margin-top:3px}
.levelbody{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1fr);gap:16px;align-items:center}
.gauge{width:100%;max-width:210px;margin:auto;display:block;--gauge:var(--gray)}.gauge .track{stroke:#e8eff3;fill:none;stroke-width:13}.gauge .arc{stroke:var(--gauge);fill:none;stroke-width:13;stroke-linecap:round;transition:stroke-dasharray .35s,stroke .35s}
.gauge text{fill:var(--ink);font-family:inherit}.gauge .big{font-size:38px;font-weight:800;letter-spacing:-2px}.gauge .small{font-size:11px;fill:var(--muted)}
.reading{border-top:1px solid var(--line);padding:9px 0;display:flex;align-items:center;justify-content:space-between;gap:8px}.reading:first-child{border:0;padding-top:0}
.reading span{color:var(--muted);font-size:13px}.reading strong{font-size:15px;font-variant-numeric:tabular-nums;text-align:right;overflow-wrap:anywhere}
.scale{margin-top:14px}.scalehead{display:flex;justify-content:space-between;gap:8px;font-size:13px;font-weight:700}
.bar{height:10px;border-radius:10px;background:#e8eff3;margin:8px 0 4px;overflow:hidden}.bar div{height:100%;width:0;background:var(--gray);border-radius:10px;transition:width .35s}
.ticks{display:flex;justify-content:space-between;font-size:11px;color:var(--muted)}
.calib{margin-top:10px;font-size:12px;color:var(--muted);padding-top:10px;border-top:1px solid var(--line)}
.alarm{border:1px solid var(--line);background:#f5f8fa;border-radius:12px;padding:11px 13px;margin:14px 0;display:flex;gap:10px;align-items:flex-start}
.alarm.good{background:#ecf8f2;border-color:#cfe9dc;color:var(--green)}.alarm.warn{background:#fff6e8;border-color:#f1dfbd;color:var(--amber)}.alarm.bad{background:#fff0f0;border-color:#f5d0d5;color:var(--red)}
.alarm b{display:block;margin-bottom:2px;font-size:14px}.alarm p{font-size:12.5px;margin:0;color:inherit}
.netgrid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:0 16px;border-top:1px solid var(--line);padding-top:8px;margin-top:8px}
.netgrid .reading{padding:7px 0}.netgrid .reading strong{font-size:12.5px}
.chartwrap{margin-top:14px;padding-top:12px;border-top:1px solid var(--line)}
.charthead{display:flex;justify-content:space-between;align-items:center;margin-bottom:6px;font-size:12.5px;font-weight:700;color:var(--muted)}
.chartbox svg{width:100%;height:130px;display:block}.chartbox text{font:11px system-ui;fill:var(--muted)}
.history{list-style:none;padding:0;margin:0}.history li{display:grid;grid-template-columns:78px 125px 1fr auto;gap:10px;align-items:center;padding:9px 0;border-top:1px solid var(--line);font-size:13px}
.history li:first-child{border-top:0}.history time{font-variant-numeric:tabular-nums;color:var(--muted)}.history .tag{font-weight:700;color:var(--accent);font-size:12px}.history .eventval{font-weight:700;font-variant-numeric:tabular-nums}
.empty{padding:10px 0;color:var(--muted);font-size:13px}.mono{font-family:ui-monospace,Consolas,monospace}
@media(max-width:960px){.stations{grid-template-columns:1fr}.summary{grid-template-columns:repeat(2,minmax(0,1fr))}}
@media(max-width:520px){.levelbody,.netgrid{grid-template-columns:1fr}.history li{grid-template-columns:68px 1fr auto}.history .tag{grid-column:1/-1}}
</style>
</head>
<body>
<header><div class="headerline"><div class="brand"><div class="mark" aria-hidden="true"><svg width="26" height="26" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7"><path d="M3 20V9l9-5 9 5v11M2 20h20M7 20v-6h4v6m4-8h3m-3 4h3M10 8h4"/></svg></div><div><div class="eyebrow">Çukurova Üniversitesi</div><h1>Smart Campus IoT</h1></div></div><div class="clock"><strong id="clock">--:--:--</strong><span id="date">--</span></div></div></header>
<main>
<div class="sectionhead"><div><h2>Lavabo Sarf Malzeme İzleme İstasyonu</h2><p class="sub">Tuvalet kağıdı ve sıvı sabunluk için canlı mesafe sensörü verileri</p></div><span class="pill" id="sysPill"><i class="dot"></i> Bağlanıyor</span></div>

<form class="cfg" id="cfgForm">
  <label>Tuvalet Kağıdı ESP32 Adresi (boş = bu cihaz)<input id="url1" placeholder="http://192.168.1.51"></label>
  <label>Sabunluk ESP32 Adresi<input id="url2" placeholder="http://192.168.1.52"></label>
  <button type="submit">Adresleri Kaydet</button>
</form>

<section class="summary" aria-label="Sistem özeti">
  <div class="tile"><div class="k">GENEL DURUM</div><strong id="overall" class="mutedText">Bekleniyor</strong><small>Tuvalet kağıdı &amp; sabunluk</small></div>
  <div class="tile"><div class="k">AKTİF SEVİYE ALARMI</div><strong id="alarmCount">—</strong><small>Düşük / Kritik / Boş</small></div>
  <div class="tile"><div class="k">ÇEVRİMİÇİ DÜĞÜM</div><strong id="onlineCount">0 / 2</strong><small>2 × VL53L0X / I²C</small></div>
  <div class="tile"><div class="k">BEKLEYEN BİLDİRİM</div><strong id="pending">—</strong><small>Toplam Telegram kuyruğu</small></div>
</section>

<div class="stations" id="stations"></div>

<section class="card">
  <div class="cardhead"><div><h3>Birleşik Olay Geçmişi</h3><p class="sub">Tuvalet kağıdı ve sabunluk durum değişimleri (tarayıcı oturumu)</p></div><span class="pill" id="eventCount">0 olay</span></div>
  <ul class="history" id="history"><li class="empty">Henüz olay kaydı yok.</li></ul>
</section>
</main>

<script>
'use strict';
const $=id=>document.getElementById(id), set=(id,v)=>{const el=$(id);if(el)el.textContent=v;};
const COLORS={good:'#087b57',warn:'#a65d08',bad:'#ba3543',muted:'#718393'};
const isLocalHost=['','localhost','127.0.0.1'].includes(location.hostname);
const STORAGE_KEY='smart_campus_restroom_v1';
const pct=(d,f,e)=>Math.max(0,Math.min(100,Math.round((e-d)*100/(e-f))));

function normBase(v){
  v=(v||'').trim().replace(/\/+$/,'');
  if(!v||v==='.'||v==='/') return '';
  if(!/^https?:\/\//i.test(v)) v='http://'+v;
  return v;
}

const saved=JSON.parse(localStorage.getItem(STORAGE_KEY)||'null');
const nodes=[
  {
    id:'paper',
    name:'Tuvalet Kağıdı',
    cardTitle:'Tuvalet Kağıdı Doluluk Seviyesi',
    scaleLabel:'Tuvalet kağıdı seviyesi',
    okBody:'Tuvalet kağıdı kullanıma hazır.',
    lowBody:'Tuvalet kağıdı yenilemesi planlanmalı.',
    emptyTitle:'Tuvalet kağıdı bitti',
    emptyBody:'Personel tuvalet kağıdını yenilemeli.',
    fullLog:'Tuvalet kağıdı dolu',
    emptyLog:'Tuvalet kağıdı bitti',
    base:saved?saved[0]:(isLocalHost?'http://node-paper.local':''),
    points:[],lastEventKey:'',lastSeq:null,wasOnline:false,inFlight:false,online:false,sev:-1,alarm:0,pending:0
  },
  {
    id:'soap',
    name:'Sıvı Sabunluk',
    cardTitle:'Sabunluk Doluluk Seviyesi',
    scaleLabel:'Sıvı sabun seviyesi',
    okBody:'Sabunluk kullanıma hazır.',
    lowBody:'Sıvı sabun dolumu planlanmalı.',
    emptyTitle:'Sıvı sabun bitti',
    emptyBody:'Personel sabunluğu doldurmalı.',
    fullLog:'Sabunluk dolu',
    emptyLog:'Sıvı sabun bitti',
    base:saved?saved[1]:'http://node-soap.local',
    points:[],lastEventKey:'',lastSeq:null,wasOnline:false,inFlight:false,online:false,sev:-1,alarm:0,pending:0
  }
];

function buildStationCard(n){
  return `<section class="card">
    <div class="cardhead">
      <div><h3>${n.cardTitle}</h3><p class="sub" id="${n.id}_loc">Bağlantı bekleniyor...</p></div>
      <div style="display:flex;gap:6px;flex-wrap:wrap;justify-content:flex-end">
        <span class="pill" id="${n.id}_conn"><i class="dot"></i> Bağlanıyor</span>
        <span class="pill" id="${n.id}_status"><i class="dot"></i> Ölçüm yok</span>
      </div>
    </div>
    <div class="levelbody">
      <svg class="gauge" id="${n.id}_gauge" viewBox="0 0 200 200" role="img" aria-label="${n.name} doluluk">
        <circle class="track" cx="100" cy="100" r="81"/>
        <circle id="${n.id}_arc" class="arc" cx="100" cy="100" r="81" stroke-dasharray="0 509" transform="rotate(-90 100 100)"/>
        <text id="${n.id}_pct" x="100" y="104" text-anchor="middle" class="big">—</text>
        <text x="100" y="126" text-anchor="middle" class="small">DOLULUK ORANI</text>
      </svg>
      <div>
        <div class="reading"><span>Yüzdelik oran</span><strong id="${n.id}_pctText">—</strong></div>
        <div class="reading"><span>Sensör mesafesi</span><strong id="${n.id}_dist">—</strong></div>
        <div class="reading"><span>Cihaz durumu</span><strong id="${n.id}_raw">—</strong></div>
        <div class="reading"><span>Son veri</span><strong id="${n.id}_time">—</strong></div>
      </div>
    </div>
    <div class="scale">
      <div class="scalehead"><span>${n.scaleLabel}</span><span id="${n.id}_scaleVal">—</span></div>
      <div class="bar"><div id="${n.id}_bar"></div></div>
      <div class="ticks"><span>%0</span><span>%25</span><span>%50</span><span>%75</span><span>%100</span></div>
    </div>
    <div class="calib" id="${n.id}_calib">Kalibrasyon: dolu ≤ 70 mm · boş ≥ 130 mm</div>
    <div class="alarm" id="${n.id}_alarm" role="status"><span class="dot" style="margin-top:6px"></span><div><b id="${n.id}_aTitle">Ölçüm bekleniyor</b><p id="${n.id}_aBody">Sensör verisi geldiğinde güncellenecek.</p></div></div>
    <div class="netgrid">
      <div class="reading"><span>Cihaz</span><strong class="mono" id="${n.id}_dev">—</strong></div>
      <div class="reading"><span>IP</span><strong class="mono" id="${n.id}_ip">—</strong></div>
      <div class="reading"><span>Sinyal</span><strong id="${n.id}_rssi">—</strong></div>
      <div class="reading"><span>Telegram</span><strong id="${n.id}_tg">—</strong></div>
    </div>
    <div class="chartwrap">
      <div class="charthead"><span>Doluluk Trendi (Son 60 örnek)</span><span id="${n.id}_cCount">0 örnek</span></div>
      <div class="chartbox"><svg viewBox="0 0 420 140" preserveAspectRatio="none">
        <g stroke="#e0e8ee" stroke-width="1"><path d="M30 10H410M30 40H410M30 70H410M30 100H410M30 130H410"/></g>
        <g><text x="1" y="14">100</text><text x="8" y="44">75</text><text x="8" y="74">50</text><text x="8" y="104">25</text><text x="14" y="134">0</text></g>
        <path id="${n.id}_trend" fill="none" stroke="#147eae" stroke-width="2.5" vector-effect="non-scaling-stroke" stroke-linejoin="round"/>
        <circle id="${n.id}_dot" r="3" fill="#147eae" visibility="hidden"/>
      </svg></div>
    </div>
  </section>`;
}

$('stations').innerHTML=nodes.map(buildStationCard).join('');
$('url1').value=nodes[0].base;
$('url2').value=nodes[1].base;

$('cfgForm').addEventListener('submit',e=>{
  e.preventDefault();
  nodes[0].base=normBase($('url1').value);
  nodes[1].base=normBase($('url2').value);
  $('url1').value=nodes[0].base;
  $('url2').value=nodes[1].base;
  localStorage.setItem(STORAGE_KEY,JSON.stringify([nodes[0].base,nodes[1].base]));
  nodes.forEach(n=>{n.lastEventKey='';n.lastSeq=null;refreshNode(n);});
});

function clock(){const d=new Date();set('clock',d.toLocaleTimeString('tr-TR'));set('date',d.toLocaleDateString('tr-TR',{day:'numeric',month:'short',year:'numeric'}));}
clock();setInterval(clock,1000);

function pill(id,text,cls=''){
  const el=$(id);if(!el)return;
  el.className='pill '+cls;el.replaceChildren();
  const dot=document.createElement('i');dot.className='dot';
  el.append(dot,document.createTextNode(' '+text));
}

let events=[];
function eventLog(n,key,text,val='—'){
  if(key===n.lastEventKey)return;
  n.lastEventKey=key;
  events.unshift({time:new Date().toLocaleTimeString('tr-TR'),tag:n.name,text,val});
  events=events.slice(0,20);
  set('eventCount',events.length+' olay');
  $('history').replaceChildren(...events.map(e=>{
    const li=document.createElement('li'),t=document.createElement('time'),tag=document.createElement('span'),msg=document.createElement('span'),v=document.createElement('span');
    t.textContent=e.time;tag.textContent=e.tag;tag.className='tag';msg.textContent=e.text;v.textContent=e.val;v.className='eventval';
    li.append(t,tag,msg,v);return li;
  }));
}

function plot(n,p){
  n.points.push(p);n.points=n.points.slice(-60);
  set(n.id+'_cCount',n.points.filter(x=>x!==null).length+' örnek');
  let path='',open=false;
  const pos=(i,v)=>[30+i*380/59,130-v*1.2];
  n.points.forEach((v,i)=>{
    if(v===null){open=false;return;}
    const [x,y]=pos(i+60-n.points.length,v);
    path+=(open?' L':' M')+x+' '+y;open=true;
  });
  $(n.id+'_trend').setAttribute('d',path);
  const last=n.points[n.points.length-1];
  if(last===null||last===undefined){$(n.id+'_dot').setAttribute('visibility','hidden');}
  else{const [x,y]=pos(59,last);$(n.id+'_dot').setAttribute('cx',x);$(n.id+'_dot').setAttribute('cy',y);$(n.id+'_dot').setAttribute('visibility','visible');}
}

function renderLevel(n,p,cls){
  const label=p===null?'—':'%'+p;
  [n.id+'_pct',n.id+'_pctText',n.id+'_scaleVal'].forEach(id=>set(id,label));
  $(n.id+'_gauge').style.setProperty('--gauge',COLORS[cls]);
  $(n.id+'_arc').setAttribute('stroke-dasharray',p===null||p===0?'0 509':(p*509/100)+' 509');
  $(n.id+'_bar').style.width=(p??0)+'%';
  $(n.id+'_bar').style.background=COLORS[cls];
}

function setAlarm(n,title,body,cls=''){
  set(n.id+'_aTitle',title);set(n.id+'_aBody',body);
  $(n.id+'_alarm').className='alarm '+cls;
}

function invalidate(n,offline){
  renderLevel(n,null,'muted');
  set(n.id+'_dist','—');set(n.id+'_raw','—');
  pill(n.id+'_status',offline?'Bağlantı yok':'Ölçüm hatası','warn');
  setAlarm(n,offline?'Yerel bağlantı kesildi':'Sensör verisi geçersiz',offline?'ESP32 güç ve Wi-Fi IP adresini kontrol edin.':'VL53L0X kablo ve görüş alanını kontrol edin.','warn');
  n.sev=1;n.alarm=offline?0:1;
}

function updateSummary(){
  const online=nodes.filter(n=>n.online).length;
  const alarms=nodes.reduce((a,n)=>a+n.alarm,0);
  const pending=nodes.reduce((a,n)=>a+n.pending,0);
  const worst=Math.max(...nodes.map(n=>n.sev));
  set('onlineCount',online+' / '+nodes.length);
  set('alarmCount',online?String(alarms):'—');
  set('pending',online?String(pending):'—');
  if(online===0){pill('sysPill','Tüm düğümler çevrimdışı','bad');set('overall','Bağlantı yok');$('overall').className='badText';}
  else if(worst>=2){pill('sysPill',online+'/'+nodes.length+' çevrimiçi','warn');set('overall','Kritik');$('overall').className='badText';}
  else if(worst===1||online<nodes.length){pill('sysPill',online+'/'+nodes.length+' çevrimiçi','warn');set('overall','Uyarı');$('overall').className='warnText';}
  else{pill('sysPill','Tüm düğümler aktif','good');set('overall','Normal');$('overall').className='goodText';}
}

function apply(n,data){
  if(!data||typeof data!=='object'||!('distance_mm' in data)||!('status' in data))throw Error('invalid API');
  n.online=true;
  pill(n.id+'_conn','Aktif','good');
  const f=Number.isFinite(data.full_mm)?data.full_mm:70,e=Number.isFinite(data.empty_mm)?data.empty_mm:130,d=data.distance_mm;
  set(n.id+'_calib',`Kalibrasyon: dolu ≤ ${f} mm · boş ≥ ${e} mm`);
  set(n.id+'_loc',data.location||n.name);
  set(n.id+'_dev',data.device||'—');
  set(n.id+'_ip',data.ip||n.base||'Bu cihaz');
  set(n.id+'_time',new Date().toLocaleTimeString('tr-TR'));
  set(n.id+'_rssi',Number.isFinite(data.rssi)&&data.rssi<0?data.rssi+' dBm':'—');
  const ts={DISABLED:'Devre dışı',NOT_CHECKED:'Hazır',SENDING:'Gönderiliyor',OK:'Başarılı',RETRY:'Tekrar',ERROR:'Hata'};
  set(n.id+'_tg',ts[data.telegram_state]||'—');
  n.pending=Number.isInteger(data.pending)?data.pending:0;

  const fresh=n.wasOnline;n.wasOnline=true;
  const newSample=!fresh||data.sequence==null||data.sequence!==n.lastSeq;n.lastSeq=data.sequence;
  const valid=Number.isFinite(d)&&d>=0&&data.sensor_valid!==false&&data.status!=='MEASURING'&&e>f&&!(Number.isFinite(data.sample_age_ms)&&data.sample_age_ms>5000);
  if(!valid){invalidate(n,false);eventLog(n,'invalid','Geçerli sensör ölçümü yok');if(newSample)plot(n,null);updateSummary();return;}

  const p=pct(d,f,e),empty=data.status==='EMPTY'||d>=e;
  const cls=empty||p<=5?'bad':p<=20?'warn':'good';
  const label=empty?'BOŞ':p<=5?'KRİTİK':p<=20?'DÜŞÜK':data.status==='FULL'?'DOLU':'NORMAL';
  n.sev=cls==='bad'?2:cls==='warn'?1:0;
  n.alarm=cls==='good'?0:1;

  renderLevel(n,p,cls);
  set(n.id+'_dist',d+' mm');set(n.id+'_raw',data.status);
  pill(n.id+'_status',label,cls);
  setAlarm(n,cls==='good'?'Aktif seviye alarmı yok':empty?n.emptyTitle:p<=5?'Kritik doluluk seviyesi':'Düşük doluluk seviyesi',
             cls==='good'?n.okBody:empty?n.emptyBody:n.lowBody,cls);
  eventLog(n,label,label==='BOŞ'?n.emptyLog:label==='DOLU'?n.fullLog:label==='KRİTİK'?'Kritik seviye':label==='DÜŞÜK'?'Düşük seviye':'Normal seviye','%'+p);
  if(newSample)plot(n,p);
  updateSummary();
}

async function refreshNode(n){
  if(n.inFlight)return;n.inFlight=true;
  const ctrl=new AbortController(),timer=setTimeout(()=>ctrl.abort(),3000);
  try{
    const r=await fetch(n.base+'/api/reading',{cache:'no-store',signal:ctrl.signal});
    if(!r.ok)throw Error('HTTP');
    apply(n,await r.json());
  }catch(_){
    n.online=false;n.pending=0;
    pill(n.id+'_conn','Bağlantı yok','bad');
    invalidate(n,true);
    set(n.id+'_rssi','—');set(n.id+'_tg','—');
    eventLog(n,'offline','Yerel bağlantı kesildi');
    if(n.wasOnline)plot(n,null);
    n.wasOnline=false;
    updateSummary();
  }finally{clearTimeout(timer);n.inFlight=false;}
}

function tick(){nodes.forEach(refreshNode);}
tick();setInterval(tick,2000);
</script>
</body></html>)CAMPUS_HTML";
