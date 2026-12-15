import { NeonPainter, TAU, clamp } from './engine/neon-renderer.js';
import { SPECIES_CATALOG, CURATED_PRESETS, renderSpeciesThumbnail } from './engine/species-catalog.js';
import { DECOR_THEMES } from './engine/reef-decor.js';
import { HolidayTreeScene } from './engine/holiday-tree.js';
import { VectorDrawer, loadSavedVectorFish, saveVectorFish, deleteVectorFish, packVfishBinary } from './engine/vector-drawer.js';
import { BioLabSession } from './engine/bio-lab.js';
import { LAB_ROSTER_IDS } from './engine/bio-behavior.js';
import { renderCatalogThumbnail } from './engine/bio-anatomy-catalog.js';

const $ = (id) => document.getElementById(id);

// Simulation state
let activeScene = 'reef'; // 'reef' | 'tree'
let viewMode = 'flat'; // 'flat' | 'prism' | 'quad'
let activeDecor = 'lush_grass';
let glowBoost = 1.05;
let speedBoost = 1.18;
let brightness = 1.0;
let showClock = true;
let showRain = false;
let holoStdMode = false;
let autoRotateMode = 'off';
let autoRotateTimer = 0;
let tapRipples = [];
let activeIds = [...LAB_ROSTER_IDS];
let savedVectors = loadSavedVectorFish();
let foods = [];
let bubbles = Array.from({ length: 14 }, () => ({
  x: 16 + Math.random() * 208,
  y: Math.random() * 230,
  vy: 7 + Math.random() * 11,
  r: 0.7 + Math.random() * 1.4,
}));
let rainDrops = [];
let fountainUntil = 0;

const world = { time: 0, cx: 0.15, cy: 0, tx: 0.25, nextCurrent: 5, meals: 0 };
const holidayScene = new HolidayTreeScene();
const bioLab = new BioLabSession();
window.__bioLab = bioLab;

function findSpec(token) {
  if (token.startsWith('vec_')) {
    return savedVectors.find((v) => v.id === token) || null;
  }
  return SPECIES_CATALOG.find((s) => s.id === token) || null;
}

function rebuildSwimmers() {
  const specs = activeIds.map((id) => findSpec(id)).filter(Boolean);
  bioLab.loadSpecs(specs);
  $('activeCount').textContent = bioLab.eco.agents.length;
  renderSpeciesGrid();
}

function renderNeonReefBackground(painter, time) {
  renderReefDecorBack(painter, activeDecor, time, world);

  // Rising glowing bubbles
  for (const b of bubbles) {
    const ring = [];
    for (let i = 0; i <= 10; i++) {
      const a = (TAU * i) / 10;
      ring.push({ x: b.x + Math.cos(a) * b.r, y: b.y + Math.sin(a) * b.r });
    }
    painter.drawStroke(ring, { color: '#7bf0ff', width: 0.75, alpha: 0.42, glow: 4, closed: true });
  }

  // Optional rain ripples at surface
  if (showRain) {
    for (const r of rainDrops) {
      if (r.y < 22) {
        painter.drawStroke([{ x: r.x, y: r.y - 4 }, { x: r.x, y: r.y }], { color: '#9cf5ff', width: 0.9, alpha: 0.7, glow: 4 });
      } else {
        const a = clamp(1 - r.ripple / 15, 0, 1);
        painter.drawStroke([{ x: r.x - r.ripple, y: 22 }, { x: r.x + r.ripple, y: 22 }], {
          color: '#7eeeff', width: 0.9, alpha: a * 0.65, glow: 5,
        });
      }
    }
  }
}

function updateReef(dt) {
  world.time += dt;
  if (world.time >= world.nextCurrent) {
    world.tx = (Math.random() - 0.5) * 0.85;
    world.nextCurrent = world.time + 7 + Math.random() * 10;
  }
  world.cx += (world.tx - world.cx) * (1 - Math.exp(-dt * 0.35));

  const fountain = world.time < fountainUntil;
  for (const b of bubbles) {
    b.y -= b.vy * (fountain ? 2.6 : 1.0) * dt;
    b.x += (world.cx * 5 + Math.sin(world.time * 2.5 + b.y * 0.08) * 3) * dt;
    if (b.y < 14) {
      b.y = 222 + Math.random() * 14;
      b.x = fountain ? (95 + Math.random() * 50) : (16 + Math.random() * 208);
    }
  }

  for (let i = foods.length - 1; i >= 0; i--) {
    const f = foods[i];
    if (!f.active) { foods.splice(i, 1); continue; }
    f.age += dt;
    f.y = Math.min(f.sinking ? 210 : 180, f.y + (f.sinking ? 28 : 7.5) * dt);
    f.x += Math.sin(world.time * 2.5 + f.age) * 3 * dt;
    if (f.age > 24) foods.splice(i, 1);
  }

  if (showRain && Math.random() < dt * 4.5 && rainDrops.length < 14) {
    rainDrops.push({ x: 18 + Math.random() * 204, y: 2, ripple: 0.5 });
  }
  for (let i = rainDrops.length - 1; i >= 0; i--) {
    const r = rainDrops[i];
    if (r.y < 22) r.y += 55 * dt;
    else { r.ripple += 18 * dt; if (r.ripple > 15) rainDrops.splice(i, 1); }
  }

  for (let i = tapRipples.length - 1; i >= 0; i--) {
    tapRipples[i].r += 68 * dt;
    tapRipples[i].alpha -= 1.25 * dt;
    if (tapRipples[i].alpha <= 0) tapRipples.splice(i, 1);
  }

  bioLab.step(dt, world, foods, speedBoost);
}

