// Full-Catalog Anatomical Neon Renderers (covers all 25 built-in species + custom vector fish)
// Builds on the verified 5-archetype architecture in bio-anatomy.js:
// - 70% crisp cyber-neon structural lines + 30% anatomical gradient & micro-motion
// - Breathing operculum/gill slits, independent pectoral/dorsal fins, SoftChain silk/barbels, gaze-tracked eye

import { TAU, clamp } from './neon-renderer.js';
import { renderClassicRay, renderNeonTurtle } from './species-catalog.js';
import { BioPainter } from './bio-painter.js';
import {
  makeSideProjector,
  renderAnatomicalSmallFish,
  renderAnatomicalBetta,
  renderAnatomicalShark,
  renderAnatomicalJelly,
  renderAnatomicalBenthic,
} from './bio-anatomy.js';

function sampleOval(cx, cy, rx, ry, n = 20) {
  const pts = [];
  for (let i = 0; i <= n; i++) {
    const a = (TAU * i) / n;
    pts.push({ x: cx + Math.cos(a) * rx, y: cy + Math.sin(a) * ry });
  }
  return pts;
}

/**
 * Renders remaining 2.5D side-profile reef species:
 * angelfish ('angel'), blue_tang & yellow_tang ('tang'), lionfish ('lion'),
 * puffer ('puffer' with alert puff-up), seahorse ('seahorse' with high-freq dorsal flutter).
 */
