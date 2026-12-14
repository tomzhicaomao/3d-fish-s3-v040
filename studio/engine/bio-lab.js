// Bio-Lab Prototype Controller:
// - Orchestrates the 14-creature 3-layer representative ecosystem
// - Exposes A/B toggles: softMode (analytic|verlet), wakeMode (vortex|grid), glowMode (layered|offscreen)
// - Renders regular 240x240 view and 4-way Prism Quad view with anti-blowout energy budgeting
// - Draws Debug Overlay (intent tags, sense rings, interaction links, wake vectors, frame P95)
// - Provides 60-second automated telemetry & A/B benchmark sampler

import { TAU, clamp } from './neon-renderer.js';
import { BioWakeField } from './bio-wake.js';
import { BioPainter, renderPrismQuadCanvas } from './bio-painter.js';
import { renderAnatomicalEntity } from './bio-anatomy-catalog.js';
import { BioEcosystem, LAB_ROSTER_IDS } from './bio-behavior.js';
import { renderReefDecorBack, renderReefDecorFront } from './reef-decor.js';

const INTENT_SHORT = {
  FOUNTAIN_SPLIT: 'SPLIT',
  STARTLE_WAVE: 'WAVE',
  FORAGE: 'FOOD',
  PAIR_PLAY: 'PAIR',
  PROBE_JELLY: 'PROBE',
  SCHOOL_COUZIN: 'SCHOOL',
  HOVER_OBSERVE: 'HOVER',
  CRUISE: 'CRUISE',
  PREDATOR_CRUISE: 'PATROL',
  LOW_PATROL: 'DIVE',
  DRIFT: 'DRIFT',
  WAKE_SWAY: 'SWAY',
  BENTHIC_EVADE: 'EVADE',
  FORAGE_FLOOR: 'FLOOR',
};

const LINK_COLORS = {
  FOUNTAIN_SPLIT: 'rgba(255, 174, 66, 0.78)',
  PAIR_PLAY: 'rgba(255, 108, 206, 0.82)',
  PROBE_JELLY: 'rgba(72, 240, 255, 0.80)',
  BENTHIC_EVADE: 'rgba(255, 82, 104, 0.85)',
};

export function percentile(arr, p) {
  if (!arr.length) return 0;
  const sorted = [...arr].sort((a, b) => a - b);
  const idx = Math.min(sorted.length - 1, Math.floor((p / 100) * sorted.length));
  return sorted[idx];
}

export class BioLabSession {
  constructor() {
    this.wakeField = new BioWakeField('vortex');
    this.eco = new BioEcosystem(this.wakeField, { softMode: 'analytic' });
    this.config = {
      softMode: 'analytic',  // 'analytic' | 'verlet'
      wakeMode: 'vortex',    // 'vortex' | 'grid'
      glowMode: 'layered',   // 'layered' | 'offscreen'
      prismQuad: false,
      debugOverlay: false,
      debugSense: true,
      debugLinks: true,
      debugWake: true,
    };

    this.sceneCanvas = null;
    this.sceneCtx = null;
    this.painter = null;

    this.stepMsWindow = [];
    this.renderMsWindow = [];
    this.totalMsWindow = [];
    this.lastStepMs = 0;
    this.lastRenderMs = 0;
  }

  setConfig(partial) {
    Object.assign(this.config, partial);
    if (partial.softMode) this.eco.softMode = partial.softMode;
    if (partial.wakeMode) this.wakeField.setMode(partial.wakeMode);
  }

  reset() {
    this.eco.buildRepresentativeRoster(LAB_ROSTER_IDS);
    this.stepMsWindow.length = 0;
    this.renderMsWindow.length = 0;
    this.totalMsWindow.length = 0;
  }

  loadSpecs(specs) {
    this.eco.buildFromSpecs(specs);
    this.stepMsWindow.length = 0;
    this.renderMsWindow.length = 0;
    this.totalMsWindow.length = 0;
  }

  triggerGlassTap(x, y) {
    this.eco.triggerGlassTap(x, y);
  }

