// Continuous-State Steering / Utility + Cross-Layer Ecological Arbitrator
// Covers 5 representative archetypes across Layer 0 / 1 / 2 (14 mixed creatures default):
// - Schooling small fish: 5x neon_tetra + 2x clownfish
// - Flowing long-fin fish: 2x betta_neon
// - Large pelagic predator: 1x neon_shark
// - Upper pelagic jellyfish: 1x sakura_jelly + 1x moon_jelly
// - Benthic shrimp & crab: 1x sakura_shrimp + 1x fiddler_crab

import { TAU, clamp, approach, wrapAngle } from './neon-renderer.js';
import { SPECIES_CATALOG } from './species-catalog.js';
import { SoftChain } from './bio-softbody.js';
import { makeSideProjector } from './bio-anatomy.js';

export const LAB_ROSTER_IDS = [
  'neon_tetra', 'neon_tetra', 'neon_tetra', 'neon_tetra', 'neon_tetra',
  'clownfish', 'clownfish',
  'betta_neon', 'betta_neon',
  'neon_shark',
  'sakura_jelly', 'moon_jelly',
  'sakura_shrimp', 'fiddler_crab',
];

function findCatalogSpec(id) {
  return SPECIES_CATALOG.find((s) => s.id === id);
}

const LONG_SHAPES = new Set(['shark', 'whaleshark', 'arowana', 'barracuda', 'eel']);
const FLAT_WING_SHAPES = new Set(['manta', 'classic_ray', 'turtle']);
const SILK_VEIL_SHAPES = new Set(['betta', 'goldfish']);

export class BioAgent {
  constructor(spec, index, total) {
    this.id = `${spec.id}_${index}`;
    this.spec = spec;
    this.layer = spec.layer ?? 0; // 0=pelagic, 1=jelly, 2=benthic
    this.isPredator = Boolean(spec.predator);
    this.isLarge = Boolean(spec.large);
    this.isFlatWing = FLAT_WING_SHAPES.has(spec.shape);
    this.isLongBody = !this.isFlatWing && LONG_SHAPES.has(spec.shape);
    this.hasSilkVeil = SILK_VEIL_SHAPES.has(spec.shape);
    this.is3DCruiser = this.isFlatWing || this.isLongBody;

    this.archetype =
      this.layer === 1 ? 'jelly' :
      this.layer === 2 ? 'benthic' :
      this.is3DCruiser ? (this.isPredator ? 'shark' : 'giant') :
      this.hasSilkVeil ? 'betta' :
      spec.shape === 'tetra' ? 'tetra' :
      spec.shape === 'clown' ? 'clown' : 'reef';

    this.scale = spec.scale || 0.20;
    this.growth = 1.0;
    this.bodyRadius = (this.isLarge ? 25 : (spec.shape === 'tetra' ? 9.5 : 14.0));
    this.senseRadius =
      this.isPredator ? 86 :
      this.isLarge ? 74 :
      spec.shape === 'tetra' ? 56 :
      this.layer === 1 ? 42 :
      this.layer === 2 ? 64 : 62;

    // Spatial placement by ecological niche (stratified vertical lanes to reduce crowding)
    const frac = (index + 0.5) / Math.max(1, total);
    const baseSpd = (spec.speed || 15) * 1.12;
    if (this.archetype === 'tetra') {
      const idxInSchool = index % 5;
      this.x = 50 + idxInSchool * 22 + (Math.random() - 0.5) * 4;
      this.y = 76 + (idxInSchool % 3) * 12;
      this.z = (idxInSchool - 2) * 6;
      this.cruise = baseSpd + Math.random() * 2.5;
    } else if (this.is3DCruiser) {
      this.x = 64 + ((index * 53) % 124);
      this.y = 88 + (index % 3) * 18;
      this.z = ((index % 3) - 1) * 12;
      this.cruise = Math.max(13, baseSpd * 1.1);
    } else if (this.hasSilkVeil) {
      this.x = 64 + ((index * 67) % 112);
      this.y = 110 + (index % 3) * 20;
      this.z = (index % 2 === 0 ? -10 : 10);
      this.cruise = Math.max(11.5, baseSpd * 0.92);
    } else if (this.layer === 1) {
      this.x = 56 + ((index * 61) % 128);
      this.y = 46 + (index % 2) * 18;
      this.z = (index % 2 === 0 ? -6 : 10);
      this.cruise = 5.5;
    } else if (this.layer === 2) {
      this.x = 54 + ((index * 67) % 132);
      this.y = spec.shape === 'shrimp' ? 204 : 208;
      this.z = 0;
      this.cruise = spec.shape === 'shrimp' ? 14 : 11;
    } else {
      this.x = 56 + ((index * 47) % 128);
      this.y = clamp(72 + frac * 86, 62, 162);
      this.z = ((index % 3) - 1) * 8;
      this.cruise = Math.max(11, baseSpd);
    }

    this.homeY = this.y;
    this.homeZ = this.z;
    this.facing = this.archetype === 'shark' ? -1 : 1;
    this.heading = this.facing > 0 ? 0 : Math.PI;
    this.vx = Math.cos(this.heading) * this.cruise * 0.6;
    this.vy = 0;
    this.vz = 0;
    this.speed = Math.hypot(this.vx, this.vy);
    this.yawRate = 0;
    this.pitch = 0;
    this.roll = 0;

    // Smooth 2.5D turn animation with strict anti-jitter cooldown
    this.turning = false;
    this.turnElapsed = 0;
    this.turnDuration = this.archetype === 'betta' ? 0.62 : 0.42;
    this.turnFrom = this.facing;
    this.turnTo = this.facing;
    this.turnCooldown = 0;

    // 4 Continuous Internal States (0..1)
    this.alert = 0.05;
    this.curiosity = 0.25 + Math.random() * 0.35;
    this.social = this.archetype === 'tetra' ? 0.78 : (this.archetype === 'shark' ? 0.05 : 0.48 + Math.random() * 0.2);
    this.rest = 0.15 + Math.random() * 0.25;

    // Steering / Utility & Arbitrator state
    this.intent = this.layer === 1 ? 'DRIFT' : (this.layer === 2 ? 'FORAGE_FLOOR' : 'CRUISE');
    this.intentDwell = 0;
    this.intentScore = 0.2;
    this.pairPartner = null;
    this.pairTimer = 0;
    this.pairCooldown = 2 + Math.random() * 4;
    this.probeTarget = null;
    this.probeCooldown = 2 + Math.random() * 4;
    this.hoverTimer = 0;

    // C-start prep + burst state
    this.cStartPhase = 'none'; // 'none' | 'prep' | 'burst'
    this.cStartTimer = 0;
    this.cStartSign = 1;
    this.cStartBend = 0;
    this.cStartCooldown = 0;
    this.cStartEscapeDir = { x: 1, y: 0 };

    // Startle wave propagation queue & telemetry
    this.pendingStartle = null; // { triggerAt, fromX, fromY, originTime, sourceId }
    this.startleCooldown = 0;

    // Organ micro-motion clocks & gaze tracking
    this.clock = Math.random() * TAU;
    this.gillPhase = Math.random() * TAU;
    this.gillAmp = 0.45;
    this.pecPhase = Math.random() * TAU;
    this.tailAmp = 0.8;
    this.gazeDir = { x: this.facing, y: 0 };
    this.gazeTarget = null;
    this.wanderAngle = (Math.random() - 0.5) * 1.6;
    this.diveCycle = 4 + Math.random() * 6; // shark periodic gentle cruise depth sweep
    this.diveTimer = 0;
    this.wakeEmitAcc = 0;
    this.wake = [];

    // Horizontal X-Z spine chain:
    // - Long-bodied fish: 24 nodes for silk-like full-body S/U turns
    // - Small/mid side-profile fish: 9 nodes for smooth organic 3D arc turns (zero robotic paper-flip!)
    this.spineCount = this.isLongBody ? 24 : (this.layer === 0 && !this.isFlatWing ? 9 : 0);
    this.spine = [];
    if (this.spineCount > 0) {
      const spanScale = this.spec.shape === 'puffer' ? 115 : (this.spec.shape === 'seahorse' ? 92 : 172);
      const seg0 = (spanScale * this.scale) / (this.spineCount - 1);
      const hx = Math.cos(this.heading), hz = Math.sin(this.heading);
      for (let i = 0; i < this.spineCount; i++) {
        this.spine.push({
          x: this.x - hx * seg0 * i,
          y: this.y,
          z: this.z - hz * seg0 * i,
        });
      }
    }

    // Soft-tissue chains (driven by BioSoftbody A/B: analytic vs verlet)
    this.softChains = [];
    if (this.hasSilkVeil) {
      // 5 radial silk tail veil rays (Betta & Butterfly-tail Goldfish)
      for (let r = 0; r < 5; r++) {
        this.softChains.push(new SoftChain(7, 3.2, {
          damping: 0.87,
          waveFreq: 3.1 + (r % 2) * 0.35,
          waveK: 4.2,
          waveAmp: 2.8,
          phaseOffset: r * 0.45,
          stiffness: 0.36,
        }));
      }
    } else if (this.layer === 1) {
      // 6 primary tentacles + 2 oral arms
      for (let i = 0; i < 6; i++) {
        this.softChains.push(new SoftChain(9, 3.0 + (i % 2) * 0.45, {
          damping: 0.90,
          waveFreq: 2.2 + (i % 3) * 0.25,
          waveK: 5.2,
          waveAmp: 3.6,
          phaseOffset: i * 1.05,
          stiffness: 0.16,
          gravityY: 0.55,
        }));
      }
      for (let i = 0; i < 2; i++) {
        this.softChains.push(new SoftChain(7, 2.6, {
          damping: 0.88,
          waveFreq: 2.6,
          waveK: 5.8,
          waveAmp: 2.4,
          phaseOffset: i * 2.1,
          stiffness: 0.22,
          gravityY: 0.45,
        }));
      }
    } else if (this.spec.shape === 'shrimp') {
      // 2 long tactile antennae
      for (let i = 0; i < 2; i++) {
        this.softChains.push(new SoftChain(6, 3.2 - i * 0.3, {
          damping: 0.84,
          waveFreq: 3.4 + i * 0.6,
          waveK: 3.8,
          waveAmp: 1.9,
          phaseOffset: i * 1.7,
          stiffness: 0.42,
        }));
      }
    }

    // Telemetry anti-jitter / corner trackers
    this.angle = 0;
    this.cornerStuckTime = 0;
    this.flipHistory = []; // timestamps of facing flips
    this.lastVxSign = this.facing;
  }

