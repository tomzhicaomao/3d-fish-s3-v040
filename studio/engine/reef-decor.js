// 9 curated gallery-grade 3-layer depth luminous seabed, aquatic plant & coral decor themes
// Architecture: OffscreenCanvas static terrain cache + 20Hz caustics/god-rays cache + 60Hz dynamic mid/front layers.
// Aesthetic: Restrained & translucent (midground alpha 0.42~0.65, soft god rays & light caustics so fish remain the star).
import { NeonPainter, TAU } from './neon-renderer.js';

export const DECOR_THEMES = [
  { id: 'lush_grass',     name: '幽青丝带水草' },
  { id: 'staghorn_coral', name: '海扇荧光珊瑚' },
  { id: 'sakura_anemone', name: '幻樱海葵秘境' },
  { id: 'bamboo_kelp',    name: '翠影竹韵海藻' },
  { id: 'crystal_cave',   name: '冰晶蓝洞圣殿' },
  { id: 'golden_reef',    name: '鎏金日落珊瑚' },
  { id: 'biolum_garden',  name: '极光荧光菇林' },
  { id: 'abyss_rocks',    name: '丁达尔深海岩' },
  { id: 'pure_holo',      name: '纯黑极简全息' },
];

const W = 240;
const H = 240;

const SILK_KELP = [
  { x: 14, h: 76, w: 2.0, ph: 0.3, f: 0.72, back: true },
  { x: 24, h: 98, w: 2.4, ph: 1.5, f: 0.62, back: false },
  { x: 36, h: 66, w: 1.8, ph: 3.1, f: 0.80, back: false },
  { x: 50, h: 48, w: 1.5, ph: 2.2, f: 0.88, back: true },
  { x: 74, h: 36, w: 1.4, ph: 4.5, f: 0.84, back: true },
  { x: 112, h: 32, w: 1.4, ph: 1.9, f: 0.78, back: true },
  { x: 138, h: 38, w: 1.5, ph: 0.7, f: 0.74, back: true },
  { x: 184, h: 46, w: 1.6, ph: 2.8, f: 0.86, back: true },
  { x: 198, h: 74, w: 2.1, ph: 4.9, f: 0.68, back: false },
  { x: 212, h: 92, w: 2.4, ph: 3.2, f: 0.60, back: false },
  { x: 226, h: 62, w: 1.9, ph: 1.4, f: 0.76, back: true },
];

// Theme lighting & caustics presets (restrained & translucent)
const THEME_LIGHT = {
  lush_grass:     { ray: '#26d6ff', rayStr: 0.058, center: false, mist: 'rgba(14, 92, 108, 0.28)', caustic: '#6cf6ff', wave1: '#2fd8ff', wave2: '#a8fff6', yBed: 204 },
  staghorn_coral: { ray: '#7a94ff', rayStr: 0.052, center: false, mist: 'rgba(42, 30, 96, 0.28)',  caustic: '#90d8ff', wave1: '#5ec8ff', wave2: '#ffd4f0', yBed: 206 },
  sakura_anemone: { ray: '#ff8ad8', rayStr: 0.048, center: false, mist: 'rgba(78, 26, 82, 0.26)',  caustic: '#ffb8eb', wave1: '#ff7ec8', wave2: '#ffe6f7', yBed: 208 },
  bamboo_kelp:    { ray: '#52f0c8', rayStr: 0.056, center: false, mist: 'rgba(14, 82, 70, 0.26)',  caustic: '#7affdf', wave1: '#42e8be', wave2: '#c8fff0', yBed: 206 },
  crystal_cave:   { ray: '#4ce8ff', rayStr: 0.088, center: true,  mist: 'rgba(16, 62, 120, 0.30)', caustic: '#8ef5ff', wave1: '#4ce8ff', wave2: '#e2fbff', yBed: 208 },
  golden_reef:    { ray: '#ffbe6b', rayStr: 0.072, center: false, mist: 'rgba(108, 56, 22, 0.26)', caustic: '#ffd98a', wave1: '#ffb35c', wave2: '#fff0c2', yBed: 206 },
  biolum_garden:  { ray: '#845ef7', rayStr: 0.056, center: false, mist: 'rgba(38, 22, 92, 0.30)',  caustic: '#78f5ff', wave1: '#62e0ff', wave2: '#d8b4ff', yBed: 208 },
  abyss_rocks:    { ray: '#3ee8ff', rayStr: 0.082, center: true,  mist: 'rgba(10, 48, 82, 0.30)',  caustic: '#6ae8ff', wave1: '#3ad4ff', wave2: '#b8f4ff', yBed: 204 },
};

// OffscreenCanvas cache with automatic fallback to regular <canvas>
function createSurface() {
  if (typeof OffscreenCanvas !== 'undefined') {
    return new OffscreenCanvas(W, H);
  }
  const c = document.createElement('canvas');
  c.width = W;
  c.height = H;
  return c;
}

let staticCache = null;
let staticCacheKey = '';
let lightCache = null;
let lastLightTime = -1;
let lastLightKey = '';

