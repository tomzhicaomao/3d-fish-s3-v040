// Exquisite jewelry-grade holographic 3D Christmas tree + silk-trail fireworks on pure black
import { TAU, clamp } from './neon-renderer.js';

const THEMES = [
  {
    name: '冰雪极光青白',
    core: '#0f5c78',
    needle: '#4cf0ff',
    needleHi: '#e6ffff',
    ribbon: '#ffffff',
    ribbon2: '#6bf2ff',
    ornaments: ['#fff4b0', '#ff8ce0', '#80f8ff', '#ffffff'],
    star: '#fff6c7',
    ring: '#33d6ff',
    fwPalette: ['#6cf6ff', '#ffffff', '#ffe88a', '#ff8ae0', '#8cb4ff'],
  },
  {
    name: '鎏金暖光圣诞',
    core: '#145c3c',
    needle: '#38f09c',
    needleHi: '#d9ffea',
    ribbon: '#ffe285',
    ribbon2: '#fff9e0',
    ornaments: ['#ff5e5e', '#ffd859', '#ffffff', '#ff9e47'],
    star: '#ffe678',
    ring: '#ffc45c',
    fwPalette: ['#ffe078', '#ff7059', '#ffffff', '#75ffc2', '#ffaa4f'],
  },
  {
    name: '赛博星云粉紫',
    core: '#4c1878',
    needle: '#d278ff',
    needleHi: '#a3f8ff',
    ribbon: '#ff7ee2',
    ribbon2: '#75f2ff',
    ornaments: ['#66f6ff', '#ffeb78', '#ff70cf', '#ffffff'],
    star: '#ffa8ec',
    ring: '#b866ff',
    fwPalette: ['#ff78de', '#66f6ff', '#d085ff', '#ffeb82', '#ffffff'],
  },
];

export class HolidayTreeScene {
  constructor() {
    this.themeIdx = 0;
    this.time = 0;
    this.nextAutoFw = 0.55;
    this.fireworks = [];

    // 36 depth-layered snowflakes
    this.snow = Array.from({ length: 36 }, () => ({
      x: Math.random() * 240,
      y: Math.random() * 240,
      vy: 8 + Math.random() * 17,
      r: 0.45 + Math.random() * 1.0,
      drift: Math.random() * TAU,
      alpha: 0.25 + Math.random() * 0.45,
    }));

    // 360 sculpted 3D stardust pine needles clustered into 7 organic drooping bough tiers
    this.needles = [];
    const tiers = 7;
    for (let i = 0; i < 360; i++) {
      const tier = i % tiers;
      const tierBase = (tier + 0.45) / tiers;
      const localU = Math.random();
      const yNorm = clamp(tierBase + (localU - 0.45) * (0.95 / tiers), 0.02, 0.99);
      const maxR = 4 + Math.pow(yNorm, 0.92) * 58;
      // Concentrate points near outer silhouette + subtle drooping bough tips
      const radialFill = 0.48 + 0.52 * Math.sqrt(Math.random());
      const angle = Math.random() * TAU;
      const boughFlute = 1 + 0.14 * Math.cos(angle * (5 + Math.floor(tier * 0.7)));
      this.needles.push({
        yNorm,
        angle,
        radius: maxR * radialFill * boughFlute,
        droop: radialFill * radialFill * 5.2,
        twinklePhase: Math.random() * TAU,
        twinkleSpd: 2.2 + Math.random() * 4.5,
        bright: radialFill > 0.82,
      });
    }

    // 38 breathing glowing ornaments arranged in golden spiral
    this.ornaments = Array.from({ length: 38 }, (_, i) => {
      const yNorm = 0.12 + Math.sqrt((i + 0.4) / 38) * 0.84;
      return {
        yNorm,
        angle: i * 2.39996,
        radius: 6 + Math.pow(yNorm, 0.92) * 57,
        colorIdx: i % 4,
        phase: Math.random() * TAU,
      };
    });

    // Base swirling stardust floor particles
    this.baseDust = Array.from({ length: 72 }, (_, i) => ({
      angle: (TAU * i) / 72,
      r: 22 + (i % 4) * 14 + Math.random() * 6,
      spd: (i % 2 === 0 ? 0.55 : -0.42) * (0.8 + Math.random() * 0.4),
      phase: Math.random() * TAU,
    }));
  }

  get theme() {
    return THEMES[this.themeIdx] || THEMES[0];
  }

  setTheme(idx) {
    this.themeIdx = clamp(idx, 0, THEMES.length - 1);
  }