  updateHorizontalSpine() {
    if (!this.spine || this.spineCount < 2) return;
    this.spine[0].x = this.x;
    this.spine[0].y = this.y;
    this.spine[0].z = this.z;
    const spanScale = this.isLongBody
      ? 192
      : (this.spec.shape === 'puffer' ? 115 : (this.spec.shape === 'seahorse' ? 92 : 172));
    const seg = (spanScale * this.scale * this.growth) / (this.spineCount - 1);
    const maxYawJoint = this.spec.shape === 'eel' ? 0.23
      : (this.isLongBody ? 0.165 : (this.spec.shape === 'puffer' || this.spec.shape === 'seahorse' ? 0.22 : 0.34));
    let prevYaw = wrapAngle(this.heading + Math.PI);
    for (let i = 1; i < this.spineCount; i++) {
      const prev = this.spine[i - 1];
      const cur = this.spine[i];
      let yaw = Math.atan2(cur.z - prev.z, cur.x - prev.x);
      const diff = wrapAngle(yaw - prevYaw);
      if (Math.abs(diff) > maxYawJoint) {
        yaw = wrapAngle(prevYaw + Math.sign(diff) * maxYawJoint);
      }
      const dy = clamp(cur.y - prev.y, -seg * 0.32, seg * 0.32);
      const horizSeg = Math.sqrt(Math.max(0.01, seg * seg - dy * dy));
      cur.x = prev.x + Math.cos(yaw) * horizSeg;
      cur.z = prev.z + Math.sin(yaw) * horizSeg;
      cur.y = prev.y + dy * 0.92;
      prevYaw = yaw;
    }
  }
}

export class BioEcosystem {
  constructor(wakeField, opts = {}) {
    this.wake = wakeField;
    this.softMode = opts.softMode || 'analytic'; // 'analytic' | 'verlet'
    this.agents = [];
    this.links = []; // active ecological links for Debug Overlay
    this.eventLog = []; // rolling recent event markers
    this.metrics = this._emptyMetrics();
    this.simTime = 0;
    this.buildRepresentativeRoster();
  }

  _emptyMetrics() {
    return {
      elapsed: 0,
      frames: 0,
      events: {
        STARTLE_WAVE: 0,
        FOUNTAIN_SPLIT: 0,
        PAIR_PLAY: 0,
        PROBE_JELLY: 0,
        BENTHIC_EVADE: 0,
        C_START_TURN: 0,
        WAKE_PERTURB: 0,
      },
      startleDelaysMs: [],
      cornerStuckCount: 0,
      highFreqFlipCount: 0,
      wallBounceTurns: 0,
      totalTurns: 0,
      intentSamples: {},
    };
  }

  resetMetrics() {
    this.metrics = this._emptyMetrics();
  }

  buildRepresentativeRoster(ids = LAB_ROSTER_IDS) {
    const specs = ids.map((id) => findCatalogSpec(id)).filter(Boolean);
    this.buildFromSpecs(specs);
  }

  buildFromSpecs(specs) {
    this.agents = [];
    specs.forEach((spec, idx) => {
      if (spec) this.agents.push(new BioAgent(spec, idx, specs.length));
    });
    this.links = [];
    this.eventLog = [];
    this.wake.reset();
    this.resetMetrics();
  }

  triggerGlassTap(tx, ty) {
    for (const a of this.agents) {
      const d = Math.hypot(a.x - tx, a.y - ty);
      if (d > 145) continue;
      if (a.layer === 0) {
        a.alert = clamp(a.alert + 0.85, 0, 1);
        a.curiosity = clamp(a.curiosity + 0.35, 0, 1);
        a.rest = Math.max(0, a.rest - 0.5);
        this._triggerCStart(a, a.x - tx, a.y - ty);
        if (a.archetype === 'tetra') {
          this._propagateStartleWave(a, tx, ty, this.simTime);
        }
      } else if (a.layer === 2) {
        a.alert = clamp(a.alert + 0.7, 0, 1);
      }
    }
    this.wake.emit(tx, ty, 0, -24, 1.8, 38, 0.9, 'tap');
  }

  _recordEvent(type, ax, ay, bx, by, meta = null) {
    if (this.metrics.events[type] !== undefined) {
      this.metrics.events[type]++;
    }
    this.eventLog.push({ type, ax, ay, bx, by, time: this.simTime, meta });
    if (this.eventLog.length > 28) this.eventLog.shift();
  }

  _triggerCStart(agent, awayX, awayY) {
    if (agent.cStartCooldown > 0 || agent.cStartPhase !== 'none') return;
    const len = Math.hypot(awayX, awayY) || 1;
    agent.cStartEscapeDir = { x: awayX / len, y: awayY / len };
    agent.cStartPhase = 'prep';
    agent.cStartTimer = 0.14;
    agent.cStartSign = (awayY >= 0 ? 1 : -1) * (agent.facing || 1);
    agent.cStartCooldown = 1.6;
    this._recordEvent('C_START_TURN', agent.x, agent.y, agent.x + awayX * 0.2, agent.y + awayY * 0.2);
  }

