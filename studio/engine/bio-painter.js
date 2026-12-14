// Anti-blowout Neon + Anatomical Painter with A/B switch:
// Mode A: 'layered'   (Energy-budgeted lighten layers with role-based halo caps & dark eye backing)
// Mode B: 'offscreen' (Per-entity offscreen canvas compositing to prevent intra-entity blowout, then blit)

import { TAU, clamp } from './neon-renderer.js';

export class BioPainter {
  constructor(ctx, opts = {}) {
    this.mainCtx = ctx;
    this.ctx = ctx;
    this.glowBoost = opts.glowBoost ?? 1.0;
    this.glowMode = opts.glowMode ?? 'layered'; // 'layered' | 'offscreen'
    this.viewScale = opts.viewScale ?? 1.0; // <1 in Prism quad view -> tighter halo budget
    this.densityFactor = opts.densityFactor ?? 1.0; // attenuates halo when 12-15 entities on screen
    this.offCanvas = null;
    this.offCtx = null;
    this.inEntityOffscreen = false;
    this.strokeCount = 0;
  }

  configure({ glowBoost, glowMode, viewScale, densityFactor } = {}) {
    if (glowBoost !== undefined) this.glowBoost = glowBoost;
    if (glowMode !== undefined) this.glowMode = glowMode;
    if (viewScale !== undefined) this.viewScale = viewScale;
    if (densityFactor !== undefined) this.densityFactor = densityFactor;
  }

  ensureOffscreen() {
    if (!this.offCanvas && typeof document !== 'undefined') {
      this.offCanvas = document.createElement('canvas');
      this.offCanvas.width = 240;
      this.offCanvas.height = 240;
      this.offCtx = this.offCanvas.getContext('2d');
    }
    return this.offCtx;
  }

  beginFrame() {
    this.strokeCount = 0;
  }

  beginEntity() {
    if (this.glowMode === 'offscreen') {
      const octx = this.ensureOffscreen();
      if (octx) {
        octx.clearRect(0, 0, 240, 240);
        this.ctx = octx;
        this.inEntityOffscreen = true;
      }
    }
  }

  endEntity(alpha = 1.0) {
    if (this.inEntityOffscreen && this.offCanvas) {
      const mctx = this.mainCtx;
      mctx.globalCompositeOperation = 'source-over';
      mctx.globalAlpha = clamp(alpha, 0, 1);
      mctx.drawImage(this.offCanvas, 0, 0);
      mctx.globalAlpha = 1.0;
      this.ctx = this.mainCtx;
      this.inEntityOffscreen = false;
    }
  }

  _buildSmoothPath(ctx, pts, closed) {
    ctx.beginPath();
    ctx.moveTo(pts[0].x, pts[0].y);
    if (pts.length === 2) {
      ctx.lineTo(pts[1].x, pts[1].y);
    } else {
      for (let i = 1; i < pts.length - 1; i++) {
        const mx = (pts[i].x + pts[i + 1].x) * 0.5;
        const my = (pts[i].y + pts[i + 1].y) * 0.5;
        ctx.quadraticCurveTo(pts[i].x, pts[i].y, mx, my);
      }
      const last = pts[pts.length - 1];
      ctx.lineTo(last.x, last.y);
    }
    if (closed) ctx.closePath();
  }

