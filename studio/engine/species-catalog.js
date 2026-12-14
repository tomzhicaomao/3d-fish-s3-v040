// 18 high-aesthetic neon-vector marine species + 4 curated minimalist presets
import { TAU, clamp } from './neon-renderer.js';

function sampleArc(cx, cy, rx, ry, a0, a1, n = 14) {
  const pts = [];
  for (let i = 0; i <= n; i++) {
    const a = a0 + (a1 - a0) * (i / n);
    pts.push({ x: cx + Math.cos(a) * rx, y: cy + Math.sin(a) * ry });
  }
  return pts;
}

/**
 * Generates multi-layer neon vector geometry in normalized local coordinates:
 * head at +x (~75..92), tail at -x (~-95..-75), y in [-55..55].
 */
function buildFishVectors(shape, primary, secondary, accent) {
  const layers = [];
  if (shape === 'clown') {
    const body = [
      { x: 82, y: 0 }, { x: 64, y: -26 }, { x: 20, y: -36 }, { x: -30, y: -28 },
      { x: -64, y: -12 }, { x: -94, y: -26 }, { x: -84, y: 0 }, { x: -94, y: 26 },
      { x: -64, y: 12 }, { x: -30, y: 28 }, { x: 20, y: 36 }, { x: 64, y: 26 }, { x: 82, y: 0 },
    ];
    layers.push({ points: body, style: { color: primary, color2: accent, width: 1.5, glow: 9, fill: true, fillAlpha: 0.2, closed: true } });
    // Iconic glowing white bands
    layers.push({ points: [{ x: 42, y: -28 }, { x: 36, y: 0 }, { x: 42, y: 28 }], style: { color: secondary, width: 2.0, glow: 8 } });
    layers.push({ points: [{ x: 4, y: -34 }, { x: -2, y: 0 }, { x: 4, y: 34 }], style: { color: secondary, width: 2.1, glow: 8 } });
    layers.push({ points: [{ x: -46, y: -20 }, { x: -50, y: 0 }, { x: -46, y: 20 }], style: { color: secondary, width: 1.6, glow: 7 } });
    // Dorsal & pectoral fins
    layers.push({ points: [{ x: 30, y: -34 }, { x: 10, y: -50 }, { x: -26, y: -44 }, { x: -42, y: -24 }], style: { color: accent, width: 1.2, glow: 6, fill: true, fillAlpha: 0.14 } });
    layers.push({ points: sampleArc(58, -7, 4.5, 4.5, 0, TAU, 10), style: { color: '#fff7e8', width: 1.1, glow: 5, closed: true } });
  } else if (shape === 'angel') {
    const body = [
      { x: 80, y: 0 }, { x: 50, y: -30 }, { x: 6, y: -56 }, { x: -42, y: -66 },
      { x: -36, y: -24 }, { x: -86, y: -30 }, { x: -72, y: 0 }, { x: -86, y: 30 },
      { x: -36, y: 24 }, { x: -42, y: 66 }, { x: 6, y: 56 }, { x: 50, y: 30 }, { x: 80, y: 0 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.45, glow: 10, fill: true, fillAlpha: 0.17, closed: true } });
    layers.push({ points: [{ x: 34, y: -34 }, { x: 26, y: 0 }, { x: 34, y: 34 }], style: { color: accent, width: 1.5, glow: 7 } });
    layers.push({ points: [{ x: -4, y: -50 }, { x: -12, y: 0 }, { x: -4, y: 50 }], style: { color: secondary, width: 1.6, glow: 8 } });
    layers.push({ points: sampleArc(56, -7, 4.2, 4.2, 0, TAU, 10), style: { color: '#ffffff', width: 1.1, glow: 5, closed: true } });
  } else if (shape === 'tang') {
    const body = [
      { x: 86, y: 2 }, { x: 60, y: -30 }, { x: 10, y: -42 }, { x: -45, y: -28 },
      { x: -62, y: -10 }, { x: -96, y: -28 }, { x: -80, y: 0 }, { x: -96, y: 28 },
      { x: -62, y: 10 }, { x: -45, y: 28 }, { x: 10, y: 40 }, { x: 60, y: 28 }, { x: 86, y: 2 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.5, glow: 10, fill: true, fillAlpha: 0.2, closed: true } });
    // Sweeping neon lateral ribbon + glowing tail wedge
    layers.push({ points: [{ x: 48, y: -12 }, { x: 6, y: -20 }, { x: -40, y: -10 }, { x: -58, y: 0 }], style: { color: accent, width: 1.6, glow: 8 } });
    layers.push({ points: [{ x: -62, y: -9 }, { x: -94, y: -25 }, { x: -81, y: 0 }, { x: -94, y: 25 }, { x: -62, y: 9 }], style: { color: secondary, width: 1.6, glow: 10, fill: true, fillAlpha: 0.25 } });
    layers.push({ points: sampleArc(62, -7, 4, 4, 0, TAU, 10), style: { color: '#ffffff', width: 1.1, glow: 5, closed: true } });
  } else if (shape === 'betta' || shape === 'goldfish') {
    const isBetta = shape === 'betta';
    const body = [
      { x: 78, y: 0 }, { x: 46, y: -22 }, { x: -6, y: -22 }, { x: -46, y: -10 },
      { x: -46, y: 10 }, { x: -6, y: 24 }, { x: 46, y: 22 }, { x: 78, y: 0 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.45, glow: 9, fill: true, fillAlpha: 0.22, closed: true } });
    // Flowing translucent silk veil tail (multi-ribbed for fluid elegance)
    const veil = [
      { x: -42, y: -12 }, { x: -78, y: -48 }, { x: -108, y: -24 },
      { x: -102, y: 0 }, { x: -108, y: 28 }, { x: -78, y: 48 }, { x: -42, y: 12 },
    ];
    layers.push({ points: veil, style: { color: secondary, color2: accent, width: 1.35, glow: 11, fill: true, fillAlpha: 0.16, closed: true } });
    for (const dy of [-24, -8, 8, 24]) {
      layers.push({ points: [{ x: -44, y: dy * 0.25 }, { x: -74, y: dy * 0.85 }, { x: -100, y: dy }], style: { color: accent, width: 0.9, alpha: 0.72, glow: 6 } });
    }
    if (isBetta) {
      layers.push({ points: [{ x: 34, y: -22 }, { x: 2, y: -54 }, { x: -44, y: -44 }, { x: -40, y: -14 }], style: { color: secondary, width: 1.2, glow: 8, fill: true, fillAlpha: 0.14 } });
      layers.push({ points: [{ x: 24, y: 22 }, { x: -6, y: 52 }, { x: -48, y: 44 }, { x: -40, y: 14 }], style: { color: accent, width: 1.2, glow: 8, fill: true, fillAlpha: 0.14 } });
    }
    layers.push({ points: sampleArc(56, -5, 3.8, 3.8, 0, TAU, 10), style: { color: '#ffffff', width: 1.1, glow: 5, closed: true } });
  } else if (shape === 'tetra') {
    const body = [
      { x: 84, y: 0 }, { x: 44, y: -16 }, { x: -18, y: -15 }, { x: -58, y: -7 },
      { x: -92, y: -20 }, { x: -76, y: 0 }, { x: -92, y: 20 }, { x: -58, y: 7 },
      { x: -18, y: 15 }, { x: 44, y: 16 }, { x: 84, y: 0 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.35, glow: 9, fill: true, fillAlpha: 0.16, closed: true } });
    // Iconic electric neon stripe
    layers.push({ points: [{ x: 64, y: -4 }, { x: 12, y: -5 }, { x: -50, y: -2 }], style: { color: '#00f6ff', width: 2.2, glow: 11 } });
    layers.push({ points: [{ x: 6, y: 6 }, { x: -40, y: 6 }, { x: -74, y: 0 }], style: { color: accent, width: 1.8, glow: 10 } });
    layers.push({ points: sampleArc(64, -3, 3.4, 3.4, 0, TAU, 10), style: { color: '#ffffff', width: 1.0, glow: 4, closed: true } });
  } else if (shape === 'lion') {
    const body = [
      { x: 78, y: 2 }, { x: 44, y: -24 }, { x: -20, y: -24 }, { x: -58, y: -10 },
      { x: -94, y: -26 }, { x: -82, y: 0 }, { x: -94, y: 26 }, { x: -58, y: 10 },
      { x: -20, y: 24 }, { x: 44, y: 24 }, { x: 78, y: 2 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.45, glow: 9, fill: true, fillAlpha: 0.18, closed: true } });
    // Feather-like radiating dorsal spines
    for (let i = 0; i < 6; i++) {
      const bx = 38 - i * 16;
      const tipX = bx - 14 - i * 3;
      const tipY = -54 + Math.abs(i - 2) * 5;
      layers.push({ points: [{ x: bx, y: -22 }, { x: (bx + tipX) * 0.5 + 3, y: (tipY - 22) * 0.5 }, { x: tipX, y: tipY }], style: { color: i % 2 ? secondary : accent, width: 1.25, glow: 8 } });
    }
    for (const sx of [32, 8, -16, -38]) {
      layers.push({ points: [{ x: sx, y: -21 }, { x: sx - 4, y: 0 }, { x: sx, y: 21 }], style: { color: secondary, width: 1.3, glow: 6 } });
    }
    layers.push({ points: sampleArc(56, -5, 4, 4, 0, TAU, 10), style: { color: '#fff3d6', width: 1.1, glow: 5, closed: true } });
  } else if (shape === 'puffer') {
    const body = sampleArc(12, 0, 56, 44, 0, TAU, 24);
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.5, glow: 9, fill: true, fillAlpha: 0.2, closed: true } });
    layers.push({ points: [{ x: -44, y: -8 }, { x: -82, y: -22 }, { x: -74, y: 0 }, { x: -82, y: 22 }, { x: -44, y: 8 }], style: { color: accent, width: 1.3, glow: 7, fill: true, fillAlpha: 0.15 } });
    layers.push({ points: [{ x: 34, y: 20 }, { x: 10, y: 26 }, { x: -18, y: 20 }], style: { color: secondary, width: 1.2, alpha: 0.7, glow: 5 } });
    layers.push({ points: sampleArc(46, -12, 5.2, 5.2, 0, TAU, 10), style: { color: '#ffffff', width: 1.2, glow: 6, closed: true } });
  } else if (shape === 'manta') {
    const wing = [
      { x: 74, y: 0 }, { x: 32, y: -18 }, { x: -12, y: -62 }, { x: -44, y: -24 },
      { x: -102, y: 0 }, { x: -44, y: 24 }, { x: -12, y: 62 }, { x: 32, y: 18 }, { x: 74, y: 0 },
    ];
    layers.push({ points: wing, style: { color: primary, color2: secondary, width: 1.5, glow: 12, fill: true, fillAlpha: 0.18, closed: true } });
    layers.push({ points: [{ x: 64, y: 0 }, { x: 14, y: 0 }, { x: -96, y: 0 }], style: { color: accent, width: 1.1, alpha: 0.85, glow: 8 } });
    layers.push({ points: [{ x: 32, y: -12 }, { x: -8, y: -44 }], style: { color: secondary, width: 1.0, alpha: 0.65, glow: 6 } });
    layers.push({ points: [{ x: 32, y: 12 }, { x: -8, y: 44 }], style: { color: secondary, width: 1.0, alpha: 0.65, glow: 6 } });
  } else if (shape === 'seahorse') {
    const spine = [
      { x: 36, y: -44 }, { x: 14, y: -52 }, { x: -4, y: -34 }, { x: 6, y: -8 },
      { x: 2, y: 20 }, { x: -10, y: 44 }, { x: 4, y: 54 }, { x: 16, y: 44 }, { x: 8, y: 36 },
    ];
    layers.push({ points: spine, style: { color: primary, color2: secondary, width: 2.2, glow: 10 } });
    layers.push({ points: [{ x: 14, y: -52 }, { x: 26, y: -42 }, { x: 20, y: -18 }, { x: 24, y: 6 }, { x: 8, y: 28 }, { x: -8, y: 42 }], style: { color: accent, width: 1.3, glow: 8, fill: true, fillAlpha: 0.18 } });
    layers.push({ points: [{ x: -4, y: -16 }, { x: -24, y: -22 }, { x: -24, y: -4 }, { x: -4, y: 2 }], style: { color: secondary, width: 1.1, glow: 7, fill: true, fillAlpha: 0.15 } });
    layers.push({ points: sampleArc(16, -42, 3.2, 3.2, 0, TAU, 10), style: { color: '#ffffff', width: 1.0, glow: 5, closed: true } });
  } else if (shape === 'shark') {
    // Sleek predatory shark with tall swept dorsal fin, gill slits & crescent tail
    const body = [
      { x: 96, y: 4 }, { x: 66, y: -18 }, { x: 22, y: -26 }, { x: -2, y: -56 },
      { x: -16, y: -24 }, { x: -64, y: -10 }, { x: -102, y: -34 }, { x: -86, y: 0 },
      { x: -100, y: 28 }, { x: -64, y: 10 }, { x: -12, y: 22 }, { x: 34, y: 20 },
      { x: 68, y: 14 }, { x: 96, y: 4 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.65, glow: 11, fill: true, fillAlpha: 0.2, closed: true } });
    // Pectoral fin + glowing lateral streak + 3 gill slits
    layers.push({ points: [{ x: 28, y: 14 }, { x: 6, y: 46 }, { x: -14, y: 18 }], style: { color: secondary, width: 1.3, glow: 8, fill: true, fillAlpha: 0.15 } });
    layers.push({ points: [{ x: 62, y: -4 }, { x: 10, y: -8 }, { x: -58, y: -2 }], style: { color: accent, width: 1.1, alpha: 0.78, glow: 7 } });
    for (const gx of [44, 37, 30]) {
      layers.push({ points: [{ x: gx, y: -6 }, { x: gx - 2, y: 8 }], style: { color: accent, width: 1.0, alpha: 0.8, glow: 5 } });
    }
    layers.push({ points: sampleArc(70, -5, 3.6, 3.6, 0, TAU, 10), style: { color: '#ffffff', width: 1.15, glow: 6, closed: true } });
  } else if (shape === 'whaleshark') {
    // Gentle giant whale shark with broad flat snout & bioluminescent star spots
    const body = [
      { x: 96, y: 0 }, { x: 84, y: -22 }, { x: 36, y: -32 }, { x: -10, y: -48 },
      { x: -24, y: -26 }, { x: -68, y: -12 }, { x: -104, y: -34 }, { x: -88, y: 0 },
      { x: -102, y: 26 }, { x: -68, y: 12 }, { x: -14, y: 26 }, { x: 46, y: 26 },
      { x: 86, y: 16 }, { x: 96, y: 0 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.65, glow: 12, fill: true, fillAlpha: 0.18, closed: true } });
    layers.push({ points: [{ x: 34, y: 18 }, { x: 8, y: 50 }, { x: -12, y: 22 }], style: { color: secondary, width: 1.25, glow: 8, fill: true, fillAlpha: 0.14 } });
    // Iconic bioluminescent dot constellation on dorsal back
    const spots = [[56, -12], [38, -16], [20, -14], [2, -16], [-18, -12], [-38, -8], [44, -2], [24, 0], [4, -2], [-16, 0]];
    for (const [sx, sy] of spots) {
      layers.push({ points: sampleArc(sx, sy, 2.2, 2.2, 0, TAU, 6), style: { color: accent, width: 1.0, glow: 6, closed: true } });
    }
    layers.push({ points: sampleArc(78, -6, 3.5, 3.5, 0, TAU, 10), style: { color: '#ffffff', width: 1.1, glow: 5, closed: true } });
  } else if (shape === 'arowana') {
    // Majestic golden dragon fish with barbels & flowing long ribbon fins
    const body = [
      { x: 94, y: -2 }, { x: 64, y: -18 }, { x: 10, y: -20 }, { x: -56, y: -16 },
      { x: -98, y: -22 }, { x: -92, y: 0 }, { x: -98, y: 22 }, { x: -56, y: 18 },
      { x: 10, y: 24 }, { x: 64, y: 18 }, { x: 94, y: -2 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.6, glow: 11, fill: true, fillAlpha: 0.22, closed: true } });
    // Dragon barbels + long sweeping dorsal & anal fins
    layers.push({ points: [{ x: 92, y: -4 }, { x: 106, y: -14 }, { x: 112, y: -8 }], style: { color: accent, width: 1.1, glow: 7 } });
    layers.push({ points: [{ x: 92, y: 2 }, { x: 104, y: 12 }], style: { color: accent, width: 1.0, glow: 6 } });
    layers.push({ points: [{ x: -12, y: -20 }, { x: -58, y: -34 }, { x: -94, y: -24 }], style: { color: secondary, width: 1.2, glow: 8, fill: true, fillAlpha: 0.14 } });
    layers.push({ points: [{ x: -4, y: 22 }, { x: -54, y: 36 }, { x: -94, y: 24 }], style: { color: secondary, width: 1.2, glow: 8, fill: true, fillAlpha: 0.14 } });
    layers.push({ points: [{ x: 56, y: 0 }, { x: 12, y: 0 }, { x: -54, y: 0 }], style: { color: accent, width: 1.1, alpha: 0.72, glow: 6 } });
    layers.push({ points: sampleArc(74, -6, 3.8, 3.8, 0, TAU, 10), style: { color: '#ffffff', width: 1.1, glow: 5, closed: true } });
  } else if (shape === 'barracuda') {
    // Razor-sleek silver-cyan predator
    const body = [
      { x: 102, y: 0 }, { x: 66, y: -12 }, { x: 0, y: -14 }, { x: -64, y: -8 },
      { x: -102, y: -24 }, { x: -84, y: 0 }, { x: -102, y: 24 }, { x: -64, y: 8 },
      { x: 0, y: 14 }, { x: 66, y: 12 }, { x: 102, y: 0 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.45, glow: 10, fill: true, fillAlpha: 0.18, closed: true } });
    for (const bx of [40, 22, 4, -14, -32]) {
      layers.push({ points: [{ x: bx, y: -12 }, { x: bx - 4, y: 2 }], style: { color: accent, width: 1.1, alpha: 0.75, glow: 5 } });
    }
    layers.push({ points: sampleArc(78, -3, 3.4, 3.4, 0, TAU, 10), style: { color: '#ffffff', width: 1.0, glow: 5, closed: true } });
  } else if (shape === 'eel') {
    // Sinuous glowing moray eel
    const body = [
      { x: 92, y: -4 }, { x: 60, y: -16 }, { x: 18, y: -10 }, { x: -24, y: -18 },
      { x: -68, y: -10 }, { x: -106, y: 0 }, { x: -68, y: 10 }, { x: -24, y: 2 },
      { x: 18, y: 12 }, { x: 60, y: 10 }, { x: 92, y: 6 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.5, glow: 10, fill: true, fillAlpha: 0.2, closed: true } });
    layers.push({ points: [{ x: 74, y: -14 }, { x: 24, y: -22 }, { x: -26, y: -26 }, { x: -76, y: -14 }], style: { color: accent, width: 1.15, alpha: 0.8, glow: 8 } });
    layers.push({ points: sampleArc(78, -5, 3.5, 3.5, 0, TAU, 10), style: { color: '#fff37a', width: 1.1, glow: 6, closed: true } });
  } else if (shape === 'turtle') {
    // Luminous geometric sea turtle
    const shell = sampleArc(0, 0, 56, 36, 0, TAU, 20);
    layers.push({ points: shell, style: { color: primary, color2: secondary, width: 1.6, glow: 11, fill: true, fillAlpha: 0.2, closed: true } });
    // Geometric inner shell scutes
    layers.push({ points: sampleArc(0, 0, 30, 18, 0, TAU, 8), style: { color: accent, width: 1.1, alpha: 0.78, glow: 6, closed: true } });
    // Head + sweeping front flippers + rear flippers
    layers.push({ points: sampleArc(72, -2, 18, 12, 0, TAU, 12), style: { color: secondary, width: 1.4, glow: 8, fill: true, fillAlpha: 0.16, closed: true } });
    layers.push({ points: [{ x: 30, y: -26 }, { x: 10, y: -64 }, { x: -18, y: -48 }, { x: -4, y: -26 }], style: { color: primary, width: 1.35, glow: 9, fill: true, fillAlpha: 0.16, closed: true } });
    layers.push({ points: [{ x: 30, y: 26 }, { x: 10, y: 64 }, { x: -18, y: 48 }, { x: -4, y: 26 }], style: { color: primary, width: 1.35, glow: 9, fill: true, fillAlpha: 0.16, closed: true } });
    layers.push({ points: sampleArc(78, -5, 3.2, 3.2, 0, TAU, 8), style: { color: '#ffffff', width: 1.0, glow: 5, closed: true } });
  }
  return layers;
}

