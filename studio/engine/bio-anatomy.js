// Anatomical layered neon renderers for the 5 representative cross-layer archetypes:
// 1. Schooling small fish: neon_tetra, clownfish (side-profile 2.5D + independent organs)
// 2. Flowing long-fin fish: betta_neon (silk multi-ribbed veil fins driven by SoftChain A/B)
// 3. Large predator: neon_shark (24-node horizontal X-Z spine + gill slits + sweeping pectorals)
// 4. Upper pelagic jelly: sakura_jelly, moon_jelly (double bell + gonad crown + SoftChain tentacles)
// 5. Benthic shrimp & crab: sakura_shrimp, fiddler_crab (articulated limbs + SoftChain antennae + threat claw)
//
// Visual ratio: 70% crisp cyber-neon structural lines + 30% translucent anatomical gradient & micro-motion.
// ESP32 compatibility: normalized control geometry & compact state scalars (gillOpen, pecPhase, cStartBend, gaze).

import { TAU, clamp, smoothstep } from './neon-renderer.js';

function deformSideOrgPoint(pt, phase, amp, cStartBend = 0) {
  const rear = clamp((84 - pt.x) / 176, 0, 1);
  const travelWave = (0.3 + 7.8 * rear * rear) * amp * Math.sin(phase - 5.2 * rear);
  // C-start prep curves the whole body into a tight C before explosive burst
  const cCurve = cStartBend * 18 * Math.sin(rear * Math.PI);
  const bend = travelWave + cCurve;
  const slope = (-(15.6 * rear * Math.sin(phase - 5.2 * rear)
    - 5.2 * (0.3 + 7.8 * rear * rear) * Math.cos(phase - 5.2 * rear)) * amp / 176)
    + (cStartBend * 0.24 * Math.cos(rear * Math.PI));
  return {
    x: pt.x - pt.y * slope * 0.45,
    y: pt.y + bend,
  };
}

export function makeSideProjector(entity) {
  const s = entity.scale * entity.growth;
  const amp = (entity.spec.flex ?? 1.0) * entity.tailAmp;
  const cBend = entity.cStartBend || 0;
  const camDist = 250;
  const halfThick = (entity.spec.shape === 'puffer' ? 14.5 : (entity.spec.shape === 'clown' ? 11.5 : 9.2)) * s;

  // Use 9-node horizontal X-Z spine chain for organic large-fish-style 3D arc turns!
  if (entity.spine && entity.spineCount >= 2) {
    const sinHead = Math.abs(Math.sin(entity.heading));
    const turning = sinHead > 0.18;
    const curDir = Math.cos(entity.heading) >= 0 ? 1 : -1;
    const isPuffer = entity.spec.shape === 'puffer';
    const isSeahorse = entity.spec.shape === 'seahorse';
    const snoutX = isSeahorse ? 38 : (isPuffer ? 64 : 86);
    const totalLen = isSeahorse ? 92 : (isPuffer ? 128 : 178);
    const swishScale = isPuffer ? 0.45 : (isSeahorse ? 0.38 : 1.0);

    const sampleSpine = (u) => {
      const fIdx = clamp(u, 0, 1) * (entity.spineCount - 1);
      const i0 = Math.min(entity.spineCount - 2, Math.floor(fIdx));
      const frac = fIdx - i0;
      const p0 = entity.spine[i0];
      const p1 = entity.spine[i0 + 1];
      const cx = p0.x + (p1.x - p0.x) * frac;
      const cy = p0.y + (p1.y - p0.y) * frac;
      const cz = p0.z + (p1.z - p0.z) * frac;
      const a = entity.spine[Math.max(0, i0 - 1)];
      const b = entity.spine[Math.min(entity.spineCount - 1, i0 + 2)];
      let tx = a.x - b.x, tz = a.z - b.z;
      const len = Math.hypot(tx, tz) || 1;
      tx /= len; tz /= len;
      return { cx, cy, cz, rx: tz, rz: -tx };
    };

    const project = (pt, wallShift = 0, extraY = 0) => {
      const u = clamp((snoutX - pt.x) / totalLen, 0, 1);
      const fr = sampleSpine(u);
      const swish = ((0.35 + 9.2 * u * u) * amp * swishScale * Math.sin(entity.clock - 5.0 * u)
        + cBend * 14 * Math.sin(u * Math.PI)) * s;
      const taper = u > 0.04 && u < 0.80 ? Math.sin(((u - 0.04) / 0.76) * Math.PI) : 0;
      const lat = swish + wallShift * taper;
      const wx = fr.cx + fr.rx * lat;
      const wy = fr.cy + (pt.y + extraY) * s;
      const wz = fr.cz + fr.rz * lat;
      const persp = camDist / Math.max(95, wz + camDist);
      return { x: 120 + (wx - 120) * persp, y: 120 + (wy - 120) * persp };
    };

    return { project, sinHead, headYaw: entity.heading, halfThick, s, dir: curDir, turnBaseDir: curDir, turning, pitch: entity.pitch || 0 };
  }

  // Fallback for static thumbnail mocks without a live spine array
  const dir = entity.facing || 1;
  const project = (pt, wallShift = 0, extraY = 0) => ({
    x: entity.x + pt.x * s * dir,
    y: entity.y + (pt.y + extraY) * s,
  });
  return { project, sinHead: 0, headYaw: 0, halfThick, s, dir, turnBaseDir: dir, turning: false, pitch: 0 };
}

/**
 * Renders small schooling fish (neon_tetra) and reef clownfish (clownfish)
 * with anatomical dorsal-ventral gradient, breathing operculum, independent pectoral/pelvic fins,
 * damped tail tip, and gaze-tracked eye.
 */
