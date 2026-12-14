// Non-contact hydrodynamic wake module with A/B switch:
// Mode A: 'vortex' (Point / Rankine Vortex kernels, O(N*V))
// Mode B: 'grid'   (16x16 coarse Eulerian velocity grid with diffusion & decay, O(G))

import { clamp } from './neon-renderer.js';

const GRID_N = 16;
const CELL_SIZE = 240 / GRID_N; // 15px per cell
const MAX_VORTICES = 28;

export class BioWakeField {
  constructor(mode = 'vortex') {
    this.mode = mode; // 'vortex' | 'grid'
    this.vortices = [];
    this.u = new Float32Array(GRID_N * GRID_N);
    this.v = new Float32Array(GRID_N * GRID_N);
    this.uTmp = new Float32Array(GRID_N * GRID_N);
    this.vTmp = new Float32Array(GRID_N * GRID_N);
    this.lastStepMs = 0;
  }

  setMode(mode) {
    if (mode !== 'vortex' && mode !== 'grid') return;
    this.mode = mode;
    this.reset();
  }

  reset() {
    this.vortices.length = 0;
    this.u.fill(0);
    this.v.fill(0);
  }

  /**
   * Injects a localized fluid impulse / shed vortex from a tail beat or passing large fish.
   * @param {number} x
   * @param {number} y
   * @param {number} vx - flow velocity X (px/s)
   * @param {number} vy - flow velocity Y (px/s)
   * @param {number} strength - 0.1..2.5
   * @param {number} radius - influence radius in px
   * @param {number} spin - signed circulation for vortex swirl (-1..1)
   * @param {string} sourceId - emitter id to avoid self-perturbation
   */
  emit(x, y, vx, vy, strength = 1.0, radius = 26, spin = 0, sourceId = '') {
    if (this.mode === 'vortex') {
      if (this.vortices.length >= MAX_VORTICES) {
        this.vortices.shift();
      }
      this.vortices.push({
        x, y,
        vx: clamp(vx, -55, 55),
        vy: clamp(vy, -55, 55),
        strength: clamp(strength, 0.1, 2.5),
        radius: clamp(radius, 12, 48),
        spin: clamp(spin, -1.5, 1.5),
        age: 0,
        ttl: 1.55 + strength * 0.45,
        sourceId,
      });
      return;
    }

    // Coarse grid injection (bilinear splat into 2x2 neighborhood)
    const gx = clamp(x / CELL_SIZE - 0.5, 0, GRID_N - 1.001);
    const gy = clamp(y / CELL_SIZE - 0.5, 0, GRID_N - 1.001);
    const ix = Math.floor(gx);
    const iy = Math.floor(gy);
    const fx = gx - ix;
    const fy = gy - iy;
    const scale = clamp(strength, 0.15, 2.2) * 0.55;
    const ivx = clamp(vx, -65, 65) * scale;
    const ivy = clamp(vy, -65, 65) * scale;

    const weights = [
      [ix, iy, (1 - fx) * (1 - fy)],
      [Math.min(GRID_N - 1, ix + 1), iy, fx * (1 - fy)],
      [ix, Math.min(GRID_N - 1, iy + 1), (1 - fx) * fy],
      [Math.min(GRID_N - 1, ix + 1), Math.min(GRID_N - 1, iy + 1), fx * fy],
    ];
    for (const [cx, cy, w] of weights) {
      const idx = cy * GRID_N + cx;
      this.u[idx] = clamp(this.u[idx] + ivx * w, -45, 45);
      this.v[idx] = clamp(this.v[idx] + ivy * w, -45, 45);
    }
  }

  step(dt, ambientCx = 0) {
    const t0 = performance.now();
    if (this.mode === 'vortex') {
      for (let i = this.vortices.length - 1; i >= 0; i--) {
        const vt = this.vortices[i];
        vt.age += dt;
        if (vt.age >= vt.ttl) {
          this.vortices.splice(i, 1);
          continue;
        }
        const drag = Math.exp(-dt * 1.4);
        vt.x += (vt.vx * 0.28 + ambientCx * 4) * dt;
        vt.y += vt.vy * 0.28 * dt;
        vt.vx *= drag;
        vt.vy *= drag;
        vt.radius += 7.5 * dt; // viscous core expansion
      }
      this.lastStepMs = performance.now() - t0;
      return;
    }

    // Coarse grid: 1-pass diffusive smoothing + exponential dissipation
    const decay = Math.exp(-dt * 1.65);
    const diff = clamp(dt * 2.2, 0.02, 0.22);
    const u = this.u, v = this.v, uT = this.uTmp, vT = this.vTmp;

    for (let y = 0; y < GRID_N; y++) {
      const yUp = Math.max(0, y - 1) * GRID_N;
      const yDn = Math.min(GRID_N - 1, y + 1) * GRID_N;
      const row = y * GRID_N;
      for (let x = 0; x < GRID_N; x++) {
        const idx = row + x;
        const xL = Math.max(0, x - 1);
        const xR = Math.min(GRID_N - 1, x + 1);
        const avgU = (u[row + xL] + u[row + xR] + u[yUp + x] + u[yDn + x]) * 0.25;
        const avgV = (v[row + xL] + v[row + xR] + v[yUp + x] + v[yDn + x]) * 0.25;
        uT[idx] = (u[idx] * (1 - diff) + avgU * diff) * decay;
        vT[idx] = (v[idx] * (1 - diff) + avgV * diff) * decay;
      }
    }
    this.u.set(uT);
    this.v.set(vT);
    this.lastStepMs = performance.now() - t0;
  }

