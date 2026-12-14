// Soft-tissue secondary lag motion module with A/B switch:
// Mode A: 'analytic' (damped traveling phase-lag wave driven by anchor kinematics + wake sample)
// Mode B: 'verlet'   (distance-constrained Verlet spring chain with fluid drag + wake coupling)

import { clamp } from './neon-renderer.js';

export class SoftChain {
  /**
   * @param {number} count - number of nodes (including root anchor 0)
   * @param {number} segLen - rest segment length in world px
   * @param {object} opts
   */
  constructor(count, segLen, opts = {}) {
    this.count = count;
    this.segLen = segLen;
    this.damping = opts.damping ?? 0.88;
    this.waveFreq = opts.waveFreq ?? 3.6;
    this.waveK = opts.waveK ?? 4.8;
    this.waveAmp = opts.waveAmp ?? 3.2;
    this.phaseOffset = opts.phaseOffset ?? Math.random() * 6.28;
    this.stiffness = opts.stiffness ?? 0.35; // directional rest bias (0=free tentacle, 0.5=fin ray)
    this.gravityY = opts.gravityY ?? 0;

    this.pts = [];
    this.prev = [];
    this.initialized = false;
    for (let i = 0; i < count; i++) {
      this.pts.push({ x: 0, y: 0 });
      this.prev.push({ x: 0, y: 0 });
    }
    this.lagVx = 0;
    this.lagVy = 0;
  }

  reset(rootX, rootY, dirX, dirY) {
    for (let i = 0; i < this.count; i++) {
      const px = rootX + dirX * this.segLen * i;
      const py = rootY + dirY * this.segLen * i;
      this.pts[i].x = px;
      this.pts[i].y = py;
      this.prev[i].x = px;
      this.prev[i].y = py;
    }
    this.initialized = true;
  }

  /**
   * Updates chain points in world space.
   * @param {'analytic'|'verlet'} mode
   * @param {number} dt
   * @param {number} time
   * @param {number} rootX
   * @param {number} rootY
   * @param {number} dirX - unit rest direction X (e.g. tail backward or tentacle downward)
   * @param {number} dirY - unit rest direction Y
   * @param {number} anchorVx - anchor velocity X
   * @param {number} anchorVy - anchor velocity Y
   * @param {{x:number,y:number}} flow - ambient + wake flow at chain
   * @param {number} energy - 0.3..2.0 modulation (tail beat / pulse / startle)
   */
  update(mode, dt, time, rootX, rootY, dirX, dirY, anchorVx, anchorVy, flow, energy = 1.0) {
    const safeDt = clamp(dt, 0.004, 0.04);
    if (!this.initialized) {
      this.reset(rootX, rootY, dirX, dirY);
    }

    // Perpendicular unit vector to rest direction
    const nx = -dirY;
    const ny = dirX;

    if (mode === 'analytic') {
      // Exponentially lagged anchor velocity gives inertia drag without iterative solver
      const alpha = 1 - Math.exp(-safeDt * 4.5);
      this.lagVx += (anchorVx - this.lagVx) * alpha;
      this.lagVy += (anchorVy - this.lagVy) * alpha;
      const relVx = (flow.x - this.lagVx) * 0.14;
      const relVy = (flow.y - this.lagVy) * 0.14;

      this.pts[0].x = rootX;
      this.pts[0].y = rootY;
      for (let i = 1; i < this.count; i++) {
        const u = i / (this.count - 1);
        const u2 = u * u;
        const dist = this.segLen * i;
        const w1 = Math.sin(time * this.waveFreq - this.waveK * u + this.phaseOffset);
        const w2 = Math.sin(time * (this.waveFreq * 1.65) - this.waveK * 1.45 * u + this.phaseOffset * 1.3);
        const lateral = (w1 * 0.78 + w2 * 0.22) * this.waveAmp * energy * (0.2 + 0.8 * u2);
        const dragX = clamp(relVx * u2 * 3.2, -dist * 0.65, dist * 0.65);
        const dragY = clamp((relVy + this.gravityY * 0.2) * u2 * 3.2, -dist * 0.65, dist * 0.65);
        const px = rootX + dirX * dist + nx * lateral + dragX;
        const py = rootY + dirY * dist + ny * lateral + dragY;
        this.pts[i].x = px;
        this.pts[i].y = py;
        this.prev[i].x = px;
        this.prev[i].y = py;
      }
      return this.pts;
    }

    // Mode B: Verlet spring chain (3 constraint iterations)
    this.pts[0].x = rootX;
    this.pts[0].y = rootY;
    this.prev[0].x = rootX;
    this.prev[0].y = rootY;

    const dt2 = safeDt * safeDt;
    const damp = clamp(this.damping, 0.72, 0.96);

    for (let i = 1; i < this.count; i++) {
      const p = this.pts[i];
      const pr = this.prev[i];
      const vx = (p.x - pr.x) * damp;
      const vy = (p.y - pr.y) * damp;
      pr.x = p.x;
      pr.y = p.y;

      const u = i / (this.count - 1);
      const restX = rootX + dirX * this.segLen * i;
      const restY = rootY + dirY * this.segLen * i;
      const flutter = Math.sin(time * this.waveFreq - this.waveK * u + this.phaseOffset)
        * this.waveAmp * 14 * energy * (0.3 + 0.7 * u);

      const ax = (restX - p.x) * this.stiffness * 36 + nx * flutter + flow.x * 3.2;
      const ay = (restY - p.y) * this.stiffness * 36 + ny * flutter + flow.y * 3.2 + this.gravityY * 18;

      p.x += vx + ax * dt2;
      p.y += vy + ay * dt2;
    }

    // Distance constraint relaxation
    for (let iter = 0; iter < 3; iter++) {
      this.pts[0].x = rootX;
      this.pts[0].y = rootY;
      for (let i = 1; i < this.count; i++) {
        const a = this.pts[i - 1];
        const b = this.pts[i];
        let dx = b.x - a.x;
        let dy = b.y - a.y;
        const d = Math.hypot(dx, dy) || 0.0001;
        const diff = (d - this.segLen) / d;
        if (i === 1) {
          b.x -= dx * diff;
          b.y -= dy * diff;
        } else {
          a.x += dx * diff * 0.25;
          a.y += dy * diff * 0.25;
          b.x -= dx * diff * 0.75;
          b.y -= dy * diff * 0.75;
        }
      }
    }
    return this.pts;
  }
}