export function renderAnatomicalSmallFish(painter, entity) {
  const { spec } = entity;
  const isTetra = spec.shape === 'tetra';
  const { project, sinHead, halfThick, s, dir, turning } = makeSideProjector(entity);
  const shift = turning ? halfThick * 0.55 : 0;

  painter.beginEntity();

  // Body silhouette
  const bodyPts = isTetra
    ? [
        { x: 84, y: 0 }, { x: 54, y: -15 }, { x: 8, y: -17 }, { x: -34, y: -12 },
        { x: -62, y: -6 }, { x: -94, y: -21 }, { x: -78, y: 0 }, { x: -94, y: 21 },
        { x: -62, y: 6 }, { x: -34, y: 13 }, { x: 8, y: 17 }, { x: 54, y: 14 }, { x: 84, y: 0 },
      ]
    : [
        { x: 82, y: 1 }, { x: 64, y: -24 }, { x: 20, y: -34 }, { x: -30, y: -26 },
        { x: -62, y: -11 }, { x: -94, y: -25 }, { x: -83, y: 0 }, { x: -94, y: 25 },
        { x: -62, y: 11 }, { x: -30, y: 26 }, { x: 20, y: 34 }, { x: 64, y: 24 }, { x: 82, y: 1 },
      ];

  // 1. Back-wall 3D volume rim during turn
  if (turning && sinHead > 0.14) {
    painter.drawStroke(bodyPts.map((p) => project(p, -halfThick)), {
      color: spec.primary,
      width: 0.85,
      alpha: 0.34 * sinHead,
      glow: 2,
      closed: true,
      role: 'detail',
    });
  }

  // 2. Dorsal & anal translucent fins (independent subtle phase lag)
  const finFlutter = Math.sin(entity.clock * 1.15 - 1.1) * 3.2;
  if (isTetra) {
    const dorsal = [
      { x: 18, y: -16 }, { x: 4, y: -33 + finFlutter * 0.45 }, { x: -16, y: -28 + finFlutter * 0.7 }, { x: -18, y: -14 },
    ].map((p) => project(p, shift));
    painter.drawStroke(dorsal, {
      color: '#6bf6ff', color2: '#2399ff', width: 0.9, alpha: 0.72, glow: 4, fill: true, fillAlpha: 0.11, role: 'fin',
    });
    const anal = [
      { x: -16, y: 14 }, { x: -34, y: 26 - finFlutter * 0.4 }, { x: -54, y: 18 }, { x: -52, y: 8 },
    ].map((p) => project(p, shift));
    painter.drawStroke(anal, {
      color: spec.secondary, width: 0.85, alpha: 0.68, glow: 3, fill: true, fillAlpha: 0.10, role: 'fin',
    });
  } else {
    const dorsal = [
      { x: 34, y: -31 }, { x: 14, y: -49 + finFlutter * 0.4 }, { x: -18, y: -47 + finFlutter * 0.65 }, { x: -44, y: -24 },
    ].map((p) => project(p, shift));
    painter.drawStroke(dorsal, {
      color: spec.accent, color2: spec.primary, width: 1.05, alpha: 0.82, glow: 5, fill: true, fillAlpha: 0.14, role: 'fin',
    });
    const pelvic = [
      { x: 18, y: 31 }, { x: 4, y: 45 - finFlutter * 0.35 }, { x: -18, y: 39 }, { x: -24, y: 26 },
    ].map((p) => project(p, shift));
    painter.drawStroke(pelvic, {
      color: spec.accent, width: 0.95, alpha: 0.74, glow: 4, fill: true, fillAlpha: 0.12, role: 'fin',
    });
  }

  // 3. Main body with dorsal-to-ventral anatomical gradient
  painter.drawStroke(bodyPts.map((p) => project(p, shift)), {
    color: spec.primary,
    color2: isTetra ? '#10386e' : '#a83412',
    gradAxis: 'dorsal',
    width: isTetra ? 1.25 : 1.4,
    glow: 6,
    fill: true,
    fillAlpha: 0.22,
    closed: true,
    role: 'body',
  });

  // 4. Anatomical markings (neon lateral band / clownfish white bands)
  if (isTetra) {
    // Signature electric cyan iridescent lateral stripe + crimson posterior belly glow
    const stripe = [{ x: 64, y: -4 }, { x: 24, y: -6 }, { x: -18, y: -4 }, { x: -56, y: -1 }].map((p) => project(p, shift + 0.6));
    painter.drawStroke(stripe, { color: '#28f8ff', color2: '#6cffd8', width: 1.65, alpha: 0.96, glow: 7, role: 'body' });
    const belly = [{ x: 4, y: 6 }, { x: -30, y: 7 }, { x: -64, y: 2 }].map((p) => project(p, shift + 0.5));
    painter.drawStroke(belly, { color: '#ff3b62', color2: '#ff6e7f', width: 1.45, alpha: 0.9, glow: 6, role: 'fin' });
  } else {
    const bands = [
      [{ x: 42, y: -26 }, { x: 35, y: 0 }, { x: 42, y: 26 }],
      [{ x: 4, y: -33 }, { x: -4, y: 0 }, { x: 4, y: 33 }],
      [{ x: -44, y: -20 }, { x: -49, y: 0 }, { x: -44, y: 20 }],
    ];
    for (const b of bands) {
      painter.drawStroke(b.map((p) => project(p, shift + 0.6)), {
        color: '#e8fbff', width: 1.7, alpha: 0.86, glow: 4, role: 'detail',
      });
    }
  }

  // 5. Breathing operculum (gill cover micro-expansion)
  const gillOpen = (0.5 + 0.5 * Math.sin(entity.gillPhase)) * entity.gillAmp;
  const gx = isTetra ? 46 : 48;
  const gH = isTetra ? 9.5 : 16.5;
  const gillPts = [
    { x: gx + 3, y: -gH },
    { x: gx - 2.5 - gillOpen * 4.5, y: 0 },
    { x: gx + 2, y: gH },
  ].map((p) => project(p, shift + 0.8));
  painter.drawStroke(gillPts, {
    color: isTetra ? '#9cf8ff' : '#ffd8a8',
    width: 0.85,
    alpha: 0.55 + gillOpen * 0.35,
    glow: 2,
    role: 'gill',
  });

  // 6. Independent phase pectoral fin (Labriform sculling when hovering, tucked when dashing)
  const hoverFactor = clamp(1.1 - entity.speed / Math.max(10, entity.cruise * 1.25), 0.15, 1.0);
  const pecSwing = Math.sin(entity.pecPhase) * (9.5 * hoverFactor + 2.5);
  const pecTuck = (1 - hoverFactor) * 10;
  const px0 = isTetra ? 34 : 30;
  const py0 = isTetra ? 5 : 8;
  const pecPts = [
    { x: px0, y: py0 },
    { x: px0 - 14 - pecTuck, y: py0 + 14 + pecSwing },
    { x: px0 - 24 - pecTuck * 0.8, y: py0 + 6 + pecSwing * 0.65 },
    { x: px0 - 6, y: py0 + 2 },
  ].map((p) => project(p, shift + 1.2));
  painter.drawStroke(pecPts, {
    color: isTetra ? '#7cf6ff' : spec.accent,
    width: 0.9,
    alpha: 0.72,
    glow: 3,
    fill: true,
    fillAlpha: 0.14,
    closed: true,
    role: 'fin',
  });

  // 7. Gaze-tracked anatomical eye
  const eyeLocal = isTetra ? { x: 64, y: -3.5 } : { x: 58, y: -7.5 };
  const eyePos = project(eyeLocal, shift + 1.0);
  const eyeR = clamp((isTetra ? 4.4 : 5.2) * s, 1.15, 3.0);
  const gz = entity.gazeDir || { x: dir, y: 0 };
  painter.drawAnatomicalEye(eyePos.x, eyePos.y, eyeR, gz.x, gz.y, isTetra ? '#5ef6ff' : '#ffd27d', 0.98);

  painter.endEntity();
}