  /**
   * Role-aware energy-budgeted neon stroke + optional anatomical gradient fill.
   * role: 'body' | 'fin' | 'membrane' | 'detail' | 'gill' | 'tentacle'
   */
  drawStroke(pts, {
    color = '#48f0ff',
    color2 = null,
    gradAxis = 'along', // 'along' | 'dorsal' (vertical dorsal-to-ventral gradient)
    width = 1.3,
    alpha = 1.0,
    glow = 6,
    fill = false,
    fillAlpha = 0.16,
    closed = false,
    role = 'body',
  } = {}) {
    if (!pts || pts.length < 2 || alpha <= 0.008) return;
    this.strokeCount++;
    const ctx = this.ctx;
    ctx.lineCap = 'round';
    ctx.lineJoin = 'round';

    // Hardware-accelerated fast path:
    // Avoid Skia GPU 'lighten' texture-barrier stalls by using 'source-over' for structural passes
    // and strictly energy-capped 'lighter' (native additive blend) for soft neon halos.
    const useSourceOver = this.inEntityOffscreen;

    // Only allocate linear gradients for primary body/membrane fills to minimize GC & Skia shader churn
    let style = color;
    if (color2 && (role === 'body' || role === 'membrane')) {
      let x0, y0, x1, y1;
      if (gradAxis === 'dorsal') {
        let minY = Infinity, maxY = -Infinity, cx = 0;
        for (let i = 0; i < pts.length; i++) {
          cx += pts[i].x;
          if (pts[i].y < minY) minY = pts[i].y;
          if (pts[i].y > maxY) maxY = pts[i].y;
        }
        cx /= pts.length;
        x0 = cx; y0 = minY; x1 = cx; y1 = maxY + 0.1;
      } else {
        const a = pts[0], b = pts[pts.length - 1];
        x0 = a.x; y0 = a.y; x1 = b.x; y1 = b.y;
      }
      const grad = ctx.createLinearGradient(x0, y0, x1, y1);
      grad.addColorStop(0, color);
      grad.addColorStop(1, color2);
      style = grad;
    }

    // Energy budget coefficients by role & view scale
    const scaleAtten = clamp(this.viewScale, 0.52, 1.0);
    const boost = clamp(this.glowBoost, 0.45, 1.4) * this.densityFactor * scaleAtten;

    const roleHaloCap =
      role === 'detail' || role === 'gill' ? 0.0 :
      role === 'membrane' || role === 'tentacle' ? 0.48 :
      role === 'fin' ? 0.58 : 0.92;

    const roleCoreWhite =
      role === 'body' ? 0.18 :
      role === 'fin' ? 0.08 : 0.0;

    this._buildSmoothPath(ctx, pts, closed);

    // 1. Optional anatomical translucent fill (30% organic body volume)
    if (fill) {
      ctx.globalCompositeOperation = 'source-over';
      ctx.globalAlpha = clamp(alpha * fillAlpha * (useSourceOver ? 1.15 : 0.9), 0, 0.36);
      ctx.fillStyle = style;
      ctx.fill();
    }

    // 2. Single-pass energy-budgeted neon halo (strictly capped to prevent additive washout)
    if (glow > 0 && roleHaloCap > 0.1) {
      const hMul = boost * roleHaloCap * clamp(glow / 9, 0.3, 1.0);
      ctx.globalCompositeOperation = useSourceOver ? 'source-over' : 'lighter';
      ctx.globalAlpha = clamp(alpha * 0.14 * hMul, 0, 0.24);
      ctx.strokeStyle = color;
      ctx.lineWidth = width * (2.2 * scaleAtten + 0.45);
      ctx.stroke();
    }

    // 3. Crisp neon structural core (70% cyber-neon crispness)
    ctx.globalCompositeOperation = 'source-over';
    ctx.globalAlpha = clamp(alpha * 0.94, 0, 1);
    ctx.strokeStyle = style;
    ctx.lineWidth = Math.max(0.55, width * (0.85 + 0.15 * scaleAtten));
    ctx.stroke();

    // 4. Subtle inner highlight filament (only on primary structural edges)
    if (roleCoreWhite > 0.01) {
      ctx.globalAlpha = clamp(alpha * roleCoreWhite * scaleAtten, 0, 0.24);
      ctx.strokeStyle = '#e8ffff';
      ctx.lineWidth = Math.max(0.35, width * 0.28);
      ctx.stroke();
    }

    ctx.globalAlpha = 1.0;
  }

