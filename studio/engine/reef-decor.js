// 9 curated gallery-grade luminous seabed, aquatic plant & coral decor themes
// Harmonious restrained palettes (35-45% luminance) with multi-frequency organic sway so fish remain the star.
import { TAU } from './neon-renderer.js';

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

const SILK_KELP = [
  { x: 14, h: 74, w: 2.0, ph: 0.3, f: 0.72, back: true },
  { x: 22, h: 96, w: 2.5, ph: 1.5, f: 0.62, back: false },
  { x: 32, h: 66, w: 1.8, ph: 3.1, f: 0.80, back: false },
  { x: 44, h: 48, w: 1.5, ph: 2.2, f: 0.88, back: true },
  { x: 66, h: 34, w: 1.4, ph: 4.5, f: 0.84, back: true },
  { x: 108, h: 30, w: 1.4, ph: 1.9, f: 0.78, back: true },
  { x: 132, h: 36, w: 1.5, ph: 0.7, f: 0.74, back: true },
  { x: 184, h: 44, w: 1.6, ph: 2.8, f: 0.86, back: true },
  { x: 200, h: 72, w: 2.1, ph: 4.9, f: 0.68, back: false },
  { x: 212, h: 90, w: 2.5, ph: 3.2, f: 0.60, back: false },
  { x: 224, h: 60, w: 1.9, ph: 1.4, f: 0.76, back: true },
];

function drawGodRays(ctx, time, colorHex, strength = 0.05, centerFocus = false) {
  ctx.save();
  ctx.globalCompositeOperation = 'lighten';
  const rays = centerFocus
    ? [{ x: 96, w: 34, tilt: -14, ph: 0.3 }, { x: 120, w: 48, tilt: 0, ph: 1.5 }, { x: 144, w: 34, tilt: 14, ph: 2.8 }]
    : [{ x: 52, w: 36, tilt: 28, ph: 0.4 }, { x: 122, w: 46, tilt: 34, ph: 1.9 }, { x: 186, w: 32, tilt: 24, ph: 3.5 }];
  for (const r of rays) {
    const drift = Math.sin(time * 0.45 + r.ph) * 7;
    const pulse = Math.min(0.065, strength * 0.65) * (0.72 + 0.28 * Math.sin(time * 0.7 + r.ph));
    const grad = ctx.createLinearGradient(r.x + drift, 0, r.x + drift + r.tilt, 215);
    grad.addColorStop(0, colorHex);
    grad.addColorStop(1, 'rgba(0,0,0,0)');
    ctx.globalAlpha = pulse;
    ctx.fillStyle = grad;
    ctx.beginPath();
    ctx.moveTo(r.x - r.w * 0.36 + drift, 0);
    ctx.lineTo(r.x + r.w * 0.36 + drift, 0);
    ctx.lineTo(r.x + r.w * 0.82 + drift + r.tilt, 220);
    ctx.lineTo(r.x - r.w * 0.22 + drift + r.tilt, 220);
    ctx.closePath();
    ctx.fill();
  }
  ctx.restore();
}

function drawSeabedMist(ctx, colorHex) {
  ctx.save();
  ctx.globalCompositeOperation = 'lighten';
  const g = ctx.createLinearGradient(0, 182, 0, 240);
  g.addColorStop(0, 'rgba(0,0,0,0)');
  g.addColorStop(1, colorHex);
  ctx.globalAlpha = 0.65;
  ctx.fillStyle = g;
  ctx.fillRect(0, 182, 240, 58);
  ctx.restore();
}

function drawSilkBlade(painter, b, time, cx, rootColor, tipColor) {
  const rootY = 232;
  const steps = 16;
  const center = [], left = [], right = [];
  for (let k = 0; k <= steps; k++) {
    const u = k / steps;
    const w1 = Math.sin(time * b.f * 1.35 - u * 2.5 + b.ph);
    const w2 = Math.sin(time * b.f * 2.15 - u * 4.3 + b.ph * 1.4);
    const sway = (b.back ? 7.0 : 11.5) * u * u * (0.74 * w1 + 0.26 * w2) + cx * u * u * 10;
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
    width: b.back ? 0.6 : 0.78,
    alpha: b.back ? 0.16 : 0.29,
    glow: 3,
    fill: true,
    fillAlpha: b.back ? 0.06 : 0.11,
    closed: true,
  });
}