export function renderAnatomicalReefSideFish(painter, entity) {
  const { spec } = entity;
  const shape = spec.shape;
  const { project, sinHead, halfThick, s, dir, turning } = makeSideProjector(entity);
  const shift = turning ? halfThick * 0.55 : 0;
  const gillOpen = (0.5 + 0.5 * Math.sin(entity.gillPhase)) * entity.gillAmp;
  const hoverFactor = clamp(1.1 - entity.speed / Math.max(10, entity.cruise * 1.25), 0.18, 1.0);
  const pecSwing = Math.sin(entity.pecPhase) * (9.0 * hoverFactor + 2.5);
  const finFlutter = Math.sin(entity.clock * 1.15 - 1.1) * 3.8;
  const gz = entity.gazeDir || { x: dir, y: 0 };

  painter.beginEntity();

  if (shape === 'angel') {
    const body = [
      { x: 80, y: 0 }, { x: 52, y: -28 }, { x: 8, y: -56 }, { x: -42, y: -68 + finFlutter * 0.6 },
      { x: -34, y: -24 }, { x: -86, y: -30 }, { x: -72, y: 0 }, { x: -86, y: 30 },
      { x: -34, y: 24 }, { x: -42, y: 68 - finFlutter * 0.6 }, { x: 8, y: 56 }, { x: 52, y: 28 }, { x: 80, y: 0 },
    ];
    if (turning && sinHead > 0.14) {
      painter.drawStroke(body.map((p) => project(p, -halfThick)), {
        color: spec.primary, width: 0.85, alpha: 0.34 * sinHead, glow: 2, closed: true, role: 'detail',
      });
    }
    painter.drawStroke(body.map((p) => project(p, shift)), {
      color: spec.primary, color2: '#133e6e', gradAxis: 'dorsal',
      width: 1.35, glow: 6, fill: true, fillAlpha: 0.21, closed: true, role: 'body',
    });
    // Luminous vertical bars
    painter.drawStroke([{ x: 34, y: -34 }, { x: 26, y: 0 }, { x: 34, y: 34 }].map((p) => project(p, shift + 0.6)), {
      color: spec.accent, width: 1.35, alpha: 0.82, glow: 4, role: 'detail',
    });
    painter.drawStroke([{ x: -4, y: -50 }, { x: -12, y: 0 }, { x: -4, y: 50 }].map((p) => project(p, shift + 0.6)), {
      color: spec.secondary, width: 1.5, alpha: 0.86, glow: 5, role: 'fin',
    });
    // Trailing pelvic filaments
    painter.drawStroke([{ x: 32, y: 32 }, { x: 18, y: 58 + finFlutter * 0.5 }, { x: -8, y: 74 + finFlutter }].map((p) => project(p, shift + 0.7)), {
      color: spec.secondary, width: 0.85, alpha: 0.76, glow: 3, role: 'tentacle',
    });
    // Breathing operculum + pectoral fin
    painter.drawStroke([{ x: 46, y: -15 }, { x: 40 - gillOpen * 4.5, y: 0 }, { x: 45, y: 15 }].map((p) => project(p, shift + 0.8)), {
      color: spec.accent, width: 0.85, alpha: 0.58 + gillOpen * 0.3, glow: 1, role: 'gill',
    });
    painter.drawStroke([{ x: 30, y: 6 }, { x: 14, y: 20 + pecSwing * 0.7 }, { x: 6, y: 10 + pecSwing * 0.5 }, { x: 22, y: 3 }].map((p) => project(p, shift + 1.0)), {
      color: spec.secondary, width: 0.85, alpha: 0.7, glow: 3, fill: true, fillAlpha: 0.13, closed: true, role: 'fin',
    });
    const eye = project({ x: 56, y: -7 }, shift + 1.0);
    painter.drawAnatomicalEye(eye.x, eye.y, clamp(4.6 * s, 1.3, 2.8), gz.x, gz.y, spec.secondary, 0.98);
  } else if (shape === 'tang') {
    const body = [
      { x: 86, y: 2 }, { x: 60, y: -30 }, { x: 10, y: -41 }, { x: -45, y: -27 },
      { x: -62, y: -10 }, { x: -96, y: -27 }, { x: -80, y: 0 }, { x: -96, y: 27 },
      { x: -62, y: 10 }, { x: -45, y: 27 }, { x: 10, y: 39 }, { x: 60, y: 27 }, { x: 86, y: 2 },
    ];
    if (turning && sinHead > 0.14) {
      painter.drawStroke(body.map((p) => project(p, -halfThick)), {
        color: spec.primary, width: 0.85, alpha: 0.34 * sinHead, glow: 2, closed: true, role: 'detail',
      });
    }
    // Sweeping dorsal & anal fin crests
    painter.drawStroke([{ x: 38, y: -34 }, { x: 8, y: -49 + finFlutter * 0.35 }, { x: -40, y: -37 + finFlutter * 0.5 }, { x: -50, y: -22 }].map((p) => project(p, shift)), {
      color: spec.accent, width: 0.95, alpha: 0.76, glow: 4, fill: true, fillAlpha: 0.13, role: 'fin',
    });
    painter.drawStroke([{ x: 20, y: 36 }, { x: -16, y: 46 - finFlutter * 0.35 }, { x: -50, y: 31 }, { x: -52, y: 18 }].map((p) => project(p, shift)), {
      color: spec.accent, width: 0.9, alpha: 0.72, glow: 3, fill: true, fillAlpha: 0.12, role: 'fin',
    });
    painter.drawStroke(body.map((p) => project(p, shift)), {
      color: spec.primary, color2: '#0f285e', gradAxis: 'dorsal',
      width: 1.4, glow: 6, fill: true, fillAlpha: 0.22, closed: true, role: 'body',
    });
    // Signature sweeping lateral palette band + glowing tail wedge
    painter.drawStroke([{ x: 50, y: -10 }, { x: 8, y: -19 }, { x: -38, y: -10 }, { x: -58, y: 0 }].map((p) => project(p, shift + 0.6)), {
      color: spec.accent, width: 1.5, alpha: 0.86, glow: 5, role: 'detail',
    });
    painter.drawStroke([{ x: -62, y: -9 }, { x: -94, y: -24 }, { x: -81, y: 0 }, { x: -94, y: 24 }, { x: -62, y: 9 }].map((p) => project(p, shift + 0.5)), {
      color: spec.secondary, width: 1.4, alpha: 0.92, glow: 6, fill: true, fillAlpha: 0.22, closed: true, role: 'fin',
    });
    // Breathing operculum + pectoral fin
    painter.drawStroke([{ x: 52, y: -14 }, { x: 46 - gillOpen * 4.5, y: 1 }, { x: 50, y: 15 }].map((p) => project(p, shift + 0.8)), {
      color: spec.secondary, width: 0.85, alpha: 0.6 + gillOpen * 0.3, glow: 1, role: 'gill',
    });
    painter.drawStroke([{ x: 34, y: 7 }, { x: 16, y: 21 + pecSwing }, { x: 8, y: 11 + pecSwing * 0.6 }, { x: 26, y: 4 }].map((p) => project(p, shift + 1.1)), {
      color: spec.secondary, width: 0.9, alpha: 0.78, glow: 3, fill: true, fillAlpha: 0.14, closed: true, role: 'fin',
    });
    const eye = project({ x: 62, y: -7 }, shift + 1.0);
    painter.drawAnatomicalEye(eye.x, eye.y, clamp(4.6 * s, 1.3, 2.8), gz.x, gz.y, spec.secondary, 0.98);
  } else if (shape === 'lion') {
    const body = [
      { x: 78, y: 2 }, { x: 44, y: -23 }, { x: -20, y: -23 }, { x: -58, y: -10 },
      { x: -94, y: -25 }, { x: -82, y: 0 }, { x: -94, y: 25 }, { x: -58, y: 10 },
      { x: -20, y: 23 }, { x: 44, y: 23 }, { x: 78, y: 2 },
    ];
    // 6 independent phase-staggered feather dorsal spines (flare wider when alert)
    const flare = 1 + entity.alert * 0.25;
    for (let i = 0; i < 6; i++) {
      const bx = 38 - i * 16;
      const sway = Math.sin(entity.clock * 1.1 - i * 0.65) * 4.5;
      const tipX = bx - (14 + i * 3) + sway;
      const tipY = (-56 + Math.abs(i - 2) * 5) * flare;
      painter.drawStroke([{ x: bx, y: -21 }, { x: (bx + tipX) * 0.5 + 3, y: (tipY - 21) * 0.5 }, { x: tipX, y: tipY }].map((p) => project(p, shift)), {
        color: i % 2 ? spec.secondary : spec.accent, width: 1.15, alpha: 0.86, glow: 5, role: 'fin',
      });
    }
    // Radiating fan pectoral rays
    for (let i = 0; i < 4; i++) {
      const ang = 0.5 + i * 0.34;
      const swing = Math.sin(entity.pecPhase - i * 0.4) * 5;
      painter.drawStroke([
        { x: 34 - i * 3, y: 10 },
        { x: 24 - Math.cos(ang) * 28, y: 20 + Math.sin(ang) * 30 * flare + swing },
      ].map((p) => project(p, shift + 1.0)), {
        color: i % 2 ? spec.accent : spec.secondary, width: 0.95, alpha: 0.78, glow: 3, role: 'fin',
      });
    }
    painter.drawStroke(body.map((p) => project(p, shift)), {
      color: spec.primary, color2: '#5c1218', gradAxis: 'dorsal',
      width: 1.4, glow: 6, fill: true, fillAlpha: 0.22, closed: true, role: 'body',
    });
    for (const sx of [32, 8, -16, -38]) {
      painter.drawStroke([{ x: sx, y: -20 }, { x: sx - 4, y: 0 }, { x: sx, y: 20 }].map((p) => project(p, shift + 0.6)), {
        color: spec.secondary, width: 1.2, alpha: 0.82, glow: 2, role: 'detail',
      });
    }
    painter.drawStroke([{ x: 48, y: -11 }, { x: 43 - gillOpen * 4, y: 2 }, { x: 47, y: 13 }].map((p) => project(p, shift + 0.8)), {
      color: spec.secondary, width: 0.85, alpha: 0.6 + gillOpen * 0.3, glow: 1, role: 'gill',
    });
    const eye = project({ x: 56, y: -5 }, shift + 1.0);
    painter.drawAnatomicalEye(eye.x, eye.y, clamp(4.6 * s, 1.3, 2.8), gz.x, gz.y, '#ffe4a8', 0.98);
  } else if (shape === 'puffer') {
    // Organic puff-up when alert!
    const puff = 1.0 + entity.alert * 0.24;
    const body = sampleOval(10, 0, 52 * puff, 40 * puff, 22);
    if (turning && sinHead > 0.14) {
      painter.drawStroke(body.map((p) => project(p, -halfThick * 1.3)), {
        color: spec.primary, width: 0.85, alpha: 0.34 * sinHead, glow: 2, closed: true, role: 'detail',
      });
    }
    painter.drawStroke([{ x: -42 * puff, y: -8 }, { x: -80, y: -20 }, { x: -72, y: 0 }, { x: -80, y: 20 }, { x: -42 * puff, y: 8 }].map((p) => project(p, shift)), {
      color: spec.accent, width: 1.15, alpha: 0.84, glow: 4, fill: true, fillAlpha: 0.15, closed: true, role: 'fin',
    });
    painter.drawStroke(body.map((p) => project(p, shift)), {
      color: spec.primary, color2: '#6b4714', gradAxis: 'dorsal',
      width: 1.4, glow: 6, fill: true, fillAlpha: 0.24, closed: true, role: 'body',
    });
    // Belly contour + tiny spines when puffed
    painter.drawStroke([{ x: 34 * puff, y: 18 * puff }, { x: 10, y: 25 * puff }, { x: -18 * puff, y: 18 * puff }].map((p) => project(p, shift + 0.6)), {
      color: spec.secondary, width: 1.1, alpha: 0.68, glow: 2, role: 'detail',
    });
    if (entity.alert > 0.35) {
      for (let i = 0; i < 8; i++) {
        const ang = (TAU * i) / 8;
        const p0 = { x: 10 + Math.cos(ang) * 51 * puff, y: Math.sin(ang) * 39 * puff };
        const p1 = { x: 10 + Math.cos(ang) * 59 * puff, y: Math.sin(ang) * 46 * puff };
        painter.drawStroke([p0, p1].map((p) => project(p, shift + 0.5)), {
          color: spec.secondary, width: 0.85, alpha: clamp(entity.alert, 0, 0.9), glow: 2, role: 'detail',
        });
      }
    }
    // Rapid Labriform mini pectoral fin
    const fastPec = Math.sin(entity.pecPhase * 1.9) * 11;
    painter.drawStroke([{ x: 24, y: 6 }, { x: 10, y: 18 + fastPec }, { x: 2, y: 8 + fastPec * 0.6 }, { x: 16, y: 2 }].map((p) => project(p, shift + 1.1)), {
      color: spec.secondary, width: 0.9, alpha: 0.8, glow: 3, fill: true, fillAlpha: 0.15, closed: true, role: 'fin',
    });
    const eye = project({ x: 44 * puff, y: -11 * puff }, shift + 1.0);
    painter.drawAnatomicalEye(eye.x, eye.y, clamp(5.6 * s, 1.5, 3.1), gz.x, gz.y, '#fff2b0', 0.98);
  } else {
    // Seahorse: upright segmented bony body + rapid fluttering dorsal fin + curled tail
    const tailCurl = Math.sin(entity.clock * 0.85) * 4.0;
    const spine = [
      { x: 36, y: -44 }, { x: 14, y: -52 }, { x: -4, y: -34 }, { x: 6, y: -8 },
      { x: 2, y: 20 }, { x: -10, y: 44 + tailCurl * 0.4 }, { x: 4, y: 54 + tailCurl }, { x: 16, y: 44 + tailCurl * 0.7 }, { x: 8, y: 36 },
    ];
    // High-frequency translucent dorsal fin (seahorse propulsion organ)
    const dFlut = Math.sin(entity.pecPhase * 2.6) * 5.5;
    painter.drawStroke([
      { x: -4, y: -16 }, { x: -24 + dFlut * 0.5, y: -22 }, { x: -26 + dFlut, y: -4 }, { x: -4, y: 2 },
    ].map((p) => project(p, shift)), {
      color: spec.secondary, width: 1.0, alpha: 0.78, glow: 4, fill: true, fillAlpha: 0.16, closed: true, role: 'fin',
    });
    painter.drawStroke([
      { x: 14, y: -52 }, { x: 26, y: -42 }, { x: 22, y: -16 }, { x: 24, y: 8 }, { x: 8, y: 28 }, { x: -8, y: 42 },
    ].map((p) => project(p, shift)), {
      color: spec.accent, color2: spec.primary, width: 1.2, glow: 5, fill: true, fillAlpha: 0.2, role: 'body',
    });
    painter.drawStroke(spine.map((p) => project(p, shift + 0.5)), {
      color: spec.primary, color2: spec.secondary, width: 1.9, glow: 6, role: 'body',
    });
    // Bony rings along belly
    for (const ry of [-22, -8, 6, 18]) {
      painter.drawStroke([{ x: 2, y: ry }, { x: 18, y: ry + 2 }].map((p) => project(p, shift + 0.7)), {
        color: spec.secondary, width: 0.75, alpha: 0.55, glow: 1, role: 'detail',
      });
    }
    const eye = project({ x: 16, y: -42 }, shift + 1.0);
    painter.drawAnatomicalEye(eye.x, eye.y, clamp(3.8 * s, 1.2, 2.5), gz.x, gz.y, '#ffe68a', 0.98);
  }

  painter.endEntity();
}

