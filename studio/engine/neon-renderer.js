// Final Organic 2.5D/3D Neon Marine Engine
// 1. Max Blending ('lighten') + crisp silhouette core + minimalist 3D dual-wall thickness outline (zero paper-flat look, zero fake rings, zero white blowout)
// 2. Horizontal X-Z 24-node Distance-Constrained Spine Chain + Angular Constraint for long fish (arowana, shark, whale shark, eel, barracuda) -> always dorsal-up, silky horizontal U/S turns
// 3. 2.5D Skeletal Mesh Skinning + horizontal phase-delayed yaw turn + dual-wall thickness for side-profile & hand-drawn fish
// 4. Full 3D orthonormal basis & wing-flap projection for wide-winged creatures (Classic Ray, Manta, 3D Sea Turtle)
// 5. Organic Soul: Burst-and-Coast gait, individual temperament (calm/lively/social), mid-tank curious turns, seabed plant pecking & subtle mouth breath bubbles

export const TAU = Math.PI * 2;
export const clamp = (x, a, b) => Math.max(a, Math.min(b, x));
export const smoothstep = (x) => { const t = clamp(x, 0, 1); return t * t * (3 - 2 * t); };
export const approach = (a, b, d) => a + clamp(b - a, -d, d);
export const wrapAngle = (a) => Math.atan2(Math.sin(a), Math.cos(a));

const LONG_SHAPES = new Set(['arowana', 'shark', 'whaleshark', 'eel', 'barracuda']);

function deform25DPoint(p, phase, ampScale) {
  const rear = clamp((86 - p.x) / 178, 0, 1);
  const bend = (0.35 + 8.6 * rear * rear) * ampScale * Math.sin(phase - 5.1 * rear);
  const slope = -(17.2 * rear * Math.sin(phase - 5.1 * rear) - 5.1 * (0.35 + 8.6 * rear * rear) * Math.cos(phase - 5.1 * rear)) * ampScale / 178;
  const fin = clamp((Math.abs(p.y) - 22) / 28, 0, 1);
  const finWave = fin * 2.2 * ampScale * Math.sin(phase - 3.7 * rear - 0.8);
  return {
    x: p.x - p.y * slope * 0.5,
    y: p.y + bend + finWave,
  };
}

/**
 * Max-Blending ('lighten') neon vector painter:
 * Crisp core silhouette + softly attenuated halo, zero additive blowout.
 */
export class NeonPainter {
  constructor(ctx, glowBoost = 1.0) {
    this.ctx = ctx;
    this.glowBoost = glowBoost;
  }

  drawStroke(pts, {
    color = '#48f0ff',
    color2 = null,
    width = 1.5,
    alpha = 1.0,
    glow = 8,
    fill = false,
    fillAlpha = 0.14,
    closed = false,
  } = {}) {
    if (!pts || pts.length < 2 || alpha <= 0.005) return;
    const ctx = this.ctx;
    ctx.save();
    ctx.globalCompositeOperation = 'lighten';
    ctx.lineCap = 'round';
    ctx.lineJoin = 'round';

    const buildPath = () => {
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
    };

    let strokeStyle = color;
    if (color2) {
      const a = pts[0], b = pts[pts.length - 1];
      const grad = ctx.createLinearGradient(a.x, a.y, b.x, b.y);
      grad.addColorStop(0, color);
      grad.addColorStop(1, color2);
      strokeStyle = grad;
    }

    if (fill) {
      buildPath();
      ctx.globalAlpha = clamp(alpha * fillAlpha, 0, 1);
      ctx.fillStyle = strokeStyle;
      ctx.fill();
    }

    if (glow > 0) {
      const boost = clamp(this.glowBoost, 0.4, 1.5);
      buildPath();
      ctx.globalAlpha = clamp(alpha * 0.11 * boost, 0, 0.34);
      ctx.strokeStyle = strokeStyle;
      ctx.lineWidth = width * 3.3;
      ctx.stroke();

      buildPath();
      ctx.globalAlpha = clamp(alpha * 0.23 * boost, 0, 0.52);
      ctx.strokeStyle = strokeStyle;
      ctx.lineWidth = width * 1.8;
      ctx.stroke();
    }

    buildPath();
    ctx.globalAlpha = clamp(alpha * 0.96, 0, 1);
    ctx.strokeStyle = strokeStyle;
    ctx.lineWidth = width;
    ctx.stroke();

    buildPath();
    ctx.globalAlpha = clamp(alpha * 0.26, 0, 0.42);
    ctx.strokeStyle = '#ffffff';
    ctx.lineWidth = Math.max(0.45, width * 0.35);
    ctx.stroke();

    ctx.restore();
  }

  drawGlowDot(x, y, r, color, alpha = 1.0) {
    if (alpha <= 0.005) return;
    const ctx = this.ctx;
    ctx.save();
    ctx.globalCompositeOperation = 'lighten';
    const rad = r * 2.5 * clamp(this.glowBoost, 0.5, 1.4);
    const g = ctx.createRadialGradient(x, y, 0, x, y, rad);
    g.addColorStop(0, '#ffffff');
    g.addColorStop(0.32, color);
    g.addColorStop(1, 'rgba(0,0,0,0)');
    ctx.globalAlpha = clamp(alpha, 0, 1);
    ctx.fillStyle = g;
    ctx.beginPath();
    ctx.arc(x, y, rad, 0, TAU);
    ctx.fill();
    ctx.restore();
  }
}

