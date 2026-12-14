// High-precision neon vector fish workshop -> exports directly to FluidSwimmer skeletal engine
import { NeonPainter } from './neon-renderer.js';

const STORAGE_KEY = 'cyberfish_studio_vector_fish_v1';

const CANVAS_SIZE = 360;
const TRACE_TEMPLATES = {
  none: null,
  tropical: [
    [{ x: 294, y: 180 }, { x: 243, y: 126 }, { x: 168, y: 111 }, { x: 102, y: 141 }, { x: 54, y: 114 }, { x: 72, y: 180 }, { x: 54, y: 246 }, { x: 102, y: 219 }, { x: 168, y: 249 }, { x: 243, y: 234 }, { x: 294, y: 180 }],
  ],
  betta: [
    [{ x: 288, y: 180 }, { x: 228, y: 141 }, { x: 150, y: 144 }, { x: 84, y: 93 }, { x: 39, y: 144 }, { x: 48, y: 180 }, { x: 39, y: 216 }, { x: 84, y: 267 }, { x: 150, y: 216 }, { x: 228, y: 219 }, { x: 288, y: 180 }],
  ],
  manta: [
    [{ x: 291, y: 180 }, { x: 222, y: 147 }, { x: 165, y: 78 }, { x: 114, y: 141 }, { x: 39, y: 180 }, { x: 114, y: 219 }, { x: 165, y: 282 }, { x: 222, y: 213 }, { x: 291, y: 180 }],
  ],
};

export class VectorDrawer {
  constructor(canvas, onChange) {
    this.canvas = canvas;
    this.ctx = canvas.getContext('2d');
    this.onChange = onChange;
    this.strokes = [];
    this.activeStroke = null;
    this.color = '#3ee8ff';
    this.width = 2.0;
    this.fillMode = false;
    this.template = 'tropical';
    this.bindEvents();
    this.render();
  }

  bindEvents() {
    const getPos = (e) => {
      const r = this.canvas.getBoundingClientRect();
      return {
        x: ((e.clientX - r.left) * CANVAS_SIZE) / r.width,
        y: ((e.clientY - r.top) * CANVAS_SIZE) / r.height,
      };
    };

    this.canvas.addEventListener('pointerdown', (e) => {
      e.preventDefault();
      this.canvas.setPointerCapture(e.pointerId);
      const p = getPos(e);
      this.activeStroke = {
        points: [p],
        style: {
          color: this.color,
          width: this.width,
          glow: 9,
          fill: this.fillMode,
          fillAlpha: this.fillMode ? 0.2 : 0,
          closed: this.fillMode,
        },
      };
      this.strokes.push(this.activeStroke);
      this.render();
    });

    this.canvas.addEventListener('pointermove', (e) => {
      if (!this.activeStroke) return;
      e.preventDefault();
      const p = getPos(e);
      const pts = this.activeStroke.points;
      const prev = pts[pts.length - 1];
      if (Math.hypot(p.x - prev.x, p.y - prev.y) >= 3.2) {
        pts.push(p);
        this.render();
      }
    });

    const endStroke = () => {
      if (!this.activeStroke) return;
      if (this.activeStroke.points.length < 2) {
        // Turn single tap into a small glowing dot/eye ring
        const p = this.activeStroke.points[0];
        this.activeStroke.points = [
          { x: p.x - 2, y: p.y }, { x: p.x, y: p.y - 2 },
          { x: p.x + 2, y: p.y }, { x: p.x, y: p.y + 2 }, { x: p.x - 2, y: p.y },
        ];
        this.activeStroke.style.closed = true;
      }
      this.activeStroke = null;
      this.render();
      this.onChange?.();
    };
    this.canvas.addEventListener('pointerup', endStroke);
    this.canvas.addEventListener('pointercancel', endStroke);
  }

  undo() {
    this.strokes.pop();
    this.render();
  }