export const SPECIES_CATALOG = [
  { id: 'clownfish',      name: '霓虹小丑鱼', layer: 0, shape: 'clown',      primary: '#ff6f20', secondary: '#ffffff', accent: '#ffb74d', scale: 0.18, speed: 17, flex: 1.0 },
  { id: 'angelfish',      name: '极光神仙鱼', layer: 0, shape: 'angel',      primary: '#26c6ff', secondary: '#ffe066', accent: '#ffffff', scale: 0.20, speed: 14, flex: 0.9 },
  { id: 'blue_tang',      name: '深海蓝吊',   layer: 0, shape: 'tang',       primary: '#1f7aff', secondary: '#ffe44d', accent: '#00f0ff', scale: 0.19, speed: 19, flex: 1.0 },
  { id: 'yellow_tang',    name: '鎏金吊鱼',   layer: 0, shape: 'tang',       primary: '#ffd52e', secondary: '#fff5c0', accent: '#ff942e', scale: 0.18, speed: 17, flex: 1.0 },
  { id: 'betta_neon',     name: '霓虹斗鱼',   layer: 0, shape: 'betta',      primary: '#ff4fd8', secondary: '#7c6bff', accent: '#56f0ff', scale: 0.21, speed: 13, flex: 1.25 },
  { id: 'neon_tetra',     name: '冰蓝红绿灯', layer: 0, shape: 'tetra',      primary: '#2fe6ff', secondary: '#ff3b5c', accent: '#ff526f', scale: 0.13, speed: 22, flex: 1.1 },
  { id: 'goldfish_veil',  name: '蝶尾金鱼',   layer: 0, shape: 'goldfish',   primary: '#ff7d26', secondary: '#ffd86b', accent: '#fff4d6', scale: 0.20, speed: 14, flex: 1.2 },
  { id: 'lionfish',       name: '火焰狮子鱼', layer: 0, shape: 'lion',       primary: '#ff4848', secondary: '#fff1d6', accent: '#ff9c3b', scale: 0.22, speed: 12, flex: 0.85 },
  { id: 'puffer',         name: '泡泡河豚',   layer: 0, shape: 'puffer',     primary: '#ffca57', secondary: '#fff6d6', accent: '#ff8a47', scale: 0.16, speed: 12, flex: 0.65 },
  { id: 'classic_ray',    name: '原版魔鬼鱼', layer: 0, shape: 'classic_ray', primary: '#7df7ff', secondary: '#2ee0ff', accent: '#ffffff', scale: 0.92, speed: 12, flex: 1.0,  large: true },
  { id: 'manta_ray',      name: '幽蓝蝠鲼',   layer: 0, shape: 'manta',       primary: '#35d8ff', secondary: '#748dff', accent: '#d8fbff', scale: 0.42, speed: 11, flex: 1.15, large: true },
  { id: 'whale_shark',    name: '星尘鲸鲨',   layer: 0, shape: 'whaleshark', primary: '#2fa4ff', secondary: '#6ef2ff', accent: '#ffffff', scale: 0.46, speed: 9.5, flex: 0.85, large: true },
  { id: 'arowana',        name: '鎏金龙鱼',   layer: 0, shape: 'arowana',    primary: '#ffbb2e', secondary: '#ff5e3a', accent: '#fff4b8', scale: 0.36, speed: 14, flex: 1.15, large: true },
  { id: 'sea_turtle',     name: '极光海龟',   layer: 0, shape: 'turtle',      primary: '#22f0b4', secondary: '#5cf2ff', accent: '#d8fff4', scale: 0.92, speed: 10.5, flex: 1.0, large: true },
  { id: 'neon_shark',     name: '深海荧光鲨', layer: 0, shape: 'shark',      primary: '#47b8ff', secondary: '#a6e9ff', accent: '#ff5978', scale: 0.39, speed: 18, flex: 1.1,  large: true, predator: true },
  { id: 'barracuda',      name: '银电梭鱼',   layer: 0, shape: 'barracuda',  primary: '#c2f4ff', secondary: '#45d4ff', accent: '#ffe159', scale: 0.35, speed: 20, flex: 1.05, large: true, predator: true },
  { id: 'moray_eel',      name: '幽光海鳗',   layer: 0, shape: 'eel',        primary: '#9e6bff', secondary: '#3bf0d5', accent: '#ffe866', scale: 0.36, speed: 15, flex: 1.35, large: true, predator: true },
  { id: 'seahorse',       name: '琥珀海马',   layer: 0, shape: 'seahorse',   primary: '#ffaa33', secondary: '#ffe27a', accent: '#ff6644', scale: 0.16, speed: 9,  flex: 0.55 },
  { id: 'moon_jelly',     name: '冰青海月水母', layer: 1, shape: 'jelly',  primary: '#52e8ff', secondary: '#b8f7ff', accent: '#ffffff', scale: 0.22, speed: 5 },
  { id: 'sakura_jelly',   name: '樱粉荧光水母', layer: 1, shape: 'jelly',  primary: '#ff6ec7', secondary: '#ffb8e8', accent: '#fff0fa', scale: 0.23, speed: 5 },
  { id: 'gold_jelly',     name: '琥珀金丝水母', layer: 1, shape: 'jelly',  primary: '#ffc845', secondary: '#ffe999', accent: '#ffffff', scale: 0.20, speed: 5 },
  { id: 'sakura_shrimp',  name: '樱花玻璃虾', layer: 2, shape: 'shrimp',   primary: '#ff5277', secondary: '#ffa8ba', accent: '#fff0f3', scale: 0.20, speed: 12 },
  { id: 'crystal_shrimp', name: '冰晶红白虾', layer: 2, shape: 'shrimp',   primary: '#ffffff', secondary: '#ff3d4e', accent: '#a8f0ff', scale: 0.20, speed: 11 },
  { id: 'fiddler_crab',   name: '霓虹招潮蟹', layer: 2, shape: 'crab',     primary: '#ff7b29', secondary: '#ffe169', accent: '#fff6d6', scale: 0.21, speed: 10 },
  { id: 'hermit_crab',    name: '星螺寄居蟹', layer: 2, shape: 'hermit',   primary: '#e89b5a', secondary: '#ff6b57', accent: '#ffe5b8', scale: 0.21, speed: 9 },
].map((s) => ({
  ...s,
  vectors: s.layer === 0 ? buildFishVectors(s.shape, s.primary, s.secondary, s.accent) : null,
}));