  _propagateStartleWave(originAgent, threatX, threatY, originTime) {
    if (originAgent.startleCooldown > 0) return;
    originAgent.startleCooldown = 2.4;
    const waveSpeed = 118; // px/s realistic hydrodynamic startle wave propagation
    for (const mate of this.agents) {
      if (mate === originAgent || mate.archetype !== 'tetra') continue;
      if (mate.pendingStartle || mate.startleCooldown > 0) continue;
      const d = Math.hypot(mate.x - originAgent.x, mate.y - originAgent.y);
      if (d < 78 && d > 4) {
        const delaySec = clamp(d / waveSpeed, 0.06, 0.42);
        mate.pendingStartle = {
          triggerAt: this.simTime + delaySec,
          fromX: threatX,
          fromY: threatY,
          originTime,
          delayMs: delaySec * 1000,
          sourceId: originAgent.id,
          sx: originAgent.x,
          sy: originAgent.y,
        };
      }
    }
  }

  /**
   * Computes smooth curved steering away from walls & corners BEFORE hitting them
   * (eliminates corner sticking & mechanical wall-bounce).
   */
  _softBoundaryForce(agent, padX = 48, padTop = 42, padBot = 166) {
    let fx = 0, fy = 0;
    const margin = agent.isLarge ? 56 : padX;
    let edgeX = 0, edgeY = 0;
    if (agent.x < margin) {
      const t = clamp((margin - agent.x) / margin, 0, 1);
      fx += (t * 48 + t * t * 95);
      fy += Math.sign(108 - agent.y || 1) * t * 28;
      edgeX = t;
    } else if (agent.x > 240 - margin) {
      const t = clamp((agent.x - (240 - margin)) / margin, 0, 1);
      fx -= (t * 48 + t * t * 95);
      fy += Math.sign(108 - agent.y || 1) * t * 28;
      edgeX = t;
    }
    if (agent.y < padTop) {
      const t = clamp((padTop - agent.y) / padTop, 0, 1);
      fy += (t * 42 + t * t * 88);
      edgeY = t;
    } else if (agent.y > padBot) {
      const t = clamp((agent.y - padBot) / (240 - padBot), 0, 1);
      fy -= (t * 48 + t * t * 96);
      edgeY = t;
    }
    // Explicit corner anti-trap vector pulling smoothly toward open center
    if (edgeX > 0.15 && edgeY > 0.15) {
      const cx = 120 - agent.x;
      const cy = 108 - agent.y;
      const cl = Math.hypot(cx, cy) || 1;
      const cornerPush = (edgeX + edgeY) * 65;
      fx += (cx / cl) * cornerPush;
      fy += (cy / cl) * cornerPush;
    }
    return { x: fx, y: fy };
  }

  step(dt, world, foods, speedBoost = 1.0) {
    const sDt = clamp(dt * speedBoost, 0.002, 0.05);
    this.simTime += sDt;
    this.metrics.elapsed += sDt;
    this.metrics.frames++;
    this.links.length = 0;

    // 1. Update hydrodynamic wake field
    this.wake.step(sDt, world.cx);

    const predators = this.agents.filter((a) => a.isPredator);
    const jellies = this.agents.filter((a) => a.layer === 1);

    // 2. Arbitrate Pair Play (any peaceful small/mid reef pair) safely with mutual lock
    this._arbitratePairs(sDt);

    // 3. Step every agent across Layer 0, 1, 2
    for (const a of this.agents) {
      a.intentDwell += sDt;
      if (a.cStartCooldown > 0) a.cStartCooldown = Math.max(0, a.cStartCooldown - sDt);
      if (a.startleCooldown > 0) a.startleCooldown = Math.max(0, a.startleCooldown - sDt);
      if (a.pairCooldown > 0) a.pairCooldown = Math.max(0, a.pairCooldown - sDt);
      if (a.probeCooldown > 0) a.probeCooldown = Math.max(0, a.probeCooldown - sDt);
      if (a.turnCooldown > 0) a.turnCooldown = Math.max(0, a.turnCooldown - sDt);

      // Process delayed startle wave arrival
      if (a.pendingStartle && this.simTime >= a.pendingStartle.triggerAt) {
        const ps = a.pendingStartle;
        a.pendingStartle = null;
        a.alert = clamp(a.alert + 0.72, 0, 1);
        a.startleCooldown = 2.2;
        this.metrics.startleDelaysMs.push(ps.delayMs);
        this._recordEvent('STARTLE_WAVE', ps.sx, ps.sy, a.x, a.y, { delayMs: ps.delayMs });
        this._triggerCStart(a, a.x - ps.fromX, a.y - ps.fromY);
        // Secondary relay to further schoolmates
        this._propagateStartleWave(a, ps.fromX, ps.fromY, ps.originTime);
      }

      if (a.layer === 1) {
        this._stepJelly(a, sDt, world);
      } else if (a.layer === 2) {
        this._stepBenthic(a, sDt, world, foods);
      } else if (a.is3DCruiser) {
        this._step3DCruiser(a, sDt, world, foods);
      } else {
        // Find nearest predator for Fountain Split & alert evolution
        let nearPred = null, bestPD = 999;
        for (const p of predators) {
          const d = Math.hypot(p.x - a.x, p.y - a.y);
          if (d < bestPD) { bestPD = d; nearPred = p; }
        }
        this._stepPelagicFish(a, sDt, world, foods, nearPred, jellies);
      }

      // Update organ micro-motion (gill respiration, pectoral sculling, gaze tracking)
      this._updateOrgans(a, sDt, world);

      // Telemetry: track intent distribution & anti-stuck / anti-jitter
      this.metrics.intentSamples[a.intent] = (this.metrics.intentSamples[a.intent] || 0) + 1;
      this._trackStability(a, sDt);
    }

    // 4. Post-step soft anti-overlap decoupling (prevents prolonged body stacking without causing flip jitter)
    this._resolveSoftOverlaps(sDt);
  }

  _resolveSoftOverlaps(dt) {
    const ag = this.agents;
    const n = ag.length;
    for (let i = 0; i < n; i++) {
      const a = ag[i];
      if (a.layer === 2) continue;
      for (let j = i + 1; j < n; j++) {
        const b = ag[j];
        if (b.layer === 2) continue;
        const dx = b.x - a.x;
        const dy = b.y - a.y;
        const minSep = (a.bodyRadius + b.bodyRadius) * (
          (a.archetype === 'tetra' && b.archetype === 'tetra') ? 1.05 : 1.08
        );
        const d2 = dx * dx + dy * dy;
        if (d2 >= minSep * minSep) continue;

        const d = Math.sqrt(d2) || 0.01;
        const overlap = minSep - d;
        // Prefer vertical lane separation (1.35x Y weight) so fish glide over/under smoothly instead of flipping X
        let nx = dx / d;
        let ny = (Math.abs(dy) < 2.5 ? ((i % 2 === 0) ? 0.85 : -0.85) : (dy / d)) * 1.35;
        const nLen = Math.hypot(nx, ny) || 1;
        nx /= nLen;
        ny /= nLen;

        // Mass-weighted sharing: large predator & jellyfish yield less; small agile fish glide around quickly
        const wA = a.isLarge ? 0.12 : (a.layer === 1 ? 0.2 : 1.0);
        const wB = b.isLarge ? 0.12 : (b.layer === 1 ? 0.2 : 1.0);
        const wSum = wA + wB || 1;
        const push = Math.min(overlap * 0.65, 42 * dt);

        if (a.layer === 0) {
          a.x = clamp(a.x - nx * push * (wA / wSum), 18, 222);
          a.y = clamp(a.y - ny * push * (wA / wSum), 28, 182);
          a.vy = clamp(a.vy - ny * overlap * 0.55 * (wA / wSum), -a.cruise * 1.2, a.cruise * 1.2);
        }
        if (b.layer === 0) {
          b.x = clamp(b.x + nx * push * (wB / wSum), 18, 222);
          b.y = clamp(b.y + ny * push * (wB / wSum), 28, 182);
          b.vy = clamp(b.vy + ny * overlap * 0.55 * (wB / wSum), -b.cruise * 1.2, b.cruise * 1.2);
        }
      }
    }
  }