/**
 * Renders remaining 24-node horizontal X-Z spine long-bodied fish:
 * whale_shark ('whaleshark'), arowana ('arowana'), barracuda ('barracuda'), moray_eel ('eel').
 */
export function renderAnatomicalLongSpineFish(painter, entity) {
  const { spec } = entity;
  const shape = spec.shape;
  const s = entity.scale * entity.growth;
  const flex = (spec.flex ?? 1.0) * entity.tailAmp;
  const cBend = entity.cStartBend || 0;
  const depthFade = clamp(1.04 - (entity.z + 28) / 195, 0.68, 1.0);
  const camDist = 250;
  const halfThick = (shape === 'whaleshark' ? 14 : (shape === 'eel' ? 8 : 10.5)) * s;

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
    const u = clamp((98 - pt.x) / 204, 0, 1);
    const fr = sampleSpine(u);
    const swish = ((0.45 + 11.8 * u * u) * flex * Math.sin(entity.clock - 4.9 * u)
      + cBend * 13 * Math.sin(u * Math.PI)) * s;
    const taper = u > 0.04 && u < 0.78 ? Math.sin(((u - 0.04) / 0.74) * Math.PI) : 0;
    const lat = swish + wallOffset * taper;
    const wx = fr.cx + fr.rx * lat;
    const wy = fr.cy + pt.y * s;
    const wz = fr.cz + fr.rz * lat;
    const persp = camDist / Math.max(95, wz + camDist);
    return { x: 120 + (wx - 120) * persp, y: 120 + (wy - 120) * persp };
  };

  const gillOpen = (0.5 + 0.5 * Math.sin(entity.gillPhase)) * entity.gillAmp;
  const pecSway = Math.sin(entity.pecPhase * 0.7) * 4.0;
  const gz = entity.gazeDir || { x: Math.cos(entity.heading), y: 0 };

  painter.beginEntity();

  if (shape === 'whaleshark') {
    const body = [
      { x: 96, y: 0 }, { x: 84, y: -22 }, { x: 36, y: -32 }, { x: -10, y: -48 },
      { x: -24, y: -26 }, { x: -68, y: -12 }, { x: -104, y: -34 }, { x: -88, y: 0 },
      { x: -102, y: 26 }, { x: -68, y: 12 }, { x: -14, y: 26 }, { x: 46, y: 26 },
      { x: 86, y: 16 }, { x: 96, y: 0 },
    ];
    painter.drawStroke(body.map((p) => projectPt(p, -halfThick)), {
      color: spec.primary, width: 0.9, alpha: 0.28 * depthFade, glow: 2, closed: true, role: 'detail',
    });
    painter.drawStroke(body.map((p) => projectPt(p, halfThick * 0.55)), {
      color: spec.primary, color2: '#0f284c', gradAxis: 'dorsal',
      width: 1.5, alpha: depthFade, glow: 7, fill: true, fillAlpha: 0.22 * depthFade, closed: true, role: 'body',
    });
    // Bioluminescent star-spot constellation gently pulsing
    const spots = [[56, -12], [38, -16], [20, -14], [2, -16], [-18, -12], [-38, -8], [44, -2], [24, 0], [4, -2], [-16, 0]];
    for (let i = 0; i < spots.length; i++) {
      const sp = projectPt({ x: spots[i][0], y: spots[i][1] }, halfThick * 0.65);
      const pulseA = (0.55 + 0.35 * Math.sin(entity.clock * 0.8 + i * 0.7)) * depthFade;
      painter.drawGlowDot(sp.x, sp.y, 1.05, spec.accent, pulseA);
    }
    // 3 breathing gill slits + wide pectoral wing
    for (let i = 0; i < 3; i++) {
      const gx = 54 - i * 6.5;
      painter.drawStroke([{ x: gx, y: -4 }, { x: gx - 1.5 - gillOpen * 2.4, y: 5 }, { x: gx - 1.8, y: 14 }].map((p) => projectPt(p, halfThick * 0.7)), {
        color: spec.secondary, width: 0.9, alpha: (0.55 + gillOpen * 0.32) * depthFade, glow: 2, role: 'gill',
      });
    }
    painter.drawStroke([{ x: 34, y: 18 }, { x: 6, y: 50 + pecSway }, { x: -14, y: 22 }].map((p) => projectPt(p, halfThick * 0.85)), {
      color: spec.secondary, width: 1.15, alpha: 0.85 * depthFade, glow: 4, fill: true, fillAlpha: 0.14, closed: true, role: 'fin',
    });
    const eye = projectPt({ x: 78, y: -6 }, halfThick * 0.72);
    painter.drawAnatomicalEye(eye.x, eye.y, clamp(3.8 * s, 1.5, 2.7), gz.x, gz.y, spec.secondary, depthFade);
  } else if (shape === 'arowana') {
    // Sleek Neon Dragon Arowana: flat majestic dorsal line, upturned jaw, sickle pectorals,
    // flowing silk posterior dorsal/anal/fan-tail veil, minimal 2 signature inner lines
    const finWave = Math.sin(entity.clock * 1.05 - 1.7) * 4.2;
    const body = [
      { x: 96, y: -5 }, { x: 84, y: -11 }, { x: 52, y: -14 }, { x: 8, y: -15 },
      { x: -46, y: -13 }, { x: -72, y: -9 }, { x: -86, y: -14 }, { x: -102, y: -8 },
      { x: -106, y: 1 }, { x: -101, y: 11 }, { x: -84, y: 16 }, { x: -68, y: 12 },
      { x: -34, y: 18 }, { x: 18, y: 20 }, { x: 60, y: 16 }, { x: 84, y: 7 }, { x: 96, y: -5 },
    ];
    // Subtle 3D back-wall thickness
    painter.drawStroke(body.map((p) => projectPt(p, -halfThick)), {
      color: spec.primary, width: 0.8, alpha: 0.25 * depthFade, glow: 2, closed: true, role: 'detail',
    });
    // Flowing posterior silk dorsal & long sweeping anal fin curtain
    painter.drawStroke([
      { x: -24, y: -14 }, { x: -54, y: -32 + finWave * 0.6 }, { x: -84, y: -30 + finWave },
      { x: -98, y: -15 + finWave * 0.7 }, { x: -76, y: -10 },
    ].map((p) => projectPt(p, halfThick * 0.5)), {
      color: spec.secondary, color2: spec.accent, width: 1.05, alpha: 0.86 * depthFade, glow: 5, fill: true, fillAlpha: 0.14, closed: true, role: 'membrane',
    });
    painter.drawStroke([
      { x: -6, y: 19 }, { x: -42, y: 36 - finWave * 0.5 }, { x: -82, y: 32 - finWave },
      { x: -97, y: 16 - finWave * 0.7 }, { x: -72, y: 12 },
    ].map((p) => projectPt(p, halfThick * 0.5)), {
      color: spec.secondary, color2: spec.accent, width: 1.05, alpha: 0.86 * depthFade, glow: 5, fill: true, fillAlpha: 0.14, closed: true, role: 'membrane',
    });
    // Sleek golden-amber fuselage
    painter.drawStroke(body.map((p) => projectPt(p, halfThick * 0.55)), {
      color: spec.primary, color2: '#6e2408', gradAxis: 'dorsal',
      width: 1.45, alpha: depthFade, glow: 7, fill: true, fillAlpha: 0.21 * depthFade, closed: true, role: 'body',
    });
    // Graceful twin dragon barbels curving forward from upturned chin
    const bSway = Math.sin(entity.clock * 1.25) * 3.8;
    painter.drawStroke([
      { x: 95, y: -5 }, { x: 106, y: -13 + bSway * 0.5 }, { x: 117, y: -10 + bSway },
    ].map((p) => projectPt(p, halfThick * 0.35)), {
      color: spec.accent, width: 1.0, alpha: 0.92 * depthFade, glow: 4, role: 'tentacle',
    });
    painter.drawStroke([
      { x: 93, y: -1 }, { x: 105, y: 5 - bSway * 0.4 }, { x: 115, y: 2 - bSway * 0.8 },
    ].map((p) => projectPt(p, halfThick * 0.35)), {
      color: spec.primary, width: 0.85, alpha: 0.78 * depthFade, glow: 3, role: 'tentacle',
    });
    // Minimal 2 signature inner lines: luminous lateral flow ribbon + breathing gill arc
    painter.drawStroke([
      { x: 56, y: -2 }, { x: 14, y: -1 }, { x: -34, y: 0 }, { x: -74, y: 0 },
    ].map((p) => projectPt(p, halfThick * 0.65)), {
      color: spec.accent, width: 0.9, alpha: 0.68 * depthFade, glow: 2, role: 'detail',
    });
    painter.drawStroke([
      { x: 64, y: -9 }, { x: 57 - gillOpen * 4, y: 2 }, { x: 62, y: 12 },
    ].map((p) => projectPt(p, halfThick * 0.72)), {
      color: spec.accent, width: 0.9, alpha: (0.62 + gillOpen * 0.3) * depthFade, glow: 2, role: 'gill',
    });
    // Iconic long sweeping sickle pectoral fin
    painter.drawStroke([
      { x: 52, y: 14 }, { x: 34, y: 36 + pecSway * 0.7 }, { x: 4, y: 44 + pecSway },
      { x: 18, y: 24 + pecSway * 0.3 }, { x: 38, y: 16 },
    ].map((p) => projectPt(p, halfThick * 0.85)), {
      color: spec.accent, color2: spec.secondary, width: 1.1, alpha: 0.88 * depthFade, glow: 4, fill: true, fillAlpha: 0.14, closed: true, role: 'fin',
    });
    const eye = projectPt({ x: 77, y: -5.5 }, halfThick * 0.72);
    painter.drawAnatomicalEye(eye.x, eye.y, clamp(4.1 * s, 1.4, 2.7), gz.x, gz.y, spec.accent, depthFade);
  } else if (shape === 'barracuda') {
    // Sleek Neon Barracuda: razor-long torpedo body, protruding lower jaw, twin separated dorsal fins,
    // deep crescent scissor tail, minimal 1 silver lateral line + 3 swept chevron accents
    const body = [
      { x: 106, y: 1 }, { x: 86, y: -6 }, { x: 52, y: -10 }, { x: 8, y: -11 },
      { x: -42, y: -9 }, { x: -72, y: -5 }, { x: -106, y: -27 }, { x: -86, y: 0 },
      { x: -106, y: 27 }, { x: -72, y: 5 }, { x: -40, y: 9 }, { x: 10, y: 12 },
      { x: 56, y: 11 }, { x: 88, y: 7 }, { x: 106, y: 1 },
    ];
    painter.drawStroke(body.map((p) => projectPt(p, -halfThick)), {
      color: spec.primary, width: 0.75, alpha: 0.25 * depthFade, glow: 2, closed: true, role: 'detail',
    });
    // Signature twin separated dorsal fins + matching rear anal fin
    painter.drawStroke([
      { x: 14, y: -11 }, { x: 2, y: -24 }, { x: -12, y: -10 },
    ].map((p) => projectPt(p, halfThick * 0.55)), {
      color: spec.secondary, width: 0.95, alpha: 0.84 * depthFade, glow: 3, fill: true, fillAlpha: 0.12, closed: true, role: 'fin',
    });
    painter.drawStroke([
      { x: -34, y: -9 }, { x: -48, y: -24 }, { x: -58, y: -7 },
    ].map((p) => projectPt(p, halfThick * 0.55)), {
      color: spec.secondary, width: 0.95, alpha: 0.84 * depthFade, glow: 3, fill: true, fillAlpha: 0.12, closed: true, role: 'fin',
    });
    painter.drawStroke([
      { x: -34, y: 9 }, { x: -48, y: 24 }, { x: -58, y: 7 },
    ].map((p) => projectPt(p, halfThick * 0.55)), {
      color: spec.secondary, width: 0.95, alpha: 0.82 * depthFade, glow: 3, fill: true, fillAlpha: 0.12, closed: true, role: 'fin',
    });
    // Razor-sleek silver-cyan fuselage
    painter.drawStroke(body.map((p) => projectPt(p, halfThick * 0.55)), {
      color: spec.primary, color2: '#133b5c', gradAxis: 'dorsal',
      width: 1.35, alpha: depthFade, glow: 6, fill: true, fillAlpha: 0.2 * depthFade, closed: true, role: 'body',
    });
    // Minimal 1 sleek lateral gleam + 3 swept back predator stripes + gill arc
    painter.drawStroke([
      { x: 64, y: -1 }, { x: 8, y: -2 }, { x: -66, y: 0 },
    ].map((p) => projectPt(p, halfThick * 0.65)), {
      color: '#e8fbff', width: 0.8, alpha: 0.62 * depthFade, glow: 2, role: 'detail',
    });
    for (const bx of [32, 8, -16]) {
      painter.drawStroke([{ x: bx, y: -10 }, { x: bx - 7, y: -1 }, { x: bx - 4, y: 4 }].map((p) => projectPt(p, halfThick * 0.65)), {
        color: spec.accent, width: 0.9, alpha: 0.72 * depthFade, glow: 2, role: 'detail',
      });
    }
    painter.drawStroke([{ x: 66, y: -7 }, { x: 60 - gillOpen * 3.5, y: 1 }, { x: 64, y: 8 }].map((p) => projectPt(p, halfThick * 0.7)), {
      color: spec.secondary, width: 0.85, alpha: (0.64 + gillOpen * 0.3) * depthFade, glow: 1, role: 'gill',
    });
    const eye = projectPt({ x: 80, y: -2.5 }, halfThick * 0.72);
    painter.drawAnatomicalEye(eye.x, eye.y, clamp(3.8 * s, 1.35, 2.6), gz.x, gz.y, spec.accent, depthFade);
  } else {
    // Moray eel: sinuous ribbon body + continuous undulating dorsal fin crest + gill pore
    const body = [
      { x: 92, y: -4 }, { x: 60, y: -15 }, { x: 18, y: -11 }, { x: -24, y: -16 },
      { x: -68, y: -9 }, { x: -106, y: 0 }, { x: -68, y: 9 }, { x: -24, y: 4 },
      { x: 18, y: 12 }, { x: 60, y: 10 }, { x: 92, y: 6 },
    ];
    const dorsalWave = Math.sin(entity.clock * 1.4) * 3;
    painter.drawStroke([
      { x: 74, y: -13 }, { x: 24, y: -23 + dorsalWave }, { x: -26, y: -26 - dorsalWave }, { x: -76, y: -13 },
    ].map((p) => projectPt(p, halfThick * 0.45)), {
      color: spec.accent, width: 1.05, alpha: 0.8 * depthFade, glow: 4, fill: true, fillAlpha: 0.12, role: 'membrane',
    });
    painter.drawStroke(body.map((p) => projectPt(p, halfThick * 0.55)), {
      color: spec.primary, color2: '#133d42', gradAxis: 'dorsal',
      width: 1.4, alpha: depthFade, glow: 6, fill: true, fillAlpha: 0.22 * depthFade, closed: true, role: 'body',
    });
    // Breathing gill pore arc
    painter.drawStroke([{ x: 62, y: -3 }, { x: 58 - gillOpen * 3, y: 3 }].map((p) => projectPt(p, halfThick * 0.7)), {
      color: spec.secondary, width: 0.95, alpha: (0.65 + gillOpen * 0.3) * depthFade, glow: 2, role: 'gill',
    });
    const eye = projectPt({ x: 78, y: -5 }, halfThick * 0.72);
    painter.drawAnatomicalEye(eye.x, eye.y, clamp(3.8 * s, 1.3, 2.6), gz.x, gz.y, '#fff37a', depthFade);
  }

  painter.endEntity();
}