export const CURATED_PRESETS = [
  { id: 'classic_neon',   name: '经典荧光珊瑚 (5)', items: ['classic_ray', 'clownfish', 'angelfish', 'sakura_jelly', 'sakura_shrimp'] },
  { id: 'predator_chase', name: '深海掠食追逐 (5)', items: ['neon_shark', 'barracuda', 'neon_tetra', 'clownfish', 'blue_tang'] },
  { id: 'giant_ocean',    name: '巨兽深蓝巡游 (4)', items: ['whale_shark', 'sea_turtle', 'arowana', 'moon_jelly'] },
  { id: 'abyss_jelly',    name: '深海极光水母 (4)', items: ['moon_jelly', 'sakura_jelly', 'gold_jelly', 'neon_tetra'] },
  { id: 'silk_palace',    name: '丝绸流光鱼阁 (4)', items: ['betta_neon', 'goldfish_veil', 'lionfish', 'seahorse'] },
  { id: 'reef_benthic',   name: '珊瑚微景虾蟹 (5)', items: ['fiddler_crab', 'hermit_crab', 'blue_tang', 'yellow_tang', 'moon_jelly'] },
];

/**
 * Renders pulsing multi-tentacle jellyfish directly ported from ReefScene.h jelly().
 */
export function renderNeonJelly(painter, swimmer, world) {
  const { spec, x, y, angle, clock, clocks } = swimmer;
  const a = clock * Math.PI * 0.5;
  const widthPulse = 1 + 0.12 * Math.cos(a - 0.35);
  const sinA = Math.sin(a);
  const bob = 2.5 * Math.sin(a - 0.5);
  const co = Math.cos(angle), si = Math.sin(angle);
  const toWorld = (lx, ly) => ({
    x: x + lx * co - ly * si,
    y: y + lx * si + ly * co,
  });

  // 6 flowing primary tentacles
  for (let i = 0; i < 6; i++) {
    const anchorX = (-11 + i * 4.4) * widthPulse;
    const anchorY = 2 + bob;
    const ph = clocks[i] * 0.9;
    const pts = [];
    for (let j = 0; j <= 16; j++) {
      const u = j / 16;
      const sway = (4.8 * Math.sin(2 * ph - 5.4 * u + i) + 2.2 * Math.sin(3 * ph - 8.2 * u)) * u;
      pts.push(toWorld(anchorX + sway + world.cx * u * 5, anchorY + u * (24 + (i % 2) * 5)));
    }
    painter.drawStroke(pts, {
      color: spec.secondary,
      color2: spec.primary,
      width: 1.05,
      alpha: 0.72,
      glow: 7,
    });
  }

  // 2 inner oral arms
  for (let i = 0; i < 2; i++) {
    const ph = clocks[6 + i] * 0.8;
    const pts = [];
    for (let j = 0; j <= 14; j++) {
      const u = j / 14;
      const ox = (i === 0 ? -3.5 : 3.5) + Math.sin(3 * ph - 7 * u + i * 2) * 3.2 * u;
      pts.push(toWorld(ox, 2 + bob + u * 18));
    }
    painter.drawStroke(pts, { color: spec.accent, width: 1.15, alpha: 0.65, glow: 6 });
  }

  // Translucent glowing bell dome + inner ribs
  const bell = [];
  for (let i = 0; i <= 22; i++) {
    const th = Math.PI + (Math.PI * i) / 22;
    const bx = Math.cos(th) * 14 * widthPulse;
    const by = Math.sin(th) * (10.5 * (1 + 0.16 * sinA)) + 2 + bob;
    bell.push(toWorld(bx, by));
  }
  // Scalloped bottom rim
  for (let i = 6; i >= 0; i--) {
    const u = i / 6;
    const rx = (-14 + 28 * u) * widthPulse;
    const ry = 2 + bob + Math.sin(u * Math.PI * 5 + a) * 1.4;
    bell.push(toWorld(rx, ry));
  }
  painter.drawStroke(bell, {
    color: spec.primary,
    color2: spec.secondary,
    width: 1.5,
    glow: 11,
    fill: true,
    fillAlpha: 0.22,
    closed: true,
  });

  // Inner bioluminescent crown arc
  const crown = [];
  for (let i = 0; i <= 12; i++) {
    const th = Math.PI * 1.18 + (Math.PI * 0.64 * i) / 12;
    crown.push(toWorld(Math.cos(th) * 8.5 * widthPulse, Math.sin(th) * 6.5 * (1 + 0.14 * sinA) + 1 + bob));
  }
  painter.drawStroke(crown, { color: spec.accent, width: 1.1, alpha: 0.85, glow: 8 });
}