  _arbitratePairs(dt) {
    for (const a of this.agents) {
      if (a.pairTimer > 0) {
        a.pairTimer -= dt;
        const p = a.pairPartner;
        if (a.pairTimer <= 0 || !p || a.alert > 0.55 || p.alert > 0.55) {
          if (p && p.pairPartner === a) {
            p.pairPartner = null;
            p.pairTimer = 0;
            p.pairCooldown = 5.5 + Math.random() * 4;
          }
          a.pairPartner = null;
          a.pairTimer = 0;
          a.pairCooldown = 5.5 + Math.random() * 4;
        }
      }
    }

    // Attempt new pair lock for peaceful side-profile reef fish (same species or peaceful duo)
    const candidates = this.agents.filter(
      (a) => a.layer === 0 && !a.isLarge && !a.isPredator && a.archetype !== 'tetra'
        && !a.pairPartner && a.pairCooldown <= 0 && a.alert < 0.3 && a.social > 0.42
    );
    for (let i = 0; i < candidates.length; i++) {
      const a = candidates[i];
      if (a.pairPartner) continue;
      for (let j = i + 1; j < candidates.length; j++) {
        const b = candidates[j];
        if (b.pairPartner) continue;
        // Prefer same-species pairs, or allow peaceful tang/clown/angel/betta playmates
        const sameGroup = a.spec.shape === b.spec.shape || (a.spec.shape === 'tang' && b.spec.shape === 'tang');
        if (!sameGroup) continue;
        const d = Math.hypot(a.x - b.x, a.y - b.y);
        if (d < 72 && d > 14) {
          const dur = 3.4 + Math.random() * 1.8;
          a.pairPartner = b; b.pairPartner = a;
          a.pairTimer = dur; b.pairTimer = dur;
          this._recordEvent('PAIR_PLAY', a.x, a.y, b.x, b.y);
          break;
        }
      }
    }
  }

  _setIntent(agent, nextIntent, nextScore, curLiveScore, minDwell = 0.55, urgent = false) {
    if (agent.intent === nextIntent) {
      agent.intentScore = nextScore;
      return;
    }
    const curExpired = curLiveScore < 0.05;
    if (urgent || curExpired || (agent.intentDwell >= minDwell && nextScore > curLiveScore + 0.14)) {
      agent.intent = nextIntent;
      agent.intentDwell = 0;
      agent.intentScore = nextScore;
    }
  }