function drawSeabedMist(ctx, colorHex) {
  ctx.save();
  ctx.globalCompositeOperation = 'lighten';
  const g = ctx.createLinearGradient(0, 166, 0, H);
  g.addColorStop(0, 'rgba(0,0,0,0)');
  g.addColorStop(1, colorHex);
  ctx.globalAlpha = 0.72;
  ctx.fillStyle = g;
  ctx.fillRect(0, 166, W, H - 166);
  ctx.restore();
}

function drawRidge(painter, pts, c1, c2, alpha = 0.30, fillAlpha = 0.16, width = 0.85) {
  painter.drawStroke(pts, {
    color: c1, color2: c2, width, alpha, glow: 4, fill: true, fillAlpha, closed: true,
  });
}

function drawDriftwood(painter, c1, c2, alpha = 0.48) {
  const trunk = [
    { x: 18, y: 236 }, { x: 46, y: 218 }, { x: 78, y: 206 }, { x: 108, y: 196 }, { x: 126, y: 184 },
  ];
  const branchA = [{ x: 64, y: 212 }, { x: 84, y: 192 }, { x: 96, y: 174 }];
  const branchB = [{ x: 88, y: 202 }, { x: 112, y: 206 }, { x: 138, y: 216 }];
  painter.drawStroke(trunk, { color: c1, color2: c2, width: 2.2, alpha, glow: 4 });
  painter.drawStroke(branchA, { color: c1, color2: c2, width: 1.3, alpha: alpha * 0.85, glow: 3 });
  painter.drawStroke(branchB, { color: c1, color2: c2, width: 1.1, alpha: alpha * 0.78, glow: 3 });
}

function drawStaghorn(painter, bx, by, scale, c1, c2, alpha = 0.50) {
  const s = scale;
  const branches = [
    [{ x: bx, y: by }, { x: bx - 4 * s, y: by - 16 * s }, { x: bx - 14 * s, y: by - 30 * s }],
    [{ x: bx - 4 * s, y: by - 16 * s }, { x: bx - 2 * s, y: by - 32 * s }, { x: bx - 6 * s, y: by - 42 * s }],
    [{ x: bx, y: by }, { x: bx + 6 * s, y: by - 18 * s }, { x: bx + 16 * s, y: by - 32 * s }],
    [{ x: bx + 6 * s, y: by - 18 * s }, { x: bx + 8 * s, y: by - 34 * s }, { x: bx + 12 * s, y: by - 40 * s }],
  ];
  for (const pts of branches) {
    painter.drawStroke(pts, { color: c1, color2: c2, width: 1.35, alpha, glow: 4 });
  }
}

function drawTableCoral(painter, cx, cy, rx, ry, color1, color2, alpha = 0.52) {
  painter.drawStroke([{ x: cx, y: cy + 16 }, { x: cx, y: cy + 2 }], { color: color1, width: 1.6, alpha: alpha * 0.9, glow: 4 });
  for (let tier = 0; tier < 2; tier++) {
    const tr = rx * (1 - tier * 0.30);
    const ty = cy - tier * 6;
    const disc = [];
    for (let i = 0; i <= 20; i++) {
      const a = (TAU * i) / 20;
      disc.push({ x: cx + Math.cos(a) * tr, y: ty + Math.sin(a) * (ry * (1 - tier * 0.18)) });
    }
    painter.drawStroke(disc, {
      color: color1, color2, width: 0.9, alpha: alpha - tier * 0.08, glow: 4, fill: true, fillAlpha: 0.18, closed: true,
    });
  }
}

function drawCrystal(painter, bx, by, w, h, tilt, c1, c2, alpha = 0.52) {
  const tx = bx + tilt, ty = by - h;
  const poly = [
    { x: bx - w * 0.5, y: by },
    { x: bx - w * 0.42 + tilt * 0.65, y: by - h * 0.72 },
    { x: tx, y: ty },
    { x: bx + w * 0.42 + tilt * 0.65, y: by - h * 0.72 },
    { x: bx + w * 0.5, y: by },
  ];
  painter.drawStroke(poly, { color: c1, color2: c2, width: 0.92, alpha, glow: 5, fill: true, fillAlpha: 0.20, closed: true });
  painter.drawStroke([{ x: bx, y: by }, { x: tx, y: ty }], { color: c2, width: 0.6, alpha: alpha * 0.78, glow: 3 });
}

function drawShell(painter, cx, cy, r, c1, c2, alpha = 0.46) {
  const fan = [{ x: cx, y: cy + r * 0.35 }];
  for (let i = 0; i <= 8; i++) {
    const a = Math.PI + (Math.PI * i) / 8;
    fan.push({ x: cx + Math.cos(a) * r, y: cy + Math.sin(a) * r * 0.75 });
  }
  painter.drawStroke(fan, { color: c1, color2: c2, width: 0.8, alpha, glow: 3, fill: true, fillAlpha: 0.16, closed: true });
}