export class FluidSwimmer {
  constructor(spec, customVector = null, slotIndex = 0, slotTotal = 5) {
    this.spec = spec;
    this.customVector = customVector;
    this.layer = spec.layer; // 0=mid fish, 1=top jelly, 2=bottom benthic
    this.scale = spec.scale || 0.20;
    this.isPredator = Boolean(spec.predator);
    this.isLarge = Boolean(spec.large);
    this.isClassicRay = spec.shape === 'classic_ray';
    this.isNeonTurtle = spec.shape === 'turtle';
    this.isFlatWing = spec.shape === 'manta' || this.isNeonTurtle || this.isClassicRay;
    this.isLongBody = !this.isFlatWing && LONG_SHAPES.has(spec.shape);
    this.bodyRadius = (this.isLarge ? 30 : 17) * (this.scale / 0.24);

    // Individual personality traits for organic, non-mechanical behavior!
    const traits = ['calm', 'lively', 'social'];
    this.temperament = this.isPredator ? 'lively' : traits[(slotIndex + Math.floor(Math.random() * 3)) % 3];
    const traitSpeed = this.temperament === 'lively' ? 1.12 : (this.temperament === 'calm' ? 0.88 : 1.0);

    this.clock = Math.random() * 10;
    this.cruise = (spec.speed || 16) * 1.25 * traitSpeed * (0.92 + Math.random() * 0.16);
    this.speed = this.cruise;
    this.chew = 0;
    this.growth = 1.0;

    // Dedicated vertical altitude lane (Y) + gentle Z depth lane
    const laneFrac = (slotIndex + 0.5) / Math.max(1, slotTotal);
    this.homeY = 44 + laneFrac * 124;
    this.homeZ = this.isFlatWing ? ((slotIndex % 3) - 1) * 18 : ((slotIndex % 3) - 1) * 12;

    this.cruiseDir = (slotIndex % 2 === 0) ? 1 : -1;
    this.facing = this.cruiseDir;
    this.heading = this.cruiseDir > 0 ? 0 : Math.PI; // Horizontal X-Z yaw angle
    this.yawRate = 0;
    this.pitch = 0;
    this.roll = 0;

    // 2.5D horizontal turn state (for side-profile fish)
    this.turning = false;
    this.turnElapsed = 0;
    this.turnDuration = 0.48;
    this.turnFrom = this.facing;
    this.turnTo = this.facing;
    this.turnCooldown = 0;

    this.x = this.cruiseDir > 0 ? (38 + (slotIndex * 29) % 66) : (202 - (slotIndex * 29) % 66);
    this.y = this.homeY;
    this.z = this.homeZ;
    this.vx = this.cruiseDir * this.cruise;
    this.vy = 0;

    // 24-node HORIZONTAL X-Z Distance-Constrained Spine Chain (for long-bodied fish, always dorsal-up!)
    this.spineCount = 24;
    this.spine = [];
    const seg0 = (192 * this.scale) / (this.spineCount - 1);
    const hx = Math.cos(this.heading), hz = Math.sin(this.heading);
    for (let i = 0; i < this.spineCount; i++) {
      this.spine.push({
        x: this.x - hx * seg0 * i,
        y: this.y,
        z: this.z - hz * seg0 * i,
      });
    }

    this.goalY = clamp(this.homeY + (Math.random() - 0.5) * 28, 42, 174);
    this.goalTimer = 2.5 + Math.random() * 4.0;

    // Organic curiosity, mid-tank spontaneous turns, plant pecking, social schooling & breath bubbles
    this.pauseTimer = 0;
    this.nextSpontaneous = 3.5 + Math.random() * 6.5;
    this.peckTimer = 0;
    this.buddy = null;
    this.buddyTimer = 0;
    this.nextBreathBubble = 2.5 + Math.random() * 5.0;

    // Burst-and-Coast gait
    this.gaitPeriod = (this.isLarge ? 2.9 : 2.1) * (this.temperament === 'calm' ? 1.25 : 0.92) + Math.random() * 0.7;
    this.gaitTime = Math.random() * this.gaitPeriod;
    this.tailAmp = 0.85;
    this.wobbleSeed = Math.random() * 100;

    // Predator chase (non-lethal) & glass-tap states
    this.chaseTimer = 0;
    this.chaseCooldown = 3.5 + Math.random() * 4.5;
    this.chaseTarget = null;
    this.fleeTimer = 0;
    this.fleeFrom = null;
    this.startleTimer = 0;
    this.startleFrom = null;
    this.curiousTimer = 0;
    this.curiousPoint = null;
    this.wake = []; // mouth breath bubbles + burst micro-bubbles

    if (this.layer === 1) {
      this.x = 48 + ((slotIndex * 63) % 144);
      this.y = 44 + (slotIndex % 2) * 38;
      this.vx = 0; this.vy = 0;
      this.goalX = 48 + Math.random() * 144;
      this.goalY = 42 + Math.random() * 88;
      this.angle = 0;
      this.clocks = Array.from({ length: 8 }, () => Math.random() * 12);
    } else if (this.layer === 2) {
      this.facing = Math.random() > 0.5 ? 1 : -1;
      this.x = 46 + ((slotIndex * 71) % 148);
      this.y = 202 + (slotIndex % 2) * 8;
      this.vx = this.facing * 10;
      this.goalX = 38 + Math.random() * 164;
      this.pauseTimer = 0;
    }
  }