/** Graceful Zen bamboo-like swaying stem with delicate paired feather leaves */
function drawZenStem(painter, x, h, time, cx, ph, c1, c2, back) {
  const rootY = 232;
  const pts = [];
  const steps = 12;
  for (let k = 0; k <= steps; k++) {
    const u = k / steps;
    const sway = (Math.sin(time * 1.05 - u * 2.1 + ph) * 8.5 + cx * 8) * u * u;
    pts.push({ x: x + sway, y: rootY - h * u });
  }
  const alpha = back ? 0.16 : 0.30;
  painter.drawStroke(pts, { color: c1, color2: c2, width: back ? 0.65 : 0.85, alpha, glow: 3 });
  // Delicate paired bamboo-like water leaves along upper stem
  for (let k = 4; k <= steps - 1; k += 2) {
    const p = pts[k];
    const side = (k % 4 === 0) ? 1 : -1;
    const flutter = Math.sin(time * 2.1 + ph + k) * 2.2;
    const leaf = [
      p,
      { x: p.x + side * 7, y: p.y - 4 + flutter * 0.5 },
      { x: p.x + side * 14, y: p.y - 7 + flutter },
      { x: p.x + side * 6, y: p.y - 1 + flutter * 0.4 },
    ];
    painter.drawStroke(leaf, {
      color: c2, width: 0.65, alpha: alpha * 0.9, glow: 3, fill: true, fillAlpha: alpha * 0.35, closed: true,
    });
  }
}

function drawSeaFan(painter, cx, cy, size, color1, color2, time, seed) {
  const sway = Math.sin(time * 0.9 + seed) * 4.0;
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
      color: color1, color2, width: 0.78 - Math.abs(i) * 0.05, alpha: 0.30, glow: 4,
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
    painter.drawStroke(arc, { color: color2, width: 0.55, alpha: 0.20, glow: 3 });
  }
}

function drawTableCoral(painter, cx, cy, rx, ry, color1, color2) {
  painter.drawStroke([{ x: cx, y: cy + 16 }, { x: cx, y: cy + 2 }], { color: color1, width: 1.5, alpha: 0.34, glow: 4 });
  for (let tier = 0; tier < 2; tier++) {
    const tr = rx * (1 - tier * 0.32);
    const ty = cy - tier * 6;
    const disc = [];
    for (let i = 0; i <= 20; i++) {
      const a = (TAU * i) / 20;
      disc.push({ x: cx + Math.cos(a) * tr, y: ty + Math.sin(a) * (ry * (1 - tier * 0.2)) });
    }
    painter.drawStroke(disc, {
      color: color1, color2, width: 0.85, alpha: 0.31 - tier * 0.06, glow: 4, fill: true, fillAlpha: 0.11, closed: true,
    });
  }
}

function drawSilkAnemone(painter, cx, cy, count, len, color1, color2, time, seed) {
  for (let i = 0; i < count; i++) {
    const u = count > 1 ? (i / (count - 1)) * 2 - 1 : 0;
    const pts = [];
    for (let k = 0; k <= 10; k++) {
      const t = k / 10;
      const a = -Math.PI / 2 + u * 0.95 * (0.65 + 0.35 * t);
      const wave = Math.sin(time * 1.75 - t * 2.7 + i * 0.8 + seed) * (t * t * 6.8);
      const r = t * len * (0.78 + 0.25 * Math.cos(u * 1.5));
      pts.push({ x: cx + u * 6 + Math.cos(a) * r + wave, y: cy + Math.sin(a) * r });
    }
    painter.drawStroke(pts, { color: color1, color2, width: 0.82, alpha: 0.29, glow: 4 });
    const tip = pts[pts.length - 1];
    painter.drawGlowDot(tip.x, tip.y, 0.72, color2, 0.34);
  }
}

/** Faceted glowing underwater crystal spire */
function drawCrystal(painter, bx, by, w, h, tilt, c1, c2, alpha) {
  const tx = bx + tilt, ty = by - h;
  const poly = [
    { x: bx - w * 0.5, y: by },
    { x: bx - w * 0.42 + tilt * 0.65, y: by - h * 0.72 },
    { x: tx, y: ty },
    { x: bx + w * 0.42 + tilt * 0.65, y: by - h * 0.72 },
    { x: bx + w * 0.5, y: by },
  ];
  const capped = Math.min(0.32, alpha * 0.7);
  painter.drawStroke(poly, { color: c1, color2: c2, width: 0.82, alpha: capped, glow: 4, fill: true, fillAlpha: capped * 0.22, closed: true });
  painter.drawStroke([{ x: bx, y: by }, { x: tx, y: ty }], { color: c2, width: 0.55, alpha: capped * 0.65, glow: 3 });
}