function triggerGlassTapAt(tx = 120, ty = 115) {
  tapRipples.push({ x: tx, y: ty, r: 4, alpha: 0.95 });
  tapRipples.push({ x: tx, y: ty, r: 1, alpha: 0.65 });
  bioLab.triggerGlassTap(tx, ty);
}

function renderStage() {
  const canvas = $('stageCanvas');
  const ctx = canvas.getContext('2d');
  ctx.save();
  if (holoStdMode) {
    ctx.translate(240, 0);
    ctx.scale(-1, 1);
  }
  const painter = new NeonPainter(ctx, glowBoost);

  if (activeScene === 'reef') {
    bioLab.setConfig({ prismQuad: viewMode === 'quad' });
    bioLab.render(ctx, world, activeDecor, foods, bubbles, tapRipples, glowBoost, showRain ? rainDrops : null);
  } else {
    holidayScene.render(painter);
  }
  ctx.restore();

  // Clock is rendered OUTSIDE mirror transform so time is always crisp and readable!
  if (showClock) {
    const now = new Date();
    const hh = String(now.getHours()).padStart(2, '0');
    const mm = String(now.getMinutes()).padStart(2, '0');
    ctx.save();
    ctx.globalCompositeOperation = 'source-over';
    ctx.fillStyle = 'rgba(180, 240, 255, 0.56)';
    ctx.font = '500 11px ui-monospace, SFMono-Regular, monospace';
    ctx.fillText(`${hh}:${mm}`, 196, 16);
    ctx.restore();
  }

  // Simulated GP1 PWM backlight brightness attenuation
  if (brightness < 0.99) {
    ctx.save();
    ctx.globalCompositeOperation = 'source-over';
    ctx.fillStyle = `rgba(0,0,0,${(1 - brightness).toFixed(2)})`;
    ctx.fillRect(0, 0, 240, 240);
    ctx.restore();
  }
}

// 60fps loop
let lastTs = performance.now(), fpsFrames = 0, fpsTimer = lastTs;
function loop(ts) {
  const dt = Math.min(0.05, (ts - lastTs) / 1000);
  lastTs = ts;
  if (autoRotateMode === 'demo') {
    autoRotateTimer += dt;
    if (autoRotateTimer >= 25) {
      autoRotateTimer = 0;
      setActiveScene(activeScene === 'reef' ? 'tree' : 'reef');
    }
  } else if (autoRotateMode === 'schedule') {
    const hr = new Date().getHours();
    const want = (hr >= 20 || hr < 6) ? 'tree' : 'reef';
    if (activeScene !== want) setActiveScene(want);
  }
  if (activeScene === 'reef') updateReef(dt);
  else holidayScene.update(dt);
  renderStage();

  fpsFrames++;
  if (ts - fpsTimer >= 500) {
    $('fpsLabel').textContent = `${((fpsFrames * 1000) / (ts - fpsTimer)).toFixed(1)} FPS`;
    fpsFrames = 0;
    fpsTimer = ts;
  }
  requestAnimationFrame(loop);
}

// UI Bindings
function renderDecorChips() {
  const box = $('decorChips');
  box.innerHTML = '';
  DECOR_THEMES.forEach((d) => {
    const b = document.createElement('button');
    b.className = 'chip' + (d.id === activeDecor ? ' on' : '');
    b.textContent = d.name;
    b.onclick = () => {
      activeDecor = d.id;
      setActiveScene('reef');
      renderDecorChips();
      if ($('espBadge').textContent.startsWith('在线')) {
        espCall('/api/eco/decor', 'POST', { decor_id: activeDecor }).catch(() => {});
      }
    };
    box.append(b);
  });
}

function renderPresets() {
  const box = $('presetChips');
  box.innerHTML = '';
  const allPresets = [
    { id: 'bio_flagship_14', name: '三层生态旗舰 (14)', items: LAB_ROSTER_IDS },
    ...CURATED_PRESETS,
  ];
  allPresets.forEach((p) => {
    const b = document.createElement('button');
    b.className = 'chip';
    b.textContent = p.name;
    b.onclick = () => {
      activeIds = [...p.items];
      setActiveScene('reef', true);
      rebuildSwimmers();
      syncRosterToEspLive();
    };
    box.append(b);
  });
}

function renderSpeciesGrid() {
  const grid = $('speciesGrid');
  grid.innerHTML = '';
  const all = [
    ...savedVectors.map((v) => ({ ...v, isCustom: true })),
    ...SPECIES_CATALOG.map((s) => ({ ...s, isCustom: false })),
  ];
  all.forEach((sp) => {
    const on = activeIds.includes(sp.id);
    const card = document.createElement('div');
    card.className = 'spCard' + (on ? ' on' : '') + (sp.isCustom ? ' custom' : '');
    card.style.cursor = 'pointer';

    const thumb = document.createElement('canvas');
    thumb.className = 'spThumb';
    thumb.width = 112;
    thumb.height = 64;
    renderCatalogThumbnail(thumb, sp, renderSpeciesThumbnail, NeonPainter);

    const meta = document.createElement('div');
    meta.className = 'spMeta';
    const tag = sp.isCustom ? '手绘' : (sp.predator ? '掠食' : (sp.large ? '大型' : (sp.layer === 1 ? '水母' : (sp.layer === 2 ? '底栖' : '游鱼'))));
    meta.innerHTML = `<span class="spName">${sp.name}</span><span class="spTag">${tag}</span>`;

    card.append(thumb, meta);

    if (sp.isCustom) {
      const del = document.createElement('button');
      del.className = 'spDel';
      del.title = '删除这条手绘鱼';
      del.textContent = '×';
      del.onclick = (e) => {
        e.stopPropagation();
        savedVectors = deleteVectorFish(sp.id);
        activeIds = activeIds.filter((x) => x !== sp.id);
        renderSavedVectors();
        rebuildSwimmers();
      };
      card.append(del);
    }

    card.onclick = () => {
      if (on) {
        if (activeIds.length <= 1) return;
        activeIds = activeIds.filter((x) => x !== sp.id);
      } else {
        if (activeIds.length >= 15) return;
        activeIds.push(sp.id);
      }
      setActiveScene('reef', true);
      rebuildSwimmers();
      syncRosterToEspLive();
    };
    grid.append(card);
  });
}