  triggerGlassTap(tapX, tapY) {
    if (this.layer !== 0) return;
    if (Math.hypot(this.x - tapX, this.y - tapY) > 165) return;
    this.startleTimer = 1.25;
    this.startleFrom = { x: tapX, y: tapY };
    this.pauseTimer = 0;
    this.peckTimer = 0;
    this.curiousTimer = 3.5;
    this.curiousPoint = { x: clamp(tapX, 46, 194), y: clamp(tapY, 46, 174) };
  }

  /**
   * 24-node HORIZONTAL X-Z Distance-Constrained Spine Chain with Angular Constraint.
   * Bends smoothly in the horizontal water plane (dorsal fin ALWAYS upright, zero somersaults!).
   */
  updateHorizontalSpineChain() {
    this.spine[0].x = this.x;
    this.spine[0].y = this.y;
    this.spine[0].z = this.z;

    const seg = (192 * this.scale * this.growth) / (this.spineCount - 1);
    const maxYawJoint = this.spec.shape === 'eel' ? 0.24 : 0.17; // strict horizontal angular constraint
    let prevYaw = wrapAngle(this.heading + Math.PI);

    for (let i = 1; i < this.spineCount; i++) {
      const prev = this.spine[i - 1];
      const cur = this.spine[i];
      let yaw = Math.atan2(cur.z - prev.z, cur.x - prev.x);
      const diff = wrapAngle(yaw - prevYaw);
      if (Math.abs(diff) > maxYawJoint) {
        yaw = wrapAngle(prevYaw + Math.sign(diff) * maxYawJoint);
      }
      // Smoothly follow vertical altitude Y with gentle pitch damping
      const dy = clamp(cur.y - prev.y, -seg * 0.28, seg * 0.28);
      const horizSeg = Math.sqrt(Math.max(0.01, seg * seg - dy * dy));
      cur.x = prev.x + Math.cos(yaw) * horizSeg;
      cur.z = prev.z + Math.sin(yaw) * horizSeg;
      cur.y = prev.y + dy * 0.94;
      prevYaw = yaw;
    }
  }

  emitMouthBubble() {
    if (this.wake.length >= 6) return;
    const headDir = this.isLongBody ? Math.cos(this.heading) : this.facing;
    const mx = this.x + headDir * (65 * this.scale);
    const my = this.y - 2;
    this.wake.push({ x: mx, y: my, r: 0.55 + Math.random() * 0.55, alpha: 0.62, vx: (Math.random() - 0.5) * 3 });
  }