  launchFirework(tx = null, ty = null) {
    if (this.fireworks.length >= 6) return;
    const pal = this.theme.fwPalette;
    const targetX = tx ?? (Math.random() > 0.5 ? 24 + Math.random() * 54 : 162 + Math.random() * 54);
    const targetY = ty ?? (24 + Math.random() * 76);
    const color = pal[Math.floor(Math.random() * pal.length)];
    const color2 = pal[Math.floor(Math.random() * pal.length)];
    const style = Math.floor(Math.random() * 3); // 0=chrysanthemum, 1=golden willow, 2=double-ring
    this.fireworks.push({
      exploded: false,
      flash: 0,
      x: targetX + (Math.random() - 0.5) * 12,
      y: 226,
      vx: (Math.random() - 0.5) * 6,
      vy: -Math.sqrt(2 * 96 * Math.max(40, 226 - targetY)) * 0.93,
      targetY,
      color,
      color2,
      style,
      trail: [],
      sparks: [],
    });
  }

  update(dt) {
    this.time += dt;
    this.nextAutoFw -= dt;
    if (this.nextAutoFw <= 0) {
      this.launchFirework();
      this.nextAutoFw = 0.85 + Math.random() * 1.35;
    }

    for (const s of this.snow) {
      s.y += s.vy * dt;
      s.x += Math.sin(this.time * 1.2 + s.drift) * 6.5 * dt;
      if (s.y > 236) { s.y = 4; s.x = Math.random() * 240; }
    }

    for (let i = this.fireworks.length - 1; i >= 0; i--) {
      const fw = this.fireworks[i];
      if (!fw.exploded) {
        fw.trail.push({ x: fw.x, y: fw.y });
        if (fw.trail.length > 8) fw.trail.shift();
        fw.x += fw.vx * dt;
        fw.y += fw.vy * dt;
        fw.vy += 96 * dt;
        if (fw.y <= fw.targetY || fw.vy >= -12) {
          fw.exploded = true;
          fw.flash = 1.0;
          const count = fw.style === 2 ? 42 : 34;
          for (let k = 0; k < count; k++) {
            const inner = fw.style === 2 && k >= 22;
            const ang = (TAU * (inner ? k - 22 : k)) / (inner ? 20 : (fw.style === 2 ? 22 : count)) + (Math.random() - 0.5) * 0.1;
            const spd = inner ? (18 + Math.random() * 12) : (fw.style === 1 ? 34 + Math.random() * 24 : 30 + Math.random() * 40);
            fw.sparks.push({
              x: fw.x, y: fw.y,
              vx: Math.cos(ang) * spd,
              vy: Math.sin(ang) * spd,
              life: 0,
              maxLife: fw.style === 1 ? (1.55 + Math.random() * 0.65) : (0.95 + Math.random() * 0.55),
              color: inner ? fw.color2 : fw.color,
              trail: [{ x: fw.x, y: fw.y }],
              gravity: fw.style === 1 ? 44 : 28,
              drag: fw.style === 1 ? 1.02 : 1.55,
            });
          }
        }
      } else {
        fw.flash = Math.max(0, fw.flash - dt * 5.2);
        let alive = 0;
        for (const sp of fw.sparks) {
          sp.life += dt;
          if (sp.life >= sp.maxLife) continue;
          alive++;
          sp.vx *= (1 - sp.drag * dt);
          sp.vy = sp.vy * (1 - sp.drag * dt) + sp.gravity * dt;
          sp.x += sp.vx * dt;
          sp.y += sp.vy * dt;
          sp.trail.push({ x: sp.x, y: sp.y });
          if (sp.trail.length > 6) sp.trail.shift();
        }
        if (alive === 0) this.fireworks.splice(i, 1);
      }
    }
  }