function setActiveScene(mode, pushEsp = false) {
  activeScene = mode === 'tree' ? 'tree' : 'reef';
  $('sceneReefBtn').classList.toggle('active', activeScene === 'reef');
  $('sceneTreeBtn').classList.toggle('active', activeScene === 'tree');
  $('reefQuickActions').style.display = activeScene === 'reef' ? 'flex' : 'none';
  $('treeQuickActions').style.display = activeScene === 'tree' ? 'flex' : 'none';
  $('stageHint').textContent = activeScene === 'reef'
    ? '全 25 种图鉴已升级解剖微动 + 连续状态生态引擎 · 单击投喂，双击轻敲玻璃触发惊吓波与 C-start'
    : '点击画面任意位置即可定点发射菊花 / 垂柳 / 双环物理拖尾烟花！';
  if (pushEsp && isEspOnline()) {
    espCall('/api/scene', 'POST', { scene_id: activeScene === 'reef' ? 'eco_reef' : 'holiday_tree' }).catch(() => {});
  }
}

function setPrismView(mode) {
  const resolved = typeof mode === 'boolean' ? (mode ? 'prism' : 'flat') : mode;
  viewMode = resolved;
  $('viewportWrap').classList.toggle('prism', resolved === 'prism');
  ['viewFlatBtn', 'viewFlatBtn2'].forEach((id) => $(id).classList.toggle('active', resolved === 'flat'));
  ['viewPrismBtn', 'viewPrismBtn2'].forEach((id) => $(id).classList.toggle('active', resolved === 'prism'));
  $('viewQuadBtn').classList.toggle('active', resolved === 'quad');
  bioLab.setConfig({ prismQuad: resolved === 'quad' });
}

$('sceneReefBtn').onclick = () => setActiveScene('reef', true);
$('sceneTreeBtn').onclick = () => setActiveScene('tree', true);
$('viewFlatBtn').onclick = $('viewFlatBtn2').onclick = () => setPrismView('flat');
$('viewPrismBtn').onclick = $('viewPrismBtn2').onclick = () => setPrismView('prism');
$('viewQuadBtn').onclick = () => {
  setActiveScene('reef');
  setPrismView('quad');
};

// Bio-Lab A/B controls & 60s automated benchmark (acts directly on live main reef!)
function bindAbChips(containerId, key) {
  document.querySelectorAll(`#${containerId} button`).forEach((btn) => {
    btn.onclick = () => {
      document.querySelectorAll(`#${containerId} button`).forEach((x) => x.classList.remove('on'));
      btn.classList.add('on');
      bioLab.setConfig({ [key]: btn.dataset.val });
    };
  });
}
bindAbChips('abSoftChips', 'softMode');
bindAbChips('abWakeChips', 'wakeMode');
bindAbChips('abGlowChips', 'glowMode');

$('labEnterBtn').onclick = () => {
  activeIds = [...LAB_ROSTER_IDS];
  setActiveScene('reef');
  rebuildSwimmers();
};
$('labResetBtn').onclick = () => { setActiveScene('reef'); rebuildSwimmers(); };
$('chkLabDebug').onchange = (e) => bioLab.setConfig({ debugOverlay: e.target.checked });
$('chkLabSense').onchange = (e) => bioLab.setConfig({ debugSense: e.target.checked });
$('chkLabLinks').onchange = (e) => bioLab.setConfig({ debugLinks: e.target.checked });
$('chkLabWake').onchange = (e) => bioLab.setConfig({ debugWake: e.target.checked });

$('labBenchBtn').onclick = () => {
  setActiveScene('reef');
  $('labReportBox').textContent = '正在执行当前阵容 60s (3600 帧) 渲染+物理采样…';
  setTimeout(() => {
    const rep = bioLab.runAutomatedReport({
      durationSec: 60,
      fps: 60,
      renderCtx: $('stageCanvas').getContext('2d'),
      activeDecor,
      glowBoost,
    });
    rebuildSwimmers();
    $('labReportBox').textContent = JSON.stringify(rep, null, 2);
  }, 30);
};
window.__setStudioScene = setActiveScene;
window.__setStudioView = setPrismView;