  step(dt, time, world, peers, foods, speedBoost = 1.0) {
    const sDt = dt * speedBoost;
    if (this.chew > 0) this.chew = Math.max(0, this.chew - dt);

    // Layer 1: Jellyfish
    if (this.layer === 1) {
      const dist = Math.hypot(this.goalX - this.x, this.goalY - this.y);
      if (dist < 16 || Math.random() < 0.005) {
        this.goalX = 42 + Math.random() * 156;
        this.goalY = 40 + Math.random() * 96;
      }
      let sepY = 0;
      for (const o of peers) {
        if (o === this) continue;
        const d = Math.hypot(this.x - o.x, this.y - o.y);
        if (d < 44 && d > 0.5) sepY += ((this.y - o.y) / d) * 8;
      }
      const pulse = -0.21 * Math.cos(this.clock * Math.PI * 0.5 - 0.85);
      const spd = 5.4 * clamp(dist / 24, 0.55, 1.0);
      this.vx = approach(this.vx, ((this.goalX - this.x) / Math.max(dist, 1)) * spd + world.cx * 2.4, 5.2 * sDt);
      this.vy = approach(this.vy, ((this.goalY - this.y) / Math.max(dist, 1)) * spd + pulse * 16 + sepY, 5.2 * sDt);
      this.x = clamp(this.x + this.vx * sDt, 28, 212);
      this.y = clamp(this.y + this.vy * sDt, 34, 165);
      this.clock += sDt * 1.38;
      for (let i = 0; i < 8; i++) this.clocks[i] += sDt * (1.08 + (i % 3) * 0.16);
      this.angle += (-this.vx * 0.035 + world.cx * 0.06 - this.angle) * (1 - Math.exp(-sDt * 1.8));
      return;
    }

    // Layer 2: Benthic shrimp & crabs
    if (this.layer === 2) {
      this.clock += sDt * 5.4;
      let sinkFood = null, bestD = 1e9;
      for (const f of foods) {
        if (!f.active || !f.sinking) continue;
        const d = Math.abs(f.x - this.x);
        if (d < bestD) { bestD = d; sinkFood = f; }
      }
      if (sinkFood) {
        this.goalX = sinkFood.x;
        if (Math.hypot(sinkFood.x - this.x, sinkFood.y - this.y) < 16) {
          sinkFood.active = false;
          this.chew = 0.8;
          world.meals++;
        }
      } else if (Math.abs(this.goalX - this.x) < 6) {
        this.pauseTimer -= sDt;
        if (this.pauseTimer <= 0) {
          this.goalX = 34 + Math.random() * 172;
          this.pauseTimer = 0.7 + Math.random() * 1.8;
        }
      }
      const dx = this.goalX - this.x;
      const targetVx = Math.abs(dx) > 4 ? Math.sign(dx) * (sinkFood ? 26 : 15) : 0;
      this.vx = approach(this.vx, targetVx, 34 * sDt);
      this.x = clamp(this.x + this.vx * sDt, 26, 214);
      if (Math.abs(this.vx) > 1.5) this.facing = this.vx > 0 ? 1 : -1;
      return;
    }

    // === Layer 0: Organic Soul + Boids Vertical Separation + Bounded Yaw + Burst-and-Coast ===
    if (this.startleTimer > 0) this.startleTimer = Math.max(0, this.startleTimer - dt);
    if (this.fleeTimer > 0) this.fleeTimer = Math.max(0, this.fleeTimer - dt);
    if (this.chaseTimer > 0) this.chaseTimer = Math.max(0, this.chaseTimer - dt);
    if (this.chaseCooldown > 0) this.chaseCooldown = Math.max(0, this.chaseCooldown - dt);
    if (this.curiousTimer > 0) this.curiousTimer = Math.max(0, this.curiousTimer - dt);
    if (this.pauseTimer > 0) this.pauseTimer = Math.max(0, this.pauseTimer - dt);
    if (this.peckTimer > 0) this.peckTimer = Math.max(0, this.peckTimer - dt);
    if (this.buddyTimer > 0) this.buddyTimer = Math.max(0, this.buddyTimer - dt);

    // 1. Food attraction
    let nearestFood = null, bestFoodD = 125;
    for (const f of foods) {
      if (!f.active || f.sinking) continue;
      const d = Math.hypot(f.x - this.x, f.y - this.y);
      if (d < 15) {
        f.active = false;
        this.chew = 0.7;
        this.growth = Math.min(1.18, this.growth + 0.018);
        world.meals++;
        this.emitMouthBubble();
      } else if (d < bestFoodD) {
        bestFoodD = d;
        nearestFood = f;
      }
    }

    // 2. Non-lethal predator chase & corner-aware prey evasion (with hysteresis)
    if (this.isPredator && this.startleTimer <= 0) {
      if (this.chaseTimer > 0 && this.chaseTarget) {
        const dPrey = Math.hypot(this.chaseTarget.x - this.x, this.chaseTarget.y - this.y);
        if (dPrey < 36 || dPrey > 150) {
          this.chaseTimer = 0;
          this.chaseTarget = null;
          this.chaseCooldown = 5.5 + Math.random() * 4.5;
        }
      } else if (this.chaseCooldown <= 0) {
        let bestPrey = null, bestD = 120;
        for (const o of peers) {
          if (o === this || o.layer !== 0 || o.isPredator || o.isLarge) continue;
          const d = Math.hypot(o.x - this.x, o.y - this.y);
          if (d < bestD && d > 42) { bestD = d; bestPrey = o; }
        }
        if (bestPrey) {
          this.chaseTarget = bestPrey;
          this.chaseTimer = 3.0;
        }
      }
    } else if (!this.isLarge && this.startleTimer <= 0) {
      let threat = null, minD = 66;
      for (const o of peers) {
        if (!o.isPredator) continue;
        const d = Math.hypot(o.x - this.x, o.y - this.y);
        if (d < minD) { minD = d; threat = o; }
      }
      if (threat && this.fleeTimer <= 0) {
        this.fleeTimer = 1.25;
        this.fleeFrom = threat;
        this.pauseTimer = 0;
        this.peckTimer = 0;
        const rawDir = (this.x >= threat.x) ? 1 : -1;
        this.cruiseDir = (rawDir > 0 && this.x > 174) ? -1 : (rawDir < 0 && this.x < 66 ? 1 : rawDir);
        this.goalY = clamp(this.y + (this.y >= threat.y ? 52 : -52), 40, 178);
      }
    }

    // 3. Spontaneous organic soul behaviors (breaks robotic wall-to-wall pendulum!)
    this.nextSpontaneous -= dt;
    if (this.nextSpontaneous <= 0 && this.startleTimer <= 0 && this.fleeTimer <= 0 && this.chaseTimer <= 0 && !nearestFood) {
      const rollAction = Math.random();
      if (rollAction < 0.30 && this.x > 64 && this.x < 176) {
        // Spontaneous mid-tank turn & altitude shift!
        this.cruiseDir = -this.cruiseDir;
        this.goalY = clamp(this.homeY + (Math.random() - 0.5) * 56, 40, 176);
      } else if (rollAction < 0.58 && !this.isPredator && !this.isFlatWing) {
        // Curious hover & inspect viewer/tank
        this.pauseTimer = (this.temperament === 'calm' ? 1.4 : 0.75) + Math.random() * 0.7;
        if (Math.random() < 0.65) this.emitMouthBubble();
      } else if (rollAction < 0.78 && !this.isLarge) {
        // Dip down curiously to peck near seabed plants/coral!
        this.peckTimer = 1.8 + Math.random() * 1.0;
        this.goalY = 176 + Math.random() * 8;
      } else if (this.temperament === 'social' && !this.isLarge) {
        // Briefly school alongside a peaceful peer then drift apart
        const mates = peers.filter((o) => o !== this && o.layer === 0 && !o.isPredator && !o.isLarge);
        if (mates.length) {
          this.buddy = mates[Math.floor(Math.random() * mates.length)];
          this.buddyTimer = 3.2 + Math.random() * 2.0;
        }
      }
      this.nextSpontaneous = (this.temperament === 'lively' ? 3.2 : 5.0) + Math.random() * 5.5;
    }

    // Occasional gentle mouth breath bubble
    this.nextBreathBubble -= dt;
    if (this.nextBreathBubble <= 0) {
      if (Math.random() < 0.45) this.emitMouthBubble();
      this.nextBreathBubble = 3.5 + Math.random() * 6.5;
    }

    // 4. Soft wall boundaries (early graceful turn before glass)
    const turnEdge = this.isLarge ? 56 : 36;
    if (this.cruiseDir > 0 && this.x > 240 - turnEdge) {
      this.cruiseDir = -1;
      this.goalY = clamp(this.homeY + (Math.random() - 0.5) * 44, 42, 174);
    } else if (this.cruiseDir < 0 && this.x < turnEdge) {
      this.cruiseDir = 1;
      this.goalY = clamp(this.homeY + (Math.random() - 0.5) * 44, 42, 174);
    }

    this.goalTimer -= sDt;
    if (this.goalTimer <= 0 && this.peckTimer <= 0) {
      this.goalY = clamp(this.homeY + (Math.random() - 0.5) * 42, 40, 176);
      this.goalTimer = 3.2 + Math.random() * 4.0;
    }

    let targetX = this.cruiseDir > 0 ? 220 : 20;
    let targetY = this.goalY;
    let excitement = 0;

    if (this.startleTimer > 0 && this.startleFrom) {
      const rawDir = (this.x >= this.startleFrom.x) ? 1 : -1;
      this.cruiseDir = (this.x > 180) ? -1 : (this.x < 60 ? 1 : rawDir);
      targetX = this.cruiseDir > 0 ? 220 : 20;
      targetY = clamp(this.y + (this.y > 112 ? -42 : 42), 40, 178);
      excitement = 1.0;
    } else if (this.fleeTimer > 0 && this.fleeFrom) {
      targetX = this.cruiseDir > 0 ? 220 : 20;
      targetY = this.goalY;
      excitement = 0.9;
    } else if (this.chaseTimer > 0 && this.chaseTarget) {
      this.cruiseDir = (this.chaseTarget.x >= this.x) ? 1 : -1;
      targetX = this.chaseTarget.x + this.cruiseDir * 30;
      targetY = this.chaseTarget.y;
      excitement = 0.72;
    } else if (nearestFood) {
      if (Math.abs(nearestFood.x - this.x) > 16) this.cruiseDir = (nearestFood.x >= this.x) ? 1 : -1;
      targetX = nearestFood.x;
      targetY = nearestFood.y;
      excitement = 0.62;
    } else if (this.buddyTimer > 0 && this.buddy) {
      this.cruiseDir = this.buddy.cruiseDir;
      targetX = this.cruiseDir > 0 ? 220 : 20;
      targetY = clamp(this.buddy.y + (this.y >= this.buddy.y ? 22 : -22), 40, 176);
    } else if (this.curiousTimer > 0 && this.curiousPoint) {
      targetY = this.curiousPoint.y;
    }

    // Boids Vertical-Only Separation + forward deceleration yield
    let yieldBrake = 0;
    for (const o of peers) {
      if (o === this || o.layer !== 0 || this.chaseTarget === o) continue;
      const dx = this.x - o.x;
      const dy = this.y - o.y;
      const d2D = Math.hypot(dx, dy);
      const safe = (this.bodyRadius + (o.bodyRadius || 18)) * 1.25;
      if (d2D < safe && d2D > 0.5) {
        const weight = (safe - d2D) / safe;
        targetY = clamp(targetY + (dy >= 0 ? weight * 46 : -weight * 46), 38, 180);
        if (dx * this.cruiseDir < 0) yieldBrake = Math.max(yieldBrake, 0.32 * weight);
      }
    }

    // === True Burst-and-Coast Locomotion Gait ===
    this.gaitTime = (this.gaitTime + sDt * (1 + excitement * 0.7)) % this.gaitPeriod;
    const cycleFrac = this.gaitTime / this.gaitPeriod;
    const burstDuty = clamp(0.32 + excitement * 0.34, 0.32, 0.72);
    const inBurst = cycleFrac < burstDuty;
    const burstEnv = inBurst ? Math.sin((cycleFrac / burstDuty) * Math.PI) : 0;

    const pauseScale = (this.pauseTimer > 0 && excitement < 0.2) ? 0.16 : 1.0;
    const speedMult = (inBurst ? (1.06 + 0.44 * burstEnv) : 0.70) * (1 + excitement * 0.48) * (1 - yieldBrake) * pauseScale;
    const targetSpeed = this.cruise * speedMult;
    this.speed = approach(this.speed, targetSpeed, (inBurst ? 34 : 11) * sDt);

    const targetAmp = this.pauseTimer > 0 ? 0.35 : (inBurst ? (1.18 + 0.44 * burstEnv + excitement * 0.24) : (0.42 + excitement * 0.22));
    this.tailAmp = approach(this.tailAmp, targetAmp, (inBurst ? 6.0 : 2.6) * sDt);
    const tailFreq = this.pauseTimer > 0 ? 1.8 : (inBurst ? (5.4 + 2.4 * burstEnv + excitement * 1.8) : (2.0 + excitement * 1.2));
    this.clock += sDt * tailFreq;

    // === Morphology-Specific Motion Integration ===
    if (this.isFlatWing || this.isLongBody) {
      // Both Wide-Wing 3D (Ray/Manta/Turtle) and Long-Bodied Spine Fish (Arowana/Shark/WhaleShark/Eel/Barracuda)
      // steer cleanly in the HORIZONTAL X-Z plane (always dorsal-up, zero vertical somersaults!)
      const steerX = targetX - this.x;
      const steerY = targetY - this.y;
      const zLimit = this.isFlatWing ? 28 : 22;
      const zPull = clamp((this.homeZ - this.z) * 0.45, -zLimit, zLimit);
      const desiredHeading = Math.atan2(zPull, steerX);
      let err = wrapAngle(desiredHeading - this.heading);
      // Deterministically break 180-deg horizontal deadlock along the open Z side
      if (Math.abs(err) > 2.55) err = (this.z >= 0 ? -1 : 1) * Math.PI;
      const inCross = !this.isFlatWing && Math.abs(Math.sin(this.heading)) > 0.62;
      const maxYaw = (this.isFlatWing ? 2.1 : 2.55) * (inCross ? 1.55 : 1.0) + excitement * 0.5;
      this.yawRate = approach(this.yawRate, clamp(err * (inCross ? 3.8 : 2.5), -maxYaw, maxYaw), 5.8 * sDt);
      this.heading = wrapAngle(this.heading + this.yawRate * sDt);

      const desiredPitch = clamp(Math.atan2(steerY, Math.max(46, Math.abs(steerX))), -0.28, 0.28);
      this.pitch = approach(this.pitch, desiredPitch, 2.0 * sDt);
      this.roll += (clamp(-this.yawRate * (this.isFlatWing ? 0.36 : 0.16), -0.42, 0.42) - this.roll) * (1 - Math.exp(-sDt * 3.2));

      const fx = Math.cos(this.pitch) * Math.cos(this.heading);
      const fy = Math.sin(this.pitch);
      const fz = Math.cos(this.pitch) * Math.sin(this.heading);
      this.x = clamp(this.x + fx * this.speed * sDt, 24, 216);
      this.y = clamp(this.y + fy * this.speed * sDt + Math.sin(time * 1.9 + this.wobbleSeed) * 1.1 * sDt, 32, 186);
      this.z = clamp(this.z + fz * this.speed * sDt, -zLimit, zLimit);

      if (this.isLongBody) {
        this.updateHorizontalSpineChain();
      }
    } else {
      // 2.5D Side-Profile Fish: persistent this.vx + smooth horizontal phase-delayed yaw turn
      const steerX = targetX - this.x;
      const steerY = targetY - this.y;
      const desiredVx = Math.sign(steerX || this.cruiseDir) * this.speed;
      const desiredVy = clamp(steerY * 0.95, -this.speed * 0.48, this.speed * 0.48);
      const reversing = this.vx * desiredVx < 0;
      this.vx = approach(this.vx, desiredVx, (reversing ? 95 : 52) * sDt);
      this.vy = approach(this.vy, desiredVy, 34 * sDt);
      this.heading = Math.atan2(this.vy, Math.abs(this.vx) > 0.2 ? this.vx : this.cruiseDir);

      this.x = clamp(this.x + this.vx * sDt, 22, 218);
      this.y = clamp(this.y + this.vy * sDt + Math.sin(time * 2.1 + this.wobbleSeed) * 1.2 * sDt, 32, 186);

      const dir = this.vx >= 0 ? 1 : -1;
      if (this.turning) {
        this.turnElapsed += sDt;
        if (this.turnElapsed >= this.turnDuration) {
          this.facing = this.turnTo;
          this.turning = false;
          this.turnCooldown = time + 0.45;
        }
      } else if (time >= this.turnCooldown && Math.abs(this.vx) > 2.0 && dir !== this.facing) {
        this.turning = true;
        this.turnElapsed = 0;
        this.turnFrom = this.facing;
        this.turnTo = dir;
      }
    }

    // Update mouth breath bubbles & burst micro-bubbles
    if (excitement > 0.65 && inBurst && Math.random() < sDt * 6 && this.wake.length < 6) {
      this.wake.push({ x: this.x - Math.cos(this.heading) * 12, y: this.y + (Math.random() - 0.5) * 4, r: 0.5 + Math.random() * 0.55, alpha: 0.55, vx: 0 });
    }
    for (let i = this.wake.length - 1; i >= 0; i--) {
      this.wake[i].y -= 9 * sDt;
      this.wake[i].x += (this.wake[i].vx || 0) * sDt;
      this.wake[i].alpha -= 0.9 * sDt;
      if (this.wake[i].alpha <= 0) this.wake.splice(i, 1);
    }
  }