  sample(x, y, excludeSourceId = '') {
    if (this.mode === 'vortex') {
      let fx = 0, fy = 0;
      for (let i = 0; i < this.vortices.length; i++) {
        const vt = this.vortices[i];
        if (excludeSourceId && vt.sourceId === excludeSourceId) continue;
        const dx = x - vt.x;
        const dy = y - vt.y;
        const r2 = dx * dx + dy * dy;
        const R = vt.radius;
        if (r2 > R * R * 2.4) continue;
        const life = 1 - vt.age / vt.ttl;
        const falloff = Math.exp(-r2 / (R * R * 0.85)) * life * vt.strength;
        // Jet translation + Rankine swirl component
        fx += vt.vx * falloff * 0.42;
        fy += vt.vy * falloff * 0.42;
        if (vt.spin !== 0 && r2 > 1.0) {
          const invR = 1 / Math.sqrt(r2 + 24);
          const swirl = vt.spin * 14 * falloff * invR;
          fx += -dy * swirl;
          fy += dx * swirl;
        }
      }
      return { x: clamp(fx, -32, 32), y: clamp(fy, -32, 32) };
    }

    // Bilinear sample from coarse grid
    const gx = clamp(x / CELL_SIZE - 0.5, 0, GRID_N - 1.001);
    const gy = clamp(y / CELL_SIZE - 0.5, 0, GRID_N - 1.001);
    const ix = Math.floor(gx);
    const iy = Math.floor(gy);
    const tx = gx - ix;
    const ty = gy - iy;
    const ix1 = Math.min(GRID_N - 1, ix + 1);
    const iy1 = Math.min(GRID_N - 1, iy + 1);

    const i00 = iy * GRID_N + ix;
    const i10 = iy * GRID_N + ix1;
    const i01 = iy1 * GRID_N + ix;
    const i11 = iy1 * GRID_N + ix1;

    const fx = (this.u[i00] * (1 - tx) + this.u[i10] * tx) * (1 - ty)
             + (this.u[i01] * (1 - tx) + this.u[i11] * tx) * ty;
    const fy = (this.v[i00] * (1 - tx) + this.v[i10] * tx) * (1 - ty)
             + (this.v[i01] * (1 - tx) + this.v[i11] * tx) * ty;
    return { x: clamp(fx, -32, 32), y: clamp(fy, -32, 32) };
  }

  renderDebug(ctx) {
    ctx.save();
    ctx.globalCompositeOperation = 'source-over';
    if (this.mode === 'vortex') {
      for (const vt of this.vortices) {
        const life = clamp(1 - vt.age / vt.ttl, 0, 1);
        ctx.strokeStyle = `rgba(90, 230, 255, ${(life * 0.36).toFixed(2)})`;
        ctx.lineWidth = 0.7;
        ctx.beginPath();
        ctx.arc(vt.x, vt.y, vt.radius * 0.5, 0, Math.PI * 2);
        ctx.stroke();

        ctx.strokeStyle = `rgba(120, 255, 220, ${(life * 0.55).toFixed(2)})`;
        ctx.beginPath();
        ctx.moveTo(vt.x, vt.y);
        ctx.lineTo(vt.x + vt.vx * 0.25, vt.y + vt.vy * 0.25);
        ctx.stroke();
      }
    } else {
      ctx.strokeStyle = 'rgba(100, 240, 220, 0.38)';
      ctx.lineWidth = 0.7;
      for (let y = 0; y < GRID_N; y++) {
        for (let x = 0; x < GRID_N; x++) {
          const idx = y * GRID_N + x;
          const u = this.u[idx], v = this.v[idx];
          if (Math.abs(u) + Math.abs(v) < 1.2) continue;
          const cx = (x + 0.5) * CELL_SIZE;
          const cy = (y + 0.5) * CELL_SIZE;
          ctx.beginPath();
          ctx.moveTo(cx, cy);
          ctx.lineTo(cx + u * 0.45, cy + v * 0.45);
          ctx.stroke();
        }
      }
    }
    ctx.restore();
  }
}