  render(painter) {
    const ctx = painter.ctx;
    ctx.fillStyle = '#000000';
    ctx.fillRect(0, 0, 240, 240);

    const th = this.theme;
    const cx = 120;
    const topY = 40;
    const treeH = 154;
    const baseY = topY + treeH;
    const spin = this.time * 0.68;

    // 1. Soft atmospheric radial tree aura (gives volumetric holographic depth!)
    ctx.save();
    ctx.globalCompositeOperation = 'lighter';
    const aura = ctx.createRadialGradient(cx, topY + treeH * 0.62, 6, cx, topY + treeH * 0.62, 74);
    aura.addColorStop(0, th.core + '55');
    aura.addColorStop(0.6, th.core + '18');
    aura.addColorStop(1, 'rgba(0,0,0,0)');
    ctx.fillStyle = aura;
    ctx.beginPath();
    ctx.arc(cx, topY + treeH * 0.62, 74, 0, TAU);
    ctx.fill();

    // Base floor holographic reflection glow
    const floorGlow = ctx.createRadialGradient(cx, baseY + 8, 4, cx, baseY + 8, 68);
    floorGlow.addColorStop(0, th.ring + '38');
    floorGlow.addColorStop(1, 'rgba(0,0,0,0)');
    ctx.fillStyle = floorGlow;
    ctx.beginPath();
    ctx.ellipse(cx, baseY + 8, 68, 15, 0, 0, TAU);
    ctx.fill();
    ctx.restore();

    // 2. Depth snow
    for (const s of this.snow) {
      painter.drawGlowDot(s.x, s.y, s.r * 0.65, '#dff6ff', s.alpha);
    }

    // 3. Multi-style silk-trail fireworks with ignition flash core
    for (const fw of this.fireworks) {
      if (!fw.exploded) {
        if (fw.trail.length >= 2) {
          painter.drawStroke(fw.trail, { color: fw.color, width: 1.2, alpha: 0.82, glow: 6 });
        }
        painter.drawGlowDot(fw.x, fw.y, 1.5, '#ffffff', 1.0);
      } else {
        if (fw.flash > 0.02) {
          painter.drawGlowDot(fw.x, fw.y, 7.5 * fw.flash, fw.color, fw.flash * 0.75);
        }
        for (const sp of fw.sparks) {
          if (sp.life >= sp.maxLife) continue;
          const frac = 1 - sp.life / sp.maxLife;
          const glitter = frac < 0.4 ? (0.35 + 0.65 * Math.abs(Math.sin(this.time * 32 + sp.x * 2))) : 1.0;
          if (sp.trail.length >= 2) {
            painter.drawStroke(sp.trail, {
              color: sp.color,
              width: 0.95 * frac + 0.28,
              alpha: frac * glitter * 0.88,
              glow: 6 * frac,
            });
          }
          painter.drawGlowDot(sp.x, sp.y, 0.9 * frac + 0.25, sp.color, frac * glitter);
        }
      }
    }

    // 4. Delicate swirling stardust vortex base
    for (const d of this.baseDust) {
      const a = d.angle + this.time * d.spd;
      const px = cx + Math.cos(a) * d.r;
      const py = baseY + 7 + Math.sin(a) * (d.r * 0.2);
      const depth = 0.35 + 0.65 * (Math.sin(a) * 0.5 + 0.5);
      const tw = 0.6 + 0.4 * Math.sin(this.time * 3.2 + d.phase);
      painter.drawGlowDot(px, py, 0.55 + depth * 0.45, th.ring, depth * tw * 0.72);
    }

    // 5. Delicate silhouette bough edge filigree (fine gossamer lines, not thick hoops!)
    for (let tier = 0; tier < 7; tier++) {
      const tNorm = (tier + 0.85) / 7;
      const yBase = topY + tNorm * treeH;
      const rBase = 7 + Math.pow(tNorm, 0.92) * 53;
      const flutes = 5 + Math.floor(tier * 0.7);
      const frontArc = [];
      for (let i = 0; i <= 32; i++) {
        const a = (Math.PI * i) / 32; // front-facing hemisphere only for clean transparency
        const worldA = a - spin * 0.1;
        const flute = 1 + 0.13 * Math.cos((a + spin) * flutes);
        const sinA = Math.sin(a);
        const cosA = Math.cos(a);
        const px = cx + cosA * rBase * flute * (1 + sinA * 0.12);
        const py = yBase + sinA * (rBase * 0.16) + (flute - 1) * 10;
        frontArc.push({ x: px, y: py });
      }
      painter.drawStroke(frontArc, {
        color: th.needle,
        color2: th.needleHi,
        width: 0.75,
        alpha: 0.44,
        glow: 5,
      });
    }

    // 6. 360 3D Stardust Pine Needles (creates lush, complete, jewel-like holographic volume)
    for (const n of this.needles) {
      const a = n.angle + spin;
      const sinA = Math.sin(a);
      const cosA = Math.cos(a);
      const persp = 1 + sinA * 0.15;
      const px = cx + cosA * n.radius * persp;
      const py = topY + n.yNorm * treeH + sinA * n.radius * 0.15 + n.droop;
      const depth = 0.25 + 0.75 * (sinA * 0.5 + 0.5);
      const tw = 0.55 + 0.45 * Math.sin(this.time * n.twinkleSpd + n.twinklePhase);
      painter.drawGlowDot(px, py, (n.bright ? 0.75 : 0.48) * (0.65 + 0.45 * depth), n.bright ? th.needleHi : th.needle, depth * tw * 0.85);
    }

    // 7. Dual gossamer spiral starlight ribbons + ascending light comet!
    const cometU = 1 - ((this.time * 0.28) % 1);
    for (let arm = 0; arm < 2; arm++) {
      const pts = [];
      const steps = 84;
      for (let i = 0; i <= steps; i++) {
        const u = i / steps;
        const a = u * TAU * 3.8 + spin + arm * Math.PI;
        const r = 2 + Math.pow(u, 0.94) * 60;
        const sinA = Math.sin(a);
        const cosA = Math.cos(a);
        pts.push({
          x: cx + cosA * r * (1 + sinA * 0.15),
          y: topY + u * treeH + sinA * r * 0.16,
          depth: 0.28 + 0.72 * (sinA * 0.5 + 0.5),
        });
      }
      for (let i = 0; i < steps; i += 3) {
        const seg = pts.slice(i, i + 4);
        const avgD = seg.reduce((acc, p) => acc + p.depth, 0) / seg.length;
        painter.drawStroke(seg, {
          color: arm === 0 ? th.ribbon : th.ribbon2,
          width: arm === 0 ? (0.45 + avgD * 0.85) : (0.35 + avgD * 0.6),
          alpha: 0.18 + avgD * 0.72,
          glow: 4 + avgD * 6,
        });
      }
      // Ascending glowing comet bead spiraling up to the star topper
      const ci = Math.min(steps, Math.floor(cometU * steps));
      const cp = pts[ci];
      if (cp) painter.drawGlowDot(cp.x, cp.y, 1.8, '#ffffff', 0.95);
    }

    // 8. Breathing 3D ornaments
    for (const o of this.ornaments) {
      const a = o.angle + spin;
      const sinA = Math.sin(a);
      const cosA = Math.cos(a);
      const px = cx + cosA * o.radius * (1 + sinA * 0.15);
      const py = topY + o.yNorm * treeH + sinA * o.radius * 0.15;
      const depth = 0.25 + 0.75 * (sinA * 0.5 + 0.5);
      const pulse = 0.62 + 0.38 * Math.sin(this.time * 3.4 + o.phase);
      painter.drawGlowDot(px, py, (0.8 + depth * 0.95) * pulse, th.ornaments[o.colorIdx], depth * pulse);
    }

    // 9. Jewelry-grade double-layered 5-point star topper + orbiting micro-sparks
    const starY = topY - 7;
    const starPulse = 0.86 + 0.14 * Math.sin(this.time * 3.8);
    const outerStar = [];
    const innerStar = [];
    for (let i = 0; i <= 10; i++) {
      const a = -Math.PI / 2 + (TAU * i) / 10;
      const rOut = (i % 2 === 0 ? 12 : 4.2) * starPulse;
      const rIn = (i % 2 === 0 ? 6.5 : 2.3) * starPulse;
      outerStar.push({ x: cx + Math.cos(a) * rOut, y: starY + Math.sin(a) * rOut });
      innerStar.push({ x: cx + Math.cos(a) * rIn, y: starY + Math.sin(a) * rIn });
    }
    painter.drawStroke(outerStar, { color: th.star, color2: '#ffffff', width: 1.25, alpha: 0.96, glow: 12, fill: true, fillAlpha: 0.28, closed: true });
    painter.drawStroke(innerStar, { color: '#ffffff', width: 0.9, alpha: 0.9, glow: 8, closed: true });
    // Fine diamond flare cross
    painter.drawStroke([{ x: cx - 19 * starPulse, y: starY }, { x: cx + 19 * starPulse, y: starY }], { color: '#ffffff', width: 0.75, alpha: 0.62, glow: 6 });
    painter.drawStroke([{ x: cx, y: starY - 19 * starPulse }, { x: cx, y: starY + 19 * starPulse }], { color: '#ffffff', width: 0.75, alpha: 0.62, glow: 6 });
    painter.drawGlowDot(cx, starY, 2.5 * starPulse, '#ffffff', 1.0);
    for (let k = 0; k < 5; k++) {
      const oa = this.time * 1.9 + (TAU * k) / 5;
      painter.drawGlowDot(cx + Math.cos(oa) * 14, starY + Math.sin(oa) * 5.5, 0.7, th.star, 0.7);
    }
  }
}