/**
 * Renders neon articulated benthic shrimp & crab on the sand floor.
 */
export function renderNeonBenthic(painter, swimmer, time) {
  const { spec, x, y, facing, clock } = swimmer;
  const d = facing;
  const wag = Math.sin(clock);

  if (spec.shape === 'shrimp') {
    // Segmented arched translucent body
    const spine = [
      { x: x + d * 12, y: y - 3 },
      { x: x + d * 5, y: y - 6 },
      { x: x - d * 3, y: y - 5 },
      { x: x - d * 10, y: y - 2 },
      { x: x - d * 15, y: y + 1 + wag * 1.2 },
    ];
    painter.drawStroke(spine, { color: spec.primary, color2: spec.secondary, width: 2.6, glow: 9 });
    // Flowing long neon antennae
    const ant1 = [
      { x: x + d * 12, y: y - 3 },
      { x: x + d * 20, y: y - 9 + Math.sin(time * 3.5) * 2.5 },
      { x: x + d * 28, y: y - 6 + Math.cos(time * 3.0) * 3.0 },
    ];
    const ant2 = [
      { x: x + d * 11, y: y - 2 },
      { x: x + d * 18, y: y - 4 + Math.cos(time * 4.0) * 2.0 },
      { x: x + d * 25, y: y - 1 + Math.sin(time * 3.2) * 2.5 },
    ];
    painter.drawStroke(ant1, { color: spec.accent, width: 0.9, alpha: 0.8, glow: 5 });
    painter.drawStroke(ant2, { color: spec.secondary, width: 0.8, alpha: 0.65, glow: 4 });
    // Walking swimmerets
    for (let i = 0; i < 4; i++) {
      const lx = x + d * (6 - i * 4.5);
      const lift = Math.sin(clock + i * 1.3) * 2.2;
      painter.drawStroke([{ x: lx, y: y - 2 }, { x: lx - d * 1.5, y: y + 3.5 + lift }], {
        color: spec.secondary, width: 0.95, alpha: 0.85, glow: 4,
      });
    }
    painter.drawGlowDot(x + d * 11, y - 4.5, 1.0, '#ffffff', 0.95);
    return;
  }

  // Crab / Hermit crab
  const shell = sampleArc(x, y - 4, 10, 6.5, 0, TAU, 16);
  painter.drawStroke(shell, {
    color: spec.primary, color2: spec.secondary, width: 1.5, glow: 9, fill: true, fillAlpha: 0.22, closed: true,
  });
  if (spec.shape === 'hermit') {
    // Spiral neon shell crown
    const spiral = [];
    for (let i = 0; i <= 16; i++) {
      const a = i * 0.45;
      const r = 1.5 + i * 0.42;
      spiral.push({ x: x - d * 2 + Math.cos(a) * r, y: y - 9 + Math.sin(a) * r * 0.7 });
    }
    painter.drawStroke(spiral, { color: spec.accent, width: 1.25, glow: 8 });
  }
  // Articulated walking legs
  for (let side of [-1, 1]) {
    for (let k = 0; k < 3; k++) {
      const base = { x: x + side * (5 + k * 2.2), y: y - 1 };
      const knee = { x: x + side * (10 + k * 2.5), y: y + 1 + Math.sin(clock + k * 1.6 + side) * 1.6 };
      const foot = { x: x + side * (12 + k * 2.5), y: y + 5.5 + Math.cos(clock + k * 1.6) * 1.2 };
      painter.drawStroke([base, knee, foot], { color: spec.primary, width: 1.05, glow: 5 });
    }
  }
  // Raised waving neon claw
  const lift = Math.abs(Math.sin(clock * 0.65)) * 4.5;
  const claw = [
    { x: x + d * 8, y: y - 6 },
    { x: x + d * 14, y: y - 11 - lift },
    { x: x + d * 18, y: y - 14 - lift },
  ];
  painter.drawStroke(claw, { color: spec.secondary, width: 2.0, glow: 10 });
  // Glowing eyestalks
  painter.drawGlowDot(x - 4, y - 11, 1.1, '#ffffff', 0.95);
  painter.drawGlowDot(x + 4, y - 11, 1.1, '#ffffff', 0.95);
}