/**
 * Renders 3D wide-winged creatures (manta_ray, classic_ray, sea_turtle) through BioPainter anti-blowout pipeline.
 */
export function renderAnatomicalFlatWing3D(painter, entity, world) {
  const { spec } = entity;
  if (spec.shape === 'classic_ray') {
    painter.beginEntity();
    renderClassicRay(painter, entity, world);
    painter.endEntity();
    return;
  }
  if (spec.shape === 'turtle') {
    painter.beginEntity();
    renderNeonTurtle(painter, entity, world);
    painter.endEntity();
    return;
  }

  // Sleek Neon Manta Ray: sweeping organic curved wing margins, twin curled cephalic horns,
  // minimal 2 luminous wing ribs + central dorsal spine + silk 10-node undulating whip tail
  const s = entity.scale * entity.growth;
  const cp = Math.cos(entity.pitch), sp = Math.sin(entity.pitch);
  const ch = Math.cos(entity.heading), sh = Math.sin(entity.heading);
  const fwd = { x: cp * ch, y: sp, z: cp * sh };
  const hLen = Math.hypot(fwd.x, fwd.z);
  const r0 = hLen > 0.05 ? { x: fwd.z / hLen, y: 0, z: -fwd.x / hLen } : { x: 1, y: 0, z: 0 };
  const u0 = { x: fwd.y * r0.z, y: fwd.z * r0.x - fwd.x * r0.z, z: -fwd.y * r0.x };
  const roll = 0.56 - (entity.yawRate || 0) * 0.42;
  const cr = Math.cos(roll), sr = Math.sin(roll);
  const right = { x: r0.x * cr + u0.x * sr, y: r0.y * cr + u0.y * sr, z: r0.z * cr + u0.z * sr };
  const up = { x: -r0.x * sr + u0.x * cr, y: -r0.y * sr + u0.y * cr, z: -r0.z * sr + u0.z * cr };
  const depthFade = clamp(1.04 - (entity.z + 32) / 185, 0.68, 1.0);
  const camDist = 240;

  const project = (pt, deform = true) => {
    let lx = pt.x * s, ly = (pt.z || 0) * s, lz = pt.y * s;
    if (deform) {
      const wingSpan = clamp(Math.abs(pt.y) / 76, 0, 1);
      const rear = clamp((65 - pt.x) / 135, 0, 1);
      const flap = Math.pow(wingSpan, 1.5) * 24 * entity.tailAmp * Math.sin(entity.clock - wingSpan * 1.65 - rear * 0.9);
      const dome = wingSpan < 0.36 ? (1 - wingSpan / 0.36) * 6.5 * Math.cos(clamp(pt.x / 52, -1, 1) * 1.35) : 0;
      lz *= 1 - (flap / 42) * (flap / 42) * 0.16;
      ly += (flap + dome) * s;
    }
    const wx = entity.x + fwd.x * lx + up.x * ly + right.x * lz;
    const wy = entity.y + fwd.y * lx + up.y * ly + right.y * lz;
    const wz = entity.z + fwd.z * lx + up.z * ly + right.z * lz;
    const p = camDist / Math.max(85, wz + camDist);
    return { x: 120 + (wx - 120) * p, y: 120 + (wy - 120) * p };
  };

  painter.beginEntity();
  // Smooth multi-point organic manta silhouette with twin curled cephalic horns & swept crescent wings
  const wingOutline = [
    { x: 42, y: 0, z: 1.5 },
    { x: 52, y: -9, z: 1.2 }, { x: 64, y: -13, z: 0.6 }, { x: 58, y: -20, z: 0.5 }, { x: 46, y: -23, z: 0.4 },
    { x: 42, y: -38, z: 0 }, { x: 30, y: -56, z: 0 }, { x: 12, y: -70, z: 0 }, { x: -6, y: -76, z: 0 },
    { x: -16, y: -58, z: 0 }, { x: -26, y: -38, z: 0 }, { x: -38, y: -20, z: 0 }, { x: -48, y: -8, z: 0 },
    { x: -56, y: 0, z: 0 },
    { x: -48, y: 8, z: 0 }, { x: -38, y: 20, z: 0 }, { x: -26, y: 38, z: 0 }, { x: -16, y: 58, z: 0 },
    { x: -6, y: 76, z: 0 }, { x: 12, y: 70, z: 0 }, { x: 30, y: 56, z: 0 }, { x: 42, y: 38, z: 0 },
    { x: 46, y: 23, z: 0.4 }, { x: 58, y: 20, z: 0.5 }, { x: 64, y: 13, z: 0.6 }, { x: 52, y: 9, z: 1.2 },
    { x: 42, y: 0, z: 1.5 },
  ];
  painter.drawStroke(wingOutline.map((p) => project(p, true)), {
    color: spec.primary, color2: spec.secondary, gradAxis: 'dorsal',
    width: 1.45, alpha: depthFade, glow: 7, fill: true, fillAlpha: 0.17 * depthFade, closed: true, role: 'body',
  });
  // Minimal 2 sleek curved wing ribs + central bioluminescent spine ridge
  for (const side of [-1, 1]) {
    const rib = [
      { x: 30, y: side * 12, z: 1.4 }, { x: 16, y: side * 26, z: 1.0 },
      { x: -2, y: side * 40, z: 0.4 }, { x: -16, y: side * 24, z: 0.4 },
    ];
    painter.drawStroke(rib.map((p) => project(p, true)), {
      color: spec.accent, width: 0.85, alpha: 0.56 * depthFade, glow: 3, role: 'detail',
    });
  }
  const spinePts = [
    { x: 36, y: 0, z: 2.6 }, { x: 12, y: 0, z: 2.8 }, { x: -18, y: 0, z: 2.0 }, { x: -50, y: 0, z: 0.6 },
  ];
  painter.drawStroke(spinePts.map((p) => project(p, true)), {
    color: spec.accent, width: 0.9, alpha: 0.62 * depthFade, glow: 3, role: 'detail',
  });
  // Silk 10-segment undulating whip tail
  const tail = [project({ x: -54, y: 0, z: 0 }, true)];
  for (let i = 1; i <= 10; i++) {
    const u = i / 10;
    const sw = Math.sin(entity.clock * 1.15 - u * 4.4);
    tail.push(project({ x: -54 - i * 8.2, y: u * 11 * sw, z: u * 6 * sw }, false));
  }
  painter.drawStroke(tail, { color: spec.primary, color2: spec.secondary, width: 0.95, alpha: 0.84 * depthFade, glow: 4, role: 'tentacle' });

  const eL = project({ x: 48, y: -17, z: 1.4 }, true);
  const eR = project({ x: 48, y: 17, z: 1.4 }, true);
  const gz = entity.gazeDir || { x: Math.cos(entity.heading), y: 0 };
  painter.drawAnatomicalEye(eL.x, eL.y, 1.45, gz.x, gz.y, spec.accent, depthFade);
  painter.drawAnatomicalEye(eR.x, eR.y, 1.45, gz.x, gz.y, spec.accent, depthFade);
  painter.endEntity();
}