  _stepPelagicFish(a, dt, world, foods, shark, jellies) {
    // 1. Evolve 4 continuous internal states
    const wakeFlow = this.wake.sample(a.x, a.y, a.id);
    const wakeMag = Math.hypot(wakeFlow.x, wakeFlow.y);
    if (wakeMag > 4.2) {
      a.alert = clamp(a.alert + wakeMag * 0.012 * dt, 0, 1);
      if (wakeMag > 8.0 && Math.random() < dt * 2.5) {
        this._recordEvent('WAKE_PERTURB', a.x, a.y, a.x + wakeFlow.x, a.y + wakeFlow.y);
      }
    }

    let sharkDist = 999;
    if (shark) {
      sharkDist = Math.hypot(shark.x - a.x, shark.y - a.y);
      if (sharkDist < 68) {
        const threat = clamp((68 - sharkDist) / 48, 0, 1);
        a.alert = clamp(a.alert + threat * 2.4 * dt, 0, 1);
        a.rest = Math.max(0, a.rest - 1.2 * dt);
      } else {
        a.alert = Math.max(0, a.alert - 0.55 * dt);
      }
    } else {
      a.alert = Math.max(0, a.alert - 0.55 * dt);
    }

    // Curiosity & rest naturally oscillate with activity (keep fish actively swimming most of the time)
    a.curiosity = clamp(a.curiosity + (0.06 - a.alert * 0.25) * dt, 0.08, 0.92);
    const fatigueRate = a.intent === 'HOVER_OBSERVE' ? -0.38 : (a.speed > a.cruise * 0.9 ? 0.055 : -0.18);
    a.rest = clamp(a.rest + fatigueRate * dt, 0.04, 0.90);
    a.social = clamp(a.social + ((a.archetype === 'tetra' ? 0.80 : 0.52) - a.social) * 0.15 * dt, 0.15, 0.95);

    // 2. Check nearby food
    let nearestFood = null, bestFoodD = 110;
    for (const f of foods) {
      if (!f.active || f.sinking) continue;
      const d = Math.hypot(f.x - a.x, f.y - a.y);
      if (d < 13) {
        f.active = false;
        world.meals++;
        a.curiosity = Math.max(0.15, a.curiosity - 0.35);
      } else if (d < bestFoodD) {
        bestFoodD = d;
        nearestFood = f;
      }
    }

    // 3. Check jellyfish probe opportunity (Layer 0 -> Layer 1 cross-layer interaction, bounded duration)
    let nearJelly = null, bestJD = 68;
    if (a.archetype !== 'betta' && a.alert < 0.30 && a.probeCooldown <= 0) {
      if (a.intent === 'PROBE_JELLY' && a.intentDwell > 2.6) {
        a.probeCooldown = 9.0 + Math.random() * 5.0;
        a.curiosity = Math.max(0.15, a.curiosity - 0.45);
      } else {
        for (const j of jellies) {
          const d = Math.hypot(j.x - a.x, j.y - a.y);
          if (d < bestJD) { bestJD = d; nearJelly = j; }
        }
      }
    }

    // 4. Utility scoring & Live-Score Arbitration (prevents stale high-score intent lock-in!)
    const uFountain = (shark && sharkDist < 56) ? clamp((58 - sharkDist) / 38 + a.alert * 0.35, 0, 1.35) : 0;
    const uFood = nearestFood ? clamp(0.85 - bestFoodD / 160, 0.35, 0.92) : 0;
    const uPair = a.pairPartner ? 0.76 : 0;
    const uProbe = (nearJelly && a.curiosity > 0.58) ? (0.76 + a.curiosity * 0.18) : 0;
    const uSchool = a.archetype === 'tetra' ? (0.52 + a.social * 0.22) : 0;
    const uHover = (a.rest > 0.76 && a.alert < 0.22 && a.archetype !== 'tetra') ? (0.48 + (a.rest - 0.7) * 1.1) : 0;
    const uCruise = 0.46;

    let steerX = 0, steerY = 0;
    let desiredSpeed = a.cruise;
    a.gazeTarget = null;

    const scores = {
      FOUNTAIN_SPLIT: uFountain,
      FORAGE: uFood,
      PAIR_PLAY: uPair,
      PROBE_JELLY: uProbe,
      SCHOOL_COUZIN: uSchool,
      HOVER_OBSERVE: uHover,
      CRUISE: uCruise,
    };
    const candidates = [
      { id: 'FOUNTAIN_SPLIT', s: uFountain, urgent: true, dwell: 0.35 },
      { id: 'FORAGE', s: uFood, urgent: false, dwell: 0.45 },
      { id: 'PAIR_PLAY', s: uPair, urgent: false, dwell: 0.7 },
      { id: 'PROBE_JELLY', s: uProbe, urgent: false, dwell: 0.65 },
      { id: 'SCHOOL_COUZIN', s: uSchool, urgent: false, dwell: 0.55 },
      { id: 'HOVER_OBSERVE', s: uHover, urgent: false, dwell: 0.9 },
      { id: 'CRUISE', s: uCruise, urgent: false, dwell: 0.5 },
    ];
    candidates.sort((p, q) => q.s - p.s);
    const best = candidates[0];
    const curLiveScore = scores[a.intent] ?? 0;
    this._setIntent(a, best.id, best.s, curLiveScore, best.dwell, best.urgent);

    // 5. Execute Steering according to active intent
    if (a.intent === 'FOUNTAIN_SPLIT' && shark) {
      // Fountain Effect: split laterally around shark's heading axis, curve behind its tail
      const sx = Math.cos(shark.heading), sy = Math.sin(shark.heading) * 0.25;
      const rx = a.x - shark.x, ry = a.y - shark.y;
      const cross = sx * ry - sy * rx;
      const side = cross >= 0 ? 1 : -1;
      // Lateral tangent + mild backward slipstream
      const latX = -sy * side - sx * 0.45 + rx / Math.max(12, sharkDist) * 0.8;
      const latY = sx * side + ry / Math.max(12, sharkDist) * 0.9;
      steerX += latX * 58;
      steerY += latY * 58;
      desiredSpeed = a.cruise * (1.42 + a.alert * 0.35);
      a.gazeTarget = { x: shark.x, y: shark.y };
      this.links.push({ type: 'FOUNTAIN_SPLIT', ax: shark.x, ay: shark.y, bx: a.x, by: a.y });
      if (a.intentDwell < 0.08) {
        this._recordEvent('FOUNTAIN_SPLIT', shark.x, shark.y, a.x, a.y);
        if (a.archetype === 'tetra') {
          this._propagateStartleWave(a, shark.x, shark.y, this.simTime);
        }
      }
      if (sharkDist < 34) {
        this._triggerCStart(a, latX, latY);
      }
    } else if (a.intent === 'FORAGE' && nearestFood) {
      const dx = nearestFood.x - a.x, dy = nearestFood.y - a.y;
      const d = Math.hypot(dx, dy) || 1;
      steerX += (dx / d) * 48;
      steerY += (dy / d) * 48;
      desiredSpeed = a.cruise * 1.28;
      a.gazeTarget = { x: nearestFood.x, y: nearestFood.y };
    } else if (a.intent === 'PAIR_PLAY' && a.pairPartner) {
      const p = a.pairPartner;
      const mx = (a.x + p.x) * 0.5;
      const my = (a.y + p.y) * 0.5;
      const dx = a.x - mx, dy = a.y - my;
      const d = Math.hypot(dx, dy) || 1;
      const orbitR = a.archetype === 'betta' ? 28 : 24;
      // Graceful circular dance around shared midpoint
      const radial = (orbitR - d) * 2.2;
      steerX += (-dy / d) * 28 + (dx / d) * radial;
      steerY += (dx / d) * 22 + (dy / d) * radial;
      desiredSpeed = a.cruise * 0.85;
      a.gazeTarget = { x: p.x, y: p.y };
      if (a.id < p.id) {
        this.links.push({ type: 'PAIR_PLAY', ax: a.x, ay: a.y, bx: p.x, by: p.y });
      }
    } else if (a.intent === 'PROBE_JELLY' && nearJelly) {
      const dx = nearJelly.x - a.x;
      const dy = (nearJelly.y + 16) - a.y; // aim near tentacle fringe
      const d = Math.hypot(dx, dy) || 1;
      a.gazeTarget = { x: nearJelly.x, y: nearJelly.y + 10 };
      this.links.push({ type: 'PROBE_JELLY', ax: a.x, ay: a.y, bx: nearJelly.x, by: nearJelly.y + 10 });
      if (d < 22) {
        // Lightly brushed tentacle -> gentle curious recoil + wake nudge on jelly
        steerX -= (dx / d) * 44;
        steerY -= (dy / d) * 38;
        desiredSpeed = a.cruise * 1.15;
        a.curiosity = Math.max(0.12, a.curiosity - 0.42);
        a.probeCooldown = 6.0;
        this.wake.emit(nearJelly.x, nearJelly.y + 14, dx * 0.9, dy * 0.6, 0.9, 26, 0.5, a.id);
        this._recordEvent('PROBE_JELLY', a.x, a.y, nearJelly.x, nearJelly.y + 10);
      } else if (d < 36) {
        // Decelerate and hover-inspect tentacles
        steerX += (dx / d) * 8;
        steerY += (dy / d) * 8;
        desiredSpeed = a.cruise * 0.28;
        a.curiosity = Math.max(0.15, a.curiosity - 0.14 * dt);
      } else {
        steerX += (dx / d) * 32;
        steerY += (dy / d) * 28;
        desiredSpeed = a.cruise * 0.85;
      }
    } else if (a.intent === 'HOVER_OBSERVE') {
      // Labriform pectoral hovering with micro-drift
      a.wanderAngle += Math.sin(this.simTime * 0.8 + a.clock) * 0.4 * dt;
      steerX += Math.cos(a.wanderAngle) * 6;
      steerY += Math.sin(a.wanderAngle) * 5;
      desiredSpeed = a.cruise * 0.22;
      a.rest = Math.max(0.08, a.rest - 0.24 * dt);
    } else {
      // Wide, graceful full-tank figure-8 / basin cruising across open water (x: 42..198)
      const phaseRate = a.archetype === 'betta' ? 0.36 : (a.archetype === 'tetra' ? 0.42 : 0.46);
      a.wanderAngle += phaseRate * dt;
      // School shares a slowly drifting leader waypoint so the whole school sweeps across the tank together!
      const wavePhase = a.archetype === 'tetra' ? (this.simTime * 0.36) : (a.wanderAngle + a.homeY * 0.05);
      const basinX = 120 + Math.sin(wavePhase) * 76;
      const basinY = clamp(a.homeY + Math.sin(wavePhase * 1.6 + a.homeZ * 0.1) * 26, 52, 156);
      const bx = basinX - a.x;
      const by = basinY - a.y;
      const bl = Math.hypot(bx, by) || 1;
      steerX += (bx / bl) * 28 + Math.cos(a.heading) * 10;
      steerY += (by / bl) * 22;
      desiredSpeed = a.cruise * (0.92 + 0.16 * Math.sin(this.simTime * 1.4 + a.homeY));
    }

    // 6. Couzin 3-Zone Schooling for Neon Tetras (Repulsion / Orientation / Attraction)
    if (a.archetype === 'tetra') {
      let repX = 0, repY = 0, aliX = 0, aliY = 0, cohX = 0, cohY = 0;
      let aliN = 0, cohN = 0;
      for (const o of this.agents) {
        if (o === a || o.archetype !== 'tetra') continue;
        const dx = o.x - a.x, dy = o.y - a.y;
        const d = Math.hypot(dx, dy);
        if (d < 20 && d > 0.1) {
          repX -= (dx / d) * ((20 - d) / 20);
          repY -= (dy / d) * ((20 - d) / 20);
        } else if (d < 42) {
          aliX += o.vx; aliY += o.vy; aliN++;
          cohX += o.x; cohY += o.y; cohN++;
        } else if (d < 82) {
          cohX += o.x; cohY += o.y; cohN++;
        }
      }
      if (repX !== 0 || repY !== 0) {
        steerX += repX * 52;
        steerY += repY * 46;
      } else {
        if (aliN > 0) {
          const alLen = Math.hypot(aliX, aliY) || 1;
          steerX += (aliX / alLen) * 26 * a.social;
          steerY += (aliY / alLen) * 20 * a.social;
        }
        if (cohN > 0) {
          const cx = cohX / cohN - a.x;
          const cy = cohY / cohN - a.y;
          const cl = Math.hypot(cx, cy) || 1;
          steerX += (cx / cl) * 22 * a.social;
          steerY += (cy / cl) * 18 * a.social;
        }
      }
    }

    // 7. Anticipatory inter-creature separation (includes pair partner close-guard & jellyfish bell)
    let sepVx = 0, sepVy = 0;
    for (const o of this.agents) {
      if (o === a || o.layer === 2) continue;
      if (a.archetype === 'tetra' && o.archetype === 'tetra') continue;
      // Predictive lookahead (0.28s) so fish smoothly arc over/under BEFORE overlapping
      const predDx = (a.x + a.vx * 0.28) - (o.x + (o.vx || 0) * 0.28);
      const predDy = (a.y + a.vy * 0.28) - (o.y + (o.vy || 0) * 0.28);
      const d = Math.hypot(predDx, predDy);
      const padMul = o === a.pairPartner ? 1.05 : 1.38;
      const minSep = (a.bodyRadius + o.bodyRadius) * padMul;
      if (d < minSep && d > 0.1) {
        const w = (minSep - d) / minSep;
        const w2 = w * w;
        // Strongly favor vertical lane glide (Y) over horizontal reversal (X)
        const dirY = Math.abs(predDy) < 3 ? (a.homeY >= o.homeY ? 1 : -1) : Math.sign(predDy);
        steerX += (predDx / d) * w * 32;
        steerY += dirY * (w * 56 + w2 * 45);
        sepVx += (predDx / d) * w2 * 14;
        sepVy += dirY * w2 * 22;
      }
    }

    // 8. Soft curved boundary steering + wake fluid advection
    const bf = this._softBoundaryForce(a, 50, 44, 164);
    steerX += bf.x + wakeFlow.x * 0.85 + world.cx * 3.5;
    steerY += bf.y + wakeFlow.y * 0.85;
    // Hard corner-escape guarantee (never let hover or split stall in a corner)
    if ((a.x < 30 || a.x > 210) && (a.y < 40 || a.y > 170)) {
      steerX = (120 - a.x) * 2.2;
      steerY = (108 - a.y) * 2.2;
      desiredSpeed = Math.max(desiredSpeed, a.cruise * 0.9);
    }

    // 9. C-start kinematics override (prep bend -> explosive burst)
    if (a.cStartPhase === 'prep') {
      a.cStartTimer -= dt;
      a.cStartBend = approach(a.cStartBend, a.cStartSign, 10 * dt);
      desiredSpeed = a.cruise * 0.35;
      if (a.cStartTimer <= 0) {
        a.cStartPhase = 'burst';
        a.cStartTimer = 0.26;
        // Emit strong vortex ring on burst release
        this.wake.emit(a.x, a.y, -a.cStartEscapeDir.x * 32, -a.cStartEscapeDir.y * 26, 1.3, 24, a.cStartSign * 0.9, a.id);
      }
    } else if (a.cStartPhase === 'burst') {
      a.cStartTimer -= dt;
      a.cStartBend = approach(a.cStartBend, 0, 8 * dt);
      steerX = a.cStartEscapeDir.x * 95 + bf.x;
      steerY = a.cStartEscapeDir.y * 95 + bf.y;
      desiredSpeed = a.cruise * 1.9;
      if (a.cStartTimer <= 0) {
        a.cStartPhase = 'none';
      }
    } else {
      a.cStartBend = approach(a.cStartBend, 0, 5 * dt);
    }

    // 10. Integrate 3D horizontal X-Z heading, yawRate, pitch & 9-node flexible spine (like large fish!)
    const sLen = Math.hypot(steerX, steerY) || 1;
    const targetVx = (steerX / sLen) * desiredSpeed + sepVx;
    const targetVy = clamp((steerY / sLen) * desiredSpeed + sepVy, -desiredSpeed * 0.85, desiredSpeed * 0.85);

    const zLimit = 18;
    const zPull = clamp((a.homeZ - a.z) * 0.55 + Math.sin(this.simTime * 0.7 + a.homeY) * 8, -zLimit, zLimit);
    const desiredHeading = Math.atan2(zPull, Math.abs(targetVx) > 0.4 ? targetVx : a.facing);
    let yawErr = wrapAngle(desiredHeading - a.heading);
    // Deterministically arc smoothly through open Z depth when reversing ~180 deg (no paper-flip deadlock!)
    if (Math.abs(yawErr) > 2.45) {
      yawErr = (a.z >= 0 ? -1 : 1) * Math.PI;
    }
    const inCross = Math.abs(Math.sin(a.heading)) > 0.55;
    const baseYawMax = (a.hasSilkVeil ? 3.2 : (a.spec.shape === 'seahorse' ? 2.6 : 4.2)) + a.alert * 1.4;
    const maxYaw = baseYawMax * (inCross ? 1.45 : 1.0);
    a.yawRate = approach(a.yawRate, clamp(yawErr * (inCross ? 4.4 : 3.2), -maxYaw, maxYaw), 11.5 * dt);
    a.heading = wrapAngle(a.heading + a.yawRate * dt);

    const targetSpd = Math.hypot(targetVx, targetVy);
    const accel = a.cStartPhase === 'burst' ? 140 : (a.alert > 0.5 ? 85 : 46);
    a.speed = approach(a.speed, clamp(targetSpd, 2.5, a.cruise * 2.0), accel * dt);

    const desiredPitch = clamp(Math.atan2(targetVy, Math.max(12, a.speed)), -0.34, 0.34);
    a.pitch = approach(a.pitch, desiredPitch, 3.2 * dt);
    a.roll += (clamp(-a.yawRate * 0.14, -0.32, 0.32) - a.roll) * (1 - Math.exp(-dt * 4.5));

    const fx = Math.cos(a.pitch) * Math.cos(a.heading);
    const fy = Math.sin(a.pitch);
    const fz = Math.cos(a.pitch) * Math.sin(a.heading);
    a.vx = fx * a.speed;
    a.vy = fy * a.speed;
    a.vz = fz * a.speed;

    a.x = clamp(a.x + a.vx * dt, 18, 222);
    a.y = clamp(a.y + a.vy * dt + Math.sin(this.simTime * 2.0 + a.homeY) * 0.7 * dt, 26, 184);
    a.z = clamp(a.z + a.vz * dt, -zLimit, zLimit);

    // Track continuous facing sign purely for telemetry & gaze fallback (no mechanical turning timer!)
    const prevFacing = a.facing;
    if (Math.cos(a.heading) > 0.25) a.facing = 1;
    else if (Math.cos(a.heading) < -0.25) a.facing = -1;
    a.turning = Math.abs(Math.sin(a.heading)) > 0.22;
    if (a.facing !== prevFacing && a.turnCooldown <= 0) {
      a.turnCooldown = 0.5;
      this.metrics.totalTurns++;
      if (a.x < 34 || a.x > 206) this.metrics.wallBounceTurns++;
      a.flipHistory.push(this.simTime);
    }

    // Tail oscillation driven by speed & turning effort
    const speedRatio = clamp(a.speed / Math.max(8, a.cruise), 0.15, 2.0);
    a.tailAmp = approach(a.tailAmp, 0.32 + speedRatio * 0.68 + Math.abs(a.yawRate) * 0.12 + a.alert * 0.22, 4.5 * dt);
    a.clock += dt * (2.2 + speedRatio * 4.2 + Math.abs(a.yawRate) * 0.8);

    // Update 9-node horizontal X-Z spine chain
    a.updateHorizontalSpine();

    // Update silk veil SoftChains (Betta & Butterfly-tail Goldfish) anchored EXACTLY to 2.5D peduncle
    if (a.hasSilkVeil && a.softChains.length >= 5) {
      const { project, halfThick, turning } = makeSideProjector(a);
      const shift = turning ? halfThick * 0.55 : 0;
      const rootLocalYs = [-9.5, -4.8, 0, 4.8, 9.5];
      const tipLocalYs = [-36, -18, 0, 18, 36];
      const baseSeg = 3.2;

      for (let r = 0; r < 5; r++) {
        // Project both peduncle root and a reference downstream point through the exact same 2.5D turn projector
        const rootPt = project({ x: -42, y: rootLocalYs[r] }, shift);
        const guidePt = project({ x: -78, y: tipLocalYs[r] }, shift);
        let dx = guidePt.x - rootPt.x;
        let dy = guidePt.y - rootPt.y;
        const guideDist = Math.hypot(dx, dy);
        if (guideDist > 0.5) {
          dx /= guideDist;
          dy /= guideDist;
        } else {
          dx = -a.facing;
          dy = (r - 2) * 0.25;
        }
        // Smooth foreshortening during mid-turn while keeping lush silk length
        const chain = a.softChains[r];
        chain.segLen = clamp(guideDist / (chain.count - 1) * 1.45, 1.5, baseSeg);
        chain.update(
          this.softMode, dt, this.simTime,
          rootPt.x, rootPt.y,
          dx, dy, a.vx, a.vy,
          { x: wakeFlow.x + world.cx * 4, y: wakeFlow.y },
          0.7 + speedRatio * 0.5
        );
      }
    }
  }