function drawTaihuRock(painter, cx, cy, w, h, c1, c2, alpha = 0.48) {
  const poly = [
    { x: cx - w * 0.45, y: cy },
    { x: cx - w * 0.52, y: cy - h * 0.42 },
    { x: cx - w * 0.22, y: cy - h * 0.92 },
    { x: cx + w * 0.18, y: cy - h },
    { x: cx + w * 0.48, y: cy - h * 0.55 },
    { x: cx + w * 0.40, y: cy },
  ];
  painter.drawStroke(poly, { color: c1, color2: c2, width: 0.9, alpha, glow: 4, fill: true, fillAlpha: 0.18, closed: true });
  // Zen aperture hole
  const hole = [];
  for (let i = 0; i <= 10; i++) {
    const a = (TAU * i) / 10;
    hole.push({ x: cx + Math.cos(a) * (w * 0.13), y: cy - h * 0.48 + Math.sin(a) * (h * 0.14) });
  }
  painter.drawStroke(hole, { color: c2, width: 0.65, alpha: alpha * 0.65, glow: 2, closed: true });
}

function buildStaticLayer(decorId) {
  if (!staticCache) staticCache = createSurface();
  const ctx = staticCache.getContext('2d');
  ctx.globalCompositeOperation = 'source-over';
  ctx.fillStyle = '#000000';
  ctx.fillRect(0, 0, W, H);

  if (decorId === 'pure_holo') return;

  const light = THEME_LIGHT[decorId] || THEME_LIGHT.lush_grass;
  drawSeabedMist(ctx, light.mist);
  const painter = new NeonPainter(ctx, 1.0);

  if (decorId === 'lush_grass') {
    // Far mountain silhouette + moss rock slope + driftwood
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 184 }, { x: 46, y: 168 }, { x: 102, y: 182 },
      { x: 160, y: 164 }, { x: 212, y: 178 }, { x: 240, y: 170 }, { x: 240, y: 240 },
    ], '#093844', '#1e8a8d', 0.28, 0.16);
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 210 }, { x: 58, y: 198 }, { x: 122, y: 212 },
      { x: 184, y: 202 }, { x: 240, y: 214 }, { x: 240, y: 240 },
    ], '#0f5c63', '#42d4c8', 0.48, 0.18);
    drawDriftwood(painter, '#1a7570', '#5cf2d8', 0.46);
  } else if (decorId === 'staghorn_coral') {
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 186 }, { x: 54, y: 172 }, { x: 118, y: 184 },
      { x: 182, y: 168 }, { x: 240, y: 182 }, { x: 240, y: 240 },
    ], '#221b54', '#5c6bff', 0.28, 0.16);
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 214 }, { x: 48, y: 204 }, { x: 114, y: 212 },
      { x: 176, y: 202 }, { x: 240, y: 212 }, { x: 240, y: 240 },
    ], '#3b2b7a', '#8c7bff', 0.46, 0.18);
    drawStaghorn(painter, 68, 212, 0.85, '#ff5c93', '#ffd2b8', 0.48);
    drawStaghorn(painter, 174, 210, 0.78, '#7c6bff', '#8ef5ff', 0.46);
    drawTableCoral(painter, 120, 208, 27, 6, '#38c8ff', '#b2fff5', 0.54);
  } else if (decorId === 'sakura_anemone') {
    // Pink-violet reef arch + layered seabed + shells
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 176 }, { x: 34, y: 158 }, { x: 74, y: 178 },
      { x: 120, y: 188 }, { x: 166, y: 176 }, { x: 206, y: 156 }, { x: 240, y: 174 }, { x: 240, y: 240 },
    ], '#40184a', '#a65cd6', 0.28, 0.16);
    // Subtle arch outline
    const arch = [];
    for (let i = 0; i <= 18; i++) {
      const a = Math.PI + (Math.PI * i) / 18;
      arch.push({ x: 120 + Math.cos(a) * 68, y: 222 + Math.sin(a) * 44 });
    }
    painter.drawStroke(arch, { color: '#9c4ec2', color2: '#ff9ce6', width: 1.4, alpha: 0.36, glow: 5 });
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 214 }, { x: 64, y: 206 }, { x: 124, y: 214 },
      { x: 186, y: 206 }, { x: 240, y: 216 }, { x: 240, y: 240 },
    ], '#622668', '#ff8ad8', 0.46, 0.18);
    drawShell(painter, 126, 226, 8, '#ff9cd6', '#fff0fa', 0.48);
  } else if (decorId === 'bamboo_kelp') {
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 188 }, { x: 60, y: 174 }, { x: 120, y: 186 },
      { x: 180, y: 172 }, { x: 240, y: 184 }, { x: 240, y: 240 },
    ], '#0b423a', '#26a890', 0.28, 0.15);
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 214 }, { x: 70, y: 206 }, { x: 148, y: 212 },
      { x: 210, y: 204 }, { x: 240, y: 214 }, { x: 240, y: 240 },
    ], '#106256', '#52e8c8', 0.46, 0.18);
    drawTaihuRock(painter, 96, 224, 34, 34, '#147a6c', '#82ffe2', 0.48);
    drawTaihuRock(painter, 146, 226, 24, 22, '#147a6c', '#6ef5d6', 0.42);
  } else if (decorId === 'crystal_cave') {
    // Side cave walls framing a central blue-hole sanctuary
    drawRidge(painter, [
      { x: 0, y: 0 }, { x: 28, y: 0 }, { x: 16, y: 68 }, { x: 26, y: 142 },
      { x: 52, y: 204 }, { x: 82, y: 240 }, { x: 0, y: 240 },
    ], '#0c305e', '#2c82c9', 0.34, 0.18);
    drawRidge(painter, [
      { x: 240, y: 0 }, { x: 212, y: 0 }, { x: 224, y: 74 }, { x: 214, y: 146 },
      { x: 188, y: 204 }, { x: 158, y: 240 }, { x: 240, y: 240 },
    ], '#0c305e', '#2c82c9', 0.34, 0.18);
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 64, y: 214 }, { x: 120, y: 222 }, { x: 176, y: 214 }, { x: 240, y: 240 },
    ], '#134c88', '#52d6ff', 0.46, 0.18);
    drawCrystal(painter, 24, 236, 16, 58, 7, '#1c7ed6', '#9cf4ff', 0.56);
    drawCrystal(painter, 42, 236, 12, 38, 12, '#3b5bdb', '#74e8ff', 0.48);
    drawCrystal(painter, 58, 236, 9, 24, 9, '#22b8cf', '#d0f8ff', 0.44);
    drawCrystal(painter, 216, 236, 17, 62, -7, '#1c7ed6', '#9cf4ff', 0.56);
    drawCrystal(painter, 198, 236, 12, 40, -12, '#5c7cfa', '#8ef2ff', 0.48);
    drawCrystal(painter, 182, 236, 9, 25, -8, '#22b8cf', '#d0f8ff', 0.44);
  } else if (decorId === 'golden_reef') {
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 186 }, { x: 56, y: 174 }, { x: 122, y: 186 },
      { x: 184, y: 172 }, { x: 240, y: 184 }, { x: 240, y: 240 },
    ], '#5c2d12', '#c97834', 0.28, 0.16);
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 212 }, { x: 64, y: 202 }, { x: 126, y: 212 },
      { x: 188, y: 202 }, { x: 240, y: 212 }, { x: 240, y: 240 },
    ], '#85461b', '#f2a654', 0.48, 0.18);
    drawDriftwood(painter, '#9c5222', '#ffcf7a', 0.44);
    drawTableCoral(painter, 124, 210, 28, 6, '#f2994a', '#fff0b8', 0.54);
  } else if (decorId === 'biolum_garden') {
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 188 }, { x: 52, y: 174 }, { x: 116, y: 186 },
      { x: 178, y: 172 }, { x: 240, y: 186 }, { x: 240, y: 240 },
    ], '#201552', '#6445b8', 0.28, 0.16);
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 214 }, { x: 60, y: 204 }, { x: 120, y: 212 },
      { x: 184, y: 204 }, { x: 240, y: 214 }, { x: 240, y: 240 },
    ], '#283270', '#48d6c2', 0.46, 0.18);
    // Faint mycelium veins across moss bed
    painter.drawStroke([{ x: 28, y: 230 }, { x: 62, y: 222 }, { x: 116, y: 228 }, { x: 180, y: 222 }, { x: 210, y: 230 }], {
      color: '#3bc9db', color2: '#da77f2', width: 0.75, alpha: 0.36, glow: 3,
    });
  } else if (decorId === 'abyss_rocks') {
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 196 }, { x: 42, y: 178 }, { x: 96, y: 200 },
      { x: 152, y: 186 }, { x: 204, y: 174 }, { x: 240, y: 190 }, { x: 240, y: 240 },
    ], '#103f63', '#35a6c9', 0.32, 0.16);
    // Sunken ruin broken pillars
    drawRidge(painter, [
      { x: 42, y: 228 }, { x: 44, y: 172 }, { x: 56, y: 166 }, { x: 58, y: 228 },
    ], '#16557d', '#5fd8ff', 0.46, 0.16);
    drawRidge(painter, [
      { x: 182, y: 228 }, { x: 184, y: 182 }, { x: 196, y: 178 }, { x: 198, y: 228 },
    ], '#16557d', '#5fd8ff', 0.42, 0.15);
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 26, y: 214 }, { x: 74, y: 220 },
      { x: 130, y: 210 }, { x: 188, y: 218 }, { x: 240, y: 208 }, { x: 240, y: 240 },
    ], '#19668f', '#68e8ff', 0.50, 0.18);
  }
}

