#pragma once
// Editable source; run tools/build-control-page.py. Only gzip data is linked.
static const char CONTROL_PAGE[] = R"HTML(<!doctype html>
<html lang="zh-CN"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="theme-color" content="#0c1218"><title>掌心世界 · 控制台</title><style>
:root{color-scheme:dark;font-family:system-ui,-apple-system,sans-serif;background:#0c1218;color:#e8edf0;--muted:#9baab4;--line:#29343e;--accent:#a8e5d6}*{box-sizing:border-box}body{margin:0}main{max-width:760px;margin:auto;padding:20px 16px 120px}button,select,input{font:inherit;min-height:42px;border-radius:11px;border:1px solid var(--line);background:#18222b;color:inherit;padding:8px 12px}button{cursor:pointer}button:disabled{cursor:default;opacity:.42}h1{font-size:22px;margin:0}h2{font-size:17px;margin:0}p{line-height:1.6;margin:8px 0}.muted,small{color:var(--muted)}small{font-size:12px}.top,.row{display:flex;align-items:center;justify-content:space-between;gap:10px}.top{margin-bottom:20px}.top button{font-size:13px;background:transparent}.brand small{display:block;margin-top:4px}#connection{font-size:12px;white-space:nowrap}#connection:before{content:'';display:inline-block;width:6px;height:6px;background:#81909b;border-radius:50%;margin-right:6px}#connection.online:before{background:var(--accent)}#connection.offline:before{background:#edb193}.hero{border:1px solid var(--line);border-radius:18px;padding:20px;background:radial-gradient(ellipse at top right,#1b3036,transparent 75%),#111b23}.eyebrow{font-size:12px;letter-spacing:.1em;color:var(--accent)}#currentScene{font-size:26px;line-height:1.3;margin:10px 0 6px}#activeDescription{font-size:13px;color:#b9c7d0;margin-bottom:0}.pill{padding:4px 9px;border-radius:20px;font-size:11px;border:1px solid #38504e;color:#b7d7cf}.notice{font-size:13px;min-height:22px;color:#b2c4ce;margin:12px 2px}#message.error,#sceneError{color:#ffc1b5}.section{margin-top:26px}.tabs{display:grid;grid-template-columns:repeat(4,1fr);gap:5px;background:#111a22;border:1px solid var(--line);padding:5px;border-radius:14px;margin:14px 0}.tabs button{border:0;background:transparent;font-size:13px;padding:9px 4px;color:var(--muted)}.tabs button[aria-pressed=true]{background:#283a41;color:#e0faf2}.count{font-size:10px;margin-left:4px;opacity:.65}.cards{display:grid;grid-template-columns:1fr 1fr;gap:10px}.sceneCard{min-height:96px;text-align:left;padding:14px;background:#121c25;display:flex;flex-direction:column;justify-content:space-between;gap:10px}.sceneCard[aria-pressed=true]{border-color:var(--accent);background:#182d32;box-shadow:inset 0 0 0 1px var(--accent)}.sceneCard strong{font-size:15px}.cardTop{display:flex;align-items:center;gap:6px;color:#aebdc7;font-size:11px;width:100%}.sceneDot{height:10px;width:10px;border-radius:50%;background:linear-gradient(135deg,#81d7d1,#4e7091)}.plants .sceneDot{background:linear-gradient(135deg,#d9b4c6,#967a9b)}.cosmos .sceneDot{background:linear-gradient(135deg,#dec191,#8b8dc7)}.holiday .sceneDot{background:linear-gradient(135deg,#6ef7ff,#ffe478)}.displaying{font-size:10px;color:var(--accent);margin-left:auto}.feedBox{margin-top:16px;padding-top:14px;border-top:1px solid #2c4146}.primary{background:var(--accent);color:#112924;border-color:transparent;font-weight:650}.btnRow{display:flex;gap:8px;flex-wrap:wrap}.btnRow button{flex:1;min-width:100px}.stats{display:flex;gap:14px;flex-wrap:wrap;font-size:12px;color:var(--muted);margin-top:10px}.stats strong{color:#d8e9e7}.panel{border:1px solid var(--line);border-radius:16px;background:#101921;margin-top:12px}summary{list-style:none;padding:16px;cursor:pointer;display:flex;justify-content:space-between;font-size:15px;font-weight:500}summary::-webkit-details-marker{display:none}summary:after{content:'＋';color:var(--muted)}details[open]>summary:after{content:'−'}.inside{padding:0 16px 18px}.formRow{display:grid;grid-template-columns:1fr 1fr;align-items:center;gap:12px;padding:10px 0;border-top:1px solid #22303b}.formRow select,.formRow input{width:100%}.chips{display:flex;flex-wrap:wrap;gap:7px;margin:10px 0}.chip{min-height:34px;padding:5px 10px;font-size:12px;border-radius:18px;background:#16222c}.chip[aria-pressed=true]{background:#22423d;border-color:var(--accent);color:#dffaf2}.drawWrap{display:flex;flex-direction:column;align-items:center;gap:10px;margin:10px 0}#drawCanvas{width:256px;height:256px;image-rendering:pixelated;border:1px solid #3c525e;border-radius:10px;background:#081018;touch-action:none;cursor:crosshair}.palette{display:flex;gap:6px;flex-wrap:wrap;justify-content:center}.swatch{width:28px;height:28px;min-height:28px;padding:0;border-radius:8px;border:2px solid transparent}.swatch.active{border-color:#fff;transform:scale(1.1)}.customList{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:10px}.customItem{border:1px solid var(--line);border-radius:10px;padding:10px;background:#142029;display:flex;flex-direction:column;gap:6px}.dock{position:fixed;bottom:0;left:0;right:0;background:#101921f5;border-top:1px solid #31434a;padding:12px 16px max(12px,env(safe-area-inset-bottom));z-index:3}.dock>div{max-width:720px;margin:auto;display:flex;gap:14px;align-items:center;justify-content:space-between}.dock small{display:block;font-size:11px;margin-bottom:3px}.dock strong{font-size:15px}[hidden]{display:none!important}@media(min-width:640px){.cards{grid-template-columns:repeat(3,1fr)}}
</style></head><body><main>
<header class="top"><div class="brand"><h1>掌心世界 v2</h1><small id="netBanner">正在读取网络状态…</small></div><div><div id="connection">正在连接</div><button id="reconnect" style="margin-top:6px">刷新</button></div></header>
<section class="hero"><div class="row"><span class="eyebrow">正在展示</span><span id="activeCategory" class="pill">—</span></div><h2 id="currentScene">连接你的摆件</h2><p id="activeDescription">请保持设备在同一网络。</p>
<div id="feedBox" class="feedBox" hidden><div class="btnRow"><button id="feed" class="primary">投浮水鱼粮</button><button id="feedSink">投沉底蟹粮</button><button id="fountain">气泡喷泉</button></div><div class="stats"><span>生物 <strong id="fish">—</strong></span><span>食物 <strong id="food">—</strong></span><span>已吃 <strong id="meals">—</strong></span><span id="wthStat"></span></div></div>
<div id="holidayBox" class="feedBox" hidden><div class="btnRow"><button id="fireworkBtn" class="primary">放一发烟花</button><select id="treeTheme"><option value="0">冰雪青白</option><option value="1">经典暖金</option><option value="2">赛博霓虹</option></select></div></div>
</section>
<p id="message" class="notice">正在读取设备状态…</p>

<section class="section"><div class="row"><h2>场景收藏</h2><button id="reloadScenes">更新列表</button></div><nav id="categories" class="tabs"></nav><div id="sceneCards" class="cards"></div><p id="sceneDescription" class="muted" style="font-size:13px"></p></section>

<section class="section"><h2 style="margin-bottom:10px">生态与创意工坊</h2>
<details class="panel" id="ecoPanel" open><summary>20种海洋生物图鉴 & 审美投放</summary><div class="inside">
<p class="muted" style="font-size:12px">为保证 1.54 寸小屏干净高级，最多同时投放 <b>8 只</b>（其中水母 ≤ 2、底层虾蟹 ≤ 2）。</p>
<small>一键审美预设：</small><div id="presetChips" class="chips"></div>
<small>勾选生物（当前已选 <b id="rosterCount">0</b>/8）：</small><div id="speciesChips" class="chips"></div>
<div class="btnRow"><button id="applyRoster" class="primary">应用到鱼缸</button></div>
</div></details>

<details class="panel" id="drawPanel"><summary>手绘像素鱼工坊 (32×32)</summary><div class="inside">
<p class="muted" style="font-size:12px">在下方画布用手指画出你的专属小鱼，保存至板载 Flash（最多 24 条），一键投放后会自己摆尾游动。</p>
<div class="drawWrap"><canvas id="drawCanvas" width="32" height="32"></canvas>
<div class="palette" id="palette"></div>
<div class="btnRow" style="width:100%"><button id="toolPen" class="primary">画笔</button><button id="toolErase">橡皮</button><button id="toolFill">填色</button><button id="tplFish">鱼轮廓模板</button><button id="clearCanvas">清空</button></div></div>
<div class="formRow"><label>名称<small>最多 18 字节</small></label><input id="fishName" placeholder="例如：旺财小鱼" maxlength="16"></div>
<div class="formRow"><label>活动水层</label><select id="fishLayer"><option value="0">中层鱼类（游动追食）</option><option value="1">上层水母（脉冲漂浮）</option><option value="2">底层虾蟹（沙底爬行）</option></select></div>
<div class="btnRow"><button id="saveCustomFish" class="primary">保存手绘鱼</button></div>
<div id="customList" class="customList"></div>
</div></details>
</section>

<section class="section"><h2 style="margin-bottom:10px">联网与桌面设置</h2>
<details class="panel"><summary>家庭 Wi-Fi 与局域网访问</summary><div class="inside">
<p class="muted" style="font-size:12px">连入家庭 Wi-Fi 后，任何同局域网设备打开 <b>http://cyberfish.local</b> 或局域网 IP 即可控制。</p>
<div class="btnRow"><button id="scanWifi">扫描周边 Wi-Fi</button><button id="clearWifi">清除已存 Wi-Fi</button></div>
<div class="formRow"><label>Wi-Fi 名称 (SSID)</label><input id="wifiSsid" list="wifiList" placeholder="选择或输入名称"><datalist id="wifiList"></datalist></div>
<div class="formRow"><label>Wi-Fi 密码</label><input id="wifiPass" type="password" placeholder="输入密码"></div>
<div class="btnRow"><button id="saveWifi" class="primary">保存并连接家庭 Wi-Fi</button></div>
</div></details>

<details class="panel"><summary>昼夜光影 · 时钟 · 天气 · 定时息屏</summary><div class="inside">
<div class="formRow"><label>角落极简时钟</label><select id="showClock"><option value="1">开启</option><option value="0">关闭</option></select></div>
<div class="formRow"><label>昼夜节律光影</label><select id="dayNight"><option value="1">开启（随时间变色）</option><option value="0">关闭</option></select></div>
<div class="formRow"><label>真实天气雨滴联动</label><select id="weatherEn"><option value="1">开启（下雨出涟漪）</option><option value="0">关闭</option></select></div>
<div class="formRow"><label>所在城市</label><select id="cityPreset"><option value="Beijing,39.9042,116.4074">北京</option><option value="Shanghai,31.2304,121.4737">上海</option><option value="Guangzhou,23.1291,113.2644">广州</option><option value="Shenzhen,22.5431,114.0579">深圳</option><option value="Hangzhou,30.2741,120.1551">杭州</option><option value="Chengdu,30.5728,104.0668">成都</option></select></div>
<div class="formRow"><label>夜间定时息屏<small>关闭 LCD 画面输出</small></label><select id="sleepEn"><option value="0">关闭</option><option value="1">开启</option></select></div>
<div class="formRow"><label>息屏时段 (小时)</label><div class="btnRow"><input id="sleepStart" type="number" min="0" max="23" value="23"><input id="sleepEnd" type="number" min="0" max="23" value="7"></div></div>
<div class="btnRow"><button id="saveOrnament" class="primary">保存联动设置</button></div>
</div></details>

<details class="panel"><summary>屏幕调整与工具</summary><div class="inside">
<div class="formRow"><label>画面方向</label><select id="rotation"><option value="0">0°</option><option value="1">90°</option><option value="2">180°</option><option value="3">270°</option></select></div>
<div class="formRow"><label>左右镜像<small>45°全息棱镜建议开启</small></label><select id="mirror"><option value="0">关闭</option><option value="1">开启</option></select></div>
<div class="formRow"><label>颜色模式</label><select id="inverted"><option value="1">模式 A</option><option value="0">模式 B</option></select></div>
<div class="btnRow"><button id="save" class="primary">保存屏幕设置</button><button id="test">测试 8 秒</button><button id="info">连接信息 15 秒</button></div>
<p class="muted" style="font-size:12px;margin-top:10px" id="hardware">正在读取…</p>
</div></details>
</section>
</main>
<div class="dock"><div><span><small id="selectionState">当前场景</small><strong id="selectedName">正在读取…</strong></span><button id="switchScene" class="primary" disabled>正在展示</button></div></div>

<script>
const $=id=>document.getElementById(id),groups=[['ocean','海洋'],['holiday','节日'],['plants','植物'],['cosmos','宇宙']];
let scenes=[],activeId='',selectedId='',category='ocean',connected=false,rosterSet=[],customFish=[],catalog={species:[],presets:[]};
const say=(t,err=false)=>{$('message').textContent=t;$('message').classList.toggle('error',err)};
async function req(url,opt={}){const r=await fetch(url,{...opt,cache:'no-store'});const d=await r.json();if(!r.ok||d.ok===false)throw Error(d.error||'请求失败');return d}

// Pixel editor (32x32)
const COLORS=['#ff5a36','#ffb800','#ffe84c','#36e68a','#00e5ff','#4d88ff','#d46bff','#ff70c8','#ffffff','#94a3b8'];
let penColor=COLORS[0],tool='pen',drawing=false;
const cvs=$('drawCanvas'),ctx=cvs.getContext('2d');
ctx.imageSmoothingEnabled=false;
function initPalette(){
  const p=$('palette');p.innerHTML='';
  COLORS.forEach((c,i)=>{const b=document.createElement('button');b.className='swatch'+(i===0?' active':'');b.style.background=c;
    b.onclick=()=>{penColor=c;tool='pen';updateDrawTools();document.querySelectorAll('.swatch').forEach(x=>x.classList.remove('active'));b.classList.add('active')};p.append(b)});
}
function updateDrawTools(){['toolPen','toolErase','toolFill'].forEach(id=>$(id).classList.toggle('primary',(id==='toolPen'&&tool==='pen')||(id==='toolErase'&&tool==='erase')||(id==='toolFill'&&tool==='fill')))}
function canvasPos(e){const r=cvs.getBoundingClientRect(),t=e.touches?e.touches[0]:e;return[Math.max(0,Math.min(31,Math.floor((t.clientX-r.left)*32/r.width))),Math.max(0,Math.min(31,Math.floor((t.clientY-r.top)*32/r.height)))]}
function paintAt(x,y){if(tool==='erase'){ctx.clearRect(x,y,1,1)}else if(tool==='pen'){ctx.fillStyle=penColor;ctx.fillRect(x,y,1,1)}else{floodFill(x,y,penColor)}}
function floodFill(sx,sy,hex){
  const img=ctx.getImageData(0,0,32,32),d=img.data,i0=(sy*32+sx)*4;
  const sr=d[i0],sg=d[i0+1],sb=d[i0+2],sa=d[i0+3];
  const nr=parseInt(hex.slice(1,3),16),ng=parseInt(hex.slice(3,5),16),nb=parseInt(hex.slice(5,7),16);
  if(sa>128&&sr===nr&&sg===ng&&sb===nb)return;
  const st=[[sx,sy]],seen=new Uint8Array(1024);
  while(st.length){const[x,y]=st.pop();if(x<0||x>31||y<0||y>31)continue;const p=y*32+x;if(seen[p])continue;seen[p]=1;
    const k=p*4;if(Math.abs(d[k]-sr)>12||Math.abs(d[k+1]-sg)>12||Math.abs(d[k+2]-sb)>12||Math.abs(d[k+3]-sa)>30)continue;
    d[k]=nr;d[k+1]=ng;d[k+2]=nb;d[k+3]=255;st.push([x+1,y],[x-1,y],[x,y+1],[x,y-1])}
  ctx.putImageData(img,0,0);
}
cvs.addEventListener('pointerdown',e=>{e.preventDefault();drawing=true;paintAt(...canvasPos(e))});
cvs.addEventListener('pointermove',e=>{if(!drawing||tool==='fill')return;e.preventDefault();paintAt(...canvasPos(e))});
window.addEventListener('pointerup',()=>drawing=false);
$('toolPen').onclick=()=>{tool='pen';updateDrawTools()};
$('toolErase').onclick=()=>{tool='erase';updateDrawTools()};
$('toolFill').onclick=()=>{tool='fill';updateDrawTools()};
$('clearCanvas').onclick=()=>ctx.clearRect(0,0,32,32);
$('tplFish').onclick=()=>{
  ctx.clearRect(0,0,32,32);ctx.fillStyle=penColor;
  for(let y=10;y<=22;y++)for(let x=9;x<=24;x++){const dx=(x-16.5)/8,dy=(y-16)/6;if(dx*dx+dy*dy<=1)ctx.fillRect(x,y,1,1)}
  for(let y=11;y<=21;y++)for(let x=4;x<=9;x++)if(Math.abs(y-16)>=Math.floor((9-x)*0.8))ctx.fillRect(x,y,1,1);
  ctx.fillStyle='#ffffff';ctx.fillRect(20,13,2,2);ctx.fillStyle='#000000';ctx.fillRect(21,13,1,1);
};
function exportRgb565Hex(){
  const d=ctx.getImageData(0,0,32,32).data;let hex='';
  for(let i=0;i<1024;i++){const a=d[i*4+3];if(a<90){hex+='0000';continue}
    let r=d[i*4]>>3,g=d[i*4+1]>>2,b=d[i*4+2]>>3;let v=(r<<11)|(g<<5)|b;if(v===0)v=0x0821;
    hex+=v.toString(16).padStart(4,'0')}
  return hex;
}

function renderScenes(){
  const tabs=$('categories');tabs.innerHTML='';
  groups.forEach(([k,lbl])=>{const b=document.createElement('button');b.setAttribute('aria-pressed',String(k===category));
    b.innerHTML=`${lbl}<span class="count">${scenes.filter(s=>s.category===k).length}</span>`;
    b.onclick=()=>{category=k;renderScenes()};tabs.append(b)});
  const box=$('sceneCards');box.innerHTML='';
  scenes.filter(s=>s.category===category).forEach(s=>{
    const b=document.createElement('button');b.className='sceneCard '+category;b.setAttribute('aria-pressed',String(s.id===selectedId));
    b.innerHTML=`<span class="cardTop"><span class="sceneDot"></span><span>${s.animated===false?'静态':'动态'}</span><span class="displaying">${s.id===activeId?'正在展示':''}</span></span><strong>${s.name}</strong>`;
    b.onclick=()=>{selectedId=s.id;updateDock();renderScenes()};box.append(b);
  });
  updateDock();
}
function updateDock(){
  const s=scenes.find(x=>x.id===selectedId);
  $('selectedName').textContent=s?s.name:'—';$('sceneDescription').textContent=s?s.description:'';
  $('switchScene').disabled=!connected||!s||selectedId===activeId;
  $('switchScene').textContent=selectedId===activeId?'正在展示':'切换场景';
}

function renderCatalog(){
  const pc=$('presetChips');pc.innerHTML='';
  catalog.presets.forEach(p=>{const b=document.createElement('button');b.className='chip';b.textContent=p.name;
    b.onclick=async()=>{try{const d=await req('/api/eco/roster',{method:'POST',body:new URLSearchParams({preset:p.id})});
      rosterSet=d.active_list.split(',').filter(Boolean);renderCatalog();say('已应用审美预设：'+p.name)}catch(e){say(e.message,true)}};pc.append(b)});
  const sc=$('speciesChips');sc.innerHTML='';
  const all=[...catalog.species.map(s=>({token:s.id,label:s.name,layer:s.layer})),...customFish.map(c=>({token:'custom:'+c.id,label:'★'+c.name,layer:c.layer}))];
  all.forEach(item=>{
    const on=rosterSet.includes(item.token);const b=document.createElement('button');b.className='chip';b.setAttribute('aria-pressed',String(on));
    const tag=item.layer===1?' [浮]':(item.layer===2?' [底]':'');b.textContent=item.label+tag;
    b.onclick=()=>{if(on){rosterSet=rosterSet.filter(x=>x!==item.token)}else{if(rosterSet.length>=8){say('同屏最多 8 只以保持画面美观',true);return}rosterSet.push(item.token)}renderCatalog()};
    sc.append(b);
  });
  $('rosterCount').textContent=rosterSet.length;
}
function renderCustomList(){
  const cl=$('customList');cl.innerHTML='';
  if(!customFish.length){cl.innerHTML='<small class="muted">暂无手绘鱼，快在上方画一条吧！</small>';return}
  customFish.forEach(c=>{
    const div=document.createElement('div');div.className='customItem';
    div.innerHTML=`<strong>${c.name}</strong><div class="btnRow"><button class="addC">投放</button><button class="delC">删除</button></div>`;
    div.querySelector('.addC').onclick=async()=>{const tok='custom:'+c.id;if(!rosterSet.includes(tok)){if(rosterSet.length>=8)rosterSet.pop();rosterSet.push(tok)}
      await req('/api/eco/roster',{method:'POST',body:new URLSearchParams({list:rosterSet.join(',')})});
      await req('/api/scene',{method:'POST',body:new URLSearchParams({scene_id:'eco_reef'})});
      await refreshAll();say('已将「'+c.name+'」投入鱼缸！')};
    div.querySelector('.delC').onclick=async()=>{await req('/api/fish/custom/delete',{method:'POST',body:new URLSearchParams({id:c.id})});
      rosterSet=rosterSet.filter(x=>x!=='custom:'+c.id);await loadCustom();renderCatalog();say('已删除')};
    cl.append(div);
  });
}

async function loadCustom(){const d=await req('/api/fish/custom');customFish=d.items||[];renderCustomList()}
async function refreshAll(){
  try{
    const st=await req('/api/status');connected=true;$('connection').className='online';
    $('connection').textContent=st.sta_connected?'家庭Wi-Fi':'热点模式';
    $('netBanner').textContent=st.sta_connected?`已连 ${st.sta_ssid} · http://${st.mdns} (${st.ip})`:`热点直连 · http://${st.ip}`;
    activeId=st.scene_id;if(!selectedId)selectedId=activeId;
    const sc=await req('/api/scenes');scenes=sc.scenes;const cur=scenes.find(x=>x.id===activeId);
    if(cur){$('currentScene').textContent=cur.name;$('activeDescription').textContent=cur.description;$('activeCategory').textContent=cur.category}
    $('feedBox').hidden=!st.feed_enabled;$('holidayBox').hidden=activeId!=='holiday_tree';
    $('fish').textContent=st.fish_count;$('food').textContent=st.food_count;$('meals').textContent=st.meals;
    $('wthStat').innerHTML=st.weather_code>=0?`天气 <strong>${st.temp_c.toFixed(0)}°C${st.is_raining?' 雨':''}</strong>`:'';
    $('rotation').value=String(st.rotation);$('mirror').value=st.mirror?'1':'0';$('inverted').value=st.inverted?'1':'0';
    $('showClock').value=st.show_clock?'1':'0';$('dayNight').value=st.day_night?'1':'0';$('weatherEn').value=st.weather_enabled?'1':'0';
    $('sleepEn').value=st.sleep_enabled?'1':'0';$('sleepStart').value=st.sleep_start;$('sleepEnd').value=st.sleep_end;
    $('treeTheme').value=String(st.tree_theme||0);
    $('hardware').textContent=`${st.board_name} · ${st.fps.toFixed(1)} FPS · Heap ${(st.free_heap/1024).toFixed(0)}KB · v${st.firmware_version}`;
    renderScenes();say('设备已就绪');
  }catch(e){connected=false;$('connection').className='offline';$('connection').textContent='未连接';say(e.message,true)}
}

$('reconnect').onclick=refreshAll;
$('reloadScenes').onclick=refreshAll;
$('switchScene').onclick=async()=>{await req('/api/scene',{method:'POST',body:new URLSearchParams({scene_id:selectedId})});activeId=selectedId;await refreshAll();say('已切换场景')};
$('feed').onclick=async()=>{await req('/api/feed',{method:'POST'});await refreshAll();say('已投喂浮水鱼粮')};
$('feedSink').onclick=async()=>{await req('/api/feed',{method:'POST',body:new URLSearchParams({type:'sinking'})});await refreshAll();say('已投喂沉底蟹粮')};
$('fountain').onclick=async()=>{await req('/api/eco/fountain',{method:'POST'});say('气泡喷泉已开启！')};
$('fireworkBtn').onclick=async()=>{await req('/api/holiday/firework',{method:'POST'});say('烟花已发射！')};
$('treeTheme').onchange=async()=>{await req('/api/holiday/theme',{method:'POST',body:new URLSearchParams({theme:$('treeTheme').value})});say('已切换圣诞树配色')};
$('applyRoster').onclick=async()=>{const d=await req('/api/eco/roster',{method:'POST',body:new URLSearchParams({list:rosterSet.join(',')})});rosterSet=d.active_list.split(',').filter(Boolean);renderCatalog();say('鱼缸生物已更新！')};
$('saveCustomFish').onclick=async()=>{
  const hex=exportRgb565Hex();if(!/[1-9a-f]/.test(hex)){say('画布还是空的，先画几笔吧',true);return}
  await req('/api/fish/custom',{method:'POST',body:new URLSearchParams({name:$('fishName').value.trim()||'手绘小鱼',layer:$('fishLayer').value,pixels:hex})});
  await loadCustom();renderCatalog();say('手绘鱼已保存到板载 Flash！');
};
$('scanWifi').onclick=async()=>{say('正在扫描 Wi-Fi…');const d=await req('/api/wifi/scan');
  $('wifiList').innerHTML=d.networks.map(n=>`<option value="${n.ssid}">${n.ssid} (${n.rssi}dBm)</option>`).join('');say(`扫描到 ${d.networks.length} 个网络`)};
$('saveWifi').onclick=async()=>{await req('/api/wifi/save',{method:'POST',body:new URLSearchParams({ssid:$('wifiSsid').value.trim(),pass:$('wifiPass').value})});
  say('已保存，设备正在连接家庭 Wi-Fi！稍后请在家庭网络下访问 http://cyberfish.local')};
$('clearWifi').onclick=async()=>{await req('/api/wifi/clear',{method:'POST'});say('已清除家庭 Wi-Fi，设备将重启热点模式')};
$('saveOrnament').onclick=async()=>{
  const [city_name,city_lat,city_lon]=$('cityPreset').value.split(',');
  await req('/api/ornament',{method:'POST',body:new URLSearchParams({
    show_clock:$('showClock').value,day_night:$('dayNight').value,weather:$('weatherEn').value,
    sleep_enabled:$('sleepEn').value,sleep_start:$('sleepStart').value,sleep_end:$('sleepEnd').value,
    city_name,city_lat,city_lon})});say('桌面联动设置已保存');
};
$('save').onclick=async()=>{await req('/api/settings',{method:'POST',body:new URLSearchParams({rotation:$('rotation').value,mirror:$('mirror').value,inverted:$('inverted').value})});say('屏幕设置已保存')};
$('test').onclick=()=>req('/api/test',{method:'POST'}).then(()=>say('正在显示测试图 8 秒'));
$('info').onclick=()=>req('/api/info',{method:'POST'}).then(()=>say('正在显示连接信息 15 秒'));

(async()=>{initPalette();updateDrawTools();await refreshAll();const cat=await req('/api/eco/catalog');catalog=cat;rosterSet=(cat.active_list||'').split(',').filter(Boolean);await loadCustom();renderCatalog()})();
</script></body></html>)HTML";