  renderVectorFish(painter, layers) {
    for (const w of this.wake) {
      painter.drawGlowDot(w.x, w.y, w.r, '#a8f6ff', w.alpha);
    }

    if (this.isFlatWing) {
      this.renderFlatWing3D(painter, layers);
    } else if (this.isLongBody) {
      this.renderHorizontalSpineFish(painter, layers);
    } else {
      this.renderSideProfile25D(painter, layers);
    }
  }

  /**
   * (A) Full 3D orthonormal basis & perspective wing flap (Manta / Sea Turtle).
   */
  renderFlatWing3D(painter, layers) {
    const s = this.scale * this.growth;
    const cp = Math.cos(this.pitch), sp = Math.sin(this.pitch);
    const ch = Math.cos(this.heading), sh = Math.sin(this.heading);
    const fwd = { x: cp * ch, y: sp, z: cp * sh };
    const hLen = Math.hypot(fwd.x, fwd.z);
    const r0 = hLen > 0.05 ? { x: fwd.z / hLen, y: 0, z: -fwd.x / hLen } : { x: 1, y: 0, z: 0 };
    const u0 = { x: fwd.y * r0.z, y: fwd.z * r0.x - fwd.x * r0.z, z: -fwd.y * r0.x };
    const cr = Math.cos(this.roll), sr = Math.sin(this.roll);
    const right = { x: r0.x * cr + u0.x * sr, y: r0.y * cr + u0.y * sr, z: r0.z * cr + u0.z * sr };
    const up = { x: -r0.x * sr + u0.x * cr, y: -r0.y * sr + u0.y * cr, z: -r0.z * sr + u0.z * cr };

    const depthFade = clamp(1.06 - (this.z + 32) / 180, 0.68, 1.0);
    const camDist = 240;

    for (const layer of layers) {
      const out = [];
      for (const pt of layer.points) {
        const wingSpan = clamp(Math.abs(pt.y) / 56, 0, 1);
        const rear = clamp((85 - pt.x) / 180, 0, 1);
        const flap = Math.pow(wingSpan, 1.45) * 18 * this.tailAmp * Math.sin(this.clock - wingSpan * 1.6 - rear * 0.9);
        const dome = wingSpan < 0.4 ? -(1 - wingSpan / 0.4) * 5.0 * Math.sin(rear * Math.PI) : 0;
        const lx = pt.x * s, ly = (flap + dome) * s, lz = pt.y * s;
        const wx = this.x + fwd.x * lx + up.x * ly + right.x * lz;
        const wy = this.y + fwd.y * lx + up.y * ly + right.y * lz;
        const wz = this.z + fwd.z * lx + up.z * ly + right.z * lz;
        const p = camDist / Math.max(85, wz + camDist);
        out.push({ x: 120 + (wx - 120) * p, y: 120 + (wy - 120) * p });
      }
      painter.drawStroke(out, {
        ...layer.style,
        alpha: (layer.style.alpha ?? 1.0) * depthFade,
        fillAlpha: (layer.style.fillAlpha ?? 0.14) * depthFade,
      });
    }
  }