/**
 * Renders user hand-drawn custom vector fish (vec_*) seamlessly through 2.5D turn + BioPainter.
 */
export function renderAnatomicalCustomVector(painter, entity) {
  const layers = entity.spec.vectors || [];
  if (!layers.length) return;
  const { project, sinHead, halfThick, turning } = makeSideProjector(entity);
  const shift = turning ? halfThick * 0.55 : 0;

  painter.beginEntity();
  if (turning && sinHead > 0.14) {
    painter.drawStroke(layers[0].points.map((p) => project(p, -halfThick)), {
      color: layers[0].style?.color || '#3ee8ff', width: 0.8, alpha: 0.35 * sinHead, glow: 2, closed: layers[0].style?.closed, role: 'detail',
    });
  }
  layers.forEach((layer, idx) => {
    painter.drawStroke(layer.points.map((p) => project(p, shift)), {
      ...layer.style,
      role: idx === 0 ? 'body' : 'fin',
    });
  });
  painter.endEntity();
}

const LONG_SHAPES = new Set(['shark', 'whaleshark', 'arowana', 'barracuda', 'eel']);
const FLAT_WING_SHAPES = new Set(['manta', 'classic_ray', 'turtle']);

/**
 * Unified dispatcher covering all 25 catalog species + custom hand-drawn vector fish.
 */