  _step3DCruiser(a, dt, world, foods) {
    // Periodic gentle patrol depth sweep (triggers benthic crab/shrimp evasion when passing low)
    a.diveCycle -= dt;
    if (a.diveCycle <= 0) {
      a.diveTimer = 3.8 + Math.random() * 2.0;
      a.diveCycle = (a.isPredator ? 7.5 : 11.5) + Math.random() * 4.5;
    }
    if (a.diveTimer > 0) a.diveTimer -= dt;

    // Check nearby floating food for giant / predator curiosity
    let nearestFood = null, bestFoodD = 95;
    for (const f of foods) {
      if (!f.active || f.sinking) continue;
      const d = Math.hypot(f.x - a.x, f.y - a.y);
      if (d < 16) {
        f.active = false;
        world.meals++;
      } else if (d < bestFoodD) {
        bestFoodD = d;
        nearestFood = f;
      }
    }

    // Locate small fish centroid for predator sweeping pass-through
    const smalls = this.agents.filter((o) => o.layer === 0 && !o.isLarge);
    let schoolX = 120, schoolY = 98;
    if (smalls.length) {
      schoolX = smalls.reduce((s, o) => s + o.x, 0) / smalls.length;
      schoolY = smalls.reduce((s, o) => s + o.y, 0) / smalls.length;
    }

    let targetX = nearestFood ? nearestFood.x : (a.x + Math.cos(a.heading) * 60);
    let targetY = nearestFood
      ? nearestFood.y
      : (a.diveTimer > 0 ? 156 : clamp(a.isPredator ? (schoolY * 0.45 + 58) : (a.homeY + Math.sin(this.simTime * 0.45 + a.homeZ) * 24), 52, 144));

    if (nearestFood) {
      this._setIntent(a, 'FORAGE', 0.85, a.intent === 'FORAGE' ? 0.85 : 0.55, 0.5);
    } else if (a.diveTimer > 0) {
      this._setIntent(a, 'LOW_PATROL', 0.72, a.intent === 'LOW_PATROL' ? 0.72 : 0.55, 0.8);
    } else {
      this._setIntent(a, a.isPredator ? 'PREDATOR_CRUISE' : 'CRUISE', 0.55, a.intent === 'LOW_PATROL' ? 0 : 0.55, 0.8);
    }
    a.gazeTarget = nearestFood
      ? { x: nearestFood.x, y: nearestFood.y }
      : (a.diveTimer > 0 ? { x: targetX, y: 204 } : { x: schoolX, y: schoolY });

    // Smooth wide-tank patrol steering in horizontal X-Z plane (always dorsal-up!)
    const bf = this._softBoundaryForce(a, 46, 46, 168);
    const attractX = nearestFood ? (nearestFood.x - a.x) * 0.7 : (a.isPredator ? (schoolX - a.x) * 0.14 : 0);
    let desiredX = Math.cos(a.heading) * 35 + bf.x * 1.6 + attractX;
    if (a.x < 48) desiredX = Math.abs(desiredX) + 28;
    if (a.x > 192) desiredX = -Math.abs(desiredX) - 28;
    const zLimit = a.isFlatWing ? 28 : 22;
    const zPull = clamp((a.homeZ - a.z) * 0.45 + Math.sin(this.simTime * 0.52 + a.homeY) * 14, -zLimit, zLimit);
    const desiredHeading = Math.atan2(zPull, desiredX);
    let err = wrapAngle(desiredHeading - a.heading);
    if (Math.abs(err) > 2.55) err = (a.z >= 0 ? -1 : 1) * Math.PI;
    const maxYaw = a.isFlatWing ? 1.85 : (a.spec.shape === 'eel' ? 2.4 : 2.1);
    a.yawRate = approach(a.yawRate, clamp(err * 2.4, -maxYaw, maxYaw), 4.6 * dt);
    a.heading = wrapAngle(a.heading + a.yawRate * dt);

    const desiredPitch = clamp(Math.atan2(targetY - a.y + bf.y * 0.5, 64), -0.26, 0.26);
    a.pitch = approach(a.pitch, desiredPitch, 1.8 * dt);
    a.roll += (clamp(-a.yawRate * (a.isFlatWing ? 0.34 : 0.2), -0.4, 0.4) - a.roll) * (1 - Math.exp(-dt * 3.0));

    const targetSpd = a.cruise * (a.diveTimer > 0 ? 0.92 : 1.04);
    a.speed = approach(a.speed, targetSpd, 16 * dt);
    const fx = Math.cos(a.pitch) * Math.cos(a.heading);
    const fy = Math.sin(a.pitch);
    const fz = Math.cos(a.pitch) * Math.sin(a.heading);
    a.vx = fx * a.speed;
    a.vy = fy * a.speed;
    a.x = clamp(a.x + a.vx * dt, 26, 214);
    a.y = clamp(a.y + a.vy * dt, 38, 174);
    a.z = clamp(a.z + fz * a.speed * dt, -zLimit, zLimit);
    a.facing = Math.cos(a.heading) >= 0 ? 1 : -1;

    a.tailAmp = approach(a.tailAmp, 0.85 + Math.abs(a.yawRate) * 0.25, 3.0 * dt);
    a.clock += dt * ((a.isFlatWing ? 2.6 : 4.2) + Math.abs(a.yawRate) * 1.3);
    if (a.isLongBody) {
      a.updateHorizontalSpine();
    }

    // Emit hydrodynamic wake vortices from tail / wingtips
    a.wakeEmitAcc += dt;
    if (a.wakeEmitAcc >= 0.18) {
      a.wakeEmitAcc = 0;
      const tail = a.isLongBody ? a.spine[a.spineCount - 1] : { x: a.x - fx * 18, y: a.y };
      const spin = Math.sin(a.clock) >= 0 ? 1.0 : -1.0;
      const wakeStr = a.isPredator ? 1.55 : 1.15;
      this.wake.emit(tail.x, tail.y, -a.vx * 0.8, -a.vy * 0.65 + spin * 5, wakeStr, 32, spin, a.id);
    }
  }