  step(dt, world, foods, speedBoost = 1.0) {
    const t0 = performance.now();
    this.eco.step(dt, world, foods, speedBoost);
    this.lastStepMs = performance.now() - t0;
    this.stepMsWindow.push(this.lastStepMs);
    if (this.stepMsWindow.length > 180) this.stepMsWindow.shift();
  }

  _ensureSceneCanvas() {
    if (!this.sceneCanvas && typeof document !== 'undefined') {
      this.sceneCanvas = document.createElement('canvas');
      this.sceneCanvas.width = 240;
      this.sceneCanvas.height = 240;
      this.sceneCtx = this.sceneCanvas.getContext('2d');
    }
    return this.sceneCtx;
  }

  render(targetCtx, world, activeDecor, foods, bubbles, tapRipples, glowBoost = 1.0, rainDrops = null) {
    const t0 = performance.now();
    const isQuad = this.config.prismQuad;
    const drawCtx = isQuad ? (this._ensureSceneCanvas() || targetCtx) : targetCtx;

    if (!this.painter || this.painter.mainCtx !== drawCtx) {
      this.painter = new BioPainter(drawCtx);
    }

    const densityFactor = clamp(1.0 - Math.max(0, this.eco.agents.length - 8) * 0.032, 0.72, 1.0);
    this.painter.configure({
      glowBoost,
      glowMode: this.config.glowMode,
      viewScale: isQuad ? 0.62 : 1.0,
      densityFactor,
    });
    this.painter.beginFrame();

    // Background reef decor & bubbles
    renderReefDecorBack(this.painter, activeDecor, world.time, world);
    for (const b of bubbles) {
      const ring = [];
      for (let i = 0; i <= 10; i++) {
        const a = (TAU * i) / 10;
        ring.push({ x: b.x + Math.cos(a) * b.r, y: b.y + Math.sin(a) * b.r });
      }
      this.painter.drawStroke(ring, { color: '#7bf0ff', width: 0.7, alpha: 0.34, glow: 3, closed: true, role: 'detail' });
    }

    // Optional rain ripples at water surface
    if (rainDrops && rainDrops.length) {
      for (const r of rainDrops) {
        if (r.y < 22) {
          this.painter.drawStroke([{ x: r.x, y: r.y - 4 }, { x: r.x, y: r.y }], {
            color: '#9cf5ff', width: 0.85, alpha: 0.65, glow: 3, role: 'detail',
          });
        } else {
          const a = clamp(1 - r.ripple / 15, 0, 1);
          this.painter.drawStroke([{ x: r.x - r.ripple, y: 22 }, { x: r.x + r.ripple, y: 22 }], {
            color: '#7eeeff', width: 0.85, alpha: a * 0.6, glow: 4, role: 'detail',
          });
        }
      }
    }

    for (const f of foods) {
      this.painter.drawGlowDot(f.x, f.y, 1.7, f.sinking ? '#ffaa44' : '#ffe866', 0.92);
    }

    // Depth-sorted back-to-front anatomical rendering across ALL 25 species & custom vectors
    const sorted = [...this.eco.agents].sort((a, b) => (b.z || 0) - (a.z || 0));
    for (const a of sorted) {
      renderAnatomicalEntity(this.painter, a, world);
    }

    renderReefDecorFront(this.painter, activeDecor, world.time, world);

    // Glass tap ripples
    for (const rp of tapRipples) {
      const ring = [];
      for (let i = 0; i <= 24; i++) {
        const a = (TAU * i) / 24;
        ring.push({ x: rp.x + Math.cos(a) * rp.r, y: rp.y + Math.sin(a) * rp.r });
      }
      this.painter.drawStroke(ring, { color: '#7cf5ff', width: 1.0, alpha: rp.alpha * 0.85, glow: 5, closed: true, role: 'detail' });
    }

    // Debug overlay (drawn on scene before quad projection or directly on flat view)
    if (this.config.debugOverlay && !isQuad) {
      this.renderDebugOverlay(drawCtx);
    }

    if (isQuad && this.sceneCanvas) {
      renderPrismQuadCanvas(targetCtx, this.sceneCanvas);
      if (this.config.debugOverlay) {
        this._renderHudOnly(targetCtx);
      }
    }

    this.lastRenderMs = performance.now() - t0;
    this.renderMsWindow.push(this.lastRenderMs);
    this.totalMsWindow.push(this.lastStepMs + this.lastRenderMs);
    if (this.renderMsWindow.length > 180) {
      this.renderMsWindow.shift();
      this.totalMsWindow.shift();
    }
  }