/**
 * Renders flowing long-fin Betta (betta_neon) with SoftChain-driven silk veil tail,
 * flaring dorsal/anal curtains, breathing operculum (flares during pair display),
 * independent pectoral fins, and gaze-tracked eye.
 */
export function renderAnatomicalBetta(painter, entity) {
  const { spec } = entity;
  const { project, sinHead, halfThick, s, dir, turning } = makeSideProjector(entity);
  const shift = turning ? halfThick * 0.55 : 0;
  const flare = entity.intent === 'PAIR_PLAY' || entity.alert > 0.55 ? 1.25 : 1.0;

  painter.beginEntity();

  // 1. SoftChain-driven translucent silk tail veil (constructed from 5 physical/analytic fin rays)
  if (entity.softChains && entity.softChains.length >= 5) {
    const rays = entity.softChains.slice(0, 5);
    // Outer translucent veil membrane polygon connecting top ray -> tips -> bottom ray
    const topRay = rays[0].pts;
    const botRay = rays[4].pts;
    const veilPoly = [];
    for (let i = 0; i < topRay.length; i++) veilPoly.push(topRay[i]);
    for (let r = 1; r < 4; r++) {
      const rp = rays[r].pts;
      veilPoly.push(rp[rp.length - 1]);
    }
    for (let i = botRay.length - 1; i >= 0; i--) veilPoly.push(botRay[i]);

    painter.drawStroke(veilPoly, {
      color: spec.secondary,
      color2: spec.accent,
      width: 1.05,
      alpha: 0.78,
      glow: 6,
      fill: true,
      fillAlpha: 0.13,
      closed: true,
      role: 'membrane',
    });

    // Individual delicate silk fin rays inside the veil
    for (let r = 0; r < 5; r++) {
      painter.drawStroke(rays[r].pts, {
        color: r % 2 === 0 ? spec.accent : spec.primary,
        color2: spec.secondary,
        width: 0.72,
        alpha: 0.62,
        glow: 3,
        role: 'fin',
      });
    }
  }

  // 2. Sweeping dorsal & anal silk curtains (Betta: dramatic flare; Goldfish: round fan fins)
  const isGoldfish = spec.shape === 'goldfish';
  const wave = Math.sin(entity.clock * 0.9 - 1.2) * 4.5 * flare;
  const dorsal = isGoldfish
    ? [
        { x: 26, y: -22 },
        { x: 4, y: -44 + wave * 0.4 },
        { x: -24, y: -38 + wave * 0.7 },
        { x: -34, y: -15 },
      ].map((p) => project(p, shift))
    : [
        { x: 30, y: -20 },
        { x: 6, y: -52 * flare + wave * 0.45 },
        { x: -34, y: -56 * flare + wave * 0.85 },
        { x: -56, y: -32 * flare + wave },
        { x: -42, y: -11 },
      ].map((p) => project(p, shift));
  painter.drawStroke(dorsal, {
    color: spec.secondary, color2: spec.accent, width: 1.05, alpha: 0.82, glow: 5, fill: true, fillAlpha: 0.13, role: 'membrane',
  });

  const anal = isGoldfish
    ? [
        { x: 10, y: 22 },
        { x: -12, y: 38 - wave * 0.35 },
        { x: -34, y: 32 - wave * 0.6 },
        { x: -36, y: 14 },
      ].map((p) => project(p, shift))
    : [
        { x: 24, y: 20 },
        { x: -2, y: 54 * flare - wave * 0.4 },
        { x: -44, y: 52 * flare - wave * 0.8 },
        { x: -58, y: 26 * flare - wave * 0.9 },
        { x: -42, y: 11 },
      ].map((p) => project(p, shift));
  painter.drawStroke(anal, {
    color: spec.primary, color2: spec.accent, width: 1.05, alpha: 0.82, glow: 5, fill: true, fillAlpha: 0.13, role: 'membrane',
  });

  // 3. Sleek iridescent torso
  const body = [
    { x: 78, y: 0 }, { x: 52, y: -19 }, { x: 6, y: -22 }, { x: -44, y: -11 },
    { x: -44, y: 11 }, { x: 6, y: 22 }, { x: 52, y: 19 }, { x: 78, y: 0 },
  ];
  if (turning && sinHead > 0.14) {
    painter.drawStroke(body.map((p) => project(p, -halfThick)), {
      color: spec.primary, width: 0.85, alpha: 0.34 * sinHead, glow: 2, closed: true, role: 'detail',
    });
  }
  painter.drawStroke(body.map((p) => project(p, shift)), {
    color: spec.primary,
    color2: '#3f1e78',
    gradAxis: 'dorsal',
    width: 1.35,
    glow: 6,
    fill: true,
    fillAlpha: 0.24,
    closed: true,
    role: 'body',
  });

  // Subtle metallic lateral sheen line
  const sheen = [{ x: 56, y: -3 }, { x: 14, y: -5 }, { x: -36, y: -2 }].map((p) => project(p, shift + 0.6));
  painter.drawStroke(sheen, { color: spec.accent, width: 0.85, alpha: 0.62, glow: 2, role: 'detail' });

  // 4. Operculum (flares wider when displaying or alert)
  const gillOpen = (0.5 + 0.5 * Math.sin(entity.gillPhase)) * entity.gillAmp * flare;
  const gill = [
    { x: 48, y: -12 },
    { x: 41 - gillOpen * 5.5, y: 0 },
    { x: 46, y: 12 },
  ].map((p) => project(p, shift + 0.9));
  painter.drawStroke(gill, { color: '#ff96ea', width: 0.95, alpha: 0.62 + gillOpen * 0.3, glow: 2, role: 'gill' });

  // 5. Delicate fan-like pectoral fin (constant Labriform hovering balance)
  const pecSwing = Math.sin(entity.pecPhase) * 11;
  const pec = [
    { x: 34, y: 6 },
    { x: 20, y: 22 + pecSwing * 0.8 },
    { x: 8, y: 14 + pecSwing },
    { x: 24, y: 4 },
  ].map((p) => project(p, shift + 1.1));
  painter.drawStroke(pec, {
    color: spec.accent, width: 0.85, alpha: 0.72, glow: 3, fill: true, fillAlpha: 0.14, closed: true, role: 'fin',
  });

  // 6. Gaze-tracked eye
  const eyePos = project({ x: 58, y: -5 }, shift + 1.0);
  const eyeR = clamp(4.6 * s, 1.3, 2.8);
  const gz = entity.gazeDir || { x: dir, y: 0 };
  painter.drawAnatomicalEye(eyePos.x, eyePos.y, eyeR, gz.x, gz.y, '#7df7ff', 0.98);

  painter.endEntity();
}