$('feedFloatBtn').onclick = () => {
  for (let i = 0; i < 4; i++) foods.push({ x: 40 + Math.random() * 160, y: 20 + Math.random() * 14, sinking: false, active: true, age: 0 });
  if (isEspOnline()) espCall('/api/feed', 'POST', { type: 'floating' }).catch(() => {});
};
$('feedSinkBtn').onclick = () => {
  for (let i = 0; i < 4; i++) foods.push({ x: 40 + Math.random() * 160, y: 26 + Math.random() * 14, sinking: true, active: true, age: 0 });
  if (isEspOnline()) espCall('/api/feed', 'POST', { type: 'sinking' }).catch(() => {});
};
$('tapGlassBtn').onclick = () => triggerGlassTapAt(120 + (Math.random() - 0.5) * 60, 110 + (Math.random() - 0.5) * 40);
$('bubbleBtn').onclick = () => {
  fountainUntil = world.time + 4.5;
  if (isEspOnline()) espCall('/api/eco/fountain', 'POST').catch(() => {});
};
$('launchFwBtn').onclick = () => {
  holidayScene.launchFirework();
  if (isEspOnline()) espCall('/api/holiday/firework', 'POST').catch(() => {});
};
$('salvoBtn').onclick = () => {
  setActiveScene('tree', true);
  holidayScene.launchFirework(52, 56);
  setTimeout(() => holidayScene.launchFirework(188, 52), 220);
  setTimeout(() => holidayScene.launchFirework(120, 34), 450);
  if (isEspOnline()) espCall('/api/holiday/firework', 'POST').catch(() => {});
};

let lastCanvasClick = 0;
$('stageCanvas').addEventListener('pointerdown', (e) => {
  const r = e.target.getBoundingClientRect();
  let x = ((e.clientX - r.left) * 240) / r.width;
  const y = ((e.clientY - r.top) * 240) / r.height;
  if (holoStdMode) x = 240 - x;
  if (activeScene === 'reef' || activeScene === 'lab') {
    const now = performance.now();
    if (now - lastCanvasClick < 320) {
      triggerGlassTapAt(x, y);
    } else {
      foods.push({ x, y, sinking: y > 170, active: true, age: 0 });
    }
    lastCanvasClick = now;
  } else {
    holidayScene.launchFirework(x, y);
  }
});

let tuneSyncTimer = null;
function pushEspTune() {
  if (!$('espBadge').textContent.startsWith('在线')) return;
  clearTimeout(tuneSyncTimer);
  tuneSyncTimer = setTimeout(() => {
    espCall('/api/eco/tune', 'POST', { glow: glowBoost.toFixed(2), speed: speedBoost.toFixed(2) }).catch(() => {});
  }, 140);
}
$('glowSlider').oninput = (e) => { glowBoost = parseFloat(e.target.value); $('glowVal').textContent = `${glowBoost.toFixed(2)}×`; pushEspTune(); };
$('speedSlider').oninput = (e) => { speedBoost = parseFloat(e.target.value); $('speedVal').textContent = `${speedBoost.toFixed(2)}×`; pushEspTune(); };
let brightSyncTimer = null;
$('brightSlider').oninput = (e) => {
  brightness = parseFloat(e.target.value);
  $('brightVal').textContent = `${Math.round(brightness * 100)}%`;
  if ($('espBadge').textContent.startsWith('在线')) {
    clearTimeout(brightSyncTimer);
    brightSyncTimer = setTimeout(() => {
      espCall('/api/brightness', 'POST', { value: Math.round(brightness * 100) }).catch(() => {});
    }, 150);
  }
};
$('chkClock').onchange = (e) => { showClock = e.target.checked; };
$('chkRain').onchange = (e) => { showRain = e.target.checked; };
$('chkHoloStd').onchange = (e) => { holoStdMode = e.target.checked; setPrismView(holoStdMode); };
$('autoRotateMode').onchange = (e) => { autoRotateMode = e.target.value; autoRotateTimer = 0; };

document.querySelectorAll('.tabs button').forEach((btn) => {
  btn.onclick = () => {
    document.querySelectorAll('.tabs button').forEach((x) => x.classList.remove('active'));
    document.querySelectorAll('.pane').forEach((x) => x.classList.remove('active'));
    btn.classList.add('active');
    $('pane-' + btn.dataset.tab).classList.add('active');
  };
});

document.querySelectorAll('#treeThemeChips button').forEach((btn) => {
  btn.onclick = () => {
    document.querySelectorAll('#treeThemeChips button').forEach((x) => x.classList.remove('on'));
    btn.classList.add('on');
    const th = parseInt(btn.dataset.th, 10);
    holidayScene.setTheme(th);
    setActiveScene('tree', true);
    if (isEspOnline()) espCall('/api/holiday/theme', 'POST', { theme: String(th) }).catch(() => {});
  };
});

// Neon Vector Fish Workshop
const drawer = new VectorDrawer($('vectorCanvas'));
const DRAW_COLORS = ['#3ee8ff', '#ff6f20', '#ffe066', '#ff5ec4', '#52f2a0', '#8c7bff', '#ff4757', '#ffffff'];
const palBox = $('drawPalette');
DRAW_COLORS.forEach((c, i) => {
  const b = document.createElement('button');
  b.className = 'swatch' + (i === 0 ? ' active' : '');
  b.style.background = c;
  b.style.boxShadow = `0 0 10px ${c}`;
  b.onclick = () => {
    drawer.color = c;
    document.querySelectorAll('#drawPalette .swatch').forEach((x) => x.classList.remove('active'));
    b.classList.add('active');
  };
  palBox.append(b);
});
$('traceTpl').onchange = (e) => drawer.setTemplate(e.target.value);
$('brushWidth').oninput = (e) => { drawer.width = parseFloat(e.target.value); };
$('fillMode').onchange = (e) => { drawer.fillMode = e.target.checked; };
$('undoBtn').onclick = () => drawer.undo();
$('clearVecBtn').onclick = () => drawer.clear();
$('fullscreenDrawBtn').onclick = () => {
  const box = $('canvasBox');
  const on = box.classList.toggle('fullscreen');
  $('fullscreenDrawBtn').textContent = on ? '退出全屏' : '全屏大画布';
};