// 20Hz cached god rays + subtle seabed caustics
function updateLightLayer(decorId, time) {
  if (!lightCache) lightCache = createSurface();
  const ctx = lightCache.getContext('2d');
  ctx.clearRect(0, 0, W, H);
  const cfg = THEME_LIGHT[decorId];
  if (!cfg) return;

  ctx.save();
  ctx.globalCompositeOperation = 'lighten';

  // Soft Tyndall god rays
  const rays = cfg.center
    ? [{ x: 96, w: 34, tilt: -14, ph: 0.3 }, { x: 120, w: 48, tilt: 0, ph: 1.5 }, { x: 144, w: 34, tilt: 14, ph: 2.8 }]
    : [{ x: 52, w: 36, tilt: 28, ph: 0.4 }, { x: 122, w: 46, tilt: 34, ph: 1.9 }, { x: 186, w: 32, tilt: 24, ph: 3.5 }];
  for (const r of rays) {
    const drift = Math.sin(time * 0.45 + r.ph) * 7;
    const pulse = cfg.rayStr * (0.74 + 0.26 * Math.sin(time * 0.72 + r.ph));
    const grad = ctx.createLinearGradient(r.x + drift, 0, r.x + drift + r.tilt, 218);
    grad.addColorStop(0, cfg.ray);
    grad.addColorStop(1, 'rgba(0,0,0,0)');
    ctx.globalAlpha = pulse;
    ctx.fillStyle = grad;
    ctx.beginPath();
    ctx.moveTo(r.x - r.w * 0.36 + drift, 0);
    ctx.lineTo(r.x + r.w * 0.36 + drift, 0);
    ctx.lineTo(r.x + r.w * 0.82 + drift + r.tilt, 222);
    ctx.lineTo(r.x - r.w * 0.22 + drift + r.tilt, 222);
    ctx.closePath();
    ctx.fill();
  }

  // Light dynamic seabed caustics (restrained alpha 0.08~0.16)
  ctx.strokeStyle = cfg.caustic;
  ctx.lineWidth = 0.75;
  for (let i = 0; i < 12; i++) {
    const cx = 18 + ((i * 19 + Math.sin(time * 1.1 + i * 0.9) * 7 + W) % (W - 36));
    const cy = cfg.yBed + (i % 3) * 9 + Math.cos(time * 1.4 + i) * 1.8;
    const rx = 9 + Math.sin(time * 1.7 + i * 1.3) * 3.5;
    const ry = 2.0 + Math.cos(time * 1.5 + i) * 0.6;
    ctx.globalAlpha = 0.08 + 0.07 * (0.5 + 0.5 * Math.sin(time * 2.1 + i * 1.2));
    ctx.beginPath();
    ctx.ellipse(cx, cy, Math.max(2, rx), Math.max(0.8, ry), 0, 0, TAU);
    ctx.stroke();
  }
  ctx.restore();
}