/**
 * Renders large pelagic predator (neon_shark) using 24-node horizontal X-Z spine chain,
 * dorsal-ventral countershading gradient, 3 animated breathing gill slits, sweeping pectoral fins,
 * Carangiform crescent tail, and predatory gaze-tracked eye.
 */
export function renderAnatomicalShark(painter, entity) {
  const { spec } = entity;
  const s = entity.scale * entity.growth;
  const flex = (spec.flex ?? 1.05) * entity.tailAmp;
  const cBend = entity.cStartBend || 0;
  const depthFade = clamp(1.04 - (entity.z + 28) / 195, 0.68, 1.0);
  const camDist = 250;
  const halfThick = 11.5 * s;

  const sampleSpine = (u) => {
    const fIdx = clamp(u, 0, 1) * (entity.spineCount - 1);
    const i0 = Math.min(entity.spineCount - 2, Math.floor(fIdx));
    const frac = fIdx - i0;
    const p0 = entity.spine[i0];
    const p1 = entity.spine[i0 + 1];
    const cx = p0.x + (p1.x - p0.x) * frac;
    const cy = p0.y + (p1.y - p0.y) * frac;
    const cz = p0.z + (p1.z - p0.z) * frac;
    const a = entity.spine[Math.max(0, i0 - 1)];
    const b = entity.spine[Math.min(entity.spineCount - 1, i0 + 2)];
    let tx = a.x - b.x, tz = a.z - b.z;
    const len = Math.hypot(tx, tz) || 1;
    tx /= len; tz /= len;
    return { cx, cy, cz, rx: tz, rz: -tx };
  };

  const projectPt = (pt, wallOffset = 0) => {
    const u = clamp((96 - pt.x) / 198, 0, 1);
    const fr = sampleSpine(u);
    const swish = ((0.4 + 11.5 * u * u) * flex * Math.sin(entity.clock - 4.9 * u)
      + cBend * 14 * Math.sin(u * Math.PI)) * s;
    const taper = u > 0.04 && u < 0.78 ? Math.sin(((u - 0.04) / 0.74) * Math.PI) : 0;
    const lat = swish + wallOffset * taper;
    const wx = fr.cx + fr.rx * lat;
    const wy = fr.cy + pt.y * s;
    const wz = fr.cz + fr.rz * lat;
    const persp = camDist / Math.max(95, wz + camDist);
    return { x: 120 + (wx - 120) * persp, y: 120 + (wy - 120) * persp };
  };

  painter.beginEntity();

  const body = [
    { x: 96, y: 3 }, { x: 68, y: -16 }, { x: 24, y: -24 }, { x: -2, y: -56 },
    { x: -16, y: -22 }, { x: -46, y: -15 }, { x: -54, y: -23 }, { x: -64, y: -10 },
    { x: -102, y: -36 }, { x: -85, y: -2 }, { x: -98, y: 26 }, { x: -64, y: 9 },
    { x: -12, y: 20 }, { x: 34, y: 19 }, { x: 68, y: 13 }, { x: 96, y: 3 },
  ];

  // 1. Far-side 3D thickness silhouette + far pectoral fin
  painter.drawStroke(body.map((p) => projectPt(p, -halfThick)), {
    color: spec.primary, width: 0.9, alpha: 0.30 * depthFade, glow: 2, closed: true, role: 'detail',
  });
  const pecSway = Math.sin(entity.pecPhase * 0.65) * 4.0;
  const farPec = [
    { x: 26, y: 12 }, { x: 6, y: 40 - pecSway * 0.6 }, { x: -12, y: 16 },
  ].map((p) => projectPt(p, -halfThick * 1.15));
  painter.drawStroke(farPec, {
    color: '#2570b8', width: 0.9, alpha: 0.42 * depthFade, glow: 2, fill: true, fillAlpha: 0.08, closed: true, role: 'fin',
  });

  // 2. Main predatory fuselage with countershading gradient
  painter.drawStroke(body.map((p) => projectPt(p, halfThick * 0.55)), {
    color: spec.primary,
    color2: '#133252',
    gradAxis: 'dorsal',
    width: 1.5,
    alpha: depthFade,
    glow: 7,
    fill: true,
    fillAlpha: 0.22 * depthFade,
    closed: true,
    role: 'body',
  });

  // 3. Bioluminescent lateral line + countershading belly edge
  const latLine = [
    { x: 66, y: -3 }, { x: 20, y: -6 }, { x: -24, y: -4 }, { x: -62, y: -1 },
  ].map((p) => projectPt(p, halfThick * 0.65));
  painter.drawStroke(latLine, {
    color: spec.secondary, width: 0.95, alpha: 0.72 * depthFade, glow: 3, role: 'detail',
  });

  // 4. Three breathing gill slits (pulsing softly with respiration / speed)
  const gillOpen = (0.5 + 0.5 * Math.sin(entity.gillPhase)) * entity.gillAmp;
  for (let i = 0; i < 3; i++) {
    const gx = 46 - i * 6.5;
    const slit = [
      { x: gx, y: -5 },
      { x: gx - 1.5 - gillOpen * 2.2, y: 1.5 },
      { x: gx - 1.8, y: 8 },
    ].map((p) => projectPt(p, halfThick * 0.7));
    painter.drawStroke(slit, {
      color: spec.accent,
      width: 0.9 + gillOpen * 0.35,
      alpha: (0.62 + gillOpen * 0.32) * depthFade,
      glow: 2,
      role: 'gill',
    });
  }

  // 5. Foreground sweeping pectoral wing
  const nearPec = [
    { x: 28, y: 12 },
    { x: 4, y: 47 + pecSway },
    { x: -16, y: 20 + pecSway * 0.4 },
    { x: -6, y: 14 },
  ].map((p) => projectPt(p, halfThick * 0.85));
  painter.drawStroke(nearPec, {
    color: spec.secondary, color2: spec.primary, width: 1.15, alpha: 0.86 * depthFade, glow: 4, fill: true, fillAlpha: 0.14, closed: true, role: 'fin',
  });

  // 6. Sharp predatory eye tracking target
  const eyePos = projectPt({ x: 72, y: -4.5 }, halfThick * 0.72);
  const gz = entity.gazeDir || { x: Math.cos(entity.heading), y: 0 };
  painter.drawAnatomicalEye(eyePos.x, eyePos.y, clamp(3.9 * s, 1.5, 2.8), gz.x, gz.y, spec.accent, depthFade);

  painter.endEntity();
}