function renderSavedVectors() {
  const box = $('savedVecGrid');
  box.innerHTML = '';
  if (!savedVectors.length) {
    box.innerHTML = '<small style="color:var(--muted)">暂无手绘荧光鱼，在上方画几笔即可入缸预览！</small>';
    return;
  }
  savedVectors.forEach((v) => {
    const div = document.createElement('div');
    div.className = 'savedCard';
    const thumb = document.createElement('canvas');
    thumb.className = 'spThumb';
    thumb.width = 112;
    thumb.height = 64;
    renderSpeciesThumbnail(thumb, v, NeonPainter);
    const title = document.createElement('strong');
    title.style.fontSize = '12px';
    let sizeTag = '';
    try {
      const pk = packVfishBinary(v);
      sizeTag = ` · ${pk.byteLength}B`;
    } catch {}
    title.textContent = v.name + sizeTag;
    const row = document.createElement('div');
    row.className = 'quickRow';
    row.innerHTML = `<button class="deploy primary">入缸</button><button class="pushEsp">推实体</button><button class="del">删除</button>`;
    div.append(thumb, title, row);
    div.querySelector('.deploy').onclick = () => {
      if (!activeIds.includes(v.id)) {
        if (activeIds.length >= 15) activeIds.pop();
        activeIds.push(v.id);
      }
      setActiveScene('reef');
      rebuildSwimmers();
    };
    div.querySelector('.pushEsp').onclick = async () => {
      try {
        const pk = packVfishBinary(v);
        const res = await espCall('/api/fish/custom', 'POST', {
          format: 'vfish',
          id: v.id,
          name: v.name,
          layer: String(v.layer || 0),
          vfish: pk.hex,
        });
        $('espLog').textContent = res.ok
          ? `已推送矢量鱼「${v.name}」到实体屏（${pk.strokeCount}笔 / ${pk.vertexCount}点 / ${pk.byteLength}B）`
          : `推送失败：${res.error || '未知错误'}`;
      } catch {
        $('espLog').textContent = '推送失败：请先在「ESP32 & OTA」页测试连接实体设备。';
      }
    };
    div.querySelector('.del').onclick = () => {
      savedVectors = deleteVectorFish(v.id);
      activeIds = activeIds.filter((x) => x !== v.id);
      renderSavedVectors();
      rebuildSwimmers();
    };
    box.append(div);
  });
}

$('saveDeployBtn').onclick = () => {
  const fish = drawer.exportNormalizedFish($('vecFishName').value.trim());
  if (!fish) return;
  savedVectors = saveVectorFish(fish);
  if (activeIds.length >= 15) activeIds.pop();
  activeIds.push(fish.id);
  setActiveScene('reef');
  renderSavedVectors();
  rebuildSwimmers();
};

// Live ESP32 Device Link (Real-time bidirectional sync)
const isEspOnline = () => $('espBadge').textContent.startsWith('在线');
let rosterSyncTimer = null;
function syncRosterToEspLive() {
  if (!isEspOnline()) return;
  clearTimeout(rosterSyncTimer);
  rosterSyncTimer = setTimeout(async () => {
    try {
      const tokens = [];
      for (const id of activeIds) {
        if (tokens.length >= 8) break;
        if (id.startsWith('vec_')) {
          const v = savedVectors.find((x) => x.id === id);
          if (!v) continue;
          const pk = packVfishBinary(v);
          await espCall('/api/fish/custom', 'POST', {
            format: 'vfish', id: v.id, name: v.name, layer: String(v.layer || 0), vfish: pk.hex,
          });
          tokens.push('custom:' + v.id);
        } else {
          tokens.push(id);
        }
      }
      if (tokens.length) {
        await espCall('/api/eco/roster', 'POST', { list: tokens.join(',') });
      }
    } catch {}
  }, 180);
}