  /**
   * (B) Horizontal X-Z 24-node Distance-Constrained Spine Chain + Minimalist 3D Dual-Wall Thickness Outline.
   * Long fish (arowana, shark, whale shark, eel, barracuda) glide & curve like living silk horizontally
   * with dorsal fin ALWAYS upright — zero somersaults, zero paper-flatness, zero fake rings!
   */
  renderHorizontalSpineFish(painter, layers) {
    const s = this.scale * this.growth;
    const flex = (this.spec.flex ?? 1.0) * this.tailAmp;
    const depthFade = clamp(1.06 - (this.z + 28) / 190, 0.7, 1.0);
    const camDist = 250;
    const halfThick = (this.spec.shape === 'whaleshark' ? 14 : (this.spec.shape === 'eel' ? 8 : 11)) * s;

    const sampleHorizSpine = (u) => {
      const fIdx = clamp(u, 0, 1) * (this.spineCount - 1);
      const i0 = Math.min(this.spineCount - 2, Math.floor(fIdx));
      const frac = fIdx - i0;
      const p0 = this.spine[i0], p1 = this.spine[i0 + 1];
      const cx = p0.x + (p1.x - p0.x) * frac;
      const cy = p0.y + (p1.y - p0.y) * frac;
      const cz = p0.z + (p1.z - p0.z) * frac;
      const a = this.spine[Math.max(0, i0 - 1)];
      const b = this.spine[Math.min(this.spineCount - 1, i0 + 2)];
      let tx = a.x - b.x, tz = a.z - b.z;
      const len = Math.hypot(tx, tz) || 1;
      tx /= len; tz /= len;
      // Lateral horizontal normal perpendicular to spine in X-Z plane (always dorsal-up!)
      return { cx, cy, cz, rx: tz, rz: -tx };
    };

    const projectPt = (pt, wallOffset = 0) => {
      const u = clamp((92 - pt.x) / 192, 0, 1);
      const fr = sampleHorizSpine(u);
      const swish = (0.7 + 12.5 * u * u) * flex * Math.sin(this.clock - 5.0 * u) * s;
      // Spindle thickness taper: fullest on torso, 0 at snout & tail tip
      const taper = u > 0.04 && u < 0.78 ? Math.sin(((u - 0.04) / 0.74) * Math.PI) : 0;
      const lat = swish + wallOffset * taper;
      const wx = fr.cx + fr.rx * lat;
      const wy = fr.cy + pt.y * s;
      const wz = fr.cz + fr.rz * lat;
      const persp = camDist / Math.max(95, wz + camDist);
      return { x: 120 + (wx - 120) * persp, y: 120 + (wy - 120) * persp };
    };

    // 1. Minimalist 3D back-wall silhouette offset (ONLY main body contour layers[0], soft alpha)
    if (layers.length > 0) {
      const backPts = layers[0].points.map((pt) => projectPt(pt, -halfThick));
      painter.drawStroke(backPts, {
        color: layers[0].style.color,
        width: Math.max(0.85, (layers[0].style.width || 1.4) * 0.72),
        alpha: 0.36 * depthFade,
        glow: 3,
        fill: false,
        closed: layers[0].style.closed,
      });
    }

    // 2. Crisp foreground silhouette & markings
    layers.forEach((layer, idx) => {
      const out = layer.points.map((pt) => projectPt(pt, idx === 0 ? halfThick * 0.55 : halfThick * 0.6));
      painter.drawStroke(out, {
        ...layer.style,
        alpha: (layer.style.alpha ?? 1.0) * depthFade,
        fillAlpha: (layer.style.fillAlpha ?? 0.14) * depthFade,
      });
    });
  }