/** Bioluminescent deep-sea mushroom coral with gentle breathing cap */
function drawGlowMushroom(painter, cx, cy, stemH, capW, c1, c2, time, ph) {
  const sway = Math.sin(time * 1.1 + ph) * 2.8;
  const topX = cx + sway, topY = cy - stemH;
  painter.drawStroke([{ x: cx, y: cy }, { x: cx + sway * 0.4, y: cy - stemH * 0.5 }, { x: topX, y: topY }], {
    color: c1, width: 1.0, alpha: 0.28, glow: 4,
  });
  const pulse = 0.85 + 0.15 * Math.sin(time * 2.2 + ph);
  const cap = [];
  for (let i = 0; i <= 14; i++) {
    const a = Math.PI + (Math.PI * i) / 14;
    cap.push({ x: topX + Math.cos(a) * capW * pulse, y: topY + Math.sin(a) * (capW * 0.55) });
  }
  painter.drawStroke(cap, {
    color: c1, color2: c2, width: 0.88, alpha: 0.34 * pulse, glow: 5, fill: true, fillAlpha: 0.14 * pulse, closed: true,
  });
  painter.drawGlowDot(topX, topY - capW * 0.22, 0.85 * pulse, c2, 0.34 * pulse);
}

function drawFloatingSpores(painter, count, time, c1, c2, yMin = 60, yMax = 215) {
  for (let i = 0; i < count; i++) {
    const px = 16 + ((i * 23 + Math.sin(time * 0.45 + i * 1.3) * 16 + 240) % 208);
    const py = yMax - ((time * (4.5 + (i % 3) * 1.8) + i * 29) % (yMax - yMin));
    const a = 0.22 + 0.28 * Math.sin(time * 2.2 + i);
    painter.drawGlowDot(px, py, 0.65, i % 2 ? c1 : c2, a);
  }
}