  clear() {
    this.strokes = [];
    this.render();
  }

  setTemplate(name) {
    this.template = name;
    this.render();
  }

  render() {
    const ctx = this.ctx;
    ctx.fillStyle = '#05080d';
    ctx.fillRect(0, 0, CANVAS_SIZE, CANVAS_SIZE);

    // Subtle alignment guide (head -> right)
    ctx.save();
    ctx.strokeStyle = 'rgba(130, 180, 210, 0.14)';
    ctx.setLineDash([5, 5]);
    ctx.beginPath();
    ctx.moveTo(20, 180); ctx.lineTo(340, 180);
    ctx.moveTo(180, 24); ctx.lineTo(180, 336);
    ctx.stroke();
    ctx.fillStyle = 'rgba(140, 210, 230, 0.38)';
    ctx.font = '13px system-ui';
    ctx.fillText('← 鱼尾', 18, 170);
    ctx.fillText('鱼头 →', 298, 170);
    ctx.restore();

    // Optional faint trace template
    const tpl = TRACE_TEMPLATES[this.template];
    if (tpl) {
      ctx.save();
      ctx.strokeStyle = 'rgba(120, 225, 255, 0.22)';
      ctx.lineWidth = 1.2;
      ctx.setLineDash([5, 5]);
      for (const poly of tpl) {
        ctx.beginPath();
        poly.forEach((p, i) => (i === 0 ? ctx.moveTo(p.x, p.y) : ctx.lineTo(p.x, p.y)));
        ctx.stroke();
      }
      ctx.restore();
    }

    const painter = new NeonPainter(ctx, 1.0);
    for (const s of this.strokes) {
      painter.drawStroke(s.points, s.style);
    }
  }

  /**
   * Normalizes strokes to local fish coordinates [-90..90] x [-55..55]
   * so FluidSwimmer can apply spine-wave deformation & 3D perspective turns.
   */
  exportNormalizedFish(name) {
    if (!this.strokes.length) return null;
    let minX = CANVAS_SIZE, maxX = 0, minY = CANVAS_SIZE, maxY = 0;
    for (const s of this.strokes) {
      for (const p of s.points) {
        minX = Math.min(minX, p.x); maxX = Math.max(maxX, p.x);
        minY = Math.min(minY, p.y); maxY = Math.max(maxY, p.y);
      }
    }
    const cx = (minX + maxX) * 0.5;
    const cy = (minY + maxY) * 0.5;
    const span = Math.max(40, maxX - minX, (maxY - minY) * 1.35);
    const scale = 172 / span;

    const layers = this.strokes.map((s) => ({
      points: s.points.map((p) => ({
        x: Math.round((p.x - cx) * scale * 10) / 10,
        y: Math.round((p.y - cy) * scale * 10) / 10,
      })),
      style: { ...s.style, width: Math.max(1.1, s.style.width * 0.72) },
    }));

    return {
      id: 'vec_' + Date.now().toString(36),
      name: name || '手绘荧光鱼',
      layer: 0,
      primary: this.strokes[0].style.color,
      accent: this.strokes[this.strokes.length - 1].style.color,
      scale: 0.22,
      speed: 16,
      flex: 1.05,
      vectors: layers,
    };
  }
}

export function loadSavedVectorFish() {
  try {
    const raw = JSON.parse(localStorage.getItem(STORAGE_KEY) || '[]');
    if (!Array.isArray(raw)) return [];
    return raw.filter((item) => (
      item && typeof item === 'object' &&
      typeof item.id === 'string' && item.id.length > 0 &&
      Array.isArray(item.vectors) && item.vectors.length > 0 &&
      item.vectors.every((v) => v && Array.isArray(v.points) && v.points.length >= 2)
    ));
  } catch {
    return [];
  }
}