/**
 * Renders Layer 1 Jellyfish (sakura_jelly / moon_jelly) with pulsing double bell,
 * radial umbrella ribs, internal gonad crown, and SoftChain-driven trailing tentacles.
 */
export function renderAnatomicalJelly(painter, entity) {
  const { spec, x, y, angle, clock } = entity;
  const a = clock * Math.PI * 0.5;
  const widthPulse = 1 + 0.14 * Math.cos(a - 0.35);
  const sinA = Math.sin(a);
  const bob = 2.4 * Math.sin(a - 0.5);
  const co = Math.cos(angle), si = Math.sin(angle);
  const toWorld = (lx, ly) => ({
    x: x + lx * co - ly * si,
    y: y + lx * si + ly * co,
  });

  painter.beginEntity();

  // 1. SoftChain-driven primary tentacles (6) + oral arms (2)
  if (entity.softChains && entity.softChains.length >= 8) {
    for (let i = 0; i < 6; i++) {
      painter.drawStroke(entity.softChains[i].pts, {
        color: spec.secondary,
        color2: spec.primary,
        width: 0.92,
        alpha: 0.68,
        glow: 4,
        role: 'tentacle',
      });
    }
    for (let i = 6; i < 8; i++) {
      painter.drawStroke(entity.softChains[i].pts, {
        color: spec.accent,
        color2: spec.secondary,
        width: 1.1,
        alpha: 0.58,
        glow: 4,
        role: 'membrane',
      });
    }
  }

  // 2. Outer translucent bell dome + scalloped margin
  const bell = [];
  for (let i = 0; i <= 22; i++) {
    const th = Math.PI + (Math.PI * i) / 22;
    bell.push(toWorld(
      Math.cos(th) * 14.5 * widthPulse,
      Math.sin(th) * (10.8 * (1 + 0.17 * sinA)) + 2 + bob
    ));
  }
  for (let i = 6; i >= 0; i--) {
    const u = i / 6;
    bell.push(toWorld(
      (-14.5 + 29 * u) * widthPulse,
      2 + bob + Math.sin(u * Math.PI * 5 + a) * 1.4
    ));
  }
  painter.drawStroke(bell, {
    color: spec.primary,
    color2: spec.secondary,
    gradAxis: 'dorsal',
    width: 1.35,
    glow: 7,
    fill: true,
    fillAlpha: 0.17,
    closed: true,
    role: 'body',
  });

  // 3. Radial anatomical umbrella ribs (4 delicate arcs)
  for (const frac of [-0.55, -0.18, 0.18, 0.55]) {
    const rib = [
      toWorld(frac * 3 * widthPulse, -7.2 * (1 + 0.15 * sinA) + 2 + bob),
      toWorld(frac * 9.5 * widthPulse, -3.4 * (1 + 0.15 * sinA) + 2 + bob),
      toWorld(frac * 13 * widthPulse, 1.8 + bob),
    ];
    painter.drawStroke(rib, { color: spec.secondary, width: 0.65, alpha: 0.36, glow: 1, role: 'detail' });
  }

  // 4. Bioluminescent inner gonad crown (pulses brighter on bell contraction)
  const crownAlpha = 0.62 + 0.28 * Math.max(0, sinA);
  const crown = [];
  for (let i = 0; i <= 12; i++) {
    const th = Math.PI * 1.15 + (Math.PI * 0.70 * i) / 12;
    crown.push(toWorld(
      Math.cos(th) * 7.8 * widthPulse,
      Math.sin(th) * 5.8 * (1 + 0.14 * sinA) + 1.2 + bob
    ));
  }
  painter.drawStroke(crown, { color: spec.accent, width: 1.0, alpha: crownAlpha, glow: 5, role: 'fin' });

  painter.endEntity();
}