  /**
   * Draws an anatomical eye with dark backing, neon iris ring, and gaze-tracked pupil glint.
   */
  drawAnatomicalEye(x, y, r, gazeX, gazeY, irisColor = '#6ef6ff', alpha = 1.0) {
    if (alpha <= 0.02) return;
    const ctx = this.ctx;
    ctx.save();
    // Dark sclera/pupil backing via source-over so eye stays legible against glowing body
    ctx.globalCompositeOperation = 'source-over';
    ctx.globalAlpha = clamp(alpha * 0.88, 0, 1);
    ctx.fillStyle = '#040911';
    ctx.beginPath();
    ctx.arc(x, y, r * 1.15, 0, TAU);
    ctx.fill();

    // Neon iris ring
    ctx.globalCompositeOperation = 'source-over';
    ctx.strokeStyle = irisColor;
    ctx.lineWidth = Math.max(0.65, r * 0.42);
    ctx.globalAlpha = clamp(alpha * 0.92, 0, 1);
    ctx.beginPath();
    ctx.arc(x, y, r * 0.95, 0, TAU);
    ctx.stroke();

    // Gaze-tracked pupil offset (clamped inside iris)
    const ox = clamp(gazeX, -1, 1) * r * 0.42;
    const oy = clamp(gazeY, -1, 1) * r * 0.42;
    ctx.fillStyle = '#02050a';
    ctx.beginPath();
    ctx.arc(x + ox, y + oy, r * 0.52, 0, TAU);
    ctx.fill();

    // Crisp specular catchlight on gaze side
    ctx.fillStyle = '#ffffff';
    ctx.globalAlpha = clamp(alpha * 0.95, 0, 1);
    ctx.beginPath();
    ctx.arc(x + ox * 0.65 + r * 0.22, y + oy * 0.65 - r * 0.24, Math.max(0.45, r * 0.28), 0, TAU);
    ctx.fill();
    ctx.restore();
  }

  drawGlowDot(x, y, r, color, alpha = 1.0) {
    if (alpha <= 0.008) return;
    const ctx = this.ctx;
    ctx.globalCompositeOperation = this.inEntityOffscreen ? 'source-over' : 'lighter';
    const rad = r * 2.1 * clamp(this.glowBoost, 0.5, 1.3) * clamp(this.viewScale, 0.6, 1.0);
    const g = ctx.createRadialGradient(x, y, 0, x, y, rad);
    g.addColorStop(0, '#ffffff');
    g.addColorStop(0.35, color);
    g.addColorStop(1, 'rgba(0,0,0,0)');
    ctx.globalAlpha = clamp(alpha * 0.85, 0, 1);
    ctx.fillStyle = g;
    ctx.beginPath();
    ctx.arc(x, y, rad, 0, TAU);
    ctx.fill();
    ctx.globalAlpha = 1.0;
    ctx.globalCompositeOperation = 'source-over';
  }
}

/**
 * Renders a 240x240 source canvas into a 4-way holographic Pepper's Ghost Prism Quad view
 * (top, bottom, left, right views facing inward toward the pyramid apex).
 */
export function renderPrismQuadCanvas(targetCtx, sourceCanvas) {
  targetCtx.save();
  targetCtx.globalCompositeOperation = 'source-over';
  targetCtx.fillStyle = '#010306';
  targetCtx.fillRect(0, 0, 240, 240);

  const qSize = 86;
  const offset = 74; // distance from center (120,120) to each quadrant center
  const quads = [
    { cx: 120, cy: 120 - offset, rot: 0 },            // Top
    { cx: 120, cy: 120 + offset, rot: Math.PI },      // Bottom
    { cx: 120 - offset, cy: 120, rot: -Math.PI / 2 }, // Left
    { cx: 120 + offset, cy: 120, rot: Math.PI / 2 },  // Right
  ];

  for (const q of quads) {
    targetCtx.save();
    targetCtx.translate(q.cx, q.cy);
    targetCtx.rotate(q.rot);
    // Horizontal mirror for real 45-deg prism reflection accuracy
    targetCtx.scale(-1, 1);
    targetCtx.drawImage(sourceCanvas, -qSize * 0.5, -qSize * 0.5, qSize, qSize);
    targetCtx.restore();
  }

  // Subtle pyramid reflection guides & center apex reticle
  targetCtx.strokeStyle = 'rgba(72, 220, 255, 0.14)';
  targetCtx.lineWidth = 0.7;
  targetCtx.beginPath();
  targetCtx.moveTo(0, 0); targetCtx.lineTo(240, 240);
  targetCtx.moveTo(240, 0); targetCtx.lineTo(0, 240);
  targetCtx.stroke();

  targetCtx.fillStyle = 'rgba(8, 16, 26, 0.85)';
  targetCtx.beginPath();
  targetCtx.arc(120, 120, 16, 0, TAU);
  targetCtx.fill();
  targetCtx.strokeStyle = 'rgba(90, 230, 255, 0.25)';
  targetCtx.stroke();

  targetCtx.restore();
}