  renderDebugOverlay(ctx) {
    ctx.save();
    ctx.globalCompositeOperation = 'source-over';

    if (this.config.debugWake) {
      this.wakeField.renderDebug(ctx);
    }

    if (this.config.debugSense) {
      ctx.setLineDash([2, 3]);
      ctx.lineWidth = 0.6;
      for (const a of this.eco.agents) {
        if (a.archetype === 'tetra' && !a.id.endsWith('_0')) continue; // avoid cluttering 5 overlapping tetra rings
        ctx.strokeStyle = a.isPredator ? 'rgba(255, 110, 130, 0.25)' : 'rgba(90, 230, 255, 0.16)';
        ctx.beginPath();
        ctx.arc(a.x, a.y, a.senseRadius, 0, TAU);
        ctx.stroke();
      }
      ctx.setLineDash([]);
    }

    if (this.config.debugLinks) {
      ctx.lineWidth = 1.0;
      for (const lk of this.eco.links) {
        ctx.strokeStyle = LINK_COLORS[lk.type] || 'rgba(180,255,255,0.6)';
        ctx.beginPath();
        ctx.moveTo(lk.ax, lk.ay);
        ctx.lineTo(lk.bx, lk.by);
        ctx.stroke();
      }
    }

    // Intent tags + compact alert/curiosity bar
    ctx.font = '600 7px ui-monospace, SFMono-Regular, monospace';
    ctx.textAlign = 'center';
    for (const a of this.eco.agents) {
      const label = INTENT_SHORT[a.intent] || a.intent;
      const ly = clamp(a.y - 11, 16, 232);
      ctx.fillStyle = a.alert > 0.5 ? '#ff7b89' : (a.intent === 'PAIR_PLAY' ? '#ff9ee0' : '#aef8ff');
      ctx.fillText(label, a.x, ly);

      // Tiny alert indicator bar
      if (a.alert > 0.15) {
        ctx.fillStyle = 'rgba(255, 85, 108, 0.85)';
        ctx.fillRect(a.x - 6, ly + 2, 12 * a.alert, 1.5);
      }
    }

    ctx.restore();
    this._renderHudOnly(ctx);
  }

  _renderHudOnly(ctx) {
    const p95 = percentile(this.totalMsWindow, 95);
    const avg = this.totalMsWindow.length
      ? this.totalMsWindow.reduce((s, v) => s + v, 0) / this.totalMsWindow.length
      : 0;
    ctx.save();
    ctx.globalCompositeOperation = 'source-over';
    ctx.fillStyle = 'rgba(4, 10, 18, 0.72)';
    ctx.fillRect(4, 4, 152, 24);
    ctx.strokeStyle = 'rgba(80, 220, 255, 0.32)';
    ctx.lineWidth = 0.7;
    ctx.strokeRect(4, 4, 152, 24);
    ctx.fillStyle = p95 < 8 ? '#6ef8d4' : '#ff8a65';
    ctx.font = '600 8px ui-monospace, SFMono-Regular, monospace';
    ctx.textAlign = 'left';
    ctx.fillText(`N=${this.eco.agents.length} ${avg.toFixed(2)}ms P95:${p95.toFixed(2)}ms`, 8, 14);
    ctx.fillStyle = '#9fd8f0';
    ctx.fillText(`S:${this.config.softMode[0].toUpperCase()} W:${this.config.wakeMode[0].toUpperCase()} G:${this.config.glowMode[0].toUpperCase()} ${this.config.prismQuad ? 'QUAD' : 'FLAT'}`, 8, 24);
    ctx.restore();
  }