// Exact 3D geometry of the original firmware's CompleteReef manta ray (ported 1:1 from ReefArt.h & ReefScene.h)
const CLASSIC_RAY_ART = [
  { color: '#7fffff', alpha: 0.98, glow: 9, pts: [[16,0,.5],[17.3,-2.2,.5],[19,-3.9,.5],[21,-5.1,.5],[23,-5.7,.5],[24.7,-5.8,.5],[26,-5.2,.5]] },
  { color: '#7fffff', alpha: 0.96, glow: 9, pts: [[26,-5.2,.4],[25.1,-7.3,.4],[23.6,-8.9,.4],[21.8,-10.1,.4],[19.9,-11.1,.4],[18,-12,.4]] },
  { color: '#7fffff', alpha: 0.98, glow: 9, pts: [[18,-12,0],[18.7,-15,0],[18.9,-18,0],[18.5,-21,0],[17.6,-24,0],[16.3,-26.9,0],[14.5,-29.6,0],[12.3,-32.2,0],[9.7,-34.7,0],[6.8,-36.9,0],[3.5,-38.9,0],[-0.1,-40.6,0],[-4,-42,0]] },
  { color: '#2fe6ff', alpha: 0.84, glow: 8, pts: [[-4,-42,0],[-5.4,-37.7,0],[-6.8,-33.6,0],[-8,-29.7,0],[-9.2,-26,0],[-10.4,-22.5,0],[-11.6,-19.3,0],[-12.8,-16.2,0],[-14,-13.4,0],[-15.2,-10.9,0],[-16.6,-8.5,0],[-18,-6.5,0]] },
  { color: '#2fe6ff', alpha: 0.80, glow: 5, pts: [[-18,-6.5,0],[-20.3,-5.4,0],[-21.8,-4.1,0],[-22.8,-2.7,0],[-23.4,-1.3,0],[-24,0,0]] },
  { color: '#0c88c4', alpha: 0.58, glow: 4, pts: [[13,-4.5,1.1],[8.5,-7.9,1.1],[4,-9.6,1.1],[-0.5,-9.8,1.1],[-5,-8.8,1.1],[-9.5,-6.6,1.1],[-14,-3.5,1.1]] },
  { color: '#0c88c4', alpha: 0.45, glow: 3, pts: [[8,-11.5,.5],[3.6,-16.3,.5],[-0.6,-18.2,.5],[-4.5,-17.9,.5],[-8,-15.6,.5],[-11,-12,.5]] },
  { color: '#7fffff', alpha: 0.98, glow: 9, pts: [[16,0,.5],[17.3,2.2,.5],[19,3.9,.5],[21,5.1,.5],[23,5.7,.5],[24.7,5.8,.5],[26,5.2,.5]] },
  { color: '#7fffff', alpha: 0.96, glow: 9, pts: [[26,5.2,.4],[25.1,7.3,.4],[23.6,8.9,.4],[21.8,10.1,.4],[19.9,11.1,.4],[18,12,.4]] },
  { color: '#7fffff', alpha: 0.98, glow: 9, pts: [[18,12,0],[18.7,15,0],[18.9,18,0],[18.5,21,0],[17.6,24,0],[16.3,26.9,0],[14.5,29.6,0],[12.3,32.2,0],[9.7,34.7,0],[6.8,36.9,0],[3.5,38.9,0],[-0.1,40.6,0],[-4,42,0]] },
  { color: '#2fe6ff', alpha: 0.84, glow: 8, pts: [[-4,42,0],[-5.4,37.7,0],[-6.8,33.6,0],[-8,29.7,0],[-9.2,26,0],[-10.4,22.5,0],[-11.6,19.3,0],[-12.8,16.2,0],[-14,13.4,0],[-15.2,10.9,0],[-16.6,8.5,0],[-18,6.5,0]] },
  { color: '#2fe6ff', alpha: 0.80, glow: 5, pts: [[-18,6.5,0],[-20.3,5.4,0],[-21.8,4.1,0],[-22.8,2.7,0],[-23.4,1.3,0],[-24,0,0]] },
  { color: '#0c88c4', alpha: 0.58, glow: 4, pts: [[13,4.5,1.1],[8.5,7.9,1.1],[4,9.6,1.1],[-0.5,9.8,1.1],[-5,8.8,1.1],[-9.5,6.6,1.1],[-14,3.5,1.1]] },
  { color: '#0c88c4', alpha: 0.45, glow: 3, pts: [[8,11.5,.5],[3.6,16.3,.5],[-0.6,18.2,.5],[-4.5,17.9,.5],[-8,15.6,.5],[-11,12,.5]] },
  { color: '#0c88c4', alpha: 0.56, glow: 4, pts: [[14,0,1.8],[8.9,0,1.8],[3.6,0,1.8],[-2.1,0,1.8],[-8.2,0,1.8],[-14.8,0,1.8],[-22,0,1.8]] },
];