export function renderReefDecor(painter, decorId, time, world) {
  const ctx = painter.ctx;
  ctx.fillStyle = '#000000';
  ctx.fillRect(0, 0, 240, 240);

  if (decorId === 'pure_holo') return;

  if (decorId === 'lush_grass') {
    drawGodRays(ctx, time, '#26d6ff', 0.065);
    drawSeabedMist(ctx, 'rgba(18, 95, 110, 0.22)');
    for (const b of SILK_KELP) drawSilkBlade(painter, b, time, world.cx, '#0d7a78', '#52f0df');
    drawFloatingSpores(painter, 8, time, '#78f5ff', '#9cffd8', 90, 220);
  } else if (decorId === 'staghorn_coral') {
    drawGodRays(ctx, time, '#6e8cff', 0.055);
    drawSeabedMist(ctx, 'rgba(42, 32, 92, 0.25)');
    drawSeaFan(painter, 38, 226, 46, '#ff5c93', '#ffc299', time, 0.4);
    drawTableCoral(painter, 118, 212, 26, 6, '#38c8ff', '#a8fff2');
    drawSeaFan(painter, 200, 226, 42, '#9d6bff', '#70f2ff', time, 2.3);
    drawSilkAnemone(painter, 78, 228, 7, 22, '#ff8e72', '#ffe5a8', time, 1.4);
    drawSilkAnemone(painter, 162, 228, 7, 20, '#36d6d6', '#b8fff5', time, 3.1);
  } else if (decorId === 'sakura_anemone') {
    drawGodRays(ctx, time, '#ff8ad8', 0.05);
    drawSeabedMist(ctx, 'rgba(72, 24, 78, 0.24)');
    drawSilkAnemone(painter, 40, 228, 11, 38, '#ff5eb8', '#ffd6f5', time, 0.2);
    drawSilkAnemone(painter, 98, 230, 9, 26, '#a66bff', '#d9f4ff', time, 1.8);
    drawSilkAnemone(painter, 156, 230, 9, 28, '#ff78a8', '#ffe4c4', time, 3.3);
    drawSilkAnemone(painter, 204, 228, 11, 36, '#d66bff', '#9cf5ff', time, 4.7);
    drawFloatingSpores(painter, 12, time, '#ffa8e6', '#ffe0b8', 110, 222);
  } else if (decorId === 'bamboo_kelp') {
    drawGodRays(ctx, time, '#52f0c8', 0.06);
    drawSeabedMist(ctx, 'rgba(14, 78, 68, 0.24)');
    drawZenStem(painter, 18, 108, time, world.cx, 0.4, '#117565', '#6ef5d6', true);
    drawZenStem(painter, 32, 86, time, world.cx, 1.6, '#18967e', '#9cffdf', false);
    drawZenStem(painter, 52, 62, time, world.cx, 2.9, '#117565', '#6ef5d6', true);
    drawZenStem(painter, 188, 66, time, world.cx, 0.9, '#117565', '#6ef5d6', true);
    drawZenStem(painter, 208, 94, time, world.cx, 2.2, '#18967e', '#9cffdf', false);
    drawZenStem(painter, 224, 112, time, world.cx, 3.8, '#117565', '#6ef5d6', true);
    drawFloatingSpores(painter, 10, time, '#8cffe0', '#d8fff4', 70, 218);
  } else if (decorId === 'crystal_cave') {
    drawGodRays(ctx, time, '#4ce8ff', 0.11, true);
    drawSeabedMist(ctx, 'rgba(18, 66, 122, 0.28)');
    drawCrystal(painter, 22, 236, 16, 56, 6, '#1c7ed6', '#9cf4ff', 0.46);
    drawCrystal(painter, 38, 236, 12, 38, 12, '#3b5bdb', '#74e8ff', 0.36);
    drawCrystal(painter, 54, 236, 9, 24, 9, '#22b8cf', '#d0f8ff', 0.32);
    drawCrystal(painter, 218, 236, 17, 62, -7, '#1c7ed6', '#9cf4ff', 0.46);
    drawCrystal(painter, 200, 236, 12, 40, -12, '#5c7cfa', '#8ef2ff', 0.36);
    drawCrystal(painter, 184, 236, 9, 25, -8, '#22b8cf', '#d0f8ff', 0.32);
    drawFloatingSpores(painter, 14, time, '#8ef5ff', '#ffffff', 40, 216);
  } else if (decorId === 'golden_reef') {
    drawGodRays(ctx, time, '#ffbe6b', 0.085);
    drawSeabedMist(ctx, 'rgba(105, 58, 24, 0.24)');
    drawSeaFan(painter, 42, 228, 48, '#e87a3e', '#ffe49c', time, 0.5);
    drawSeaFan(painter, 198, 228, 46, '#d95f76', '#ffd285', time, 2.2);
    drawTableCoral(painter, 120, 214, 28, 6, '#f2994a', '#fff0b8');
    for (const b of [SILK_KELP[0], SILK_KELP[2], SILK_KELP[8], SILK_KELP[10]]) {
      drawSilkBlade(painter, b, time, world.cx, '#a85d28', '#ffdb8a');
    }
    drawFloatingSpores(painter, 12, time, '#ffe28a', '#ffb88c', 70, 220);
  } else if (decorId === 'biolum_garden') {
    drawGodRays(ctx, time, '#845ef7', 0.065);
    drawSeabedMist(ctx, 'rgba(38, 22, 92, 0.28)');
    drawGlowMushroom(painter, 32, 230, 32, 16, '#3bc9db', '#b8faff', time, 0.3);
    drawGlowMushroom(painter, 56, 232, 20, 11, '#9775fa', '#e5dbff', time, 1.5);
    drawGlowMushroom(painter, 116, 232, 24, 14, '#20c997', '#c3fae8', time, 2.8);
    drawGlowMushroom(painter, 182, 232, 22, 12, '#da77f2', '#f8d8ff', time, 3.9);
    drawGlowMushroom(painter, 208, 230, 36, 17, '#38d9a9', '#b8faff', time, 5.1);
    drawFloatingSpores(painter, 16, time, '#78f5ff', '#e0aaff', 55, 224);
  } else if (decorId === 'abyss_rocks') {
    drawGodRays(ctx, time, '#3ee8ff', 0.095);
    drawSeabedMist(ctx, 'rgba(12, 54, 88, 0.28)');
    const backRidge = [
      { x: 0, y: 236 }, { x: 0, y: 204 }, { x: 42, y: 186 }, { x: 96, y: 208 },
      { x: 152, y: 194 }, { x: 204, y: 180 }, { x: 240, y: 196 }, { x: 240, y: 236 },
    ];
    const frontRidge = [
      { x: 0, y: 238 }, { x: 26, y: 214 }, { x: 74, y: 220 },
      { x: 130, y: 212 }, { x: 188, y: 218 }, { x: 240, y: 208 }, { x: 240, y: 238 },
    ];
    painter.drawStroke(backRidge, { color: '#144c73', color2: '#3bb2d0', width: 0.78, alpha: 0.22, glow: 4, fill: true, fillAlpha: 0.08 });
    painter.drawStroke(frontRidge, { color: '#1b6d96', color2: '#68e8ff', width: 0.85, alpha: 0.30, glow: 5, fill: true, fillAlpha: 0.10 });
    drawFloatingSpores(painter, 14, time, '#7af5ff', '#a8d8ff', 36, 205);
  }
}