export function renderAnatomicalEntity(painter, entity, world) {
  if (entity.layer === 1) {
    renderAnatomicalJelly(painter, entity);
  } else if (entity.layer === 2) {
    renderAnatomicalBenthic(painter, entity);
  } else if (entity.spec.id?.startsWith('vec_')) {
    renderAnatomicalCustomVector(painter, entity);
  } else if (FLAT_WING_SHAPES.has(entity.spec.shape)) {
    renderAnatomicalFlatWing3D(painter, entity, world);
  } else if (entity.spec.shape === 'shark') {
    renderAnatomicalShark(painter, entity);
  } else if (LONG_SHAPES.has(entity.spec.shape)) {
    renderAnatomicalLongSpineFish(painter, entity);
  } else if (entity.spec.shape === 'betta' || entity.spec.shape === 'goldfish') {
    renderAnatomicalBetta(painter, entity);
  } else if (entity.spec.shape === 'tetra' || entity.spec.shape === 'clown') {
    renderAnatomicalSmallFish(painter, entity);
  } else {
    renderAnatomicalReefSideFish(painter, entity);
  }
}

const REDRAWN_THUMB_IDS = new Set([
  'arowana', 'manta_ray', 'barracuda',
  'sakura_shrimp', 'crystal_shrimp', 'fiddler_crab', 'hermit_crab',
]);