/**
 * 1:1 port of ReefScene.h prepareRay() + rayProject() + ray() for the iconic original manta ray!
 */
export function renderClassicRay(painter, swimmer, world) {
  const phase = swimmer.clock * 0.9;
  const f = {
    x: Math.cos(swimmer.pitch) * Math.cos(swimmer.heading),
    y: Math.sin(swimmer.pitch),
    z: Math.cos(swimmer.pitch) * Math.sin(swimmer.heading),
  };
  const h = Math.hypot(f.x, f.z);
  const r0 = h >= 0.06 ? { x: f.z / h, y: 0, z: -f.x / h } : { x: 1, y: 0, z: 0 };
  const up0 = { x: f.y * r0.z, y: f.z * r0.x - f.x * r0.z, z: -f.y * r0.x };
  const roll = 0.65 - swimmer.yawRate * 0.55;
  const co = Math.cos(roll), si = Math.sin(roll);
  const right = { x: r0.x * co + up0.x * si, y: r0.y * co + up0.y * si, z: r0.z * co + up0.z * si };
  const normal = { x: -r0.x * si + up0.x * co, y: -r0.y * si + up0.y * co, z: -r0.z * si + up0.z * co };

  const poseZ = (swimmer.z || -10) * 0.65 + (world?.cx || 0) * 6;
  const baseProj = 235 / (poseZ + 235);
  const poseX = (swimmer.x - 120) / (0.86 * baseProj);
  const poseY = (swimmer.y - 120) / (0.86 * baseProj);
  const brightness = clamp(1 - (poseZ + 20) / 220, 0.64, 1.0);

  const project = (vx, vy, vz, deform = true) => {
    let x = vx, y = vy, z = vz;
    if (deform) {
      const u = Math.min(Math.abs(y) / 42, 1.0);
      const lon = (20 - x) / 42;
      const flap = Math.sqrt(u) * u * 18 * Math.sin(phase - u * 1.65 - lon * 0.9);
      const dome = u < 0.36 ? (1 - u / 0.36) * 3.5 * Math.cos(clamp(x / 22, -1, 1) * 1.45) : 0;
      y *= 1 - (flap / 20) * (flap / 20) * 0.16;
      z += flap + dome;
    }
    const wx = poseX + f.x * x + right.x * y + normal.x * z;
    const wy = poseY + f.y * x + right.y * y + normal.y * z;
    const wz = poseZ + f.z * x + right.z * y + normal.z * z;
    const p = 235 / Math.max(70, wz + 235);
    return { x: 120 + wx * p * 0.86, y: 120 + wy * p * 0.86 };
  };

  for (const l of CLASSIC_RAY_ART) {
    const pts = l.pts.map(([vx, vy, vz]) => project(vx, vy, vz, true));
    painter.drawStroke(pts, { color: l.color, width: l.glow >= 8 ? 1.35 : 0.95, alpha: l.alpha * brightness, glow: l.glow });
  }
  // 9-segment undulating whip tail
  const tailPts = [project(-24, 0, 0, true)];
  for (let i = 1; i <= 9; i++) {
    const u = i / 9;
    const s = Math.sin(phase * 1.15 - u * 4.2);
    tailPts.push(project(-24 - i * 4.5, u * 5 * s, u * 3 * s, false));
  }
  painter.drawStroke(tailPts, { color: '#2fe6ff', color2: '#0c78b8', width: 1.05, alpha: 0.82 * brightness, glow: 7 });
  // Glowing eyes
  const e1 = project(19, -8.5, 1, true);
  const e2 = project(19, 8.5, 1, true);
  painter.drawGlowDot(e1.x, e1.y, 1.1, '#e6ffff', 0.92 * brightness);
  painter.drawGlowDot(e2.x, e2.y, 1.1, '#e6ffff', 0.92 * brightness);
}