function drawSurfaceRipple(painter, time, c1, c2) {
  const pts = [];
  for (let x = 0; x <= W; x += 12) {
    const y = 13 + Math.sin(time * 1.8 + x * 0.055) * 1.8 + Math.cos(time * 1.15 - x * 0.085) * 0.9;
    pts.push({ x, y });
  }
  painter.drawStroke(pts, { color: c1, color2: c2, width: 0.75, alpha: 0.36, glow: 3 });
}

function drawSilkBlade(painter, b, time, cx, rootColor, tipColor, alphaBoost = 1.0) {
  const rootY = 234;
  const steps = 14;
  const center = [], left = [], right = [];
  for (let k = 0; k <= steps; k++) {
    const u = k / steps;
    const w1 = Math.sin(time * b.f * 1.35 - u * 2.5 + b.ph);
    const w2 = Math.sin(time * b.f * 2.15 - u * 4.3 + b.ph * 1.4);
    const sway = (b.back ? 7.0 : 11.0) * u * u * (0.74 * w1 + 0.26 * w2) + cx * u * u * 10;
    center.push({ x: b.x + sway, y: rootY - b.h * u });
  }
  for (let k = 0; k <= steps; k++) {
    const u = k / steps;
    const a = center[Math.max(0, k - 1)], c = center[Math.min(steps, k + 1)];
    const dx = c.x - a.x, dy = c.y - a.y;
    const len = Math.max(0.001, Math.hypot(dx, dy));
    const width = Math.sin(Math.pow(u, 0.7) * Math.PI) * b.w;
    left.push({ x: center[k].x - (dy / len) * width, y: center[k].y + (dx / len) * width });
    right.push({ x: center[k].x + (dy / len) * width, y: center[k].y - (dx / len) * width });
  }
  painter.drawStroke([...left, ...right.reverse()], {
    color: rootColor,
    color2: tipColor,
    width: b.back ? 0.65 : 0.85,
    alpha: (b.back ? 0.24 : 0.48) * alphaBoost,
    glow: 3,
    fill: true,
    fillAlpha: b.back ? 0.09 : 0.16,
    closed: true,
  });
}

function drawZenStem(painter, x, h, time, cx, ph, c1, c2, back) {
  const rootY = 234;
  const pts = [];
  const steps = 12;
  for (let k = 0; k <= steps; k++) {
    const u = k / steps;
    const sway = (Math.sin(time * 1.05 - u * 2.1 + ph) * 8.0 + cx * 8) * u * u;
    pts.push({ x: x + sway, y: rootY - h * u });
  }
  const alpha = back ? 0.24 : 0.48;
  painter.drawStroke(pts, { color: c1, color2: c2, width: back ? 0.7 : 0.9, alpha, glow: 3 });
  for (let k = 4; k <= steps - 1; k += 2) {
    const p = pts[k];
    const side = (k % 4 === 0) ? 1 : -1;
    const flutter = Math.sin(time * 2.1 + ph + k) * 2.0;
    const leaf = [
      p,
      { x: p.x + side * 7, y: p.y - 4 + flutter * 0.5 },
      { x: p.x + side * 14, y: p.y - 7 + flutter },
      { x: p.x + side * 6, y: p.y - 1 + flutter * 0.4 },
    ];
    painter.drawStroke(leaf, {
      color: c2, width: 0.68, alpha: alpha * 0.92, glow: 3, fill: true, fillAlpha: alpha * 0.34, closed: true,
    });
  }
}