export function saveVectorFish(fishObj) {
  const list = loadSavedVectorFish().filter((f) => f.id !== fishObj.id);
  list.unshift(fishObj);
  localStorage.setItem(STORAGE_KEY, JSON.stringify(list.slice(0, 24)));
  return list;
}

export function deleteVectorFish(id) {
  const list = loadSavedVectorFish().filter((f) => f.id !== id);
  localStorage.setItem(STORAGE_KEY, JSON.stringify(list));
  return list;
}

// --- .vfish Binary Compression & Serialization (< 500B for ESP32-S3) ---
const VFISH_MAX_STROKES = 12;
const VFISH_MAX_VERTS = 100;
const VFISH_COORD_RANGE = 100.0;

function perpDist(p, a, b) {
  const dx = b.x - a.x, dy = b.y - a.y;
  const lenSq = dx * dx + dy * dy;
  if (lenSq < 1e-9) return Math.hypot(p.x - a.x, p.y - a.y);
  const t = Math.max(0, Math.min(1, ((p.x - a.x) * dx + (p.y - a.y) * dy) / lenSq));
  return Math.hypot(p.x - (a.x + t * dx), p.y - (a.y + t * dy));
}

function douglasPeucker(pts, eps) {
  if (pts.length <= 2) return pts.slice();
  let maxD = -1, idx = 0;
  const end = pts.length - 1;
  for (let i = 1; i < end; i++) {
    const d = perpDist(pts[i], pts[0], pts[end]);
    if (d > maxD) { maxD = d; idx = i; }
  }
  if (maxD > eps) {
    const left = douglasPeucker(pts.slice(0, idx + 1), eps);
    const right = douglasPeucker(pts.slice(idx), eps);
    return left.slice(0, -1).concat(right);
  }
  return [pts[0], pts[end]];
}

// Closed-loop-safe simplification: split at farthest vertex so closed contours never collapse
function simplifyStroke(pts, eps, closed) {
  if (!closed || pts.length <= 4) return douglasPeucker(pts, eps);
  const isLoop = Math.hypot(pts[0].x - pts[pts.length - 1].x, pts[0].y - pts[pts.length - 1].y) < 3.0;
  if (!isLoop) return douglasPeucker(pts, eps);
  let farIdx = 1, maxD = -1;
  for (let i = 1; i < pts.length - 1; i++) {
    const d = Math.hypot(pts[i].x - pts[0].x, pts[i].y - pts[0].y);
    if (d > maxD) { maxD = d; farIdx = i; }
  }
  return douglasPeucker(pts.slice(0, farIdx + 1), eps).slice(0, -1).concat(douglasPeucker(pts.slice(farIdx), eps));
}

function hexToRgb565(hex) {
  const m = String(hex || '#3ee8ff').replace('#', '');
  const n = parseInt(m.length === 3 ? m.split('').map((c) => c + c).join('') : m, 16) || 0x3ee8ff;
  const r = (n >> 16) & 255, g = (n >> 8) & 255, b = n & 255;
  return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
}

function crc16Ccitt(bytes, startOffset) {
  let crc = 0xFFFF;
  for (let i = startOffset; i < bytes.length; i++) {
    crc ^= bytes[i] << 8;
    for (let b = 0; b < 8; b++) {
      crc = (crc & 0x8000) ? ((crc << 1) ^ 0x1021) & 0xFFFF : (crc << 1) & 0xFFFF;
    }
  }
  return crc;
}

/**
 * Compresses & packs a normalized vector fish into the .vfish binary protocol:
 * Header (28B): magic("VFSH") + ver(1) + flags(1) + layer(1) + strokeCount(1)
 *               + coordRange_x10(u16 LE) + name(16B UTF-8) + crc16(u16 LE over payload)
 * Stroke (4B + 2*N B): rgb565(u16 LE) + styleByte(width4b|closed1b|fill1b|glow2b) + ptCount(u8) + int8_t[x,y]...
 */