async function espCall(path, method = 'GET', body = null) {
  const base = $('espHost').value.trim().replace(/\/+$/, '');
  const opt = { method, cache: 'no-store' };
  if (body) opt.body = new URLSearchParams(body);
  const res = await fetch(base + path, opt);
  return res.json();
}
$('espConnectBtn').onclick = async () => {
  try {
    const [d, cat] = await Promise.all([
      espCall('/api/status'),
      espCall('/api/eco/catalog').catch(() => null),
    ]);
    $('espBadge').textContent = `在线 (${d.ip})`;
    if (d.decor_id && DECOR_THEMES.some((t) => t.id === d.decor_id)) {
      activeDecor = d.decor_id;
      renderDecorChips();
    }
    if (typeof d.brightness === 'number') {
      brightness = clamp(d.brightness / 100, 0.15, 1.0);
      $('brightSlider').value = String(brightness);
      $('brightVal').textContent = `${Math.round(brightness * 100)}%`;
    }
    if (typeof d.glow === 'number') {
      glowBoost = clamp(d.glow, 0.5, 1.6);
      $('glowSlider').value = String(glowBoost);
      $('glowVal').textContent = `${glowBoost.toFixed(2)}×`;
    }
    if (typeof d.speed === 'number') {
      speedBoost = clamp(d.speed, 0.4, 2.0);
      $('speedSlider').value = String(speedBoost);
      $('speedVal').textContent = `${speedBoost.toFixed(2)}×`;
    }
    if (typeof d.tree_theme === 'number') {
      holidayScene.setTheme(d.tree_theme);
      document.querySelectorAll('#treeThemeChips button').forEach((x) => x.classList.toggle('on', parseInt(x.dataset.th, 10) === d.tree_theme));
    }
    if (d.scene_id === 'holiday_tree') setActiveScene('tree', false);
    else setActiveScene('reef', false);

    // Pull live device roster into Studio so both sides match immediately on connect!
    if (cat && cat.active_list) {
      const pulled = String(cat.active_list).split(',').map((s) => s.trim()).filter(Boolean)
        .map((tk) => tk.startsWith('custom:') ? tk.slice(7) : tk)
        .filter((id) => Boolean(findSpec(id)));
      if (pulled.length) {
        activeIds = pulled;
        rebuildSwimmers();
      }
    }
    applyDeviceTelemetry(d, true);
    startTelemetryPolling();
    $('espLog').textContent = `已实时双向连接 ${d.board_name} · v${d.firmware_version} · ${d.scene_name} · ${(typeof d.fps === 'number' ? d.fps.toFixed(1) : '--')} FPS（网页与实体屏已同步）`;
  } catch (e) {
    $('espBadge').textContent = '连接失败';
    $('espLog').textContent = `无法连接到 ${$('espHost').value}：请确认电脑与鱼缸在同一局域网（或热点），且浏览器允许访问局域网 HTTP。`;
  }
};
$('espInfoBtn').onclick = () => espCall('/api/info', 'POST').then(() => { $('espLog').textContent = '已触发实体屏幕显示连接信息 15 秒'; }).catch(() => {});
$('espSyncSceneBtn').onclick = async () => {
  try {
    const targetScene = activeScene === 'reef' ? 'eco_reef' : 'holiday_tree';
    await espCall('/api/scene', 'POST', { scene_id: targetScene });
    await espCall('/api/eco/tune', 'POST', { glow: glowBoost.toFixed(2), speed: speedBoost.toFixed(2) }).catch(() => {});
    if (targetScene === 'reef' || targetScene === 'eco_reef') {
      await espCall('/api/eco/decor', 'POST', { decor_id: activeDecor }).catch(() => {});
    } else {
      await espCall('/api/tree/theme', 'POST', { theme: holidayScene.themeIdx }).catch(() => {});
    }

    if (targetScene !== 'eco_reef') {
      $('espLog').textContent = '已同步圣诞树场景、主题与光晕/活力参数到实体 ESP32！';
      return;
    }

    // Merge mode: upload missing custom vector fish first, then merge Studio roster into device roster (max 8)
    const [catRes, customRes] = await Promise.all([
      espCall('/api/eco/catalog'),
      espCall('/api/fish/custom'),
    ]);
    const validBuiltin = new Set((catRes.species || []).map((s) => s.id));
    const existingCustom = new Set((customRes.items || []).map((c) => c.id));
    const existingRoster = String(catRes.active_list || '').split(',').map((s) => s.trim()).filter(Boolean);

    const studioTokens = [];
    let uploaded = 0;
    for (const id of activeIds) {
      if (id.startsWith('vec_')) {
        const v = savedVectors.find((x) => x.id === id);
        if (!v) continue;
        if (!existingCustom.has(v.id)) {
          const pk = packVfishBinary(v);
          const up = await espCall('/api/fish/custom', 'POST', {
            format: 'vfish', id: v.id, name: v.name, layer: String(v.layer || 0), vfish: pk.hex,
          });
          if (up.ok) { existingCustom.add(v.id); uploaded++; }
        }
        studioTokens.push('custom:' + v.id);
      } else if (validBuiltin.has(id)) {
        studioTokens.push(id);
      }
    }

    // Merge: keep existing device items, append new Studio items, cap at 8 (keep newest when overflowing)
    const merged = [...existingRoster];
    let addedCount = 0;
    for (const tk of studioTokens) {
      if (!merged.includes(tk)) {
        merged.push(tk);
        addedCount++;
      }
    }
    const trimmed = merged.length > 8 ? merged.slice(merged.length - 8) : merged;
    const rosterRes = await espCall('/api/eco/roster', 'POST', { list: trimmed.join(',') });
    $('espLog').textContent = rosterRes.ok
      ? `合并同步完成：上传 ${uploaded} 条手绘矢量鱼，新增 ${addedCount} 条入缸（当前实体同屏 ${trimmed.length} 条），已同步亮度 ${Math.round(brightness * 100)}%。`
      : `鱼群同步失败：${rosterRes.error || '未知错误'}`;
  } catch {
    $('espLog').textContent = '同步失败：请确认实体 ESP32 在线且已刷入支持 CORS 的新版固件。';
  }
};
$('espFeedBtn').onclick = () => espCall('/api/feed', 'POST').then(() => { $('espLog').textContent = '已遥控实体鱼缸投喂！'; }).catch(() => {});
$('espFwBtn').onclick = () => espCall('/api/holiday/firework', 'POST').then(() => { $('espLog').textContent = '已遥控实体屏幕放烟花！'; }).catch(() => {});
$('otaUploadBtn').onclick = async () => {
  const file = $('otaFile').files?.[0];
  if (!file) { $('espLog').textContent = '请先选择要无线刷入的 .bin 固件文件。'; return; }
  const base = $('espHost').value.trim().replace(/\/+$/, '');
  const fd = new FormData();
  fd.append('firmware', file, file.name);
  $('espLog').textContent = '正在通过 Wi-Fi 推送固件到实体 ESP32，请勿断电…';
  try {
    const r = await fetch(base + '/api/ota', { method: 'POST', body: fd });
    const d = await r.json();
    $('espLog').textContent = d.ok ? 'OTA 升级成功！设备正在自动重启…' : ('OTA 失败：' + (d.error || '未知错误'));
  } catch {
    $('espLog').textContent = '推送失败：请确认实体设备已刷入支持 Web OTA + CORS 的新版固件并在同一局域网。';
  }
};