function drawSeaFan(painter, cx, cy, size, color1, color2, time, seed) {
  const sway = Math.sin(time * 0.9 + seed) * 3.8;
  for (let i = -3; i <= 3; i++) {
    const spread = i * 0.24;
    const pts = [];
    for (let k = 0; k <= 10; k++) {
      const u = k / 10;
      const a = -Math.PI / 2 + spread * (0.5 + u * 0.8);
      const r = u * size * (1 - Math.abs(i) * 0.07);
      const wave = Math.sin(u * Math.PI) * sway * u;
      pts.push({ x: cx + Math.cos(a) * r + wave, y: cy + Math.sin(a) * r });
    }
    painter.drawStroke(pts, {
      color: color1, color2, width: 0.82 - Math.abs(i) * 0.05, alpha: 0.48, glow: 4,
    });
  }
  for (const frac of [0.45, 0.72, 0.94]) {
    const arc = [];
    for (let j = 0; j <= 14; j++) {
      const u = (j / 14) * 2 - 1;
      const a = -Math.PI / 2 + u * 0.88;
      const r = size * frac * (1 - u * u * 0.16);
      arc.push({ x: cx + Math.cos(a) * r + sway * frac, y: cy + Math.sin(a) * r });
    }
    painter.drawStroke(arc, { color: color2, width: 0.58, alpha: 0.32, glow: 3 });
  }
}

function drawSilkAnemone(painter, cx, cy, count, len, color1, color2, time, seed) {
  for (let i = 0; i < count; i++) {
    const u = count > 1 ? (i / (count - 1)) * 2 - 1 : 0;
    const pts = [];
    for (let k = 0; k <= 10; k++) {
      const t = k / 10;
      const a = -Math.PI / 2 + u * 0.95 * (0.65 + 0.35 * t);
      const wave = Math.sin(time * 1.75 - t * 2.7 + i * 0.8 + seed) * (t * t * 6.5);
      const r = t * len * (0.78 + 0.25 * Math.cos(u * 1.5));
      pts.push({ x: cx + u * 6 + Math.cos(a) * r + wave, y: cy + Math.sin(a) * r });
    }
    painter.drawStroke(pts, { color: color1, color2, width: 0.86, alpha: 0.46, glow: 4 });
    const tip = pts[pts.length - 1];
    painter.drawGlowDot(tip.x, tip.y, 0.76, color2, 0.48);
  }
}

function drawGlowMushroom(painter, cx, cy, stemH, capW, c1, c2, time, ph) {
  const sway = Math.sin(time * 1.1 + ph) * 2.5;
  const topX = cx + sway, topY = cy - stemH;
  painter.drawStroke([{ x: cx, y: cy }, { x: cx + sway * 0.4, y: cy - stemH * 0.5 }, { x: topX, y: topY }], {
    color: c1, width: 1.05, alpha: 0.44, glow: 4,
  });
  const pulse = 0.86 + 0.14 * Math.sin(time * 2.2 + ph);
  const cap = [];
  for (let i = 0; i <= 14; i++) {
    const a = Math.PI + (Math.PI * i) / 14;
    cap.push({ x: topX + Math.cos(a) * capW * pulse, y: topY + Math.sin(a) * (capW * 0.55) });
  }
  painter.drawStroke(cap, {
    color: c1, color2: c2, width: 0.92, alpha: 0.54 * pulse, glow: 5, fill: true, fillAlpha: 0.20 * pulse, closed: true,
  });
  painter.drawGlowDot(topX, topY - capW * 0.22, 0.9 * pulse, c2, 0.48 * pulse);
}

function drawFloatingSpores(painter, count, time, c1, c2, yMin = 56, yMax = 216) {
  for (let i = 0; i < count; i++) {
    const px = 16 + ((i * 23 + Math.sin(time * 0.45 + i * 1.3) * 16 + W) % (W - 32));
    const py = yMax - ((time * (4.5 + (i % 3) * 1.8) + i * 29) % (yMax - yMin));
    const a = 0.24 + 0.26 * Math.sin(time * 2.2 + i);
    painter.drawGlowDot(px, py, 0.65, i % 2 ? c1 : c2, a);
  }
}

function drawHydroVentBubbles(painter, x, time, seed) {
  for (let i = 0; i < 5; i++) {
    const u = ((time * 0.34 + i * 0.2 + seed) % 1);
    const bx = x + Math.sin(time * 3.0 + i * 1.7 + seed) * (2.5 + u * 5);
    const by = 224 - u * 120;
    const a = (1 - u) * 0.45;
    painter.drawGlowDot(bx, by, 0.75 + u * 0.4, '#8ef5ff', a);
  }
}

/**
 * Layer 1 + Layer 2 (Back & Midground): drawn BEFORE swimmers.
 */