export function packVfishBinary(fishObj) {
  const raw = Array.isArray(fishObj?.vectors) ? fishObj.vectors : [];
  if (!raw.length) throw new Error('手绘鱼不包含有效笔画');

  let kept = raw.filter((s) => s && Array.isArray(s.points) && s.points.length >= 2);
  if (kept.length > VFISH_MAX_STROKES) {
    const score = (s) => {
      let len = 0;
      for (let i = 1; i < s.points.length; i++) {
        len += Math.hypot(s.points[i].x - s.points[i - 1].x, s.points[i].y - s.points[i - 1].y);
      }
      return len + (s.style?.closed ? 50 : 0);
    };
    kept = [kept[0], ...kept.slice(1).sort((a, b) => score(b) - score(a)).slice(0, VFISH_MAX_STROKES - 1)];
  }

  let eps = 1.8;
  let packedStrokes = [];
  for (let iter = 0; iter < 12; iter++) {
    packedStrokes = kept.map((s) => {
      const closed = Boolean(s.style?.closed || s.style?.fill);
      const simp = simplifyStroke(s.points, eps, closed);
      const qpts = simp.map((p) => ({
        qx: Math.max(-127, Math.min(127, Math.round((p.x / VFISH_COORD_RANGE) * 127))),
        qy: Math.max(-127, Math.min(127, Math.round((p.y / VFISH_COORD_RANGE) * 127))),
      }));
      return { style: s.style || {}, closed, qpts };
    });
    const totalVerts = packedStrokes.reduce((a, s) => a + s.qpts.length, 0);
    if (totalVerts <= VFISH_MAX_VERTS) break;
    eps *= 1.32;
  }

  // Hard cap vertices in degenerate cases
  let totalVerts = 0;
  for (const s of packedStrokes) {
    const avail = Math.max(2, VFISH_MAX_VERTS - totalVerts);
    if (s.qpts.length > avail) s.qpts = s.qpts.slice(0, avail);
    totalVerts += s.qpts.length;
  }

  const totalBytes = 28 + packedStrokes.reduce((a, s) => a + 4 + s.qpts.length * 2, 0);
  const buf = new Uint8Array(totalBytes);
  const dv = new DataView(buf.buffer);

  // Header
  buf[0] = 0x56; buf[1] = 0x46; buf[2] = 0x53; buf[3] = 0x48; // "VFSH"
  buf[4] = 1; // version
  buf[5] = 0; // flags
  buf[6] = Math.min(2, Math.max(0, fishObj.layer || 0));
  buf[7] = packedStrokes.length;
  dv.setUint16(8, Math.round(VFISH_COORD_RANGE * 10), true);

  const nameBytes = new TextEncoder().encode(String(fishObj.name || '手绘鱼')).slice(0, 15);
  buf.set(nameBytes, 10);

  let off = 28;
  for (const s of packedStrokes) {
    const c565 = hexToRgb565(s.style.color);
    const wNibble = Math.max(1, Math.min(15, Math.round((s.style.width || 1.8) * 3)));
    const glowBits = Math.min(3, Math.round((s.style.glow ?? 8) / 4));
    const styleByte = (wNibble & 0x0F) | (s.closed ? 0x10 : 0) | (s.style.fill ? 0x20 : 0) | ((glowBits & 0x03) << 6);
    dv.setUint16(off, c565, true);
    buf[off + 2] = styleByte;
    buf[off + 3] = s.qpts.length;
    off += 4;
    for (const q of s.qpts) {
      dv.setInt8(off++, q.qx);
      dv.setInt8(off++, q.qy);
    }
  }

  const crc = crc16Ccitt(buf, 28);
  dv.setUint16(26, crc, true);

  let hex = '';
  for (let i = 0; i < buf.length; i++) hex += buf[i].toString(16).padStart(2, '0');

  return { bytes: buf, hex, byteLength: buf.length, strokeCount: packedStrokes.length, vertexCount: totalVerts, eps };
}