  /**
   * (C) 2.5D Skeletal Mesh Skinning + Minimalist 3D Dual-Wall Thickness Outline for side-profile & hand-drawn fish.
   * Clean side profile 90% of the time; reveals natural 3D body thickness during horizontal turns — zero fake rings!
   */
  renderSideProfile25D(painter, layers) {
    const u = this.turning ? clamp(this.turnElapsed / this.turnDuration, 0, 1) : 0;
    const easeU = smoothstep(u);
    const headYaw = this.turning ? Math.PI * easeU : 0;
    const sinHead = Math.sin(headYaw);
    const dir = this.turning ? this.turnFrom : this.facing;

    const curDir = this.turning ? (easeU < 0.5 ? this.turnFrom : this.turnTo) : this.facing;
    const pitch = clamp((this.vy / Math.max(12, this.speed)) * curDir * 0.24, -0.24, 0.24);
    const co = Math.cos(pitch), si = Math.sin(pitch);
    const s = this.scale * this.growth;
    const amp = (this.spec.flex ?? 1.0) * this.tailAmp;
    const camDist = 240;
    const halfThick = (this.spec.shape === 'puffer' ? 16 : 10) * s;

    const project25D = (pt, wallShift = 0) => {
      const q = deform25DPoint(pt, this.clock, amp);
      const rear = clamp((86 - q.x) / 180, 0, 1);
      const localYaw = this.turning ? clamp(headYaw - rear * 0.72 * sinHead, 0, Math.PI) : 0;
      const cosY = Math.cos(localYaw);
      const sinY = Math.sin(localYaw);
      const taper = rear > 0.05 && rear < 0.78 ? Math.sin(((rear - 0.05) / 0.73) * Math.PI) : 0;

      // Dual-wall thickness naturally separates horizontally when sinY > 0 during turn!
      const rawX = q.x * s * dir;
      const projX = rawX * cosY + wallShift * taper * sinY;
      const depthZ = rawX * sinY + wallShift * taper * cosY;
      const persp = camDist / Math.max(110, camDist - depthZ * 0.8);
      const whipY = this.turning ? sinY * (rear * 8 - 2) * s : 0;
      const lx = projX * persp;
      const ly = (q.y * s + whipY) * persp;
      return { x: this.x + lx * co - ly * si, y: this.y + lx * si + ly * co };
    };

    // 1. Minimalist 3D back-wall outline: reveals real volumetric body thickness ONLY when turning!
    if (this.turning && sinHead > 0.12 && layers.length > 0) {
      const backPts = layers[0].points.map((pt) => project25D(pt, -halfThick));
      painter.drawStroke(backPts, {
        color: layers[0].style.color,
        width: Math.max(0.8, (layers[0].style.width || 1.4) * 0.75),
        alpha: 0.42 * sinHead,
        glow: 3,
        fill: false,
        closed: layers[0].style.closed,
      });
    }

    // 2. Crisp primary silhouette & markings
    layers.forEach((layer, idx) => {
      const shift = this.turning ? (idx === 0 ? halfThick * 0.55 : halfThick * 0.6) : 0;
      const out = layer.points.map((pt) => project25D(pt, shift));
      painter.drawStroke(out, {
        ...layer.style,
        alpha: layer.style.alpha ?? 1.0,
        fillAlpha: layer.style.fillAlpha ?? 0.14,
      });
    });
  }
}