export function renderReefDecorBack(painter, decorId, time, world) {
  const ctx = painter.ctx;
  if (decorId === 'pure_holo') {
    ctx.fillStyle = '#000000';
    ctx.fillRect(0, 0, W, H);
    return;
  }

  // 1. Blit cached static terrain & hardscape
  if (staticCacheKey !== decorId || !staticCache) {
    buildStaticLayer(decorId);
    staticCacheKey = decorId;
  }
  ctx.save();
  ctx.globalCompositeOperation = 'source-over';
  ctx.drawImage(staticCache, 0, 0);

  // 2. Blit 20Hz cached god rays & seabed caustics
  if (lastLightKey !== decorId || Math.abs(time - lastLightTime) >= 0.05 || !lightCache) {
    updateLightLayer(decorId, time);
    lastLightTime = time;
    lastLightKey = decorId;
  }
  ctx.globalCompositeOperation = 'lighten';
  ctx.drawImage(lightCache, 0, 0);
  ctx.restore();

  // 3. 60Hz dynamic surface wave + midground swaying soft elements
  const light = THEME_LIGHT[decorId] || THEME_LIGHT.lush_grass;
  drawSurfaceRipple(painter, time, light.wave1, light.wave2);

  if (decorId === 'lush_grass') {
    for (const b of SILK_KELP) drawSilkBlade(painter, b, time, world.cx, '#0d7a78', '#52f0df');
    drawFloatingSpores(painter, 8, time, '#78f5ff', '#9cffd8', 84, 218);
  } else if (decorId === 'staghorn_coral') {
    drawSeaFan(painter, 36, 226, 46, '#ff5c93', '#ffc299', time, 0.4);
    drawSeaFan(painter, 202, 226, 42, '#9d6bff', '#70f2ff', time, 2.3);
    drawSilkAnemone(painter, 82, 228, 7, 22, '#ff8e72', '#ffe5a8', time, 1.4);
    drawSilkAnemone(painter, 158, 228, 7, 20, '#36d6d6', '#b8fff5', time, 3.1);
    drawFloatingSpores(painter, 8, time, '#90e8ff', '#ffc8ea', 82, 218);
  } else if (decorId === 'sakura_anemone') {
    drawSilkAnemone(painter, 38, 228, 10, 38, '#ff5eb8', '#ffd6f5', time, 0.2);
    drawSilkAnemone(painter, 96, 230, 8, 25, '#a66bff', '#d9f4ff', time, 1.8);
    drawSilkAnemone(painter, 156, 230, 8, 26, '#ff78a8', '#ffe4c4', time, 3.3);
    drawSilkAnemone(painter, 204, 228, 10, 36, '#d66bff', '#9cf5ff', time, 4.7);
    drawFloatingSpores(painter, 12, time, '#ffa8e6', '#ffe0b8', 96, 220);
  } else if (decorId === 'bamboo_kelp') {
    drawZenStem(painter, 18, 108, time, world.cx, 0.4, '#117565', '#6ef5d6', true);
    drawZenStem(painter, 34, 88, time, world.cx, 1.6, '#18967e', '#9cffdf', false);
    drawZenStem(painter, 54, 62, time, world.cx, 2.9, '#117565', '#6ef5d6', true);
    drawZenStem(painter, 186, 66, time, world.cx, 0.9, '#117565', '#6ef5d6', true);
    drawZenStem(painter, 206, 94, time, world.cx, 2.2, '#18967e', '#9cffdf', false);
    drawZenStem(painter, 224, 112, time, world.cx, 3.8, '#117565', '#6ef5d6', true);
    drawFloatingSpores(painter, 9, time, '#8cffe0', '#d8fff4', 70, 216);
  } else if (decorId === 'crystal_cave') {
    drawFloatingSpores(painter, 14, time, '#8ef5ff', '#ffffff', 36, 214);
  } else if (decorId === 'golden_reef') {
    drawSeaFan(painter, 40, 228, 48, '#e87a3e', '#ffe49c', time, 0.5);
    drawSeaFan(painter, 200, 228, 46, '#d95f76', '#ffd285', time, 2.2);
    for (const b of [SILK_KELP[0], SILK_KELP[2], SILK_KELP[8], SILK_KELP[10]]) {
      drawSilkBlade(painter, b, time, world.cx, '#a85d28', '#ffdb8a');
    }
    drawFloatingSpores(painter, 10, time, '#ffe28a', '#ffb88c', 70, 218);
  } else if (decorId === 'biolum_garden') {
    drawGlowMushroom(painter, 32, 230, 32, 16, '#3bc9db', '#b8faff', time, 0.3);
    drawGlowMushroom(painter, 58, 232, 20, 11, '#9775fa', '#e5dbff', time, 1.5);
    drawGlowMushroom(painter, 118, 232, 24, 14, '#20c997', '#c3fae8', time, 2.8);
    drawGlowMushroom(painter, 182, 232, 22, 12, '#da77f2', '#f8d8ff', time, 3.9);
    drawGlowMushroom(painter, 208, 230, 36, 17, '#38d9a9', '#b8faff', time, 5.1);
    drawFloatingSpores(painter, 14, time, '#78f5ff', '#e0aaff', 55, 220);
  } else if (decorId === 'abyss_rocks') {
    drawHydroVentBubbles(painter, 78, time, 0.2);
    drawHydroVentBubbles(painter, 162, time, 1.7);
    drawFloatingSpores(painter, 12, time, '#7af5ff', '#a8d8ff', 36, 205);
  }
}