  _stepJelly(a, dt, world) {
    const wakeFlow = this.wake.sample(a.x, a.y + 10, a.id);
    const pulse = -0.22 * Math.cos(a.clock * Math.PI * 0.5 - 0.85);

    a.wanderAngle += Math.sin(this.simTime * 0.35 + a.homeY) * 0.3 * dt;
    let targetVx = Math.cos(a.wanderAngle) * 4.5 + world.cx * 3.0 + wakeFlow.x * 0.55;
    let targetVy = pulse * 14 + (a.homeY - a.y) * 0.22 + wakeFlow.y * 0.45;

    // Gentle separation from other jellyfish
    for (const o of this.agents) {
      if (o === a || o.layer !== 1) continue;
      const dx = a.x - o.x, dy = a.y - o.y;
      const d = Math.hypot(dx, dy);
      if (d < 52 && d > 0.5) {
        targetVx += (dx / d) * 8;
        targetVy += (dy / d) * 6;
      }
    }
    const bf = this._softBoundaryForce(a, 34, 34, 118);
    targetVx += bf.x * 0.35;
    targetVy += bf.y * 0.35;

    a.vx = approach(a.vx, targetVx, 8 * dt);
    a.vy = approach(a.vy, targetVy, 8 * dt);
    a.x = clamp(a.x + a.vx * dt, 30, 210);
    a.y = clamp(a.y + a.vy * dt, 34, 128);
    a.speed = Math.hypot(a.vx, a.vy);
    a.clock += dt * 1.38;
    a.angle += (clamp(-a.vx * 0.032 + wakeFlow.x * 0.014, -0.35, 0.35) - a.angle) * (1 - Math.exp(-dt * 2.2));
    a.intent = Math.hypot(wakeFlow.x, wakeFlow.y) > 4.5 ? 'WAKE_SWAY' : 'DRIFT';

    // Update 6 primary tentacles + 2 oral arms via SoftChain A/B
    const widthPulse = 1 + 0.14 * Math.cos(a.clock * Math.PI * 0.5 - 0.35);
    const bob = 2.4 * Math.sin(a.clock * Math.PI * 0.5 - 0.5);
    const co = Math.cos(a.angle), si = Math.sin(a.angle);
    const downX = -si, downY = co;

    for (let i = 0; i < 6; i++) {
      const lx = (-11 + i * 4.4) * widthPulse;
      const ly = 2 + bob;
      const rx = a.x + lx * co - ly * si;
      const ry = a.y + lx * si + ly * co;
      const tipFlow = this.wake.sample(rx, ry + 14, a.id);
      a.softChains[i].update(
        this.softMode, dt, this.simTime,
        rx, ry, downX, downY, a.vx, a.vy,
        { x: tipFlow.x + world.cx * 4, y: tipFlow.y },
        1.0
      );
    }
    for (let i = 0; i < 2; i++) {
      const lx = i === 0 ? -3.4 : 3.4;
      const ly = 2 + bob;
      const rx = a.x + lx * co - ly * si;
      const ry = a.y + lx * si + ly * co;
      a.softChains[6 + i].update(
        this.softMode, dt, this.simTime,
        rx, ry, downX, downY, a.vx, a.vy,
        { x: wakeFlow.x + world.cx * 3, y: wakeFlow.y },
        0.85
      );
    }
  }