/**
 * Renders Layer 2 Benthic creatures at 1.25x scale in plump, semi-realistic stylized look:
 * - sakura_shrimp: translucent rosy-glass plump arched body + round fan tail + big glossy eye
 * - crystal_shrimp: iconic red-and-white banded crystal shrimp + fan tail + big eye
 * - fiddler_crab: plump rounded carapace + exaggerated waving/clamping giant claw + big eyestalks
 * - hermit_crab: plump conical spiral conch shell + peeking head, big eyes & twin claws (tucks in when alert!)
 */
export function renderAnatomicalBenthic(painter, entity) {
  const { spec, x, y, facing, clock, alert = 0 } = entity;
  const d = facing || 1;
  const alertBoost = clamp(alert, 0, 1);
  const sc = 1.25;
  const gz = entity.gazeDir || { x: d, y: -0.35 };
  const p = (lx, ly) => ({ x: x + d * lx * sc, y: y + ly * sc });

  painter.beginEntity();

  // === 1. Sakura Glass Shrimp & Crystal Red-White Shrimp ===
  if (spec.shape === 'shrimp') {
    const isCrystal = spec.id === 'crystal_shrimp';
    const crouch = alertBoost * 1.8;
    const tailWag = Math.sin(clock * 1.25) * 1.6;
    const hopY = alertBoost > 0.35 ? -2.2 * Math.sin(clock * 2.5) : 0;

    // 3 pairs of clean, minimal curved walking legs (no cluttered sticks)
    const legLift = Math.abs(entity.vx || 0) > 1.0 ? 1.8 : 0.45;
    for (let i = 0; i < 3; i++) {
      const bx = 5.5 - i * 4.2;
      const lift = Math.sin(clock * 1.35 + i * 1.5) * legLift;
      painter.drawStroke([
        p(bx, -1.5 + crouch + hopY),
        p(bx - 1.2, 2.2 + lift * 0.5 + hopY),
        p(bx - 2.6, 4.6 + lift + hopY),
      ], { color: isCrystal ? '#ff7c8a' : spec.secondary, width: 1.0, alpha: 0.78, glow: 2, role: 'fin' });
    }

    // Round cute fan tail (telson)
    const tailFan = [
      p(-11.5, -1.2 + hopY),
      p(-17.0, -3.2 + tailWag * 0.7 + hopY),
      p(-18.2, 0.8 + tailWag + hopY),
      p(-15.5, 3.6 + tailWag * 0.7 + hopY),
      p(-10.5, 1.4 + hopY),
    ];
    painter.drawStroke(tailFan, {
      color: isCrystal ? '#ffffff' : spec.secondary,
      color2: spec.primary,
      width: 1.05, alpha: 0.88, glow: 4, fill: true, fillAlpha: 0.22, closed: true, role: 'fin',
    });

    // Plump arched shrimp carapace + segmented abdomen silhouette
    const body = [
      p(12.2, -3.6 + crouch + hopY),   // cute upturned rostrum tip
      p(8.2, -7.2 + crouch * 0.7 + hopY),
      p(2.2, -8.2 + crouch * 0.4 + hopY),
      p(-4.5, -7.0 + hopY),
      p(-10.5, -3.4 + hopY),
      p(-12.2, 0.2 + tailWag * 0.3 + hopY),
      p(-9.5, 2.0 + hopY),
      p(-3.5, -1.2 + hopY),
      p(3.5, -0.5 + crouch * 0.5 + hopY),
      p(9.6, -0.6 + crouch + hopY),
      p(12.2, -3.6 + crouch + hopY),
    ];

    if (isCrystal) {
      // Crystal Red-White Shrimp: crisp porcelain white base + iconic bold crimson bands
      painter.drawStroke(body, {
        color: '#ffffff', color2: '#ffe0e6', gradAxis: 'dorsal',
        width: 1.45, glow: 6, fill: true, fillAlpha: 0.28, closed: true, role: 'body',
      });
      // Iconic bold crimson carapace & tail bands
      const redBands = [
        [p(7.2, -6.8 + crouch * 0.6 + hopY), p(3.4, -7.6 + crouch * 0.4 + hopY), p(4.0, -1.0 + crouch * 0.5 + hopY), p(7.6, -1.0 + crouch * 0.7 + hopY)],
        [p(-2.2, -7.0 + hopY), p(-6.2, -5.4 + hopY), p(-5.6, -0.8 + hopY), p(-1.8, -1.3 + hopY)],
      ];
      for (const band of redBands) {
        painter.drawStroke(band, {
          color: '#ff3650', color2: '#ff6e7e', width: 1.15, alpha: 0.92, glow: 4, fill: true, fillAlpha: 0.34, closed: true, role: 'fin',
        });
      }
    } else {
      // Sakura Glass Shrimp: luminous rosy translucent glass body + soft inner highlight
      painter.drawStroke(body, {
        color: '#ff7fa6', color2: '#ff3e70', gradAxis: 'dorsal',
        width: 1.45, glow: 7, fill: true, fillAlpha: 0.24, closed: true, role: 'body',
      });
      // Minimal soft dorsal glass gleam
      painter.drawStroke([
        p(6.8, -5.6 + crouch * 0.5 + hopY), p(1.0, -6.4 + hopY), p(-5.8, -4.8 + hopY),
      ], { color: '#ffe4ef', width: 0.85, alpha: 0.65, glow: 2, role: 'detail' });
    }

    // SoftChain-driven graceful long antennae
    if (entity.softChains && entity.softChains.length >= 2) {
      painter.drawStroke(entity.softChains[0].pts, {
        color: isCrystal ? '#ffffff' : '#ffd8e8', width: 0.85, alpha: 0.82, glow: 3, role: 'tentacle',
      });
      painter.drawStroke(entity.softChains[1].pts, {
        color: spec.secondary, width: 0.72, alpha: 0.62, glow: 2, role: 'tentacle',
      });
    }

    // Large glossy expressive eye
    const eyeP = p(9.2, -4.8 + crouch + hopY);
    painter.drawAnatomicalEye(eyeP.x, eyeP.y, 2.05, gz.x, gz.y, isCrystal ? '#a8f0ff' : '#ffe0ec', 0.98);
    painter.endEntity();
    return;
  }

  // === 2. Star-Conch Hermit Crab (plump spiral shell + peeking cute body, tucks in when alert!) ===
  if (spec.shape === 'hermit') {
    const peek = 1.0 - alertBoost * 0.78; // smoothly tucks back into shell when predator passes overhead!
    const shellTilt = alertBoost * 1.4;
    const stepBob = Math.abs(entity.vx || 0) > 1.0 ? Math.sin(clock * 1.5) * 0.9 : 0;

    // Cute peeking legs & twin little round claws (retract when alert)
    if (peek > 0.25) {
      for (let k = 0; k < 2; k++) {
        const lift = Math.sin(clock * 1.4 + k * 2.1) * (Math.abs(entity.vx || 0) > 1.0 ? 1.8 : 0.4);
        painter.drawStroke([
          p((4 + k * 2.5) * peek, -0.5 + shellTilt),
          p((7.5 + k * 2.8) * peek, 2.2 + lift * 0.5),
          p((9.2 + k * 2.8) * peek, 5.2 + lift),
        ], { color: spec.secondary, width: 1.15, alpha: 0.88, glow: 3, role: 'fin' });
      }
      // Cute round peeking claw waving gently
      const clawWave = Math.sin(clock * 0.9) * 2.2;
      const clawCenter = p(9.8 * peek, -2.5 - clawWave * 0.4 + shellTilt);
      const clawPoly = [
        p(5.5 * peek, -1.5 + shellTilt),
        { x: clawCenter.x + d * 3.8, y: clawCenter.y - 2.6 },
        { x: clawCenter.x + d * 5.2, y: clawCenter.y + 0.2 },
        { x: clawCenter.x + d * 2.6, y: clawCenter.y + 2.4 },
        p(5.5 * peek, 0.2 + shellTilt),
      ];
      painter.drawStroke(clawPoly, {
        color: spec.secondary, color2: spec.accent, width: 1.2, alpha: 0.9, glow: 4, fill: true, fillAlpha: 0.24, closed: true, role: 'fin',
      });
    }

    // Plump conical spiral conch shell (tilted elegantly backward)
    const shell = [
      p(4.8, -5.8 + shellTilt + stepBob),
      p(2.0, -10.8 + shellTilt + stepBob),
      p(-4.2, -12.6 + shellTilt + stepBob),
      p(-10.8, -10.2 + shellTilt + stepBob),
      p(-15.5, -5.2 + shellTilt + stepBob),   // spiral apex tip
      p(-11.8, 0.8 + shellTilt + stepBob),
      p(-4.5, 2.6 + shellTilt + stepBob),
      p(3.8, 1.4 + shellTilt + stepBob),
      p(5.6, -2.2 + shellTilt + stepBob),
      p(4.8, -5.8 + shellTilt + stepBob),
    ];
    painter.drawStroke(shell, {
      color: spec.primary, color2: '#6b3216', gradAxis: 'dorsal',
      width: 1.5, glow: 7, fill: true, fillAlpha: 0.28, closed: true, role: 'body',
    });
    // 2 clean glowing spiral whorl ribs on the shell
    painter.drawStroke([
      p(0.8, -10.2 + shellTilt + stepBob), p(-1.5, -4.5 + shellTilt + stepBob), p(0.2, 1.8 + shellTilt + stepBob),
    ], { color: spec.accent, width: 1.0, alpha: 0.72, glow: 3, role: 'detail' });
    painter.drawStroke([
      p(-6.2, -11.4 + shellTilt + stepBob), p(-7.8, -5.8 + shellTilt + stepBob), p(-6.5, 1.4 + shellTilt + stepBob),
    ], { color: spec.accent, width: 0.9, alpha: 0.62, glow: 2, role: 'detail' });

    // Expressive big peeking eyestalks
    const eyeOut = Math.max(0.22, peek);
    for (const eyOff of [-1.2, 1.6]) {
      const base = p(4.5 * eyeOut, -4.2 + shellTilt);
      const tip = p(7.6 * eyeOut + gz.x * 1.1, -7.8 - eyOff * 0.4 + gz.y * 0.8 + shellTilt);
      painter.drawStroke([base, tip], { color: spec.secondary, width: 0.95, alpha: 0.85, glow: 2, role: 'detail' });
      painter.drawAnatomicalEye(tip.x, tip.y, 1.9, gz.x, gz.y, '#ffe8a8', 0.98);
    }

    painter.endEntity();
    return;
  }

  // === 3. Neon Fiddler Crab (plump rounded body + exaggerated waving/clamping giant claw + big eyestalks) ===
  const walkAmp = Math.abs(entity.vx || 0) > 1.0 ? 2.1 : 0.45;
  const bob = Math.sin(clock * 1.4) * (Math.abs(entity.vx || 0) > 1.0 ? 0.8 : 0.25);

  // 2 clean curved leg pairs per side (less clutter, more adorable)
  for (const side of [-1, 1]) {
    for (let k = 0; k < 2; k++) {
      const ph = clock * 1.3 + k * 1.9 + (side > 0 ? 0 : Math.PI);
      const base = { x: x + side * (6.2 + k * 2.8) * sc, y: y - 1.2 * sc + bob };
      const knee = { x: x + side * (10.5 + k * 3.0) * sc, y: y + (0.6 + Math.sin(ph) * walkAmp) * sc };
      const foot = { x: x + side * (12.6 + k * 3.0) * sc, y: y + (4.8 + Math.cos(ph) * walkAmp * 0.7) * sc };
      painter.drawStroke([base, knee, foot], { color: spec.primary, width: 1.15, alpha: 0.88, glow: 3, role: 'fin' });
    }
  }

  // Plump rounded trapezoid-oval crab shell
  const shellPts = [];
  for (let i = 0; i <= 18; i++) {
    const a = (TAU * i) / 18;
    const topFlat = Math.sin(a) < 0 ? 0.88 : 1.04;
    shellPts.push({
      x: x + Math.cos(a) * 10.6 * sc * topFlat,
      y: y - 4.4 * sc + bob + Math.sin(a) * 6.8 * sc,
    });
  }
  painter.drawStroke(shellPts, {
    color: spec.primary, color2: '#7a250b', gradAxis: 'dorsal',
    width: 1.5, glow: 7, fill: true, fillAlpha: 0.28, closed: true, role: 'body',
  });
  // Cute soft highlight smile/ridge on shell
  painter.drawStroke([
    { x: x - 4.5 * sc, y: y - 6.6 * sc + bob },
    { x: x, y: y - 7.8 * sc + bob },
    { x: x + 4.5 * sc, y: y - 6.6 * sc + bob },
  ], { color: spec.accent, width: 0.85, alpha: 0.62, glow: 2, role: 'detail' });

  // Small cute secondary claw on opposite side
  const miniWiggle = Math.sin(clock * 1.1) * 1.5;
  painter.drawStroke([
    { x: x - d * 8.2 * sc, y: y - 3.6 * sc + bob },
    { x: x - d * 12.6 * sc, y: y - (6.8 + miniWiggle) * sc + bob },
    { x: x - d * 11.2 * sc, y: y - (2.4 + miniWiggle * 0.5) * sc + bob },
  ], { color: spec.primary, width: 1.25, alpha: 0.86, glow: 3, fill: true, fillAlpha: 0.2, closed: true, role: 'fin' });

  // Exaggerated plump giant fiddler claw (waves enthusiastically, snaps wide open & high when alert!)
  const waveLift = (0.5 + 0.5 * Math.sin(clock * 0.85)) * 5.2;
  const threatLift = alertBoost * 7.2;
  const totalLift = (waveLift + threatLift) * sc;
  const pinchGap = (1.6 + alertBoost * 3.8 + Math.max(0, Math.sin(clock * 0.85)) * 1.2) * sc;

  const armBase = { x: x + d * 8.0 * sc, y: y - 4.6 * sc + bob };
  const elbow = { x: x + d * 13.0 * sc, y: y - 8.2 * sc - totalLift * 0.45 + bob };
  const palm = { x: x + d * 17.5 * sc, y: y - 10.6 * sc - totalLift + bob };
  painter.drawStroke([armBase, elbow], { color: spec.primary, width: 1.8, glow: 4, role: 'body' });

  // Plump curved upper & lower giant pincer silhouette
  const bigClaw = [
    elbow,
    { x: palm.x - d * 1.2 * sc, y: palm.y - 4.6 * sc },
    { x: palm.x + d * 5.8 * sc, y: palm.y - 3.6 * sc - pinchGap * 0.55 },
    { x: palm.x + d * 2.2 * sc, y: palm.y - 0.6 * sc - pinchGap * 0.15 },
    { x: palm.x + d * 5.2 * sc, y: palm.y + 1.8 * sc + pinchGap * 0.45 },
    { x: palm.x - d * 0.5 * sc, y: palm.y + 3.2 * sc },
    elbow,
  ];
  painter.drawStroke(bigClaw, {
    color: spec.secondary, color2: spec.primary, gradAxis: 'dorsal',
    width: 1.45, glow: 7, fill: true, fillAlpha: 0.3, closed: true, role: 'body',
  });

  // High expressive big eyestalks tilting toward gaze target
  for (const ex of [-4.2, 4.2]) {
    const base = { x: x + ex * sc, y: y - 9.8 * sc + bob };
    const tip = { x: x + (ex + gz.x * 1.5) * sc, y: y - (13.6 - gz.y * 0.9) * sc + bob };
    painter.drawStroke([base, tip], { color: spec.secondary, width: 1.05, alpha: 0.88, glow: 2, role: 'detail' });
    painter.drawAnatomicalEye(tip.x, tip.y, 2.05, gz.x, gz.y, '#fff0a6', 0.98);
  }

  painter.endEntity();
}