/**
 * Renders catalog thumbnails using the upgraded anatomical renderers for the 7 redrawn species,
 * falling back to the standard thumbnail renderer for others.
 */
export function renderCatalogThumbnail(canvas, spec, fallbackFn, NeonPainterClass) {
  if (!REDRAWN_THUMB_IDS.has(spec.id)) {
    fallbackFn(canvas, spec, NeonPainterClass);
    return;
  }
  const ctx = canvas.getContext('2d');
  const W = canvas.width;
  const H = canvas.height;
  ctx.fillStyle = '#03060a';
  ctx.fillRect(0, 0, W, H);

  const painter = new BioPainter(ctx, { glowBoost: 0.95, glowMode: 'layered', viewScale: 0.85 });

  if (spec.layer === 2) {
    // Plump 1.25x benthic preview centered cleanly inside 112x64 card
    ctx.save();
    ctx.translate(W * 0.5, H * 0.62);
    ctx.scale(1.15, 1.15);
    const mock = {
      spec, x: 0, y: 0, facing: 1, vx: 0, clock: 1.1, alert: 0.05,
      gazeDir: { x: 0.8, y: -0.3 },
      softChains: spec.shape === 'shrimp' ? [
        { pts: [{ x: 14.5, y: -5.2 }, { x: 22, y: -10 }, { x: 30, y: -8 }] },
        { pts: [{ x: 13.8, y: -3.5 }, { x: 20, y: -5.5 }, { x: 27, y: -3 }] },
      ] : [],
    };
    renderAnatomicalBenthic(painter, mock);
    ctx.restore();
    return;
  }

  if (spec.shape === 'manta') {
    ctx.save();
    ctx.translate(W * 0.5 - 120 * 0.72, H * 0.5 - 120 * 0.72);
    ctx.scale(0.72, 0.72);
    const mock = {
      spec, x: 124, y: 120, z: -8, scale: 0.56, growth: 1.0,
      heading: 0.25, pitch: 0.06, yawRate: 0, roll: 0.56, clock: 1.3, tailAmp: 0.9,
      gazeDir: { x: 1, y: 0 },
    };
    renderAnatomicalFlatWing3D(painter, mock, { cx: 0 });
    ctx.restore();
    return;
  }

  // Long spine fish (arowana, barracuda): build straight horizontal 24-node spine centered in 240 space
  const spineCount = 24;
  const scale = 0.52;
  const seg = (192 * scale) / (spineCount - 1);
  const spine = [];
  for (let i = 0; i < spineCount; i++) {
    spine.push({ x: 168 - seg * i, y: 120, z: 0 });
  }
  ctx.save();
  ctx.translate(W * 0.5 - 120 * 0.72, H * 0.5 - 120 * 0.72);
  ctx.scale(0.72, 0.72);
  const mock = {
    spec, x: 168, y: 120, z: 0, scale, growth: 1.0,
    heading: 0, pitch: 0, yawRate: 0, clock: 1.4, tailAmp: 0.55,
    gillPhase: 1.2, gillAmp: 0.5, pecPhase: 1.0, cStartBend: 0,
    gazeDir: { x: 1, y: 0 }, spineCount, spine,
  };
  renderAnatomicalLongSpineFish(painter, mock);
  ctx.restore();
}