// ── v0.40 S3 Hardware, Ecology & Telemetry Controls (P1/P2) ──────────────────
let ecoMode = 'observer';
let boidCount = 18;
let camPwmKhz = 20;
let camBlackFloor = 10;
let camLockFps = 0;
let wifiThermalSleep = false;
let boidsSyncTimer = null;
let telemetryTimer = null;
let wifiScanPollTimer = null;

function setChipActive(containerId, attrName, value) {
  const valStr = String(value);
  document.querySelectorAll(`#${containerId} button`).forEach((btn) => {
    btn.classList.toggle('on', btn.dataset[attrName] === valStr);
  });
}

function fmtNum(v, digits = 1, suffix = '') {
  return (typeof v === 'number' && Number.isFinite(v)) ? `${v.toFixed(digits)}${suffix}` : '--';
}

function applyDeviceTelemetry(d, syncControls = false) {
  if (!d || typeof d !== 'object') return;
  $('telFps').textContent = fmtNum(d.fps, 1, ' FPS');
  $('telP99').textContent = fmtNum(d.p99_ms, 2, ' ms');
  $('telJitter').textContent = fmtNum(d.jitter_p99_ms, 2, ' ms');
  $('telDma').textContent = (typeof d.dma_largest_free === 'number' && Number.isFinite(d.dma_largest_free))
    ? `${(d.dma_largest_free / 1024).toFixed(1)} KB`
    : '--';
  const c0 = (typeof d.core0_pct === 'number' && Number.isFinite(d.core0_pct)) ? `${Math.round(d.core0_pct)}%` : '--';
  const c1 = (typeof d.core1_pct === 'number' && Number.isFinite(d.core1_pct)) ? `${Math.round(d.core1_pct)}%` : '--';
  $('telCpu').textContent = (c0 === '--' && c1 === '--') ? '--' : `${c0} / ${c1}`;
  $('telTemp').textContent = fmtNum(d.chip_temp_c, 1, ' °C');
  $('telAlgae').textContent = (typeof d.algae === 'number' && Number.isFinite(d.algae))
    ? `${Math.round(clamp(d.algae, 0, 1) * 100)}%`
    : '--';
  const modeVal = d.eco_mode === 'keeper' || d.eco_mode === 1 ? 'keeper' : (d.eco_mode === 'observer' || d.eco_mode === 0 ? 'observer' : null);
  $('telEcoMode').textContent = modeVal ? (modeVal === 'keeper' ? '饲养员 (Keeper)' : '观赏 (Observer)') : '--';
  $('telBoids').textContent = (typeof d.boid_count === 'number' && Number.isFinite(d.boid_count)) ? `${d.boid_count} 条` : '--';
  $('telThermal').textContent = (typeof d.wifi_thermal_sleep === 'boolean')
    ? (d.wifi_thermal_sleep ? '已开启' : '关闭')
    : '--';

  if (syncControls) {
    if (modeVal) {
      ecoMode = modeVal;
      setChipActive('ecoModeChips', 'mode', ecoMode);
    }
    if (typeof d.boid_count === 'number' && Number.isFinite(d.boid_count)) {
      boidCount = Math.round(clamp(d.boid_count, 0, 20));
      $('boidsSlider').value = String(boidCount);
      $('boidsVal').textContent = `${boidCount} 条`;
    }
    if (typeof d.pwm_khz === 'number' && [5, 20, 40].includes(d.pwm_khz)) {
      camPwmKhz = d.pwm_khz;
      setChipActive('camPwmChips', 'val', camPwmKhz);
    }
    if (typeof d.black_floor === 'number' && [0, 10, 14].includes(d.black_floor)) {
      camBlackFloor = d.black_floor;
      setChipActive('camFloorChips', 'val', camBlackFloor);
    }
    if (typeof d.lock_fps === 'number' && [0, 30, 60].includes(d.lock_fps)) {
      camLockFps = d.lock_fps;
      setChipActive('camFpsChips', 'val', camLockFps);
    }
    if (typeof d.wifi_thermal_sleep === 'boolean') {
      wifiThermalSleep = d.wifi_thermal_sleep;
      $('chkWifiThermal').checked = wifiThermalSleep;
    }
  }
}

async function pollTelemetryOnce(syncControls = false) {
  if (!isEspOnline()) return;
  try {
    const d = await espCall('/api/status');
    applyDeviceTelemetry(d, syncControls);
  } catch {}
}

function stopTelemetryPolling() {
  if (telemetryTimer) {
    clearInterval(telemetryTimer);
    telemetryTimer = null;
  }
}

function startTelemetryPolling() {
  stopTelemetryPolling();
  if (!$('chkTelemetryPoll').checked || !isEspOnline()) return;
  telemetryTimer = setInterval(() => {
    if (!isEspOnline() || !$('chkTelemetryPoll').checked) {
      stopTelemetryPolling();
      return;
    }
    pollTelemetryOnce(false);
  }, 2000);
}

async function pushCameraConfig() {
  if (!isEspOnline()) {
    $('espLog').textContent = `已更新本地拍摄参数（PWM ${camPwmKhz} kHz · 纯黑门控 ${camBlackFloor} · 锁帧 ${camLockFps || '自由'}），连接设备后生效。`;
    return;
  }
  try {
    const res = await espCall('/api/camera', 'POST', {
      pwm_khz: String(camPwmKhz),
      black_floor: String(camBlackFloor),
      lock_fps: String(camLockFps),
    });
    $('espLog').textContent = res.ok !== false
      ? `已同步相机防穿帮参数：PWM ${camPwmKhz} kHz · 纯黑门控 ${camBlackFloor} · 帧率锁定 ${camLockFps || '自由'}`
      : `相机参数设置失败：${res.error || '未知错误'}`;
  } catch {
    $('espLog').textContent = '相机参数同步失败：请确认实体 ESP32 在线且已升级至 v0.40+ 固件。';
  }
}