  /**
   * Runs a deterministic 60-second automated telemetry benchmark (3600 frames @ 60fps).
   * If renderCtx is provided, also measures full Canvas + JS P95 frame time.
   */
  runAutomatedReport({
    durationSec = 60,
    fps = 60,
    renderCtx = null,
    activeDecor = 'lush_grass',
    glowBoost = 1.0,
  } = {}) {
    const prevDebug = this.config.debugOverlay;
    this.config.debugOverlay = false;
    this.reset();

    const totalFrames = Math.round(durationSec * fps);
    const dt = 1 / fps;
    const simWorld = { time: 0, cx: 0.12, cy: 0, tx: 0.2, nextCurrent: 6, meals: 0 };
    const simFoods = [];
    const simBubbles = Array.from({ length: 12 }, (_, i) => ({
      x: 20 + i * 18, y: (i * 29) % 220, vy: 10, r: 1.0,
    }));

    const stepSamples = [];
    const renderSamples = [];
    const totalSamples = [];

    for (let f = 0; f < totalFrames; f++) {
      simWorld.time += dt;
      if (f === 600 || f === 1800 || f === 3000) {
        // Periodic gentle stimuli: glass tap or sinking/floating food to exercise full ecology
        if (f === 1800) {
          this.triggerGlassTap(120, 108);
        } else {
          simFoods.push({ x: 80 + (f % 90), y: 24, sinking: f === 3000, active: true, age: 0 });
        }
      }
      for (let i = simFoods.length - 1; i >= 0; i--) {
        const fd = simFoods[i];
        if (!fd.active) { simFoods.splice(i, 1); continue; }
        fd.age += dt;
        fd.y = Math.min(fd.sinking ? 208 : 172, fd.y + (fd.sinking ? 26 : 7) * dt);
        if (fd.age > 20) simFoods.splice(i, 1);
      }

      const t0 = performance.now();
      this.eco.step(dt, simWorld, simFoods, 1.0);
      const t1 = performance.now();
      if (renderCtx) {
        this.render(renderCtx, simWorld, activeDecor, simFoods, simBubbles, [], glowBoost);
      }
      const t2 = performance.now();

      const sMs = t1 - t0;
      const rMs = renderCtx ? (t2 - t1) : 0;
      stepSamples.push(sMs);
      if (renderCtx) renderSamples.push(rMs);
      totalSamples.push(sMs + rMs);
    }

    this.config.debugOverlay = prevDebug;
    const m = this.eco.metrics;
    const delays = m.startleDelaysMs;
    const avgDelay = delays.length ? delays.reduce((a, b) => a + b, 0) / delays.length : 0;
    const wallTurnRatio = m.totalTurns > 0 ? (m.wallBounceTurns / m.totalTurns) : 0;

    return {
      config: { ...this.config },
      creatureCount: this.eco.agents.length,
      durationSec,
      frames: totalFrames,
      events: { ...m.events },
      startleWaveDelayMs: {
        count: delays.length,
        avg: Number(avgDelay.toFixed(1)),
        min: delays.length ? Number(Math.min(...delays).toFixed(1)) : 0,
        max: delays.length ? Number(Math.max(...delays).toFixed(1)) : 0,
      },
      mechanicalWallTurnRatio: Number((wallTurnRatio * 100).toFixed(1)),
      totalTurns: m.totalTurns,
      wallBounceTurns: m.wallBounceTurns,
      cornerStuckCount: m.cornerStuckCount,
      highFreqFlipCount: m.highFreqFlipCount,
      intentDistribution: { ...m.intentSamples },
      timingMs: {
        stepAvg: Number((stepSamples.reduce((a, b) => a + b, 0) / stepSamples.length).toFixed(3)),
        stepP95: Number(percentile(stepSamples, 95).toFixed(3)),
        renderP95: renderCtx ? Number(percentile(renderSamples, 95).toFixed(3)) : null,
        totalP95: Number(percentile(totalSamples, 95).toFixed(3)),
      },
    };
  }
}
