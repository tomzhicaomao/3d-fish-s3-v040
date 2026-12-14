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
    return JSON.parse(localStorage.getItem(STORAGE_KEY) || '[]');
  } catch {
    return [];
  }
}

export function saveVectorFish(fishObj) {
  const list = loadSavedVectorFish();
  list.unshift(fishObj);
  localStorage.setItem(STORAGE_KEY, JSON.stringify(list.slice(0, 24)));
  return list;
}

export function deleteVectorFish(id) {
  const list = loadSavedVectorFish().filter((f) => f.id !== id);
  localStorage.setItem(STORAGE_KEY, JSON.stringify(list));
  return list;
}