/**
 * True 3D volumetric holographic sea turtle (same 3D orthonormal projection & dome craft as Classic Ray):
 * - Teardrop carapace rim (z = 0) + high-domed central hexagonal scutes (z = +8..+11) + subtle plastron (z = -3.5)
 * - Sweeping seagull-wing front flippers with figure-8 3D rowing stroke + rudder rear flippers
 * - Sculpted 3D head with paired lateral eyes
 */
export function renderNeonTurtle(painter, swimmer, world) {
  const phase = swimmer.clock * 0.72;
  const f = {
    x: Math.cos(swimmer.pitch) * Math.cos(swimmer.heading),
    y: Math.sin(swimmer.pitch),
    z: Math.cos(swimmer.pitch) * Math.sin(swimmer.heading),
  };
  const h = Math.hypot(f.x, f.z);
  const r0 = h >= 0.06 ? { x: f.z / h, y: 0, z: -f.x / h } : { x: 1, y: 0, z: 0 };
  const up0 = { x: f.y * r0.z, y: f.z * r0.x - f.x * r0.z, z: -f.y * r0.x };
  const roll = 0.52 - (swimmer.yawRate || 0) * 0.45;
  const co = Math.cos(roll), si = Math.sin(roll);
  const right = { x: r0.x * co + up0.x * si, y: r0.y * co + up0.y * si, z: r0.z * co + up0.z * si };
  const normal = { x: -r0.x * si + up0.x * co, y: -r0.y * si + up0.y * co, z: -r0.z * si + up0.z * co };

  const poseZ = (swimmer.z || -8) * 0.65 + (world?.cx || 0) * 5;
  const baseProj = 235 / (poseZ + 235);
  const poseX = (swimmer.x - 120) / (0.86 * baseProj);
  const poseY = (swimmer.y - 120) / (0.86 * baseProj);
  const bright = clamp(1 - (poseZ + 20) / 220, 0.66, 1.0);

  const project = (vx, vy, vz) => {
    const wx = poseX + f.x * vx + right.x * vy + normal.x * vz;
    const wy = poseY + f.y * vx + right.y * vy + normal.y * vz;
    const wz = poseZ + f.z * vx + right.z * vy + normal.z * vz;
    const p = 235 / Math.max(70, wz + 235);
    return { x: 120 + wx * p * 0.86, y: 120 + wy * p * 0.86 };
  };

  // Helper: teardrop carapace height dome (high in center-front, tapers to rim & tail)
  const domeZ = (x, y) => {
    const nx = (x - 1) / 21;
    const ny = y / 16;
    const r2 = nx * nx + ny * ny;
    return r2 >= 1 ? 0 : Math.sqrt(1 - r2) * 10.5;
  };

  // 1. Subtle lower plastron belly ring (z = -3.4) for undeniable 3D thickness!
  const belly = [];
  for (let i = 0; i <= 18; i++) {
    const a = (TAU * i) / 18;
    const bx = Math.cos(a) * 14.5 + 1;
    const by = Math.sin(a) * 10.5 * (1 - 0.14 * Math.max(0, -Math.cos(a)));
    belly.push(project(bx, by, -3.4));
  }
  painter.drawStroke(belly, { color: '#148f82', width: 0.85, alpha: 0.42 * bright, glow: 3, closed: true });

  // 2. Sculpted teardrop carapace outer rim (wider at shoulders, tapered toward tail)
  const rim = [];
  for (let i = 0; i <= 26; i++) {
    const a = (TAU * i) / 26;
    const ca = Math.cos(a), sa = Math.sin(a);
    const rx = ca > 0 ? 20.5 : 22.0;
    const ry = 16.5 * (1 + 0.14 * Math.max(0, ca) - 0.34 * Math.max(0, -ca));
    rim.push(project(ca * rx + 1, sa * ry, 0.4));
  }
  painter.drawStroke(rim, {
    color: '#22f0b4', color2: '#5cf2ff', width: 1.45, alpha: 0.94 * bright, glow: 8, fill: true, fillAlpha: 0.14 * bright, closed: true,
  });

  // 3. Raised 3D Hexagonal Central Scutes & Radiating Ribs on the high carapace dome!
  const scuteCenters = [[10, 0, 5.2, 4.4], [0.5, 0, 5.8, 5.2], [-9.5, 0, 5.0, 4.0]];
  for (const [cx, cy, rx, ry] of scuteCenters) {
    const hex = [];
    for (let i = 0; i <= 6; i++) {
      const a = (TAU * i) / 6;
      const px = cx + Math.cos(a) * rx;
      const py = cy + Math.sin(a) * ry;
      hex.push(project(px, py, domeZ(px, py) + 0.8));
    }
    painter.drawStroke(hex, { color: '#8cffea', color2: '#d8fff8', width: 1.0, alpha: 0.82 * bright, glow: 5, closed: true });
  }
  // Lateral curved dome ribs descending from central scutes down to outer rim
  for (const side of [-1, 1]) {
    const ribSpecs = [
      [[10, side * 4.4], [12.5, side * 10.5], [13.5, side * 15.2]],
      [[0.5, side * 5.2], [1.0, side * 11.2], [1.0, side * 16.3]],
      [[-9.5, side * 4.0], [-10.5, side * 9.5], [-12.0, side * 12.6]],
    ];
    for (const seg of ribSpecs) {
      const pts = seg.map(([x, y]) => project(x, y, domeZ(x, y) + 0.3));
      painter.drawStroke(pts, { color: '#38e8d8', width: 0.85, alpha: 0.58 * bright, glow: 4 });
    }
    // Mid-dome lateral ridge arc connecting the side scutes
    const sideArc = [];
    for (let i = 0; i <= 10; i++) {
      const u = i / 10;
      const x = 14 - u * 27;
      const y = side * (9.5 + 2.2 * Math.sin(u * Math.PI));
      sideArc.push(project(x, y, domeZ(x, y) + 0.3));
    }
    painter.drawStroke(sideArc, { color: '#45f0ff', width: 0.85, alpha: 0.54 * bright, glow: 4 });
  }

  // 4. Sweeping 3D Seagull-Wing Front Flippers (figure-8 underwater rowing stroke!)
  const strokeDown = Math.sin(phase);
  const strokeSweep = Math.cos(phase);
  for (const side of [-1, 1]) {
    const flapZ = -strokeDown * 11.5;
    const sweepX = strokeSweep * 6.5;
    const tipY = side * (34.0 - Math.abs(strokeDown) * 3.5);
    const fin = [
      project(14, side * 13, 0.2),
      project(17 + sweepX * 0.5, side * 23, flapZ * 0.45 + 1.5),
      project(11 + sweepX, tipY, flapZ),
      project(3 + sweepX * 0.7, side * 26, flapZ * 0.75 - 1.0),
      project(5, side * 15, -0.5),
    ];
    painter.drawStroke(fin, {
      color: '#2ef2c2', color2: '#9cfaff', width: 1.25, alpha: 0.9 * bright, glow: 7, fill: true, fillAlpha: 0.14 * bright, closed: true,
    });
    // Internal flipper leading-edge bone line
    painter.drawStroke([fin[0], fin[1], fin[2]], { color: '#d8fff8', width: 0.8, alpha: 0.65 * bright, glow: 4 });

    // Rear rudder flippers gently trailing & steering
    const rearSwing = Math.sin(phase - 1.4) * 2.5;
    const rear = [
      project(-17, side * 8, -0.4),
      project(-25, side * 13.5, rearSwing - 1.2),
      project(-29, side * 9.5, rearSwing - 1.8),
      project(-21, side * 4.5, -0.6),
    ];
    painter.drawStroke(rear, {
      color: '#22cfa8', color2: '#5ce6ff', width: 1.0, alpha: 0.76 * bright, glow: 5, fill: true, fillAlpha: 0.12 * bright, closed: true,
    });
  }

  // 5. Sculpted 3D Head & Neck slightly lifted with glowing lateral eyes
  const headBob = Math.sin(phase * 0.5) * 1.1;
  const head = [
    project(19, -4.2, 0.5),
    project(26, -5.0, 2.2 + headBob),
    project(32, -2.6, 2.4 + headBob),
    project(33.5, 0, 1.8 + headBob),
    project(32, 2.6, 2.4 + headBob),
    project(26, 5.0, 2.2 + headBob),
    project(19, 4.2, 0.5),
  ];
  painter.drawStroke(head, {
    color: '#4af5cc', color2: '#c8fff4', width: 1.2, alpha: 0.92 * bright, glow: 6, fill: true, fillAlpha: 0.18 * bright, closed: true,
  });
  // Short tail tip
  painter.drawStroke([project(-21, 0, -0.4), project(-26, 0, -1.2)], { color: '#32d8b8', width: 1.0, alpha: 0.7 * bright, glow: 3 });

  const eL = project(29, -3.8, 3.0 + headBob);
  const eR = project(29, 3.8, 3.0 + headBob);
  painter.drawGlowDot(eL.x, eL.y, 1.05, '#fff8e0', 0.94 * bright);
  painter.drawGlowDot(eR.x, eR.y, 1.05, '#fff8e0', 0.94 * bright);
}