function drawFrontTuft(painter, x, h, time, cx, ph, c1, c2, alpha = 0.58) {
  const sway = (Math.sin(time * 1.45 + ph) * 3.2 + cx * 3.5);
  const pts = [
    { x, y: 240 },
    { x: x + sway * 0.45, y: 240 - h * 0.55 },
    { x: x + sway, y: 240 - h },
  ];
  painter.drawStroke(pts, { color: c1, color2: c2, width: 1.05, alpha, glow: 3 });
}

function drawPebble(painter, cx, cy, rx, ry, c1, c2, alpha = 0.52) {
  const pts = [];
  for (let i = 0; i <= 10; i++) {
    const a = (TAU * i) / 10;
    pts.push({ x: cx + Math.cos(a) * rx, y: cy + Math.sin(a) * ry });
  }
  painter.drawStroke(pts, { color: c1, color2: c2, width: 0.75, alpha, glow: 2, fill: true, fillAlpha: 0.18, closed: true });
}

/**
 * Layer 3 (Foreground occlusion): drawn AFTER swimmers.
 * Restrained low-profile bottom tufts, pebbles & small corner silhouettes for subtle 3D parallax.
 */
export function renderReefDecorFront(painter, decorId, time, world) {
  if (decorId === 'pure_holo') return;
  const cx = world.cx || 0;

  if (decorId === 'lush_grass') {
    for (const [x, h, ph] of [[10, 22, 0.2], [20, 16, 1.1], [62, 14, 2.4], [176, 15, 3.1], [218, 19, 4.0], [230, 24, 5.2]]) {
      drawFrontTuft(painter, x, h, time, cx, ph, '#16968e', '#7effea', 0.56);
    }
    drawPebble(painter, 44, 236, 7, 3, '#10626b', '#4ce8e0', 0.48);
    drawPebble(painter, 194, 236, 8, 3.2, '#10626b', '#4ce8e0', 0.48);
  } else if (decorId === 'staghorn_coral') {
    drawPebble(painter, 24, 236, 8, 3.5, '#6e42a8', '#ff9cd6', 0.50);
    drawPebble(painter, 214, 236, 9, 3.5, '#4258b8', '#8ef5ff', 0.50);
    drawFrontTuft(painter, 14, 18, time, cx, 0.7, '#ff6ca2', '#ffd6b8', 0.52);
    drawFrontTuft(painter, 226, 19, time, cx, 2.6, '#7a6bff', '#8ef5ff', 0.52);
  } else if (decorId === 'sakura_anemone') {
    drawShell(painter, 28, 236, 6.5, '#ff8ad8', '#ffe8f8', 0.52);
    drawShell(painter, 212, 236, 6, '#b882ff', '#e4f6ff', 0.50);
    drawFrontTuft(painter, 14, 16, time, cx, 0.5, '#ff6ec4', '#ffd8f5', 0.50);
    drawFrontTuft(painter, 226, 17, time, cx, 3.2, '#c87aff', '#b8f2ff', 0.50);
  } else if (decorId === 'bamboo_kelp') {
    for (const [x, h, ph] of [[12, 26, 0.4], [24, 18, 1.9], [216, 20, 2.8], [228, 27, 4.3]]) {
      drawFrontTuft(painter, x, h, time, cx, ph, '#18967e', '#9cffdf', 0.58);
    }
    drawPebble(painter, 54, 236, 7, 2.8, '#126b5c', '#6ef5d6', 0.46);
  } else if (decorId === 'crystal_cave') {
    drawCrystal(painter, 12, 240, 8, 18, 4, '#22b8cf', '#d0f8ff', 0.54);
    drawCrystal(painter, 228, 240, 8, 20, -4, '#22b8cf', '#d0f8ff', 0.54);
  } else if (decorId === 'golden_reef') {
    drawFrontTuft(painter, 16, 20, time, cx, 0.8, '#cc7230', '#ffe29c', 0.54);
    drawFrontTuft(painter, 224, 21, time, cx, 2.9, '#cc5a6a', '#ffd285', 0.54);
    drawPebble(painter, 82, 236, 8, 3, '#9c5222', '#ffd285', 0.48);
  } else if (decorId === 'biolum_garden') {
    drawFrontTuft(painter, 16, 16, time, cx, 0.6, '#38d9a9', '#b8faff', 0.54);
    drawFrontTuft(painter, 224, 17, time, cx, 2.4, '#b197fc', '#f8d8ff', 0.54);
    painter.drawGlowDot(44, 234, 1.1, '#78f5ff', 0.42);
    painter.drawGlowDot(196, 234, 1.1, '#e0aaff', 0.42);
  } else if (decorId === 'abyss_rocks') {
    drawPebble(painter, 26, 236, 10, 4, '#14557a', '#68e8ff', 0.52);
    drawPebble(painter, 214, 236, 10, 4, '#14557a', '#68e8ff', 0.52);
  }
}

// Backward-compatible combined helper
export function renderReefDecor(painter, decorId, time, world) {
  renderReefDecorBack(painter, decorId, time, world);
  renderReefDecorFront(painter, decorId, time, world);
}