document.querySelectorAll('#ecoModeChips button').forEach((btn) => {
  btn.onclick = async () => {
    ecoMode = btn.dataset.mode;
    setChipActive('ecoModeChips', 'mode', ecoMode);
    if (!isEspOnline()) return;
    try {
      const res = await espCall('/api/eco/mode', 'POST', { mode: ecoMode });
      $('espLog').textContent = res.ok !== false
        ? `已切换生态模式为：${ecoMode === 'keeper' ? '饲养员模式 (Keeper)' : '观赏模式 (Observer)'}`
        : `生态模式切换失败：${res.error || '未知错误'}`;
      pollTelemetryOnce(false);
    } catch {
      $('espLog').textContent = '生态模式切换失败：请确认实体 ESP32 在线。';
    }
  };
});

$('boidsSlider').oninput = (e) => {
  boidCount = parseInt(e.target.value, 10);
  $('boidsVal').textContent = `${boidCount} 条`;
  if (!isEspOnline()) return;
  clearTimeout(boidsSyncTimer);
  boidsSyncTimer = setTimeout(async () => {
    try {
      const res = await espCall('/api/eco/boids', 'POST', { count: String(boidCount) });
      if (res.ok !== false) {
        $('espLog').textContent = `已更新群游小鱼数量为 ${boidCount} 条`;
        pollTelemetryOnce(false);
      }
    } catch {}
  }, 150);
};

document.querySelectorAll('#camPwmChips button').forEach((btn) => {
  btn.onclick = () => {
    camPwmKhz = parseInt(btn.dataset.val, 10);
    setChipActive('camPwmChips', 'val', camPwmKhz);
    pushCameraConfig();
  };
});

document.querySelectorAll('#camFloorChips button').forEach((btn) => {
  btn.onclick = () => {
    camBlackFloor = parseInt(btn.dataset.val, 10);
    setChipActive('camFloorChips', 'val', camBlackFloor);
    pushCameraConfig();
  };
});

document.querySelectorAll('#camFpsChips button').forEach((btn) => {
  btn.onclick = () => {
    camLockFps = parseInt(btn.dataset.val, 10);
    setChipActive('camFpsChips', 'val', camLockFps);
    pushCameraConfig();
  };
});

$('chkWifiThermal').onchange = async (e) => {
  wifiThermalSleep = e.target.checked;
  if (!isEspOnline()) return;
  try {
    const res = await espCall('/api/wifi/thermal', 'POST', { enabled: wifiThermalSleep ? '1' : '0' });
    $('espLog').textContent = res.ok !== false
      ? (wifiThermalSleep
          ? '已开启 Wi-Fi 控温模式（同步 NTP/天气后将自动休眠，短按 GPIO0 唤醒 10 分钟）'
          : '已关闭 Wi-Fi 控温模式（保持常驻连接）')
      : `控温模式设置失败：${res.error || '未知错误'}`;
    pollTelemetryOnce(false);
  } catch {
    $('espLog').textContent = 'Wi-Fi 控温模式设置失败：请确认实体 ESP32 在线。';
  }
};

function renderWifiScanResults(networks) {
  const list = $('espWifiScanList');
  list.innerHTML = '';
  if (!Array.isArray(networks) || !networks.length) {
    list.innerHTML = '<span class="hintText">未扫描到周边 Wi-Fi 热点。</span>';
    return;
  }
  networks.forEach((n) => {
    const pill = document.createElement('span');
    pill.className = 'wifiNetPill';
    const lock = n.secure ? '🔒 ' : '';
    pill.textContent = `${lock}${n.ssid} (${n.rssi} dBm)`;
    list.append(pill);
  });
}

async function pollWifiScan(attempt = 0) {
  clearTimeout(wifiScanPollTimer);
  try {
    const res = await espCall('/api/wifi/scan', 'GET');
    if (res.status === 'scanning') {
      if (attempt < 15) {
        $('espWifiScanStatus').textContent = `Core 0 正在后台扫描周边 Wi-Fi… (${attempt + 1}/15)`;
        wifiScanPollTimer = setTimeout(() => pollWifiScan(attempt + 1), 800);
      } else {
        $('espWifiScanStatus').textContent = '扫描超时，请稍后重试。';
      }
      return;
    }
    const nets = Array.isArray(res.networks) ? res.networks : [];
    $('espWifiScanStatus').textContent = `扫描完成：发现 ${nets.length} 个热点（全程未阻塞 Core 1 渲染）。`;
    renderWifiScanResults(nets);
  } catch {
    $('espWifiScanStatus').textContent = '扫描失败：请先连接实体 ESP32 设备。';
  }
}

$('espWifiScanBtn').onclick = () => {
  $('espWifiScanStatus').textContent = '正在触发 Core 0 非阻塞异步扫描…';
  $('espWifiScanList').innerHTML = '';
  pollWifiScan(0);
};

$('chkTelemetryPoll').onchange = () => {
  if ($('chkTelemetryPoll').checked) startTelemetryPolling();
  else stopTelemetryPolling();
};
$('espTelemetryRefreshBtn').onclick = () => pollTelemetryOnce(true);

// Boot
renderDecorChips();
renderPresets();
renderSavedVectors();
rebuildSwimmers();
if (location.protocol.startsWith('http') && !/^(localhost|127\.0\.0\.1)$/i.test(location.hostname)) {
  $('espHost').value = location.origin;
  $('espConnectBtn').click();
}
requestAnimationFrame(loop);