/**
 * Renders a crisp neon preview thumbnail for any built-in or user-drawn species inside a catalog card.
 */
export function renderSpeciesThumbnail(canvas, spec, NeonPainterClass) {
  const ctx = canvas.getContext('2d');
  const W = canvas.width;
  const H = canvas.height;
  ctx.fillStyle = '#03060a';
  ctx.fillRect(0, 0, W, H);

  const painter = new NeonPainterClass(ctx, 0.92);
  if (spec.shape === 'classic_ray') {
    ctx.save();
    ctx.translate(W * 0.5 - 120 * 0.62, H * 0.5 - 120 * 0.62);
    ctx.scale(0.62, 0.62);
    renderClassicRay(painter, { x: 126, y: 120, z: -10, heading: 0.25, pitch: 0.05, yawRate: 0, clock: 1.4 }, { cx: 0 });
    ctx.restore();
  } else if (spec.shape === 'turtle') {
    ctx.save();
    ctx.translate(W * 0.5 - 120 * 0.72, H * 0.5 - 120 * 0.72);
    ctx.scale(0.72, 0.72);
    renderNeonTurtle(painter, { x: 118, y: 120, z: -8, heading: 0.28, pitch: 0.08, yawRate: 0.1, clock: 1.1 }, { cx: 0 });
    ctx.restore();
  } else if (spec.layer === 1) {
    const mock = {
      spec, x: W * 0.5, y: H * 0.38, angle: 0, clock: 1.2,
      clocks: [0.4, 1.1, 2.0, 2.8, 3.6, 4.3, 1.5, 3.1],
    };
    renderNeonJelly(painter, mock, { cx: 0.1 });
  } else if (spec.layer === 2) {
    const mock = { spec, x: W * 0.46, y: H * 0.62, facing: 1, clock: 1.2 };
    renderNeonBenthic(painter, mock, 1.0);
  } else if (spec.vectors) {
    const s = Math.min(W / 230, H / 135) * 0.88;
    const cx = W * 0.52;
    const cy = H * 0.5;
    for (const layer of spec.vectors) {
      const pts = layer.points.map((p) => ({ x: cx + p.x * s, y: cy + p.y * s }));
      painter.drawStroke(pts, {
        ...layer.style,
        width: Math.max(0.9, (layer.style.width || 1.4) * 0.82),
        glow: 6,
      });
    }
  }
}