  _stepBenthic(a, dt, world, foods, shark) {
    // Check overhead diving/low pelagic fish threat (Layer 0 -> Layer 2 cross-layer interaction!)
    let threat = null, minD = 66;
    for (const o of this.agents) {
      if (o.layer !== 0) continue;
      if (o.y < 138) continue;
      const d = Math.hypot(o.x - a.x, o.y - a.y);
      const effectiveR = o.isLarge ? 74 : 46;
      if (d < effectiveR && d < minD) {
        minD = d;
        threat = o;
      }
    }

    if (threat) {
      a.alert = clamp(a.alert + 2.8 * dt, 0, 1);
      a.gazeTarget = { x: threat.x, y: threat.y };
      this.links.push({ type: 'BENTHIC_EVADE', ax: threat.x, ay: threat.y, bx: a.x, by: a.y });
      const wasEvading = a.intent === 'BENTHIC_EVADE';
      this._setIntent(a, 'BENTHIC_EVADE', 1.0, wasEvading ? 1.0 : 0.4, 0.4, true);
      if (!wasEvading) {
        this._recordEvent('BENTHIC_EVADE', threat.x, threat.y, a.x, a.y);
      }
      const awaySign = a.x >= threat.x ? 1 : -1;
      const safeSign = (awaySign > 0 && a.x > 194) ? -1 : (awaySign < 0 && a.x < 46 ? 1 : awaySign);
      if (a.spec.shape === 'shrimp') {
        // Shrimp tail-flip backward dart!
        a.vx = approach(a.vx, safeSign * 34, 95 * dt);
        a.facing = -safeSign; // shrimp flips backwards
      } else {
        // Crab raises giant claw & sidesteps away
        a.vx = approach(a.vx, safeSign * 18, 55 * dt);
        a.facing = threat.x >= a.x ? 1 : -1; // faces threat with claw raised
      }
    } else {
      a.alert = Math.max(0, a.alert - 0.75 * dt);
      // Look for sinking food
      let sinkFood = null, bestFD = 120;
      for (const f of foods) {
        if (!f.active || !f.sinking) continue;
        const d = Math.abs(f.x - a.x);
        if (d < bestFD) { bestFD = d; sinkFood = f; }
      }
      if (sinkFood) {
        this._setIntent(a, 'FORAGE_FLOOR', 0.75, a.intent === 'BENTHIC_EVADE' ? 0 : 0.4, 0.4);
        const dx = sinkFood.x - a.x;
        a.vx = approach(a.vx, Math.sign(dx) * 24, 48 * dt);
        a.gazeTarget = { x: sinkFood.x, y: sinkFood.y };
        if (Math.hypot(sinkFood.x - a.x, sinkFood.y - a.y) < 16) {
          sinkFood.active = false;
          world.meals++;
        }
      } else {
        this._setIntent(a, 'FORAGE_FLOOR', 0.4, a.intent === 'BENTHIC_EVADE' ? 0 : 0.4, 0.6);
        // Gentle sand floor patrol with pauses
        a.wanderAngle += dt * 0.75;
        const patrolTargetX = 120 + Math.sin(a.wanderAngle + (a.spec.shape === 'shrimp' ? 0 : 2.1)) * 74;
        const dx = patrolTargetX - a.x;
        const targetVx = Math.abs(dx) > 6 ? Math.sign(dx) * a.cruise * 0.75 : 0;
        a.vx = approach(a.vx, targetVx, 28 * dt);
      }
      if (Math.abs(a.vx) > 2.2) a.facing = a.vx > 0 ? 1 : -1;
    }

    a.x = clamp(a.x + a.vx * dt, 26, 214);
    a.speed = Math.abs(a.vx);
    a.clock += dt * (2.6 + a.speed * 0.25);

    // Update shrimp antennae SoftChains (anchored to 1.25x rostrum)
    if (a.spec.shape === 'shrimp' && a.softChains.length >= 2) {
      const wakeFlow = this.wake.sample(a.x, a.y - 6, a.id);
      const d = a.facing;
      const sweepBack = a.alert > 0.4 ? -d : d;
      const crouch = clamp(a.alert, 0, 1) * 1.8;
      a.softChains[0].update(
        this.softMode, dt, this.simTime,
        a.x + d * 14.5, a.y - (4.2 - crouch) * 1.25,
        sweepBack * 0.85, -0.45, a.vx, 0,
        { x: wakeFlow.x + world.cx * 4, y: wakeFlow.y },
        0.8 + a.alert * 0.7
      );
      a.softChains[1].update(
        this.softMode, dt, this.simTime,
        a.x + d * 13.8, a.y - (2.8 - crouch) * 1.25,
        sweepBack * 0.92, -0.15, a.vx, 0,
        { x: wakeFlow.x + world.cx * 4, y: wakeFlow.y },
        0.7 + a.alert * 0.6
      );
    }
  }

  _updateOrgans(a, dt) {
    // Gill respiration rate rises with alert & burst speed
    const speedRatio = clamp(a.speed / Math.max(8, a.cruise), 0, 2);
    const gillFreq = 3.2 + a.alert * 4.5 + speedRatio * 1.4;
    a.gillPhase += dt * gillFreq;
    a.gillAmp = approach(a.gillAmp, 0.38 + a.alert * 0.55 + speedRatio * 0.18, 3.5 * dt);

    // Pectoral fin Labriform sculling faster during hover/observe
    const hoverBoost = a.intent === 'HOVER_OBSERVE' || a.intent === 'PROBE_JELLY' ? 1.55 : 1.0;
    a.pecPhase += dt * (4.6 * hoverBoost + a.alert * 2.2);

    // Smooth gaze tracking toward current ecological target or forward heading
    let gx = a.facing;
    let gy = clamp(a.vy * 0.04, -0.5, 0.5);
    if (a.gazeTarget) {
      const dx = a.gazeTarget.x - a.x;
      const dy = a.gazeTarget.y - a.y;
      const d = Math.hypot(dx, dy) || 1;
      gx = dx / d;
      gy = dy / d;
    }
    a.gazeDir.x += (gx - a.gazeDir.x) * (1 - Math.exp(-dt * 8));
    a.gazeDir.y += (gy - a.gazeDir.y) * (1 - Math.exp(-dt * 8));
  }

  _trackStability(a, dt) {
    // Corner stuck detection: near any corner (within 24px of both X and Y wall) for > 1.8s
    const nearX = a.x < 24 || a.x > 216;
    const nearY = a.y < 32 || a.y > 180;
    if (a.layer === 0 && nearX && nearY) {
      a.cornerStuckTime += dt;
      if (a.cornerStuckTime > 1.8) {
        this.metrics.cornerStuckCount++;
        a.cornerStuckTime = 0;
      }
    } else {
      a.cornerStuckTime = Math.max(0, a.cornerStuckTime - dt * 2);
    }

    // High-frequency flip jitter detection: >= 3 facing flips within 1.0s
    if (a.flipHistory.length > 0) {
      while (a.flipHistory.length > 0 && this.simTime - a.flipHistory[0] > 1.0) {
        a.flipHistory.shift();
      }
      if (a.flipHistory.length >= 3) {
        this.metrics.highFreqFlipCount++;
        a.flipHistory.length = 0;
      }
    }
  }
}
