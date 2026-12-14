#pragma once
// Bundled CyberFish Studio 2.0 Web UI (bidirectional live sync)
static const char CONTROL_PAGE[] = R"HTML(<!doctype html>
<html lang="zh-CN">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width,initial-scale=1">
  <title>CyberFish Studio · 赛博全息水族馆高保真预览工坊</title>
  <style>
    :root {
      color-scheme: dark;
      --bg: #070b11;
      --panel: #0e151f;
      --card: #131d2b;
      --line: #223246;
      --text: #e9f2f7;
      --muted: #8ea2b5;
      --accent: #52f2d6;
      --cyan: #3ee8ff;
    }
    * { box-sizing: border-box; }
    body {
      margin: 0;
      font-family: -apple-system, BlinkMacSystemFont, "SF Pro Text", "Segoe UI", system-ui, sans-serif;
      background: radial-gradient(circle at 20% 0%, #101f2f 0%, var(--bg) 55%);
      color: var(--text);
      min-height: 100vh;
    }
    header {
      display: flex;
      align-items: center;
      justify-content: space-between;
      padding: 14px 24px;
      border-bottom: 1px solid var(--line);
      background: rgba(9, 14, 22, 0.85);
      backdrop-filter: blur(12px);
      position: sticky;
      top: 0;
      z-index: 10;
    }
    .brand { display: flex; align-items: baseline; gap: 12px; }
    .brand h1 { font-size: 18px; margin: 0; letter-spacing: .04em; font-weight: 600; }
    .brand span { font-size: 12px; color: var(--accent); border: 1px solid rgba(82,242,214,.35); padding: 2px 8px; border-radius: 20px; }
    .topMeta { display: flex; align-items: center; gap: 14px; font-size: 12px; color: var(--muted); }
    .topMeta b { color: var(--accent); font-weight: 600; }
    .layout {
      max-width: 1280px;
      margin: 0 auto;
      padding: 20px 18px 48px;
      display: grid;
      grid-template-columns: 420px 1fr;
      gap: 22px;
      align-items: start;
    }
    @media (max-width: 1080px) {
      .layout { grid-template-columns: 350px 1fr; gap: 16px; padding: 16px 14px 40px; }
    }
    @media (max-width: 820px) {
      header { flex-direction: column; align-items: flex-start; gap: 8px; padding: 12px 14px; }
      .layout { grid-template-columns: 1fr; padding: 12px 12px 48px; gap: 16px; }
      .stageCard { position: static !important; padding: 14px; }
      .workPanel { padding: 14px; }
      button, select, input { min-height: 44px; font-size: 14px; }
      .tabs button { padding: 10px 4px; font-size: 12px; }
    }
    .stageCard {
      background: var(--panel);
      border: 1px solid var(--line);
      border-radius: 20px;
      padding: 20px;
      display: flex;
      flex-direction: column;
      align-items: center;
      gap: 16px;
      position: sticky;
      top: 72px;
    }
    .modeSwitch {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 6px;
      width: 100%;
      background: #090e15;
      padding: 5px;
      border-radius: 13px;
      border: 1px solid var(--line);
    }
    .modeSwitch button {
      border: 0;
      background: transparent;
      color: var(--muted);
      padding: 9px 10px;
      border-radius: 9px;
      font-size: 13px;
      cursor: pointer;
      transition: .18s;
    }
    .modeSwitch button.active {
      background: #1b2f3d;
      color: #e6fff9;
      font-weight: 600;
    }
    .viewportWrap {
      position: relative;
      width: min(100%, 360px);
      aspect-ratio: 1 / 1;
      height: auto;
      display: flex;
      align-items: center;
      justify-content: center;
      border-radius: 18px;
      background: #000;
      border: 2px solid #223548;
      box-shadow: 0 20px 55px rgba(0, 0, 0, .7), inset 0 0 24px rgba(62, 232, 255, .07);
      overflow: hidden;
      transition: .3s;
    }
    .viewportWrap.prism {
      background: linear-gradient(155deg, rgba(160, 225, 255, .08) 0%, rgba(10, 18, 28, .92) 48%, rgba(62, 232, 255, .09) 100%);
      border: 2px solid rgba(130, 220, 255, .36);
      box-shadow: 0 24px 60px rgba(0, 0, 0, .75), inset 0 0 40px rgba(82, 242, 214, .12);
    }
    .viewportWrap.prism::after {
      content: "";
      position: absolute;
      inset: 0;
      pointer-events: none;
      background: linear-gradient(135deg, rgba(255,255,255,.11) 0%, transparent 45%, rgba(62,232,255,.06) 50%, transparent 55%, rgba(255,255,255,.05) 100%);
    }
    #stageCanvas {
      width: 94%;
      height: 94%;
      border-radius: 10px;
      cursor: crosshair;
      display: block;
    }
    .viewportWrap.prism #stageCanvas {
      mix-blend-mode: screen;
      transform: perspective(600px) rotateX(6deg);
    }
    .stageHint {
      font-size: 12px;
      color: var(--muted);
      text-align: center;
      margin: 0;
    }
    .quickRow {
      display: flex;
      gap: 8px;
      width: 100%;
      flex-wrap: wrap;
    }
    button, select, input {
      font: inherit;
      border-radius: 10px;
      border: 1px solid var(--line);
      background: var(--card);
      color: var(--text);
      padding: 8px 12px;
      font-size: 13px;
    }
    button { cursor: pointer; transition: .15s; }
    button:hover { border-color: #3a5673; }
    button.primary {
      background: linear-gradient(135deg, #4df0d4, #38c7ff);
      color: #06181c;
      border-color: transparent;
      font-weight: 600;
    }
    .quickRow button { flex: 1; }
    .sliderRow {
      display: flex;
      align-items: center;
      justify-content: space-between;
      width: 100%;
      gap: 12px;
      font-size: 12px;
      color: var(--muted);
    }
    .sliderRow input[type=range] { flex: 1; padding: 0; accent-color: var(--accent); }

    .workPanel {
      background: var(--panel);
      border: 1px solid var(--line);
      border-radius: 20px;
      padding: 20px;
    }
    .tabs {
      display: grid;
      grid-template-columns: repeat(4, 1fr);
      gap: 6px;
      background: #090e15;
      padding: 5px;
      border-radius: 13px;
      border: 1px solid var(--line);
      margin-bottom: 18px;
    }
    .tabs button {
      border: 0;
      background: transparent;
      color: var(--muted);
      padding: 9px 6px;
      font-size: 13px;
    }
    .tabs button.active {
      background: #1a2d3c;
      color: #e6fff9;
      font-weight: 600;
    }
    .pane { display: none; }
    .pane.active { display: block; }
    h3 { font-size: 14px; margin: 16px 0 10px; color: #c7d9e8; font-weight: 600; }
    h3:first-child { margin-top: 0; }
    .chips { display: flex; flex-wrap: wrap; gap: 8px; }
    .chip {
      padding: 6px 12px;
      border-radius: 20px;
      font-size: 12px;
      background: #121c28;
      border: 1px solid var(--line);
    }
    .chip.on {
      background: rgba(82, 242, 214, .16);
      border-color: var(--accent);
      color: #e4fff9;
    }
    .speciesGrid {
      display: grid;
      grid-template-columns: repeat(auto-fill, minmax(118px, 1fr));
      gap: 10px;
    }
    .spCard {
      position: relative;
      display: flex;
      flex-direction: column;
      align-items: stretch;
      gap: 6px;
      padding: 7px;
      border-radius: 12px;
      background: #0d1520;
      border: 1px solid var(--line);
      text-align: left;
      font-size: 12px;
      overflow: hidden;
    }
    .spCard.on {
      border-color: var(--accent);
      background: rgba(62, 232, 255, .13);
      box-shadow: 0 0 14px rgba(82, 242, 214, .18);
    }
    .spThumb {
      width: 100%;
      height: 64px;
      border-radius: 8px;
      background: #03060a;
      display: block;
    }
    .spMeta {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 4px;
      padding: 0 2px;
    }
    .spName { font-weight: 500; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
    .spTag { font-size: 10px; color: var(--muted); flex-shrink: 0; }
    .spCard.custom .spTag { color: var(--accent); }
    .spDel {
      position: absolute;
      top: 5px;
      right: 5px;
      width: 20px;
      height: 20px;
      padding: 0;
      border-radius: 50%;
      font-size: 11px;
      line-height: 18px;
      text-align: center;
      background: rgba(15, 22, 32, .85);
      border: 1px solid rgba(255, 110, 110, .4);
      color: #ff9c9c;
    }

    /* Vector Workshop: Large Touch-Friendly Canvas for Mobile & Tablet */
    .drawLayout {
      display: grid;
      grid-template-columns: 368px 1fr;
      gap: 18px;
      align-items: start;
    }
    @media (max-width: 1120px) { .drawLayout { grid-template-columns: 1fr; } }
    .canvasBox {
      display: flex;
      flex-direction: column;
      align-items: center;
      gap: 10px;
      width: 100%;
    }
    #vectorCanvas {
      width: min(100%, 368px);
      aspect-ratio: 1 / 1;
      height: auto;
      border-radius: 14px;
      border: 1.5px solid #355068;
      background: #05080d;
      touch-action: none;
      cursor: crosshair;
      display: block;
    }
    .canvasBox.fullscreen {
      position: fixed;
      inset: 0;
      z-index: 99;
      background: rgba(5, 8, 13, 0.97);
      padding: 16px;
      justify-content: center;
    }
    .canvasBox.fullscreen #vectorCanvas {
      width: min(94vw, 72vh);
      max-width: 560px;
    }
    .palette { display: flex; flex-wrap: wrap; gap: 9px; margin: 4px 0; justify-content: center; }
    .swatch {
      width: 32px;
      height: 32px;
      min-height: 32px;
      border-radius: 50%;
      padding: 0;
      border: 2px solid transparent;
    }
    .swatch.active { border-color: #fff; transform: scale(1.12); }
    .savedGrid {
      display: grid;
      grid-template-columns: repeat(auto-fill, minmax(160px, 1fr));
      gap: 8px;
      margin-top: 12px;
    }
    .savedCard {
      padding: 10px;
      border-radius: 11px;
      background: #111a26;
      border: 1px solid var(--line);
      display: flex;
      flex-direction: column;
      gap: 8px;
    }
    .formRow {
      display: grid;
      grid-template-columns: 140px 1fr;
      gap: 10px;
      align-items: center;
      margin: 10px 0;
      font-size: 13px;
    }
    .toast {
      margin-top: 12px;
      padding: 9px 12px;
      border-radius: 10px;
      background: rgba(62, 232, 255, .09);
      border: 1px solid rgba(62, 232, 255, .25);
      font-size: 12px;
      color: #c5f4ff;
    }
  </style>
</head>
<body>
<header>
  <div class="brand">
    <h1>CyberFish Studio</h1>
    <span>荧光美学 · 60fps 高保真预览工坊</span>
  </div>
  <div class="topMeta">
    <span>画布 <b>240×240</b></span>
    <span>帧率 <b id="fpsLabel">60.0 FPS</b></span>
    <span>ESP32 <b id="espBadge">未连接</b></span>
  </div>
</header>

<div class="layout">
  <!-- Left: Real-time 60fps Simulator Stage -->
  <section class="stageCard">
    <div class="modeSwitch">
      <button id="sceneReefBtn" class="active">荧光生态鱼缸</button>
      <button id="sceneTreeBtn">全息 3D 圣诞树烟花</button>
    </div>

    <div class="viewportWrap" id="viewportWrap">
      <canvas id="stageCanvas" width="240" height="240"></canvas>
    </div>

    <p class="stageHint" id="stageHint">点击画面任意位置可直接投喂 · 1:1 复刻荧光鱼缸骨骼摆尾与 3D 透视转身</p>

    <div class="quickRow" id="reefQuickActions">
      <button id="viewFlatBtn" class="active">裸屏视图</button>
      <button id="viewPrismBtn">45° 全息棱镜</button>
      <button id="viewQuadBtn">Prism 四分屏</button>
      <button id="feedFloatBtn" class="primary">浮水鱼粮</button>
      <button id="feedSinkBtn">沉底蟹粮</button>
      <button id="tapGlassBtn">轻敲玻璃</button>
      <button id="bubbleBtn">气泡流</button>
    </div>

    <div class="quickRow" id="treeQuickActions" style="display:none">
      <button id="viewFlatBtn2" class="active">裸屏视图</button>
      <button id="viewPrismBtn2">45° 全息棱镜</button>
      <button id="launchFwBtn" class="primary">放礼花烟花</button>
    </div>

    <div class="sliderRow">
      <span>霓虹光晕强度</span>
      <input id="glowSlider" type="range" min="0.5" max="1.6" step="0.05" value="1.05">
      <span id="glowVal">1.05×</span>
    </div>
    <div class="sliderRow">
      <span>生物活力游速</span>
      <input id="speedSlider" type="range" min="0.7" max="1.8" step="0.05" value="1.18">
      <span id="speedVal">1.18×</span>
    </div>
    <div class="sliderRow">
      <span>背光亮度(GP1)</span>
      <input id="brightSlider" type="range" min="0.15" max="1.0" step="0.05" value="1.0">
      <span id="brightVal">100%</span>
    </div>
    <p class="stageHint" style="margin-top:-10px;font-size:11px;opacity:.75">实体屏调光需将屏幕 BL 线从 3V3 改接 GPIO1（未改接时夜间仍自动软件黑屏兜底）</p>
    <div class="sliderRow">
      <span>环境效果</span>
      <label><input type="checkbox" id="chkClock" checked> 正向时钟</label>
      <label><input type="checkbox" id="chkRain"> 细雨涟漪</label>
      <label><input type="checkbox" id="chkHoloStd"> 全息盒标准</label>
    </div>
    <div class="sliderRow">
      <span>自动轮播</span>
      <select id="autoRotateMode" style="flex:1;padding:5px 8px;font-size:12px">
        <option value="off">关闭（保持当前场景）</option>
        <option value="demo">每 25 秒自动轮播（鱼缸 ↔ 圣诞树）</option>
        <option value="schedule">智能昼夜（白天鱼缸 · 20:00 后圣诞树）</option>
      </select>
    </div>
  </section>

  <!-- Right: Design, Vector Drawing & ESP32 Link Workbench -->
  <section class="workPanel">
    <nav class="tabs">
      <button class="active" data-tab="eco">25种荧光图鉴</button>
      <button data-tab="lab">生物力学 A/B</button>
      <button data-tab="tree">圣诞树烟花</button>
      <button data-tab="draw">荧光矢量手绘</button>
      <button data-tab="esp">ESP32 & OTA</button>
    </nav>

    <!-- Tab 1: Curated Presets + Decor + 24 Neon Species -->
    <div class="pane active" id="pane-eco">
      <h3>海底造景 / 水草珊瑚切换（独立切换 · 不改变当前鱼群）</h3>
      <div class="chips" id="decorChips"></div>

      <h3>一键审美预设（克制留白 · 黄金配比）</h3>
      <div class="chips" id="presetChips"></div>

      <h3>自由搭配生物（同屏已选 <b id="activeCount">14</b> / 15，支持全 25 种解剖级生态引擎；同步 ESP32 自动裁剪至 8 条）</h3>
      <div class="speciesGrid" id="speciesGrid"></div>
    </div>

    <!-- Tab 2: Biomechanics & Cross-Layer Ecology A/B Lab -->
    <div class="pane" id="pane-lab">
      <h3>全图鉴生物力学与跨层生态控制台（已覆盖全部 25 种图鉴 + 手绘矢量鱼）</h3>
      <div class="quickRow" style="margin-bottom:10px">
        <button id="labEnterBtn" class="primary">加载 14 条三层旗舰阵容</button>
        <button id="labResetBtn">重置当前阵容</button>
        <button id="labBenchBtn">跑 60s 自动采样</button>
      </div>

      <h3>实验 A/B 切换（实时生效 · 对比手感与 P95 耗时）</h3>
      <div class="formRow">
        <span>1. 柔软鳍膜 / 触手</span>
        <div class="chips" id="abSoftChips">
          <button class="chip on" data-val="analytic">A: 解析相位滞后波</button>
          <button class="chip" data-val="verlet">B: Verlet 弹簧链</button>
        </div>
      </div>
      <div class="formRow">
        <span>2. 非接触尾流场</span>
        <div class="chips" id="abWakeChips">
          <button class="chip on" data-val="vortex">A: 点涡 Rankine 核</button>
          <button class="chip" data-val="grid">B: 16×16 粗网格速度场</button>
        </div>
      </div>
      <div class="formRow">
        <span>3. 辉光防过曝合成</span>
        <div class="chips" id="abGlowChips">
          <button class="chip on" data-val="layered">A: 分层透明能量预算</button>
          <button class="chip" data-val="offscreen">B: 离屏单实体合成</button>
        </div>
      </div>

      <h3>Debug Overlay（意图标签 / 感知圈 / 交互连线 / 尾流 / 帧耗时）</h3>
      <div class="sliderRow" style="margin-bottom:10px">
        <label><input type="checkbox" id="chkLabDebug"> 开启 Debug Overlay</label>
        <label><input type="checkbox" id="chkLabSense" checked> 感知圈</label>
        <label><input type="checkbox" id="chkLabLinks" checked> 交互连线</label>
        <label><input type="checkbox" id="chkLabWake" checked> 尾流矢量</label>
      </div>

      <h3>60 秒自动化采样报告</h3>
      <pre id="labReportBox" class="toast" style="white-space:pre-wrap;font-family:ui-monospace,SFMono-Regular,monospace;font-size:11px;max-height:260px;overflow:auto">点击「进入实验室场景」观察 14 条三层代表生物的解剖微动、Couzin 编队、惊吓波延迟传导、鲨鱼 Fountain 分流、双鱼绕游、水母试探与底栖避让；点击「跑 60s 自动采样」输出客观指标。</pre>
    </div>

    <!-- Tab 2: Holographic 3D Christmas Tree & Fireworks -->
    <div class="pane" id="pane-tree">
      <h3>全息圣诞树配色主题</h3>
      <div class="chips" id="treeThemeChips">
        <button class="chip on" data-th="0">冰雪极光青白（视频同款升级）</button>
        <button class="chip" data-th="1">鎏金暖光圣诞</button>
        <button class="chip" data-th="2">赛博星云粉紫</button>
      </div>
      <h3>互动礼花秀</h3>
      <p style="font-size:13px;color:var(--muted);line-height:1.7">
        已采用 <b>6 层立体松枝轮廓 + 双螺旋星尘丝带 + 42 颗景深呼吸彩灯 + 立体五角星顶冠 + 底部旋转光环</b>，彻底解决原树不完整的问题。<br>
        直接在左侧画面任意空白处<b>点击</b>，即可在该位置定点发射菊花/垂柳/双环物理拖尾烟花！
      </p>
      <div class="quickRow">
        <button id="salvoBtn" class="primary">连发 3 枚庆典烟花</button>
      </div>
    </div>

    <!-- Tab 3: High-Precision Neon Vector Fish Workshop -->
    <div class="pane" id="pane-draw">
      <h3>高精度荧光矢量手绘（大画布 · 适配手机/平板手指绘图）</h3>
      <div class="drawLayout">
        <div class="canvasBox" id="canvasBox">
          <canvas id="vectorCanvas" width="360" height="360"></canvas>
          <div class="palette" id="drawPalette"></div>
          <div class="quickRow" style="max-width:368px">
            <button id="fullscreenDrawBtn">全屏大画布</button>
            <button id="undoBtn">撤销一笔</button>
            <button id="clearVecBtn">清空</button>
          </div>
        </div>
        <div>
          <div class="formRow">
            <span>临摹线稿底图</span>
            <select id="traceTpl">
              <option value="tropical">优雅热带鱼轮廓</option>
              <option value="betta">飘逸斗鱼轮廓</option>
              <option value="manta">幽蓝蝠鲼轮廓</option>
              <option value="none">纯空白画布</option>
            </select>
          </div>
          <div class="formRow">
            <span>霓虹线宽</span>
            <input id="brushWidth" type="range" min="1.2" max="5.0" step="0.2" value="2.4">
          </div>
          <div class="formRow">
            <span>半透明光晕填充</span>
            <label><input type="checkbox" id="fillMode"> 闭合区域自动柔和发光填充</label>
          </div>
          <div class="formRow">
            <span>鱼儿名称</span>
            <input id="vecFishName" placeholder="例如：星光蝶鱼" maxlength="16">
          </div>
          <div class="quickRow" style="margin-top:12px">
            <button id="saveDeployBtn" class="primary">保存并立刻入缸</button>
          </div>
          <p style="font-size:12px;color:var(--muted);margin-top:10px;line-height:1.6">
            画完点「保存并立刻入缸」，你画的每一根荧光线条都会套用原版荧光鱼缸同款的 <b>流体行波摆尾 + 三次贝塞尔巡游 + 3D 转身动画</b>！
          </p>
        </div>
      </div>
      <h3>已保存的荧光矢量鱼</h3>
      <div class="savedGrid" id="savedVecGrid"></div>
    </div>

    <!-- Tab 4: Live ESP32 Device Link -->
    <div class="pane" id="pane-esp">
      <h3>连接局域网内的实体 ESP32-S3 鱼缸</h3>
      <div class="formRow">
        <span>设备地址</span>
        <input id="espHost" value="http://cyberfish.local" placeholder="例如 http://192.168.1.88 或 http://192.168.4.1">
      </div>
      <div class="quickRow">
        <button id="espConnectBtn" class="primary">测试连接并同步状态</button>
        <button id="espInfoBtn">实体屏显示 IP</button>
      </div>
      <h3>快速遥控实体设备</h3>
      <div class="quickRow">
        <button id="espSyncSceneBtn" class="primary">合并同步场景与鱼群到实体屏</button>
        <button id="espFeedBtn">遥控实体投喂</button>
        <button id="espFwBtn">遥控实体放烟花</button>
      </div>
      <h3>网页无线 OTA 升级（免插 USB 线）</h3>
      <div class="formRow">
        <span>选择固件 (.bin)</span>
        <input id="otaFile" type="file" accept=".bin">
      </div>
      <div class="quickRow">
        <button id="otaUploadBtn" class="primary">无线推送升级到实体 ESP32</button>
      </div>
      <div class="toast" id="espLog">提示：当你在工作室网页里把所有生物、肉食追逐、轻敲玻璃和圣诞树审美调到 100% 满意后，我会把完全一致的这套引擎 + CORS + GP1 PWM 背光调光 + 网页无线 OTA 一次性同步进 ESP32 固件。</div>
    </div>
  </section>
</div>

<script>
const __M = {};

__M['engine/neon-renderer.js'] = (() => {
'use strict';
// Final Organic 2.5D/3D Neon Marine Engine
// 1. Max Blending ('lighten') + crisp silhouette core + minimalist 3D dual-wall thickness outline (zero paper-flat look, zero fake rings, zero white blowout)
// 2. Horizontal X-Z 24-node Distance-Constrained Spine Chain + Angular Constraint for long fish (arowana, shark, whale shark, eel, barracuda) -> always dorsal-up, silky horizontal U/S turns
// 3. 2.5D Skeletal Mesh Skinning + horizontal phase-delayed yaw turn + dual-wall thickness for side-profile & hand-drawn fish
// 4. Full 3D orthonormal basis & wing-flap projection for wide-winged creatures (Classic Ray, Manta, 3D Sea Turtle)
// 5. Organic Soul: Burst-and-Coast gait, individual temperament (calm/lively/social), mid-tank curious turns, seabed plant pecking & subtle mouth breath bubbles

const TAU = Math.PI * 2;
const clamp = (x, a, b) => Math.max(a, Math.min(b, x));
const smoothstep = (x) => { const t = clamp(x, 0, 1); return t * t * (3 - 2 * t); };
const approach = (a, b, d) => a + clamp(b - a, -d, d);
const wrapAngle = (a) => Math.atan2(Math.sin(a), Math.cos(a));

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
class NeonPainter {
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

class FluidSwimmer {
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

return {TAU, clamp, smoothstep, approach, wrapAngle, NeonPainter, FluidSwimmer};
})();

__M['engine/species-catalog.js'] = (() => {
'use strict';
// 18 high-aesthetic neon-vector marine species + 4 curated minimalist presets
const { TAU, clamp } = __M['engine/neon-renderer.js'];

function sampleArc(cx, cy, rx, ry, a0, a1, n = 14) {
  const pts = [];
  for (let i = 0; i <= n; i++) {
    const a = a0 + (a1 - a0) * (i / n);
    pts.push({ x: cx + Math.cos(a) * rx, y: cy + Math.sin(a) * ry });
  }
  return pts;
}

/**
 * Generates multi-layer neon vector geometry in normalized local coordinates:
 * head at +x (~75..92), tail at -x (~-95..-75), y in [-55..55].
 */
function buildFishVectors(shape, primary, secondary, accent) {
  const layers = [];
  if (shape === 'clown') {
    const body = [
      { x: 82, y: 0 }, { x: 64, y: -26 }, { x: 20, y: -36 }, { x: -30, y: -28 },
      { x: -64, y: -12 }, { x: -94, y: -26 }, { x: -84, y: 0 }, { x: -94, y: 26 },
      { x: -64, y: 12 }, { x: -30, y: 28 }, { x: 20, y: 36 }, { x: 64, y: 26 }, { x: 82, y: 0 },
    ];
    layers.push({ points: body, style: { color: primary, color2: accent, width: 1.5, glow: 9, fill: true, fillAlpha: 0.2, closed: true } });
    // Iconic glowing white bands
    layers.push({ points: [{ x: 42, y: -28 }, { x: 36, y: 0 }, { x: 42, y: 28 }], style: { color: secondary, width: 2.0, glow: 8 } });
    layers.push({ points: [{ x: 4, y: -34 }, { x: -2, y: 0 }, { x: 4, y: 34 }], style: { color: secondary, width: 2.1, glow: 8 } });
    layers.push({ points: [{ x: -46, y: -20 }, { x: -50, y: 0 }, { x: -46, y: 20 }], style: { color: secondary, width: 1.6, glow: 7 } });
    // Dorsal & pectoral fins
    layers.push({ points: [{ x: 30, y: -34 }, { x: 10, y: -50 }, { x: -26, y: -44 }, { x: -42, y: -24 }], style: { color: accent, width: 1.2, glow: 6, fill: true, fillAlpha: 0.14 } });
    layers.push({ points: sampleArc(58, -7, 4.5, 4.5, 0, TAU, 10), style: { color: '#fff7e8', width: 1.1, glow: 5, closed: true } });
  } else if (shape === 'angel') {
    const body = [
      { x: 80, y: 0 }, { x: 50, y: -30 }, { x: 6, y: -56 }, { x: -42, y: -66 },
      { x: -36, y: -24 }, { x: -86, y: -30 }, { x: -72, y: 0 }, { x: -86, y: 30 },
      { x: -36, y: 24 }, { x: -42, y: 66 }, { x: 6, y: 56 }, { x: 50, y: 30 }, { x: 80, y: 0 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.45, glow: 10, fill: true, fillAlpha: 0.17, closed: true } });
    layers.push({ points: [{ x: 34, y: -34 }, { x: 26, y: 0 }, { x: 34, y: 34 }], style: { color: accent, width: 1.5, glow: 7 } });
    layers.push({ points: [{ x: -4, y: -50 }, { x: -12, y: 0 }, { x: -4, y: 50 }], style: { color: secondary, width: 1.6, glow: 8 } });
    layers.push({ points: sampleArc(56, -7, 4.2, 4.2, 0, TAU, 10), style: { color: '#ffffff', width: 1.1, glow: 5, closed: true } });
  } else if (shape === 'tang') {
    const body = [
      { x: 86, y: 2 }, { x: 60, y: -30 }, { x: 10, y: -42 }, { x: -45, y: -28 },
      { x: -62, y: -10 }, { x: -96, y: -28 }, { x: -80, y: 0 }, { x: -96, y: 28 },
      { x: -62, y: 10 }, { x: -45, y: 28 }, { x: 10, y: 40 }, { x: 60, y: 28 }, { x: 86, y: 2 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.5, glow: 10, fill: true, fillAlpha: 0.2, closed: true } });
    // Sweeping neon lateral ribbon + glowing tail wedge
    layers.push({ points: [{ x: 48, y: -12 }, { x: 6, y: -20 }, { x: -40, y: -10 }, { x: -58, y: 0 }], style: { color: accent, width: 1.6, glow: 8 } });
    layers.push({ points: [{ x: -62, y: -9 }, { x: -94, y: -25 }, { x: -81, y: 0 }, { x: -94, y: 25 }, { x: -62, y: 9 }], style: { color: secondary, width: 1.6, glow: 10, fill: true, fillAlpha: 0.25 } });
    layers.push({ points: sampleArc(62, -7, 4, 4, 0, TAU, 10), style: { color: '#ffffff', width: 1.1, glow: 5, closed: true } });
  } else if (shape === 'betta' || shape === 'goldfish') {
    const isBetta = shape === 'betta';
    const body = [
      { x: 78, y: 0 }, { x: 46, y: -22 }, { x: -6, y: -22 }, { x: -46, y: -10 },
      { x: -46, y: 10 }, { x: -6, y: 24 }, { x: 46, y: 22 }, { x: 78, y: 0 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.45, glow: 9, fill: true, fillAlpha: 0.22, closed: true } });
    // Flowing translucent silk veil tail (multi-ribbed for fluid elegance)
    const veil = [
      { x: -42, y: -12 }, { x: -78, y: -48 }, { x: -108, y: -24 },
      { x: -102, y: 0 }, { x: -108, y: 28 }, { x: -78, y: 48 }, { x: -42, y: 12 },
    ];
    layers.push({ points: veil, style: { color: secondary, color2: accent, width: 1.35, glow: 11, fill: true, fillAlpha: 0.16, closed: true } });
    for (const dy of [-24, -8, 8, 24]) {
      layers.push({ points: [{ x: -44, y: dy * 0.25 }, { x: -74, y: dy * 0.85 }, { x: -100, y: dy }], style: { color: accent, width: 0.9, alpha: 0.72, glow: 6 } });
    }
    if (isBetta) {
      layers.push({ points: [{ x: 34, y: -22 }, { x: 2, y: -54 }, { x: -44, y: -44 }, { x: -40, y: -14 }], style: { color: secondary, width: 1.2, glow: 8, fill: true, fillAlpha: 0.14 } });
      layers.push({ points: [{ x: 24, y: 22 }, { x: -6, y: 52 }, { x: -48, y: 44 }, { x: -40, y: 14 }], style: { color: accent, width: 1.2, glow: 8, fill: true, fillAlpha: 0.14 } });
    }
    layers.push({ points: sampleArc(56, -5, 3.8, 3.8, 0, TAU, 10), style: { color: '#ffffff', width: 1.1, glow: 5, closed: true } });
  } else if (shape === 'tetra') {
    const body = [
      { x: 84, y: 0 }, { x: 44, y: -16 }, { x: -18, y: -15 }, { x: -58, y: -7 },
      { x: -92, y: -20 }, { x: -76, y: 0 }, { x: -92, y: 20 }, { x: -58, y: 7 },
      { x: -18, y: 15 }, { x: 44, y: 16 }, { x: 84, y: 0 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.35, glow: 9, fill: true, fillAlpha: 0.16, closed: true } });
    // Iconic electric neon stripe
    layers.push({ points: [{ x: 64, y: -4 }, { x: 12, y: -5 }, { x: -50, y: -2 }], style: { color: '#00f6ff', width: 2.2, glow: 11 } });
    layers.push({ points: [{ x: 6, y: 6 }, { x: -40, y: 6 }, { x: -74, y: 0 }], style: { color: accent, width: 1.8, glow: 10 } });
    layers.push({ points: sampleArc(64, -3, 3.4, 3.4, 0, TAU, 10), style: { color: '#ffffff', width: 1.0, glow: 4, closed: true } });
  } else if (shape === 'lion') {
    const body = [
      { x: 78, y: 2 }, { x: 44, y: -24 }, { x: -20, y: -24 }, { x: -58, y: -10 },
      { x: -94, y: -26 }, { x: -82, y: 0 }, { x: -94, y: 26 }, { x: -58, y: 10 },
      { x: -20, y: 24 }, { x: 44, y: 24 }, { x: 78, y: 2 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.45, glow: 9, fill: true, fillAlpha: 0.18, closed: true } });
    // Feather-like radiating dorsal spines
    for (let i = 0; i < 6; i++) {
      const bx = 38 - i * 16;
      const tipX = bx - 14 - i * 3;
      const tipY = -54 + Math.abs(i - 2) * 5;
      layers.push({ points: [{ x: bx, y: -22 }, { x: (bx + tipX) * 0.5 + 3, y: (tipY - 22) * 0.5 }, { x: tipX, y: tipY }], style: { color: i % 2 ? secondary : accent, width: 1.25, glow: 8 } });
    }
    for (const sx of [32, 8, -16, -38]) {
      layers.push({ points: [{ x: sx, y: -21 }, { x: sx - 4, y: 0 }, { x: sx, y: 21 }], style: { color: secondary, width: 1.3, glow: 6 } });
    }
    layers.push({ points: sampleArc(56, -5, 4, 4, 0, TAU, 10), style: { color: '#fff3d6', width: 1.1, glow: 5, closed: true } });
  } else if (shape === 'puffer') {
    const body = sampleArc(12, 0, 56, 44, 0, TAU, 24);
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.5, glow: 9, fill: true, fillAlpha: 0.2, closed: true } });
    layers.push({ points: [{ x: -44, y: -8 }, { x: -82, y: -22 }, { x: -74, y: 0 }, { x: -82, y: 22 }, { x: -44, y: 8 }], style: { color: accent, width: 1.3, glow: 7, fill: true, fillAlpha: 0.15 } });
    layers.push({ points: [{ x: 34, y: 20 }, { x: 10, y: 26 }, { x: -18, y: 20 }], style: { color: secondary, width: 1.2, alpha: 0.7, glow: 5 } });
    layers.push({ points: sampleArc(46, -12, 5.2, 5.2, 0, TAU, 10), style: { color: '#ffffff', width: 1.2, glow: 6, closed: true } });
  } else if (shape === 'manta') {
    const wing = [
      { x: 74, y: 0 }, { x: 32, y: -18 }, { x: -12, y: -62 }, { x: -44, y: -24 },
      { x: -102, y: 0 }, { x: -44, y: 24 }, { x: -12, y: 62 }, { x: 32, y: 18 }, { x: 74, y: 0 },
    ];
    layers.push({ points: wing, style: { color: primary, color2: secondary, width: 1.5, glow: 12, fill: true, fillAlpha: 0.18, closed: true } });
    layers.push({ points: [{ x: 64, y: 0 }, { x: 14, y: 0 }, { x: -96, y: 0 }], style: { color: accent, width: 1.1, alpha: 0.85, glow: 8 } });
    layers.push({ points: [{ x: 32, y: -12 }, { x: -8, y: -44 }], style: { color: secondary, width: 1.0, alpha: 0.65, glow: 6 } });
    layers.push({ points: [{ x: 32, y: 12 }, { x: -8, y: 44 }], style: { color: secondary, width: 1.0, alpha: 0.65, glow: 6 } });
  } else if (shape === 'seahorse') {
    const spine = [
      { x: 36, y: -44 }, { x: 14, y: -52 }, { x: -4, y: -34 }, { x: 6, y: -8 },
      { x: 2, y: 20 }, { x: -10, y: 44 }, { x: 4, y: 54 }, { x: 16, y: 44 }, { x: 8, y: 36 },
    ];
    layers.push({ points: spine, style: { color: primary, color2: secondary, width: 2.2, glow: 10 } });
    layers.push({ points: [{ x: 14, y: -52 }, { x: 26, y: -42 }, { x: 20, y: -18 }, { x: 24, y: 6 }, { x: 8, y: 28 }, { x: -8, y: 42 }], style: { color: accent, width: 1.3, glow: 8, fill: true, fillAlpha: 0.18 } });
    layers.push({ points: [{ x: -4, y: -16 }, { x: -24, y: -22 }, { x: -24, y: -4 }, { x: -4, y: 2 }], style: { color: secondary, width: 1.1, glow: 7, fill: true, fillAlpha: 0.15 } });
    layers.push({ points: sampleArc(16, -42, 3.2, 3.2, 0, TAU, 10), style: { color: '#ffffff', width: 1.0, glow: 5, closed: true } });
  } else if (shape === 'shark') {
    // Sleek predatory shark with tall swept dorsal fin, gill slits & crescent tail
    const body = [
      { x: 96, y: 4 }, { x: 66, y: -18 }, { x: 22, y: -26 }, { x: -2, y: -56 },
      { x: -16, y: -24 }, { x: -64, y: -10 }, { x: -102, y: -34 }, { x: -86, y: 0 },
      { x: -100, y: 28 }, { x: -64, y: 10 }, { x: -12, y: 22 }, { x: 34, y: 20 },
      { x: 68, y: 14 }, { x: 96, y: 4 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.65, glow: 11, fill: true, fillAlpha: 0.2, closed: true } });
    // Pectoral fin + glowing lateral streak + 3 gill slits
    layers.push({ points: [{ x: 28, y: 14 }, { x: 6, y: 46 }, { x: -14, y: 18 }], style: { color: secondary, width: 1.3, glow: 8, fill: true, fillAlpha: 0.15 } });
    layers.push({ points: [{ x: 62, y: -4 }, { x: 10, y: -8 }, { x: -58, y: -2 }], style: { color: accent, width: 1.1, alpha: 0.78, glow: 7 } });
    for (const gx of [44, 37, 30]) {
      layers.push({ points: [{ x: gx, y: -6 }, { x: gx - 2, y: 8 }], style: { color: accent, width: 1.0, alpha: 0.8, glow: 5 } });
    }
    layers.push({ points: sampleArc(70, -5, 3.6, 3.6, 0, TAU, 10), style: { color: '#ffffff', width: 1.15, glow: 6, closed: true } });
  } else if (shape === 'whaleshark') {
    // Gentle giant whale shark with broad flat snout & bioluminescent star spots
    const body = [
      { x: 96, y: 0 }, { x: 84, y: -22 }, { x: 36, y: -32 }, { x: -10, y: -48 },
      { x: -24, y: -26 }, { x: -68, y: -12 }, { x: -104, y: -34 }, { x: -88, y: 0 },
      { x: -102, y: 26 }, { x: -68, y: 12 }, { x: -14, y: 26 }, { x: 46, y: 26 },
      { x: 86, y: 16 }, { x: 96, y: 0 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.65, glow: 12, fill: true, fillAlpha: 0.18, closed: true } });
    layers.push({ points: [{ x: 34, y: 18 }, { x: 8, y: 50 }, { x: -12, y: 22 }], style: { color: secondary, width: 1.25, glow: 8, fill: true, fillAlpha: 0.14 } });
    // Iconic bioluminescent dot constellation on dorsal back
    const spots = [[56, -12], [38, -16], [20, -14], [2, -16], [-18, -12], [-38, -8], [44, -2], [24, 0], [4, -2], [-16, 0]];
    for (const [sx, sy] of spots) {
      layers.push({ points: sampleArc(sx, sy, 2.2, 2.2, 0, TAU, 6), style: { color: accent, width: 1.0, glow: 6, closed: true } });
    }
    layers.push({ points: sampleArc(78, -6, 3.5, 3.5, 0, TAU, 10), style: { color: '#ffffff', width: 1.1, glow: 5, closed: true } });
  } else if (shape === 'arowana') {
    // Majestic golden dragon fish with barbels & flowing long ribbon fins
    const body = [
      { x: 94, y: -2 }, { x: 64, y: -18 }, { x: 10, y: -20 }, { x: -56, y: -16 },
      { x: -98, y: -22 }, { x: -92, y: 0 }, { x: -98, y: 22 }, { x: -56, y: 18 },
      { x: 10, y: 24 }, { x: 64, y: 18 }, { x: 94, y: -2 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.6, glow: 11, fill: true, fillAlpha: 0.22, closed: true } });
    // Dragon barbels + long sweeping dorsal & anal fins
    layers.push({ points: [{ x: 92, y: -4 }, { x: 106, y: -14 }, { x: 112, y: -8 }], style: { color: accent, width: 1.1, glow: 7 } });
    layers.push({ points: [{ x: 92, y: 2 }, { x: 104, y: 12 }], style: { color: accent, width: 1.0, glow: 6 } });
    layers.push({ points: [{ x: -12, y: -20 }, { x: -58, y: -34 }, { x: -94, y: -24 }], style: { color: secondary, width: 1.2, glow: 8, fill: true, fillAlpha: 0.14 } });
    layers.push({ points: [{ x: -4, y: 22 }, { x: -54, y: 36 }, { x: -94, y: 24 }], style: { color: secondary, width: 1.2, glow: 8, fill: true, fillAlpha: 0.14 } });
    layers.push({ points: [{ x: 56, y: 0 }, { x: 12, y: 0 }, { x: -54, y: 0 }], style: { color: accent, width: 1.1, alpha: 0.72, glow: 6 } });
    layers.push({ points: sampleArc(74, -6, 3.8, 3.8, 0, TAU, 10), style: { color: '#ffffff', width: 1.1, glow: 5, closed: true } });
  } else if (shape === 'barracuda') {
    // Razor-sleek silver-cyan predator
    const body = [
      { x: 102, y: 0 }, { x: 66, y: -12 }, { x: 0, y: -14 }, { x: -64, y: -8 },
      { x: -102, y: -24 }, { x: -84, y: 0 }, { x: -102, y: 24 }, { x: -64, y: 8 },
      { x: 0, y: 14 }, { x: 66, y: 12 }, { x: 102, y: 0 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.45, glow: 10, fill: true, fillAlpha: 0.18, closed: true } });
    for (const bx of [40, 22, 4, -14, -32]) {
      layers.push({ points: [{ x: bx, y: -12 }, { x: bx - 4, y: 2 }], style: { color: accent, width: 1.1, alpha: 0.75, glow: 5 } });
    }
    layers.push({ points: sampleArc(78, -3, 3.4, 3.4, 0, TAU, 10), style: { color: '#ffffff', width: 1.0, glow: 5, closed: true } });
  } else if (shape === 'eel') {
    // Sinuous glowing moray eel
    const body = [
      { x: 92, y: -4 }, { x: 60, y: -16 }, { x: 18, y: -10 }, { x: -24, y: -18 },
      { x: -68, y: -10 }, { x: -106, y: 0 }, { x: -68, y: 10 }, { x: -24, y: 2 },
      { x: 18, y: 12 }, { x: 60, y: 10 }, { x: 92, y: 6 },
    ];
    layers.push({ points: body, style: { color: primary, color2: secondary, width: 1.5, glow: 10, fill: true, fillAlpha: 0.2, closed: true } });
    layers.push({ points: [{ x: 74, y: -14 }, { x: 24, y: -22 }, { x: -26, y: -26 }, { x: -76, y: -14 }], style: { color: accent, width: 1.15, alpha: 0.8, glow: 8 } });
    layers.push({ points: sampleArc(78, -5, 3.5, 3.5, 0, TAU, 10), style: { color: '#fff37a', width: 1.1, glow: 6, closed: true } });
  } else if (shape === 'turtle') {
    // Luminous geometric sea turtle
    const shell = sampleArc(0, 0, 56, 36, 0, TAU, 20);
    layers.push({ points: shell, style: { color: primary, color2: secondary, width: 1.6, glow: 11, fill: true, fillAlpha: 0.2, closed: true } });
    // Geometric inner shell scutes
    layers.push({ points: sampleArc(0, 0, 30, 18, 0, TAU, 8), style: { color: accent, width: 1.1, alpha: 0.78, glow: 6, closed: true } });
    // Head + sweeping front flippers + rear flippers
    layers.push({ points: sampleArc(72, -2, 18, 12, 0, TAU, 12), style: { color: secondary, width: 1.4, glow: 8, fill: true, fillAlpha: 0.16, closed: true } });
    layers.push({ points: [{ x: 30, y: -26 }, { x: 10, y: -64 }, { x: -18, y: -48 }, { x: -4, y: -26 }], style: { color: primary, width: 1.35, glow: 9, fill: true, fillAlpha: 0.16, closed: true } });
    layers.push({ points: [{ x: 30, y: 26 }, { x: 10, y: 64 }, { x: -18, y: 48 }, { x: -4, y: 26 }], style: { color: primary, width: 1.35, glow: 9, fill: true, fillAlpha: 0.16, closed: true } });
    layers.push({ points: sampleArc(78, -5, 3.2, 3.2, 0, TAU, 8), style: { color: '#ffffff', width: 1.0, glow: 5, closed: true } });
  }
  return layers;
}

const SPECIES_CATALOG = [
  { id: 'clownfish',      name: '霓虹小丑鱼', layer: 0, shape: 'clown',      primary: '#ff6f20', secondary: '#ffffff', accent: '#ffb74d', scale: 0.18, speed: 17, flex: 1.0 },
  { id: 'angelfish',      name: '极光神仙鱼', layer: 0, shape: 'angel',      primary: '#26c6ff', secondary: '#ffe066', accent: '#ffffff', scale: 0.20, speed: 14, flex: 0.9 },
  { id: 'blue_tang',      name: '深海蓝吊',   layer: 0, shape: 'tang',       primary: '#1f7aff', secondary: '#ffe44d', accent: '#00f0ff', scale: 0.19, speed: 19, flex: 1.0 },
  { id: 'yellow_tang',    name: '鎏金吊鱼',   layer: 0, shape: 'tang',       primary: '#ffd52e', secondary: '#fff5c0', accent: '#ff942e', scale: 0.18, speed: 17, flex: 1.0 },
  { id: 'betta_neon',     name: '霓虹斗鱼',   layer: 0, shape: 'betta',      primary: '#ff4fd8', secondary: '#7c6bff', accent: '#56f0ff', scale: 0.21, speed: 13, flex: 1.25 },
  { id: 'neon_tetra',     name: '冰蓝红绿灯', layer: 0, shape: 'tetra',      primary: '#2fe6ff', secondary: '#ff3b5c', accent: '#ff526f', scale: 0.13, speed: 22, flex: 1.1 },
  { id: 'goldfish_veil',  name: '蝶尾金鱼',   layer: 0, shape: 'goldfish',   primary: '#ff7d26', secondary: '#ffd86b', accent: '#fff4d6', scale: 0.20, speed: 14, flex: 1.2 },
  { id: 'lionfish',       name: '火焰狮子鱼', layer: 0, shape: 'lion',       primary: '#ff4848', secondary: '#fff1d6', accent: '#ff9c3b', scale: 0.22, speed: 12, flex: 0.85 },
  { id: 'puffer',         name: '泡泡河豚',   layer: 0, shape: 'puffer',     primary: '#ffca57', secondary: '#fff6d6', accent: '#ff8a47', scale: 0.16, speed: 12, flex: 0.65 },
  { id: 'classic_ray',    name: '原版魔鬼鱼', layer: 0, shape: 'classic_ray', primary: '#7df7ff', secondary: '#2ee0ff', accent: '#ffffff', scale: 0.92, speed: 12, flex: 1.0,  large: true },
  { id: 'manta_ray',      name: '幽蓝蝠鲼',   layer: 0, shape: 'manta',       primary: '#35d8ff', secondary: '#748dff', accent: '#d8fbff', scale: 0.42, speed: 11, flex: 1.15, large: true },
  { id: 'whale_shark',    name: '星尘鲸鲨',   layer: 0, shape: 'whaleshark', primary: '#2fa4ff', secondary: '#6ef2ff', accent: '#ffffff', scale: 0.46, speed: 9.5, flex: 0.85, large: true },
  { id: 'arowana',        name: '鎏金龙鱼',   layer: 0, shape: 'arowana',    primary: '#ffbb2e', secondary: '#ff5e3a', accent: '#fff4b8', scale: 0.36, speed: 14, flex: 1.15, large: true },
  { id: 'sea_turtle',     name: '极光海龟',   layer: 0, shape: 'turtle',      primary: '#22f0b4', secondary: '#5cf2ff', accent: '#d8fff4', scale: 0.92, speed: 10.5, flex: 1.0, large: true },
  { id: 'neon_shark',     name: '深海荧光鲨', layer: 0, shape: 'shark',      primary: '#47b8ff', secondary: '#a6e9ff', accent: '#ff5978', scale: 0.39, speed: 18, flex: 1.1,  large: true, predator: true },
  { id: 'barracuda',      name: '银电梭鱼',   layer: 0, shape: 'barracuda',  primary: '#c2f4ff', secondary: '#45d4ff', accent: '#ffe159', scale: 0.35, speed: 20, flex: 1.05, large: true, predator: true },
  { id: 'moray_eel',      name: '幽光海鳗',   layer: 0, shape: 'eel',        primary: '#9e6bff', secondary: '#3bf0d5', accent: '#ffe866', scale: 0.36, speed: 15, flex: 1.35, large: true, predator: true },
  { id: 'seahorse',       name: '琥珀海马',   layer: 0, shape: 'seahorse',   primary: '#ffaa33', secondary: '#ffe27a', accent: '#ff6644', scale: 0.16, speed: 9,  flex: 0.55 },
  { id: 'moon_jelly',     name: '冰青海月水母', layer: 1, shape: 'jelly',  primary: '#52e8ff', secondary: '#b8f7ff', accent: '#ffffff', scale: 0.22, speed: 5 },
  { id: 'sakura_jelly',   name: '樱粉荧光水母', layer: 1, shape: 'jelly',  primary: '#ff6ec7', secondary: '#ffb8e8', accent: '#fff0fa', scale: 0.23, speed: 5 },
  { id: 'gold_jelly',     name: '琥珀金丝水母', layer: 1, shape: 'jelly',  primary: '#ffc845', secondary: '#ffe999', accent: '#ffffff', scale: 0.20, speed: 5 },
  { id: 'sakura_shrimp',  name: '樱花玻璃虾', layer: 2, shape: 'shrimp',   primary: '#ff5277', secondary: '#ffa8ba', accent: '#fff0f3', scale: 0.20, speed: 12 },
  { id: 'crystal_shrimp', name: '冰晶红白虾', layer: 2, shape: 'shrimp',   primary: '#ffffff', secondary: '#ff3d4e', accent: '#a8f0ff', scale: 0.20, speed: 11 },
  { id: 'fiddler_crab',   name: '霓虹招潮蟹', layer: 2, shape: 'crab',     primary: '#ff7b29', secondary: '#ffe169', accent: '#fff6d6', scale: 0.21, speed: 10 },
  { id: 'hermit_crab',    name: '星螺寄居蟹', layer: 2, shape: 'hermit',   primary: '#e89b5a', secondary: '#ff6b57', accent: '#ffe5b8', scale: 0.21, speed: 9 },
].map((s) => ({
  ...s,
  vectors: s.layer === 0 ? buildFishVectors(s.shape, s.primary, s.secondary, s.accent) : null,
}));

const CURATED_PRESETS = [
  { id: 'classic_neon',   name: '经典荧光珊瑚 (5)', items: ['classic_ray', 'clownfish', 'angelfish', 'sakura_jelly', 'sakura_shrimp'] },
  { id: 'predator_chase', name: '深海掠食追逐 (5)', items: ['neon_shark', 'barracuda', 'neon_tetra', 'clownfish', 'blue_tang'] },
  { id: 'giant_ocean',    name: '巨兽深蓝巡游 (4)', items: ['whale_shark', 'sea_turtle', 'arowana', 'moon_jelly'] },
  { id: 'abyss_jelly',    name: '深海极光水母 (4)', items: ['moon_jelly', 'sakura_jelly', 'gold_jelly', 'neon_tetra'] },
  { id: 'silk_palace',    name: '丝绸流光鱼阁 (4)', items: ['betta_neon', 'goldfish_veil', 'lionfish', 'seahorse'] },
  { id: 'reef_benthic',   name: '珊瑚微景虾蟹 (5)', items: ['fiddler_crab', 'hermit_crab', 'blue_tang', 'yellow_tang', 'moon_jelly'] },
];

/**
 * Renders pulsing multi-tentacle jellyfish directly ported from ReefScene.h jelly().
 */
function renderNeonJelly(painter, swimmer, world) {
  const { spec, x, y, angle, clock, clocks } = swimmer;
  const a = clock * Math.PI * 0.5;
  const widthPulse = 1 + 0.12 * Math.cos(a - 0.35);
  const sinA = Math.sin(a);
  const bob = 2.5 * Math.sin(a - 0.5);
  const co = Math.cos(angle), si = Math.sin(angle);
  const toWorld = (lx, ly) => ({
    x: x + lx * co - ly * si,
    y: y + lx * si + ly * co,
  });

  // 6 flowing primary tentacles
  for (let i = 0; i < 6; i++) {
    const anchorX = (-11 + i * 4.4) * widthPulse;
    const anchorY = 2 + bob;
    const ph = clocks[i] * 0.9;
    const pts = [];
    for (let j = 0; j <= 16; j++) {
      const u = j / 16;
      const sway = (4.8 * Math.sin(2 * ph - 5.4 * u + i) + 2.2 * Math.sin(3 * ph - 8.2 * u)) * u;
      pts.push(toWorld(anchorX + sway + world.cx * u * 5, anchorY + u * (24 + (i % 2) * 5)));
    }
    painter.drawStroke(pts, {
      color: spec.secondary,
      color2: spec.primary,
      width: 1.05,
      alpha: 0.72,
      glow: 7,
    });
  }

  // 2 inner oral arms
  for (let i = 0; i < 2; i++) {
    const ph = clocks[6 + i] * 0.8;
    const pts = [];
    for (let j = 0; j <= 14; j++) {
      const u = j / 14;
      const ox = (i === 0 ? -3.5 : 3.5) + Math.sin(3 * ph - 7 * u + i * 2) * 3.2 * u;
      pts.push(toWorld(ox, 2 + bob + u * 18));
    }
    painter.drawStroke(pts, { color: spec.accent, width: 1.15, alpha: 0.65, glow: 6 });
  }

  // Translucent glowing bell dome + inner ribs
  const bell = [];
  for (let i = 0; i <= 22; i++) {
    const th = Math.PI + (Math.PI * i) / 22;
    const bx = Math.cos(th) * 14 * widthPulse;
    const by = Math.sin(th) * (10.5 * (1 + 0.16 * sinA)) + 2 + bob;
    bell.push(toWorld(bx, by));
  }
  // Scalloped bottom rim
  for (let i = 6; i >= 0; i--) {
    const u = i / 6;
    const rx = (-14 + 28 * u) * widthPulse;
    const ry = 2 + bob + Math.sin(u * Math.PI * 5 + a) * 1.4;
    bell.push(toWorld(rx, ry));
  }
  painter.drawStroke(bell, {
    color: spec.primary,
    color2: spec.secondary,
    width: 1.5,
    glow: 11,
    fill: true,
    fillAlpha: 0.22,
    closed: true,
  });

  // Inner bioluminescent crown arc
  const crown = [];
  for (let i = 0; i <= 12; i++) {
    const th = Math.PI * 1.18 + (Math.PI * 0.64 * i) / 12;
    crown.push(toWorld(Math.cos(th) * 8.5 * widthPulse, Math.sin(th) * 6.5 * (1 + 0.14 * sinA) + 1 + bob));
  }
  painter.drawStroke(crown, { color: spec.accent, width: 1.1, alpha: 0.85, glow: 8 });
}

/**
 * Renders neon articulated benthic shrimp & crab on the sand floor.
 */
function renderNeonBenthic(painter, swimmer, time) {
  const { spec, x, y, facing, clock } = swimmer;
  const d = facing;
  const wag = Math.sin(clock);

  if (spec.shape === 'shrimp') {
    // Segmented arched translucent body
    const spine = [
      { x: x + d * 12, y: y - 3 },
      { x: x + d * 5, y: y - 6 },
      { x: x - d * 3, y: y - 5 },
      { x: x - d * 10, y: y - 2 },
      { x: x - d * 15, y: y + 1 + wag * 1.2 },
    ];
    painter.drawStroke(spine, { color: spec.primary, color2: spec.secondary, width: 2.6, glow: 9 });
    // Flowing long neon antennae
    const ant1 = [
      { x: x + d * 12, y: y - 3 },
      { x: x + d * 20, y: y - 9 + Math.sin(time * 3.5) * 2.5 },
      { x: x + d * 28, y: y - 6 + Math.cos(time * 3.0) * 3.0 },
    ];
    const ant2 = [
      { x: x + d * 11, y: y - 2 },
      { x: x + d * 18, y: y - 4 + Math.cos(time * 4.0) * 2.0 },
      { x: x + d * 25, y: y - 1 + Math.sin(time * 3.2) * 2.5 },
    ];
    painter.drawStroke(ant1, { color: spec.accent, width: 0.9, alpha: 0.8, glow: 5 });
    painter.drawStroke(ant2, { color: spec.secondary, width: 0.8, alpha: 0.65, glow: 4 });
    // Walking swimmerets
    for (let i = 0; i < 4; i++) {
      const lx = x + d * (6 - i * 4.5);
      const lift = Math.sin(clock + i * 1.3) * 2.2;
      painter.drawStroke([{ x: lx, y: y - 2 }, { x: lx - d * 1.5, y: y + 3.5 + lift }], {
        color: spec.secondary, width: 0.95, alpha: 0.85, glow: 4,
      });
    }
    painter.drawGlowDot(x + d * 11, y - 4.5, 1.0, '#ffffff', 0.95);
    return;
  }

  // Crab / Hermit crab
  const shell = sampleArc(x, y - 4, 10, 6.5, 0, TAU, 16);
  painter.drawStroke(shell, {
    color: spec.primary, color2: spec.secondary, width: 1.5, glow: 9, fill: true, fillAlpha: 0.22, closed: true,
  });
  if (spec.shape === 'hermit') {
    // Spiral neon shell crown
    const spiral = [];
    for (let i = 0; i <= 16; i++) {
      const a = i * 0.45;
      const r = 1.5 + i * 0.42;
      spiral.push({ x: x - d * 2 + Math.cos(a) * r, y: y - 9 + Math.sin(a) * r * 0.7 });
    }
    painter.drawStroke(spiral, { color: spec.accent, width: 1.25, glow: 8 });
  }
  // Articulated walking legs
  for (let side of [-1, 1]) {
    for (let k = 0; k < 3; k++) {
      const base = { x: x + side * (5 + k * 2.2), y: y - 1 };
      const knee = { x: x + side * (10 + k * 2.5), y: y + 1 + Math.sin(clock + k * 1.6 + side) * 1.6 };
      const foot = { x: x + side * (12 + k * 2.5), y: y + 5.5 + Math.cos(clock + k * 1.6) * 1.2 };
      painter.drawStroke([base, knee, foot], { color: spec.primary, width: 1.05, glow: 5 });
    }
  }
  // Raised waving neon claw
  const lift = Math.abs(Math.sin(clock * 0.65)) * 4.5;
  const claw = [
    { x: x + d * 8, y: y - 6 },
    { x: x + d * 14, y: y - 11 - lift },
    { x: x + d * 18, y: y - 14 - lift },
  ];
  painter.drawStroke(claw, { color: spec.secondary, width: 2.0, glow: 10 });
  // Glowing eyestalks
  painter.drawGlowDot(x - 4, y - 11, 1.1, '#ffffff', 0.95);
  painter.drawGlowDot(x + 4, y - 11, 1.1, '#ffffff', 0.95);
}

// Exact 3D geometry of the original firmware's CompleteReef manta ray (ported 1:1 from ReefArt.h & ReefScene.h)
const CLASSIC_RAY_ART = [
  { color: '#7fffff', alpha: 0.98, glow: 9, pts: [[16,0,.5],[17.3,-2.2,.5],[19,-3.9,.5],[21,-5.1,.5],[23,-5.7,.5],[24.7,-5.8,.5],[26,-5.2,.5]] },
  { color: '#7fffff', alpha: 0.96, glow: 9, pts: [[26,-5.2,.4],[25.1,-7.3,.4],[23.6,-8.9,.4],[21.8,-10.1,.4],[19.9,-11.1,.4],[18,-12,.4]] },
  { color: '#7fffff', alpha: 0.98, glow: 9, pts: [[18,-12,0],[18.7,-15,0],[18.9,-18,0],[18.5,-21,0],[17.6,-24,0],[16.3,-26.9,0],[14.5,-29.6,0],[12.3,-32.2,0],[9.7,-34.7,0],[6.8,-36.9,0],[3.5,-38.9,0],[-0.1,-40.6,0],[-4,-42,0]] },
  { color: '#2fe6ff', alpha: 0.84, glow: 8, pts: [[-4,-42,0],[-5.4,-37.7,0],[-6.8,-33.6,0],[-8,-29.7,0],[-9.2,-26,0],[-10.4,-22.5,0],[-11.6,-19.3,0],[-12.8,-16.2,0],[-14,-13.4,0],[-15.2,-10.9,0],[-16.6,-8.5,0],[-18,-6.5,0]] },
  { color: '#2fe6ff', alpha: 0.80, glow: 5, pts: [[-18,-6.5,0],[-20.3,-5.4,0],[-21.8,-4.1,0],[-22.8,-2.7,0],[-23.4,-1.3,0],[-24,0,0]] },
  { color: '#0c88c4', alpha: 0.58, glow: 4, pts: [[13,-4.5,1.1],[8.5,-7.9,1.1],[4,-9.6,1.1],[-0.5,-9.8,1.1],[-5,-8.8,1.1],[-9.5,-6.6,1.1],[-14,-3.5,1.1]] },
  { color: '#0c88c4', alpha: 0.45, glow: 3, pts: [[8,-11.5,.5],[3.6,-16.3,.5],[-0.6,-18.2,.5],[-4.5,-17.9,.5],[-8,-15.6,.5],[-11,-12,.5]] },
  { color: '#7fffff', alpha: 0.98, glow: 9, pts: [[16,0,.5],[17.3,2.2,.5],[19,3.9,.5],[21,5.1,.5],[23,5.7,.5],[24.7,5.8,.5],[26,5.2,.5]] },
  { color: '#7fffff', alpha: 0.96, glow: 9, pts: [[26,5.2,.4],[25.1,7.3,.4],[23.6,8.9,.4],[21.8,10.1,.4],[19.9,11.1,.4],[18,12,.4]] },
  { color: '#7fffff', alpha: 0.98, glow: 9, pts: [[18,12,0],[18.7,15,0],[18.9,18,0],[18.5,21,0],[17.6,24,0],[16.3,26.9,0],[14.5,29.6,0],[12.3,32.2,0],[9.7,34.7,0],[6.8,36.9,0],[3.5,38.9,0],[-0.1,40.6,0],[-4,42,0]] },
  { color: '#2fe6ff', alpha: 0.84, glow: 8, pts: [[-4,42,0],[-5.4,37.7,0],[-6.8,33.6,0],[-8,29.7,0],[-9.2,26,0],[-10.4,22.5,0],[-11.6,19.3,0],[-12.8,16.2,0],[-14,13.4,0],[-15.2,10.9,0],[-16.6,8.5,0],[-18,6.5,0]] },
  { color: '#2fe6ff', alpha: 0.80, glow: 5, pts: [[-18,6.5,0],[-20.3,5.4,0],[-21.8,4.1,0],[-22.8,2.7,0],[-23.4,1.3,0],[-24,0,0]] },
  { color: '#0c88c4', alpha: 0.58, glow: 4, pts: [[13,4.5,1.1],[8.5,7.9,1.1],[4,9.6,1.1],[-0.5,9.8,1.1],[-5,8.8,1.1],[-9.5,6.6,1.1],[-14,3.5,1.1]] },
  { color: '#0c88c4', alpha: 0.45, glow: 3, pts: [[8,11.5,.5],[3.6,16.3,.5],[-0.6,18.2,.5],[-4.5,17.9,.5],[-8,15.6,.5],[-11,12,.5]] },
  { color: '#0c88c4', alpha: 0.56, glow: 4, pts: [[14,0,1.8],[8.9,0,1.8],[3.6,0,1.8],[-2.1,0,1.8],[-8.2,0,1.8],[-14.8,0,1.8],[-22,0,1.8]] },
];

/**
 * 1:1 port of ReefScene.h prepareRay() + rayProject() + ray() for the iconic original manta ray!
 */
function renderClassicRay(painter, swimmer, world) {
  const phase = swimmer.clock * 0.9;
  const f = {
    x: Math.cos(swimmer.pitch) * Math.cos(swimmer.heading),
    y: Math.sin(swimmer.pitch),
    z: Math.cos(swimmer.pitch) * Math.sin(swimmer.heading),
  };
  const h = Math.hypot(f.x, f.z);
  const r0 = h >= 0.06 ? { x: f.z / h, y: 0, z: -f.x / h } : { x: 1, y: 0, z: 0 };
  const up0 = { x: f.y * r0.z, y: f.z * r0.x - f.x * r0.z, z: -f.y * r0.x };
  const roll = 0.65 - swimmer.yawRate * 0.55;
  const co = Math.cos(roll), si = Math.sin(roll);
  const right = { x: r0.x * co + up0.x * si, y: r0.y * co + up0.y * si, z: r0.z * co + up0.z * si };
  const normal = { x: -r0.x * si + up0.x * co, y: -r0.y * si + up0.y * co, z: -r0.z * si + up0.z * co };

  const poseZ = (swimmer.z || -10) * 0.65 + (world?.cx || 0) * 6;
  const baseProj = 235 / (poseZ + 235);
  const poseX = (swimmer.x - 120) / (0.86 * baseProj);
  const poseY = (swimmer.y - 120) / (0.86 * baseProj);
  const brightness = clamp(1 - (poseZ + 20) / 220, 0.64, 1.0);

  const project = (vx, vy, vz, deform = true) => {
    let x = vx, y = vy, z = vz;
    if (deform) {
      const u = Math.min(Math.abs(y) / 42, 1.0);
      const lon = (20 - x) / 42;
      const flap = Math.sqrt(u) * u * 18 * Math.sin(phase - u * 1.65 - lon * 0.9);
      const dome = u < 0.36 ? (1 - u / 0.36) * 3.5 * Math.cos(clamp(x / 22, -1, 1) * 1.45) : 0;
      y *= 1 - (flap / 20) * (flap / 20) * 0.16;
      z += flap + dome;
    }
    const wx = poseX + f.x * x + right.x * y + normal.x * z;
    const wy = poseY + f.y * x + right.y * y + normal.y * z;
    const wz = poseZ + f.z * x + right.z * y + normal.z * z;
    const p = 235 / Math.max(70, wz + 235);
    return { x: 120 + wx * p * 0.86, y: 120 + wy * p * 0.86 };
  };

  for (const l of CLASSIC_RAY_ART) {
    const pts = l.pts.map(([vx, vy, vz]) => project(vx, vy, vz, true));
    painter.drawStroke(pts, { color: l.color, width: l.glow >= 8 ? 1.35 : 0.95, alpha: l.alpha * brightness, glow: l.glow });
  }
  // 9-segment undulating whip tail
  const tailPts = [project(-24, 0, 0, true)];
  for (let i = 1; i <= 9; i++) {
    const u = i / 9;
    const s = Math.sin(phase * 1.15 - u * 4.2);
    tailPts.push(project(-24 - i * 4.5, u * 5 * s, u * 3 * s, false));
  }
  painter.drawStroke(tailPts, { color: '#2fe6ff', color2: '#0c78b8', width: 1.05, alpha: 0.82 * brightness, glow: 7 });
  // Glowing eyes
  const e1 = project(19, -8.5, 1, true);
  const e2 = project(19, 8.5, 1, true);
  painter.drawGlowDot(e1.x, e1.y, 1.1, '#e6ffff', 0.92 * brightness);
  painter.drawGlowDot(e2.x, e2.y, 1.1, '#e6ffff', 0.92 * brightness);
}

/**
 * True 3D volumetric holographic sea turtle (same 3D orthonormal projection & dome craft as Classic Ray):
 * - Teardrop carapace rim (z = 0) + high-domed central hexagonal scutes (z = +8..+11) + subtle plastron (z = -3.5)
 * - Sweeping seagull-wing front flippers with figure-8 3D rowing stroke + rudder rear flippers
 * - Sculpted 3D head with paired lateral eyes
 */
function renderNeonTurtle(painter, swimmer, world) {
  const phase = swimmer.clock * 0.72;
  const f = {
    x: Math.cos(swimmer.pitch) * Math.cos(swimmer.heading),
    y: Math.sin(swimmer.pitch),
    z: Math.cos(swimmer.pitch) * Math.sin(swimmer.heading),
  };
  const h = Math.hypot(f.x, f.z);
  const r0 = h >= 0.06 ? { x: f.z / h, y: 0, z: -f.x / h } : { x: 1, y: 0, z: 0 };
  const up0 = { x: f.y * r0.z, y: f.z * r0.x - f.x * r0.z, z: -f.y * r0.x };
  const roll = 0.52 - (swimmer.yawRate || 0) * 0.45;
  const co = Math.cos(roll), si = Math.sin(roll);
  const right = { x: r0.x * co + up0.x * si, y: r0.y * co + up0.y * si, z: r0.z * co + up0.z * si };
  const normal = { x: -r0.x * si + up0.x * co, y: -r0.y * si + up0.y * co, z: -r0.z * si + up0.z * co };

  const poseZ = (swimmer.z || -8) * 0.65 + (world?.cx || 0) * 5;
  const baseProj = 235 / (poseZ + 235);
  const poseX = (swimmer.x - 120) / (0.86 * baseProj);
  const poseY = (swimmer.y - 120) / (0.86 * baseProj);
  const bright = clamp(1 - (poseZ + 20) / 220, 0.66, 1.0);

  const project = (vx, vy, vz) => {
    const wx = poseX + f.x * vx + right.x * vy + normal.x * vz;
    const wy = poseY + f.y * vx + right.y * vy + normal.y * vz;
    const wz = poseZ + f.z * vx + right.z * vy + normal.z * vz;
    const p = 235 / Math.max(70, wz + 235);
    return { x: 120 + wx * p * 0.86, y: 120 + wy * p * 0.86 };
  };

  // Helper: teardrop carapace height dome (high in center-front, tapers to rim & tail)
  const domeZ = (x, y) => {
    const nx = (x - 1) / 21;
    const ny = y / 16;
    const r2 = nx * nx + ny * ny;
    return r2 >= 1 ? 0 : Math.sqrt(1 - r2) * 10.5;
  };

  // 1. Subtle lower plastron belly ring (z = -3.4) for undeniable 3D thickness!
  const belly = [];
  for (let i = 0; i <= 18; i++) {
    const a = (TAU * i) / 18;
    const bx = Math.cos(a) * 14.5 + 1;
    const by = Math.sin(a) * 10.5 * (1 - 0.14 * Math.max(0, -Math.cos(a)));
    belly.push(project(bx, by, -3.4));
  }
  painter.drawStroke(belly, { color: '#148f82', width: 0.85, alpha: 0.42 * bright, glow: 3, closed: true });

  // 2. Sculpted teardrop carapace outer rim (wider at shoulders, tapered toward tail)
  const rim = [];
  for (let i = 0; i <= 26; i++) {
    const a = (TAU * i) / 26;
    const ca = Math.cos(a), sa = Math.sin(a);
    const rx = ca > 0 ? 20.5 : 22.0;
    const ry = 16.5 * (1 + 0.14 * Math.max(0, ca) - 0.34 * Math.max(0, -ca));
    rim.push(project(ca * rx + 1, sa * ry, 0.4));
  }
  painter.drawStroke(rim, {
    color: '#22f0b4', color2: '#5cf2ff', width: 1.45, alpha: 0.94 * bright, glow: 8, fill: true, fillAlpha: 0.14 * bright, closed: true,
  });

  // 3. Raised 3D Hexagonal Central Scutes & Radiating Ribs on the high carapace dome!
  const scuteCenters = [[10, 0, 5.2, 4.4], [0.5, 0, 5.8, 5.2], [-9.5, 0, 5.0, 4.0]];
  for (const [cx, cy, rx, ry] of scuteCenters) {
    const hex = [];
    for (let i = 0; i <= 6; i++) {
      const a = (TAU * i) / 6;
      const px = cx + Math.cos(a) * rx;
      const py = cy + Math.sin(a) * ry;
      hex.push(project(px, py, domeZ(px, py) + 0.8));
    }
    painter.drawStroke(hex, { color: '#8cffea', color2: '#d8fff8', width: 1.0, alpha: 0.82 * bright, glow: 5, closed: true });
  }
  // Lateral curved dome ribs descending from central scutes down to outer rim
  for (const side of [-1, 1]) {
    const ribSpecs = [
      [[10, side * 4.4], [12.5, side * 10.5], [13.5, side * 15.2]],
      [[0.5, side * 5.2], [1.0, side * 11.2], [1.0, side * 16.3]],
      [[-9.5, side * 4.0], [-10.5, side * 9.5], [-12.0, side * 12.6]],
    ];
    for (const seg of ribSpecs) {
      const pts = seg.map(([x, y]) => project(x, y, domeZ(x, y) + 0.3));
      painter.drawStroke(pts, { color: '#38e8d8', width: 0.85, alpha: 0.58 * bright, glow: 4 });
    }
    // Mid-dome lateral ridge arc connecting the side scutes
    const sideArc = [];
    for (let i = 0; i <= 10; i++) {
      const u = i / 10;
      const x = 14 - u * 27;
      const y = side * (9.5 + 2.2 * Math.sin(u * Math.PI));
      sideArc.push(project(x, y, domeZ(x, y) + 0.3));
    }
    painter.drawStroke(sideArc, { color: '#45f0ff', width: 0.85, alpha: 0.54 * bright, glow: 4 });
  }

  // 4. Sweeping 3D Seagull-Wing Front Flippers (figure-8 underwater rowing stroke!)
  const strokeDown = Math.sin(phase);
  const strokeSweep = Math.cos(phase);
  for (const side of [-1, 1]) {
    const flapZ = -strokeDown * 11.5;
    const sweepX = strokeSweep * 6.5;
    const tipY = side * (34.0 - Math.abs(strokeDown) * 3.5);
    const fin = [
      project(14, side * 13, 0.2),
      project(17 + sweepX * 0.5, side * 23, flapZ * 0.45 + 1.5),
      project(11 + sweepX, tipY, flapZ),
      project(3 + sweepX * 0.7, side * 26, flapZ * 0.75 - 1.0),
      project(5, side * 15, -0.5),
    ];
    painter.drawStroke(fin, {
      color: '#2ef2c2', color2: '#9cfaff', width: 1.25, alpha: 0.9 * bright, glow: 7, fill: true, fillAlpha: 0.14 * bright, closed: true,
    });
    // Internal flipper leading-edge bone line
    painter.drawStroke([fin[0], fin[1], fin[2]], { color: '#d8fff8', width: 0.8, alpha: 0.65 * bright, glow: 4 });

    // Rear rudder flippers gently trailing & steering
    const rearSwing = Math.sin(phase - 1.4) * 2.5;
    const rear = [
      project(-17, side * 8, -0.4),
      project(-25, side * 13.5, rearSwing - 1.2),
      project(-29, side * 9.5, rearSwing - 1.8),
      project(-21, side * 4.5, -0.6),
    ];
    painter.drawStroke(rear, {
      color: '#22cfa8', color2: '#5ce6ff', width: 1.0, alpha: 0.76 * bright, glow: 5, fill: true, fillAlpha: 0.12 * bright, closed: true,
    });
  }

  // 5. Sculpted 3D Head & Neck slightly lifted with glowing lateral eyes
  const headBob = Math.sin(phase * 0.5) * 1.1;
  const head = [
    project(19, -4.2, 0.5),
    project(26, -5.0, 2.2 + headBob),
    project(32, -2.6, 2.4 + headBob),
    project(33.5, 0, 1.8 + headBob),
    project(32, 2.6, 2.4 + headBob),
    project(26, 5.0, 2.2 + headBob),
    project(19, 4.2, 0.5),
  ];
  painter.drawStroke(head, {
    color: '#4af5cc', color2: '#c8fff4', width: 1.2, alpha: 0.92 * bright, glow: 6, fill: true, fillAlpha: 0.18 * bright, closed: true,
  });
  // Short tail tip
  painter.drawStroke([project(-21, 0, -0.4), project(-26, 0, -1.2)], { color: '#32d8b8', width: 1.0, alpha: 0.7 * bright, glow: 3 });

  const eL = project(29, -3.8, 3.0 + headBob);
  const eR = project(29, 3.8, 3.0 + headBob);
  painter.drawGlowDot(eL.x, eL.y, 1.05, '#fff8e0', 0.94 * bright);
  painter.drawGlowDot(eR.x, eR.y, 1.05, '#fff8e0', 0.94 * bright);
}

/**
 * Renders a crisp neon preview thumbnail for any built-in or user-drawn species inside a catalog card.
 */
function renderSpeciesThumbnail(canvas, spec, NeonPainterClass) {
  const ctx = canvas.getContext('2d');
  const W = canvas.width;
  const H = canvas.height;
  ctx.fillStyle = '#03060a';
  ctx.fillRect(0, 0, W, H);

  const painter = new NeonPainterClass(ctx, 0.92);
  if (spec.shape === 'classic_ray') {
    ctx.save();
    ctx.translate(W * 0.5 - 120 * 0.62, H * 0.5 - 120 * 0.62);
    ctx.scale(0.62, 0.62);
    renderClassicRay(painter, { x: 126, y: 120, z: -10, heading: 0.25, pitch: 0.05, yawRate: 0, clock: 1.4 }, { cx: 0 });
    ctx.restore();
  } else if (spec.shape === 'turtle') {
    ctx.save();
    ctx.translate(W * 0.5 - 120 * 0.72, H * 0.5 - 120 * 0.72);
    ctx.scale(0.72, 0.72);
    renderNeonTurtle(painter, { x: 118, y: 120, z: -8, heading: 0.28, pitch: 0.08, yawRate: 0.1, clock: 1.1 }, { cx: 0 });
    ctx.restore();
  } else if (spec.layer === 1) {
    const mock = {
      spec, x: W * 0.5, y: H * 0.38, angle: 0, clock: 1.2,
      clocks: [0.4, 1.1, 2.0, 2.8, 3.6, 4.3, 1.5, 3.1],
    };
    renderNeonJelly(painter, mock, { cx: 0.1 });
  } else if (spec.layer === 2) {
    const mock = { spec, x: W * 0.46, y: H * 0.62, facing: 1, clock: 1.2 };
    renderNeonBenthic(painter, mock, 1.0);
  } else if (spec.vectors) {
    const s = Math.min(W / 230, H / 135) * 0.88;
    const cx = W * 0.52;
    const cy = H * 0.5;
    for (const layer of spec.vectors) {
      const pts = layer.points.map((p) => ({ x: cx + p.x * s, y: cy + p.y * s }));
      painter.drawStroke(pts, {
        ...layer.style,
        width: Math.max(0.9, (layer.style.width || 1.4) * 0.82),
        glow: 6,
      });
    }
  }
}


return {SPECIES_CATALOG, CURATED_PRESETS, renderNeonJelly, renderNeonBenthic, renderClassicRay, renderNeonTurtle, renderSpeciesThumbnail};
})();

__M['engine/bio-painter.js'] = (() => {
'use strict';
// Anti-blowout Neon + Anatomical Painter with A/B switch:
// Mode A: 'layered'   (Energy-budgeted lighten layers with role-based halo caps & dark eye backing)
// Mode B: 'offscreen' (Per-entity offscreen canvas compositing to prevent intra-entity blowout, then blit)
const { TAU, clamp } = __M['engine/neon-renderer.js'];

class BioPainter {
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
function renderPrismQuadCanvas(targetCtx, sourceCanvas) {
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

return {BioPainter, renderPrismQuadCanvas};
})();

__M['engine/bio-wake.js'] = (() => {
'use strict';
// Non-contact hydrodynamic wake module with A/B switch:
// Mode A: 'vortex' (Point / Rankine Vortex kernels, O(N*V))
// Mode B: 'grid'   (16x16 coarse Eulerian velocity grid with diffusion & decay, O(G))
const { clamp } = __M['engine/neon-renderer.js'];

const GRID_N = 16;
const CELL_SIZE = 240 / GRID_N; // 15px per cell
const MAX_VORTICES = 28;

class BioWakeField {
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

return {BioWakeField};
})();

__M['engine/bio-softbody.js'] = (() => {
'use strict';
// Soft-tissue secondary lag motion module with A/B switch:
// Mode A: 'analytic' (damped traveling phase-lag wave driven by anchor kinematics + wake sample)
// Mode B: 'verlet'   (distance-constrained Verlet spring chain with fluid drag + wake coupling)
const { clamp } = __M['engine/neon-renderer.js'];

class SoftChain {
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

return {SoftChain};
})();

__M['engine/bio-anatomy.js'] = (() => {
'use strict';
// Anatomical layered neon renderers for the 5 representative cross-layer archetypes:
// 1. Schooling small fish: neon_tetra, clownfish (side-profile 2.5D + independent organs)
// 2. Flowing long-fin fish: betta_neon (silk multi-ribbed veil fins driven by SoftChain A/B)
// 3. Large predator: neon_shark (24-node horizontal X-Z spine + gill slits + sweeping pectorals)
// 4. Upper pelagic jelly: sakura_jelly, moon_jelly (double bell + gonad crown + SoftChain tentacles)
// 5. Benthic shrimp & crab: sakura_shrimp, fiddler_crab (articulated limbs + SoftChain antennae + threat claw)
//
// Visual ratio: 70% crisp cyber-neon structural lines + 30% translucent anatomical gradient & micro-motion.
// ESP32 compatibility: normalized control geometry & compact state scalars (gillOpen, pecPhase, cStartBend, gaze).
const { TAU, clamp, smoothstep } = __M['engine/neon-renderer.js'];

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

function makeSideProjector(entity) {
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
function renderAnatomicalSmallFish(painter, entity) {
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
function renderAnatomicalBetta(painter, entity) {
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
function renderAnatomicalShark(painter, entity) {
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
function renderAnatomicalJelly(painter, entity) {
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
function renderAnatomicalBenthic(painter, entity) {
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

return {makeSideProjector, renderAnatomicalSmallFish, renderAnatomicalBetta, renderAnatomicalShark, renderAnatomicalJelly, renderAnatomicalBenthic};
})();

__M['engine/bio-anatomy-catalog.js'] = (() => {
'use strict';
// Full-Catalog Anatomical Neon Renderers (covers all 25 built-in species + custom vector fish)
// Builds on the verified 5-archetype architecture in bio-anatomy.js:
// - 70% crisp cyber-neon structural lines + 30% anatomical gradient & micro-motion
// - Breathing operculum/gill slits, independent pectoral/dorsal fins, SoftChain silk/barbels, gaze-tracked eye
const { TAU, clamp } = __M['engine/neon-renderer.js'];
const { renderClassicRay, renderNeonTurtle } = __M['engine/species-catalog.js'];
const { BioPainter } = __M['engine/bio-painter.js'];
const {
  makeSideProjector,
  renderAnatomicalSmallFish,
  renderAnatomicalBetta,
  renderAnatomicalShark,
  renderAnatomicalJelly,
  renderAnatomicalBenthic,
} = __M['engine/bio-anatomy.js'];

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
function renderAnatomicalReefSideFish(painter, entity) {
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
function renderAnatomicalLongSpineFish(painter, entity) {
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
function renderAnatomicalFlatWing3D(painter, entity, world) {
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
function renderAnatomicalCustomVector(painter, entity) {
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
function renderAnatomicalEntity(painter, entity, world) {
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
function renderCatalogThumbnail(canvas, spec, fallbackFn, NeonPainterClass) {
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

return {renderAnatomicalReefSideFish, renderAnatomicalLongSpineFish, renderAnatomicalFlatWing3D, renderAnatomicalCustomVector, renderAnatomicalEntity, renderCatalogThumbnail};
})();

__M['engine/bio-behavior.js'] = (() => {
'use strict';
// Continuous-State Steering / Utility + Cross-Layer Ecological Arbitrator
// Covers 5 representative archetypes across Layer 0 / 1 / 2 (14 mixed creatures default):
// - Schooling small fish: 5x neon_tetra + 2x clownfish
// - Flowing long-fin fish: 2x betta_neon
// - Large pelagic predator: 1x neon_shark
// - Upper pelagic jellyfish: 1x sakura_jelly + 1x moon_jelly
// - Benthic shrimp & crab: 1x sakura_shrimp + 1x fiddler_crab
const { TAU, clamp, approach, wrapAngle } = __M['engine/neon-renderer.js'];
const { SPECIES_CATALOG } = __M['engine/species-catalog.js'];
const { SoftChain } = __M['engine/bio-softbody.js'];
const { makeSideProjector } = __M['engine/bio-anatomy.js'];

const LAB_ROSTER_IDS = [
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

class BioAgent {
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

class BioEcosystem {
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

return {LAB_ROSTER_IDS, BioAgent, BioEcosystem};
})();

__M['engine/reef-decor.js'] = (() => {
'use strict';
// 9 curated gallery-grade 3-layer depth luminous seabed, aquatic plant & coral decor themes
// Architecture: OffscreenCanvas static terrain cache + 20Hz caustics/god-rays cache + 60Hz dynamic mid/front layers.
// Aesthetic: Restrained & translucent (midground alpha 0.42~0.65, soft god rays & light caustics so fish remain the star).
const { NeonPainter, TAU } = __M['engine/neon-renderer.js'];

const DECOR_THEMES = [
  { id: 'lush_grass',     name: '幽青丝带水草' },
  { id: 'staghorn_coral', name: '海扇荧光珊瑚' },
  { id: 'sakura_anemone', name: '幻樱海葵秘境' },
  { id: 'bamboo_kelp',    name: '翠影竹韵海藻' },
  { id: 'crystal_cave',   name: '冰晶蓝洞圣殿' },
  { id: 'golden_reef',    name: '鎏金日落珊瑚' },
  { id: 'biolum_garden',  name: '极光荧光菇林' },
  { id: 'abyss_rocks',    name: '丁达尔深海岩' },
  { id: 'pure_holo',      name: '纯黑极简全息' },
];

const W = 240;
const H = 240;

const SILK_KELP = [
  { x: 14, h: 76, w: 2.0, ph: 0.3, f: 0.72, back: true },
  { x: 24, h: 98, w: 2.4, ph: 1.5, f: 0.62, back: false },
  { x: 36, h: 66, w: 1.8, ph: 3.1, f: 0.80, back: false },
  { x: 50, h: 48, w: 1.5, ph: 2.2, f: 0.88, back: true },
  { x: 74, h: 36, w: 1.4, ph: 4.5, f: 0.84, back: true },
  { x: 112, h: 32, w: 1.4, ph: 1.9, f: 0.78, back: true },
  { x: 138, h: 38, w: 1.5, ph: 0.7, f: 0.74, back: true },
  { x: 184, h: 46, w: 1.6, ph: 2.8, f: 0.86, back: true },
  { x: 198, h: 74, w: 2.1, ph: 4.9, f: 0.68, back: false },
  { x: 212, h: 92, w: 2.4, ph: 3.2, f: 0.60, back: false },
  { x: 226, h: 62, w: 1.9, ph: 1.4, f: 0.76, back: true },
];

// Theme lighting & caustics presets (restrained & translucent)
const THEME_LIGHT = {
  lush_grass:     { ray: '#26d6ff', rayStr: 0.058, center: false, mist: 'rgba(14, 92, 108, 0.28)', caustic: '#6cf6ff', wave1: '#2fd8ff', wave2: '#a8fff6', yBed: 204 },
  staghorn_coral: { ray: '#7a94ff', rayStr: 0.052, center: false, mist: 'rgba(42, 30, 96, 0.28)',  caustic: '#90d8ff', wave1: '#5ec8ff', wave2: '#ffd4f0', yBed: 206 },
  sakura_anemone: { ray: '#ff8ad8', rayStr: 0.048, center: false, mist: 'rgba(78, 26, 82, 0.26)',  caustic: '#ffb8eb', wave1: '#ff7ec8', wave2: '#ffe6f7', yBed: 208 },
  bamboo_kelp:    { ray: '#52f0c8', rayStr: 0.056, center: false, mist: 'rgba(14, 82, 70, 0.26)',  caustic: '#7affdf', wave1: '#42e8be', wave2: '#c8fff0', yBed: 206 },
  crystal_cave:   { ray: '#4ce8ff', rayStr: 0.088, center: true,  mist: 'rgba(16, 62, 120, 0.30)', caustic: '#8ef5ff', wave1: '#4ce8ff', wave2: '#e2fbff', yBed: 208 },
  golden_reef:    { ray: '#ffbe6b', rayStr: 0.072, center: false, mist: 'rgba(108, 56, 22, 0.26)', caustic: '#ffd98a', wave1: '#ffb35c', wave2: '#fff0c2', yBed: 206 },
  biolum_garden:  { ray: '#845ef7', rayStr: 0.056, center: false, mist: 'rgba(38, 22, 92, 0.30)',  caustic: '#78f5ff', wave1: '#62e0ff', wave2: '#d8b4ff', yBed: 208 },
  abyss_rocks:    { ray: '#3ee8ff', rayStr: 0.082, center: true,  mist: 'rgba(10, 48, 82, 0.30)',  caustic: '#6ae8ff', wave1: '#3ad4ff', wave2: '#b8f4ff', yBed: 204 },
};

// OffscreenCanvas cache with automatic fallback to regular <canvas>
function createSurface() {
  if (typeof OffscreenCanvas !== 'undefined') {
    return new OffscreenCanvas(W, H);
  }
  const c = document.createElement('canvas');
  c.width = W;
  c.height = H;
  return c;
}

let staticCache = null;
let staticCacheKey = '';
let lightCache = null;
let lastLightTime = -1;
let lastLightKey = '';

function drawSeabedMist(ctx, colorHex) {
  ctx.save();
  ctx.globalCompositeOperation = 'lighten';
  const g = ctx.createLinearGradient(0, 166, 0, H);
  g.addColorStop(0, 'rgba(0,0,0,0)');
  g.addColorStop(1, colorHex);
  ctx.globalAlpha = 0.72;
  ctx.fillStyle = g;
  ctx.fillRect(0, 166, W, H - 166);
  ctx.restore();
}

function drawRidge(painter, pts, c1, c2, alpha = 0.30, fillAlpha = 0.16, width = 0.85) {
  painter.drawStroke(pts, {
    color: c1, color2: c2, width, alpha, glow: 4, fill: true, fillAlpha, closed: true,
  });
}

function drawDriftwood(painter, c1, c2, alpha = 0.48) {
  const trunk = [
    { x: 18, y: 236 }, { x: 46, y: 218 }, { x: 78, y: 206 }, { x: 108, y: 196 }, { x: 126, y: 184 },
  ];
  const branchA = [{ x: 64, y: 212 }, { x: 84, y: 192 }, { x: 96, y: 174 }];
  const branchB = [{ x: 88, y: 202 }, { x: 112, y: 206 }, { x: 138, y: 216 }];
  painter.drawStroke(trunk, { color: c1, color2: c2, width: 2.2, alpha, glow: 4 });
  painter.drawStroke(branchA, { color: c1, color2: c2, width: 1.3, alpha: alpha * 0.85, glow: 3 });
  painter.drawStroke(branchB, { color: c1, color2: c2, width: 1.1, alpha: alpha * 0.78, glow: 3 });
}

function drawStaghorn(painter, bx, by, scale, c1, c2, alpha = 0.50) {
  const s = scale;
  const branches = [
    [{ x: bx, y: by }, { x: bx - 4 * s, y: by - 16 * s }, { x: bx - 14 * s, y: by - 30 * s }],
    [{ x: bx - 4 * s, y: by - 16 * s }, { x: bx - 2 * s, y: by - 32 * s }, { x: bx - 6 * s, y: by - 42 * s }],
    [{ x: bx, y: by }, { x: bx + 6 * s, y: by - 18 * s }, { x: bx + 16 * s, y: by - 32 * s }],
    [{ x: bx + 6 * s, y: by - 18 * s }, { x: bx + 8 * s, y: by - 34 * s }, { x: bx + 12 * s, y: by - 40 * s }],
  ];
  for (const pts of branches) {
    painter.drawStroke(pts, { color: c1, color2: c2, width: 1.35, alpha, glow: 4 });
  }
}

function drawTableCoral(painter, cx, cy, rx, ry, color1, color2, alpha = 0.52) {
  painter.drawStroke([{ x: cx, y: cy + 16 }, { x: cx, y: cy + 2 }], { color: color1, width: 1.6, alpha: alpha * 0.9, glow: 4 });
  for (let tier = 0; tier < 2; tier++) {
    const tr = rx * (1 - tier * 0.30);
    const ty = cy - tier * 6;
    const disc = [];
    for (let i = 0; i <= 20; i++) {
      const a = (TAU * i) / 20;
      disc.push({ x: cx + Math.cos(a) * tr, y: ty + Math.sin(a) * (ry * (1 - tier * 0.18)) });
    }
    painter.drawStroke(disc, {
      color: color1, color2, width: 0.9, alpha: alpha - tier * 0.08, glow: 4, fill: true, fillAlpha: 0.18, closed: true,
    });
  }
}

function drawCrystal(painter, bx, by, w, h, tilt, c1, c2, alpha = 0.52) {
  const tx = bx + tilt, ty = by - h;
  const poly = [
    { x: bx - w * 0.5, y: by },
    { x: bx - w * 0.42 + tilt * 0.65, y: by - h * 0.72 },
    { x: tx, y: ty },
    { x: bx + w * 0.42 + tilt * 0.65, y: by - h * 0.72 },
    { x: bx + w * 0.5, y: by },
  ];
  painter.drawStroke(poly, { color: c1, color2: c2, width: 0.92, alpha, glow: 5, fill: true, fillAlpha: 0.20, closed: true });
  painter.drawStroke([{ x: bx, y: by }, { x: tx, y: ty }], { color: c2, width: 0.6, alpha: alpha * 0.78, glow: 3 });
}

function drawShell(painter, cx, cy, r, c1, c2, alpha = 0.46) {
  const fan = [{ x: cx, y: cy + r * 0.35 }];
  for (let i = 0; i <= 8; i++) {
    const a = Math.PI + (Math.PI * i) / 8;
    fan.push({ x: cx + Math.cos(a) * r, y: cy + Math.sin(a) * r * 0.75 });
  }
  painter.drawStroke(fan, { color: c1, color2: c2, width: 0.8, alpha, glow: 3, fill: true, fillAlpha: 0.16, closed: true });
}

function drawTaihuRock(painter, cx, cy, w, h, c1, c2, alpha = 0.48) {
  const poly = [
    { x: cx - w * 0.45, y: cy },
    { x: cx - w * 0.52, y: cy - h * 0.42 },
    { x: cx - w * 0.22, y: cy - h * 0.92 },
    { x: cx + w * 0.18, y: cy - h },
    { x: cx + w * 0.48, y: cy - h * 0.55 },
    { x: cx + w * 0.40, y: cy },
  ];
  painter.drawStroke(poly, { color: c1, color2: c2, width: 0.9, alpha, glow: 4, fill: true, fillAlpha: 0.18, closed: true });
  // Zen aperture hole
  const hole = [];
  for (let i = 0; i <= 10; i++) {
    const a = (TAU * i) / 10;
    hole.push({ x: cx + Math.cos(a) * (w * 0.13), y: cy - h * 0.48 + Math.sin(a) * (h * 0.14) });
  }
  painter.drawStroke(hole, { color: c2, width: 0.65, alpha: alpha * 0.65, glow: 2, closed: true });
}

function buildStaticLayer(decorId) {
  if (!staticCache) staticCache = createSurface();
  const ctx = staticCache.getContext('2d');
  ctx.globalCompositeOperation = 'source-over';
  ctx.fillStyle = '#000000';
  ctx.fillRect(0, 0, W, H);

  if (decorId === 'pure_holo') return;

  const light = THEME_LIGHT[decorId] || THEME_LIGHT.lush_grass;
  drawSeabedMist(ctx, light.mist);
  const painter = new NeonPainter(ctx, 1.0);

  if (decorId === 'lush_grass') {
    // Far mountain silhouette + moss rock slope + driftwood
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 184 }, { x: 46, y: 168 }, { x: 102, y: 182 },
      { x: 160, y: 164 }, { x: 212, y: 178 }, { x: 240, y: 170 }, { x: 240, y: 240 },
    ], '#093844', '#1e8a8d', 0.28, 0.16);
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 210 }, { x: 58, y: 198 }, { x: 122, y: 212 },
      { x: 184, y: 202 }, { x: 240, y: 214 }, { x: 240, y: 240 },
    ], '#0f5c63', '#42d4c8', 0.48, 0.18);
    drawDriftwood(painter, '#1a7570', '#5cf2d8', 0.46);
  } else if (decorId === 'staghorn_coral') {
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 186 }, { x: 54, y: 172 }, { x: 118, y: 184 },
      { x: 182, y: 168 }, { x: 240, y: 182 }, { x: 240, y: 240 },
    ], '#221b54', '#5c6bff', 0.28, 0.16);
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 214 }, { x: 48, y: 204 }, { x: 114, y: 212 },
      { x: 176, y: 202 }, { x: 240, y: 212 }, { x: 240, y: 240 },
    ], '#3b2b7a', '#8c7bff', 0.46, 0.18);
    drawStaghorn(painter, 68, 212, 0.85, '#ff5c93', '#ffd2b8', 0.48);
    drawStaghorn(painter, 174, 210, 0.78, '#7c6bff', '#8ef5ff', 0.46);
    drawTableCoral(painter, 120, 208, 27, 6, '#38c8ff', '#b2fff5', 0.54);
  } else if (decorId === 'sakura_anemone') {
    // Pink-violet reef arch + layered seabed + shells
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 176 }, { x: 34, y: 158 }, { x: 74, y: 178 },
      { x: 120, y: 188 }, { x: 166, y: 176 }, { x: 206, y: 156 }, { x: 240, y: 174 }, { x: 240, y: 240 },
    ], '#40184a', '#a65cd6', 0.28, 0.16);
    // Subtle arch outline
    const arch = [];
    for (let i = 0; i <= 18; i++) {
      const a = Math.PI + (Math.PI * i) / 18;
      arch.push({ x: 120 + Math.cos(a) * 68, y: 222 + Math.sin(a) * 44 });
    }
    painter.drawStroke(arch, { color: '#9c4ec2', color2: '#ff9ce6', width: 1.4, alpha: 0.36, glow: 5 });
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 214 }, { x: 64, y: 206 }, { x: 124, y: 214 },
      { x: 186, y: 206 }, { x: 240, y: 216 }, { x: 240, y: 240 },
    ], '#622668', '#ff8ad8', 0.46, 0.18);
    drawShell(painter, 126, 226, 8, '#ff9cd6', '#fff0fa', 0.48);
  } else if (decorId === 'bamboo_kelp') {
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 188 }, { x: 60, y: 174 }, { x: 120, y: 186 },
      { x: 180, y: 172 }, { x: 240, y: 184 }, { x: 240, y: 240 },
    ], '#0b423a', '#26a890', 0.28, 0.15);
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 214 }, { x: 70, y: 206 }, { x: 148, y: 212 },
      { x: 210, y: 204 }, { x: 240, y: 214 }, { x: 240, y: 240 },
    ], '#106256', '#52e8c8', 0.46, 0.18);
    drawTaihuRock(painter, 96, 224, 34, 34, '#147a6c', '#82ffe2', 0.48);
    drawTaihuRock(painter, 146, 226, 24, 22, '#147a6c', '#6ef5d6', 0.42);
  } else if (decorId === 'crystal_cave') {
    // Side cave walls framing a central blue-hole sanctuary
    drawRidge(painter, [
      { x: 0, y: 0 }, { x: 28, y: 0 }, { x: 16, y: 68 }, { x: 26, y: 142 },
      { x: 52, y: 204 }, { x: 82, y: 240 }, { x: 0, y: 240 },
    ], '#0c305e', '#2c82c9', 0.34, 0.18);
    drawRidge(painter, [
      { x: 240, y: 0 }, { x: 212, y: 0 }, { x: 224, y: 74 }, { x: 214, y: 146 },
      { x: 188, y: 204 }, { x: 158, y: 240 }, { x: 240, y: 240 },
    ], '#0c305e', '#2c82c9', 0.34, 0.18);
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 64, y: 214 }, { x: 120, y: 222 }, { x: 176, y: 214 }, { x: 240, y: 240 },
    ], '#134c88', '#52d6ff', 0.46, 0.18);
    drawCrystal(painter, 24, 236, 16, 58, 7, '#1c7ed6', '#9cf4ff', 0.56);
    drawCrystal(painter, 42, 236, 12, 38, 12, '#3b5bdb', '#74e8ff', 0.48);
    drawCrystal(painter, 58, 236, 9, 24, 9, '#22b8cf', '#d0f8ff', 0.44);
    drawCrystal(painter, 216, 236, 17, 62, -7, '#1c7ed6', '#9cf4ff', 0.56);
    drawCrystal(painter, 198, 236, 12, 40, -12, '#5c7cfa', '#8ef2ff', 0.48);
    drawCrystal(painter, 182, 236, 9, 25, -8, '#22b8cf', '#d0f8ff', 0.44);
  } else if (decorId === 'golden_reef') {
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 186 }, { x: 56, y: 174 }, { x: 122, y: 186 },
      { x: 184, y: 172 }, { x: 240, y: 184 }, { x: 240, y: 240 },
    ], '#5c2d12', '#c97834', 0.28, 0.16);
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 212 }, { x: 64, y: 202 }, { x: 126, y: 212 },
      { x: 188, y: 202 }, { x: 240, y: 212 }, { x: 240, y: 240 },
    ], '#85461b', '#f2a654', 0.48, 0.18);
    drawDriftwood(painter, '#9c5222', '#ffcf7a', 0.44);
    drawTableCoral(painter, 124, 210, 28, 6, '#f2994a', '#fff0b8', 0.54);
  } else if (decorId === 'biolum_garden') {
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 188 }, { x: 52, y: 174 }, { x: 116, y: 186 },
      { x: 178, y: 172 }, { x: 240, y: 186 }, { x: 240, y: 240 },
    ], '#201552', '#6445b8', 0.28, 0.16);
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 214 }, { x: 60, y: 204 }, { x: 120, y: 212 },
      { x: 184, y: 204 }, { x: 240, y: 214 }, { x: 240, y: 240 },
    ], '#283270', '#48d6c2', 0.46, 0.18);
    // Faint mycelium veins across moss bed
    painter.drawStroke([{ x: 28, y: 230 }, { x: 62, y: 222 }, { x: 116, y: 228 }, { x: 180, y: 222 }, { x: 210, y: 230 }], {
      color: '#3bc9db', color2: '#da77f2', width: 0.75, alpha: 0.36, glow: 3,
    });
  } else if (decorId === 'abyss_rocks') {
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 0, y: 196 }, { x: 42, y: 178 }, { x: 96, y: 200 },
      { x: 152, y: 186 }, { x: 204, y: 174 }, { x: 240, y: 190 }, { x: 240, y: 240 },
    ], '#103f63', '#35a6c9', 0.32, 0.16);
    // Sunken ruin broken pillars
    drawRidge(painter, [
      { x: 42, y: 228 }, { x: 44, y: 172 }, { x: 56, y: 166 }, { x: 58, y: 228 },
    ], '#16557d', '#5fd8ff', 0.46, 0.16);
    drawRidge(painter, [
      { x: 182, y: 228 }, { x: 184, y: 182 }, { x: 196, y: 178 }, { x: 198, y: 228 },
    ], '#16557d', '#5fd8ff', 0.42, 0.15);
    drawRidge(painter, [
      { x: 0, y: 240 }, { x: 26, y: 214 }, { x: 74, y: 220 },
      { x: 130, y: 210 }, { x: 188, y: 218 }, { x: 240, y: 208 }, { x: 240, y: 240 },
    ], '#19668f', '#68e8ff', 0.50, 0.18);
  }
}

// 20Hz cached god rays + subtle seabed caustics
function updateLightLayer(decorId, time) {
  if (!lightCache) lightCache = createSurface();
  const ctx = lightCache.getContext('2d');
  ctx.clearRect(0, 0, W, H);
  const cfg = THEME_LIGHT[decorId];
  if (!cfg) return;

  ctx.save();
  ctx.globalCompositeOperation = 'lighten';

  // Soft Tyndall god rays
  const rays = cfg.center
    ? [{ x: 96, w: 34, tilt: -14, ph: 0.3 }, { x: 120, w: 48, tilt: 0, ph: 1.5 }, { x: 144, w: 34, tilt: 14, ph: 2.8 }]
    : [{ x: 52, w: 36, tilt: 28, ph: 0.4 }, { x: 122, w: 46, tilt: 34, ph: 1.9 }, { x: 186, w: 32, tilt: 24, ph: 3.5 }];
  for (const r of rays) {
    const drift = Math.sin(time * 0.45 + r.ph) * 7;
    const pulse = cfg.rayStr * (0.74 + 0.26 * Math.sin(time * 0.72 + r.ph));
    const grad = ctx.createLinearGradient(r.x + drift, 0, r.x + drift + r.tilt, 218);
    grad.addColorStop(0, cfg.ray);
    grad.addColorStop(1, 'rgba(0,0,0,0)');
    ctx.globalAlpha = pulse;
    ctx.fillStyle = grad;
    ctx.beginPath();
    ctx.moveTo(r.x - r.w * 0.36 + drift, 0);
    ctx.lineTo(r.x + r.w * 0.36 + drift, 0);
    ctx.lineTo(r.x + r.w * 0.82 + drift + r.tilt, 222);
    ctx.lineTo(r.x - r.w * 0.22 + drift + r.tilt, 222);
    ctx.closePath();
    ctx.fill();
  }

  // Light dynamic seabed caustics (restrained alpha 0.08~0.16)
  ctx.strokeStyle = cfg.caustic;
  ctx.lineWidth = 0.75;
  for (let i = 0; i < 12; i++) {
    const cx = 18 + ((i * 19 + Math.sin(time * 1.1 + i * 0.9) * 7 + W) % (W - 36));
    const cy = cfg.yBed + (i % 3) * 9 + Math.cos(time * 1.4 + i) * 1.8;
    const rx = 9 + Math.sin(time * 1.7 + i * 1.3) * 3.5;
    const ry = 2.0 + Math.cos(time * 1.5 + i) * 0.6;
    ctx.globalAlpha = 0.08 + 0.07 * (0.5 + 0.5 * Math.sin(time * 2.1 + i * 1.2));
    ctx.beginPath();
    ctx.ellipse(cx, cy, Math.max(2, rx), Math.max(0.8, ry), 0, 0, TAU);
    ctx.stroke();
  }
  ctx.restore();
}

function drawSurfaceRipple(painter, time, c1, c2) {
  const pts = [];
  for (let x = 0; x <= W; x += 12) {
    const y = 13 + Math.sin(time * 1.8 + x * 0.055) * 1.8 + Math.cos(time * 1.15 - x * 0.085) * 0.9;
    pts.push({ x, y });
  }
  painter.drawStroke(pts, { color: c1, color2: c2, width: 0.75, alpha: 0.36, glow: 3 });
}

function drawSilkBlade(painter, b, time, cx, rootColor, tipColor, alphaBoost = 1.0) {
  const rootY = 234;
  const steps = 14;
  const center = [], left = [], right = [];
  for (let k = 0; k <= steps; k++) {
    const u = k / steps;
    const w1 = Math.sin(time * b.f * 1.35 - u * 2.5 + b.ph);
    const w2 = Math.sin(time * b.f * 2.15 - u * 4.3 + b.ph * 1.4);
    const sway = (b.back ? 7.0 : 11.0) * u * u * (0.74 * w1 + 0.26 * w2) + cx * u * u * 10;
    center.push({ x: b.x + sway, y: rootY - b.h * u });
  }
  for (let k = 0; k <= steps; k++) {
    const u = k / steps;
    const a = center[Math.max(0, k - 1)], c = center[Math.min(steps, k + 1)];
    const dx = c.x - a.x, dy = c.y - a.y;
    const len = Math.max(0.001, Math.hypot(dx, dy));
    const width = Math.sin(Math.pow(u, 0.7) * Math.PI) * b.w;
    left.push({ x: center[k].x - (dy / len) * width, y: center[k].y + (dx / len) * width });
    right.push({ x: center[k].x + (dy / len) * width, y: center[k].y - (dx / len) * width });
  }
  painter.drawStroke([...left, ...right.reverse()], {
    color: rootColor,
    color2: tipColor,
    width: b.back ? 0.65 : 0.85,
    alpha: (b.back ? 0.24 : 0.48) * alphaBoost,
    glow: 3,
    fill: true,
    fillAlpha: b.back ? 0.09 : 0.16,
    closed: true,
  });
}

function drawZenStem(painter, x, h, time, cx, ph, c1, c2, back) {
  const rootY = 234;
  const pts = [];
  const steps = 12;
  for (let k = 0; k <= steps; k++) {
    const u = k / steps;
    const sway = (Math.sin(time * 1.05 - u * 2.1 + ph) * 8.0 + cx * 8) * u * u;
    pts.push({ x: x + sway, y: rootY - h * u });
  }
  const alpha = back ? 0.24 : 0.48;
  painter.drawStroke(pts, { color: c1, color2: c2, width: back ? 0.7 : 0.9, alpha, glow: 3 });
  for (let k = 4; k <= steps - 1; k += 2) {
    const p = pts[k];
    const side = (k % 4 === 0) ? 1 : -1;
    const flutter = Math.sin(time * 2.1 + ph + k) * 2.0;
    const leaf = [
      p,
      { x: p.x + side * 7, y: p.y - 4 + flutter * 0.5 },
      { x: p.x + side * 14, y: p.y - 7 + flutter },
      { x: p.x + side * 6, y: p.y - 1 + flutter * 0.4 },
    ];
    painter.drawStroke(leaf, {
      color: c2, width: 0.68, alpha: alpha * 0.92, glow: 3, fill: true, fillAlpha: alpha * 0.34, closed: true,
    });
  }
}

function drawSeaFan(painter, cx, cy, size, color1, color2, time, seed) {
  const sway = Math.sin(time * 0.9 + seed) * 3.8;
  for (let i = -3; i <= 3; i++) {
    const spread = i * 0.24;
    const pts = [];
    for (let k = 0; k <= 10; k++) {
      const u = k / 10;
      const a = -Math.PI / 2 + spread * (0.5 + u * 0.8);
      const r = u * size * (1 - Math.abs(i) * 0.07);
      const wave = Math.sin(u * Math.PI) * sway * u;
      pts.push({ x: cx + Math.cos(a) * r + wave, y: cy + Math.sin(a) * r });
    }
    painter.drawStroke(pts, {
      color: color1, color2, width: 0.82 - Math.abs(i) * 0.05, alpha: 0.48, glow: 4,
    });
  }
  for (const frac of [0.45, 0.72, 0.94]) {
    const arc = [];
    for (let j = 0; j <= 14; j++) {
      const u = (j / 14) * 2 - 1;
      const a = -Math.PI / 2 + u * 0.88;
      const r = size * frac * (1 - u * u * 0.16);
      arc.push({ x: cx + Math.cos(a) * r + sway * frac, y: cy + Math.sin(a) * r });
    }
    painter.drawStroke(arc, { color: color2, width: 0.58, alpha: 0.32, glow: 3 });
  }
}

function drawSilkAnemone(painter, cx, cy, count, len, color1, color2, time, seed) {
  for (let i = 0; i < count; i++) {
    const u = count > 1 ? (i / (count - 1)) * 2 - 1 : 0;
    const pts = [];
    for (let k = 0; k <= 10; k++) {
      const t = k / 10;
      const a = -Math.PI / 2 + u * 0.95 * (0.65 + 0.35 * t);
      const wave = Math.sin(time * 1.75 - t * 2.7 + i * 0.8 + seed) * (t * t * 6.5);
      const r = t * len * (0.78 + 0.25 * Math.cos(u * 1.5));
      pts.push({ x: cx + u * 6 + Math.cos(a) * r + wave, y: cy + Math.sin(a) * r });
    }
    painter.drawStroke(pts, { color: color1, color2, width: 0.86, alpha: 0.46, glow: 4 });
    const tip = pts[pts.length - 1];
    painter.drawGlowDot(tip.x, tip.y, 0.76, color2, 0.48);
  }
}

function drawGlowMushroom(painter, cx, cy, stemH, capW, c1, c2, time, ph) {
  const sway = Math.sin(time * 1.1 + ph) * 2.5;
  const topX = cx + sway, topY = cy - stemH;
  painter.drawStroke([{ x: cx, y: cy }, { x: cx + sway * 0.4, y: cy - stemH * 0.5 }, { x: topX, y: topY }], {
    color: c1, width: 1.05, alpha: 0.44, glow: 4,
  });
  const pulse = 0.86 + 0.14 * Math.sin(time * 2.2 + ph);
  const cap = [];
  for (let i = 0; i <= 14; i++) {
    const a = Math.PI + (Math.PI * i) / 14;
    cap.push({ x: topX + Math.cos(a) * capW * pulse, y: topY + Math.sin(a) * (capW * 0.55) });
  }
  painter.drawStroke(cap, {
    color: c1, color2: c2, width: 0.92, alpha: 0.54 * pulse, glow: 5, fill: true, fillAlpha: 0.20 * pulse, closed: true,
  });
  painter.drawGlowDot(topX, topY - capW * 0.22, 0.9 * pulse, c2, 0.48 * pulse);
}

function drawFloatingSpores(painter, count, time, c1, c2, yMin = 56, yMax = 216) {
  for (let i = 0; i < count; i++) {
    const px = 16 + ((i * 23 + Math.sin(time * 0.45 + i * 1.3) * 16 + W) % (W - 32));
    const py = yMax - ((time * (4.5 + (i % 3) * 1.8) + i * 29) % (yMax - yMin));
    const a = 0.24 + 0.26 * Math.sin(time * 2.2 + i);
    painter.drawGlowDot(px, py, 0.65, i % 2 ? c1 : c2, a);
  }
}

function drawHydroVentBubbles(painter, x, time, seed) {
  for (let i = 0; i < 5; i++) {
    const u = ((time * 0.34 + i * 0.2 + seed) % 1);
    const bx = x + Math.sin(time * 3.0 + i * 1.7 + seed) * (2.5 + u * 5);
    const by = 224 - u * 120;
    const a = (1 - u) * 0.45;
    painter.drawGlowDot(bx, by, 0.75 + u * 0.4, '#8ef5ff', a);
  }
}

/**
 * Layer 1 + Layer 2 (Back & Midground): drawn BEFORE swimmers.
 */
function renderReefDecorBack(painter, decorId, time, world) {
  const ctx = painter.ctx;
  if (decorId === 'pure_holo') {
    ctx.fillStyle = '#000000';
    ctx.fillRect(0, 0, W, H);
    return;
  }

  // 1. Blit cached static terrain & hardscape
  if (staticCacheKey !== decorId || !staticCache) {
    buildStaticLayer(decorId);
    staticCacheKey = decorId;
  }
  ctx.save();
  ctx.globalCompositeOperation = 'source-over';
  ctx.drawImage(staticCache, 0, 0);

  // 2. Blit 20Hz cached god rays & seabed caustics
  if (lastLightKey !== decorId || Math.abs(time - lastLightTime) >= 0.05 || !lightCache) {
    updateLightLayer(decorId, time);
    lastLightTime = time;
    lastLightKey = decorId;
  }
  ctx.globalCompositeOperation = 'lighten';
  ctx.drawImage(lightCache, 0, 0);
  ctx.restore();

  // 3. 60Hz dynamic surface wave + midground swaying soft elements
  const light = THEME_LIGHT[decorId] || THEME_LIGHT.lush_grass;
  drawSurfaceRipple(painter, time, light.wave1, light.wave2);

  if (decorId === 'lush_grass') {
    for (const b of SILK_KELP) drawSilkBlade(painter, b, time, world.cx, '#0d7a78', '#52f0df');
    drawFloatingSpores(painter, 8, time, '#78f5ff', '#9cffd8', 84, 218);
  } else if (decorId === 'staghorn_coral') {
    drawSeaFan(painter, 36, 226, 46, '#ff5c93', '#ffc299', time, 0.4);
    drawSeaFan(painter, 202, 226, 42, '#9d6bff', '#70f2ff', time, 2.3);
    drawSilkAnemone(painter, 82, 228, 7, 22, '#ff8e72', '#ffe5a8', time, 1.4);
    drawSilkAnemone(painter, 158, 228, 7, 20, '#36d6d6', '#b8fff5', time, 3.1);
    drawFloatingSpores(painter, 8, time, '#90e8ff', '#ffc8ea', 82, 218);
  } else if (decorId === 'sakura_anemone') {
    drawSilkAnemone(painter, 38, 228, 10, 38, '#ff5eb8', '#ffd6f5', time, 0.2);
    drawSilkAnemone(painter, 96, 230, 8, 25, '#a66bff', '#d9f4ff', time, 1.8);
    drawSilkAnemone(painter, 156, 230, 8, 26, '#ff78a8', '#ffe4c4', time, 3.3);
    drawSilkAnemone(painter, 204, 228, 10, 36, '#d66bff', '#9cf5ff', time, 4.7);
    drawFloatingSpores(painter, 12, time, '#ffa8e6', '#ffe0b8', 96, 220);
  } else if (decorId === 'bamboo_kelp') {
    drawZenStem(painter, 18, 108, time, world.cx, 0.4, '#117565', '#6ef5d6', true);
    drawZenStem(painter, 34, 88, time, world.cx, 1.6, '#18967e', '#9cffdf', false);
    drawZenStem(painter, 54, 62, time, world.cx, 2.9, '#117565', '#6ef5d6', true);
    drawZenStem(painter, 186, 66, time, world.cx, 0.9, '#117565', '#6ef5d6', true);
    drawZenStem(painter, 206, 94, time, world.cx, 2.2, '#18967e', '#9cffdf', false);
    drawZenStem(painter, 224, 112, time, world.cx, 3.8, '#117565', '#6ef5d6', true);
    drawFloatingSpores(painter, 9, time, '#8cffe0', '#d8fff4', 70, 216);
  } else if (decorId === 'crystal_cave') {
    drawFloatingSpores(painter, 14, time, '#8ef5ff', '#ffffff', 36, 214);
  } else if (decorId === 'golden_reef') {
    drawSeaFan(painter, 40, 228, 48, '#e87a3e', '#ffe49c', time, 0.5);
    drawSeaFan(painter, 200, 228, 46, '#d95f76', '#ffd285', time, 2.2);
    for (const b of [SILK_KELP[0], SILK_KELP[2], SILK_KELP[8], SILK_KELP[10]]) {
      drawSilkBlade(painter, b, time, world.cx, '#a85d28', '#ffdb8a');
    }
    drawFloatingSpores(painter, 10, time, '#ffe28a', '#ffb88c', 70, 218);
  } else if (decorId === 'biolum_garden') {
    drawGlowMushroom(painter, 32, 230, 32, 16, '#3bc9db', '#b8faff', time, 0.3);
    drawGlowMushroom(painter, 58, 232, 20, 11, '#9775fa', '#e5dbff', time, 1.5);
    drawGlowMushroom(painter, 118, 232, 24, 14, '#20c997', '#c3fae8', time, 2.8);
    drawGlowMushroom(painter, 182, 232, 22, 12, '#da77f2', '#f8d8ff', time, 3.9);
    drawGlowMushroom(painter, 208, 230, 36, 17, '#38d9a9', '#b8faff', time, 5.1);
    drawFloatingSpores(painter, 14, time, '#78f5ff', '#e0aaff', 55, 220);
  } else if (decorId === 'abyss_rocks') {
    drawHydroVentBubbles(painter, 78, time, 0.2);
    drawHydroVentBubbles(painter, 162, time, 1.7);
    drawFloatingSpores(painter, 12, time, '#7af5ff', '#a8d8ff', 36, 205);
  }
}

function drawFrontTuft(painter, x, h, time, cx, ph, c1, c2, alpha = 0.58) {
  const sway = (Math.sin(time * 1.45 + ph) * 3.2 + cx * 3.5);
  const pts = [
    { x, y: 240 },
    { x: x + sway * 0.45, y: 240 - h * 0.55 },
    { x: x + sway, y: 240 - h },
  ];
  painter.drawStroke(pts, { color: c1, color2: c2, width: 1.05, alpha, glow: 3 });
}

function drawPebble(painter, cx, cy, rx, ry, c1, c2, alpha = 0.52) {
  const pts = [];
  for (let i = 0; i <= 10; i++) {
    const a = (TAU * i) / 10;
    pts.push({ x: cx + Math.cos(a) * rx, y: cy + Math.sin(a) * ry });
  }
  painter.drawStroke(pts, { color: c1, color2: c2, width: 0.75, alpha, glow: 2, fill: true, fillAlpha: 0.18, closed: true });
}

/**
 * Layer 3 (Foreground occlusion): drawn AFTER swimmers.
 * Restrained low-profile bottom tufts, pebbles & small corner silhouettes for subtle 3D parallax.
 */
function renderReefDecorFront(painter, decorId, time, world) {
  if (decorId === 'pure_holo') return;
  const cx = world.cx || 0;

  if (decorId === 'lush_grass') {
    for (const [x, h, ph] of [[10, 22, 0.2], [20, 16, 1.1], [62, 14, 2.4], [176, 15, 3.1], [218, 19, 4.0], [230, 24, 5.2]]) {
      drawFrontTuft(painter, x, h, time, cx, ph, '#16968e', '#7effea', 0.56);
    }
    drawPebble(painter, 44, 236, 7, 3, '#10626b', '#4ce8e0', 0.48);
    drawPebble(painter, 194, 236, 8, 3.2, '#10626b', '#4ce8e0', 0.48);
  } else if (decorId === 'staghorn_coral') {
    drawPebble(painter, 24, 236, 8, 3.5, '#6e42a8', '#ff9cd6', 0.50);
    drawPebble(painter, 214, 236, 9, 3.5, '#4258b8', '#8ef5ff', 0.50);
    drawFrontTuft(painter, 14, 18, time, cx, 0.7, '#ff6ca2', '#ffd6b8', 0.52);
    drawFrontTuft(painter, 226, 19, time, cx, 2.6, '#7a6bff', '#8ef5ff', 0.52);
  } else if (decorId === 'sakura_anemone') {
    drawShell(painter, 28, 236, 6.5, '#ff8ad8', '#ffe8f8', 0.52);
    drawShell(painter, 212, 236, 6, '#b882ff', '#e4f6ff', 0.50);
    drawFrontTuft(painter, 14, 16, time, cx, 0.5, '#ff6ec4', '#ffd8f5', 0.50);
    drawFrontTuft(painter, 226, 17, time, cx, 3.2, '#c87aff', '#b8f2ff', 0.50);
  } else if (decorId === 'bamboo_kelp') {
    for (const [x, h, ph] of [[12, 26, 0.4], [24, 18, 1.9], [216, 20, 2.8], [228, 27, 4.3]]) {
      drawFrontTuft(painter, x, h, time, cx, ph, '#18967e', '#9cffdf', 0.58);
    }
    drawPebble(painter, 54, 236, 7, 2.8, '#126b5c', '#6ef5d6', 0.46);
  } else if (decorId === 'crystal_cave') {
    drawCrystal(painter, 12, 240, 8, 18, 4, '#22b8cf', '#d0f8ff', 0.54);
    drawCrystal(painter, 228, 240, 8, 20, -4, '#22b8cf', '#d0f8ff', 0.54);
  } else if (decorId === 'golden_reef') {
    drawFrontTuft(painter, 16, 20, time, cx, 0.8, '#cc7230', '#ffe29c', 0.54);
    drawFrontTuft(painter, 224, 21, time, cx, 2.9, '#cc5a6a', '#ffd285', 0.54);
    drawPebble(painter, 82, 236, 8, 3, '#9c5222', '#ffd285', 0.48);
  } else if (decorId === 'biolum_garden') {
    drawFrontTuft(painter, 16, 16, time, cx, 0.6, '#38d9a9', '#b8faff', 0.54);
    drawFrontTuft(painter, 224, 17, time, cx, 2.4, '#b197fc', '#f8d8ff', 0.54);
    painter.drawGlowDot(44, 234, 1.1, '#78f5ff', 0.42);
    painter.drawGlowDot(196, 234, 1.1, '#e0aaff', 0.42);
  } else if (decorId === 'abyss_rocks') {
    drawPebble(painter, 26, 236, 10, 4, '#14557a', '#68e8ff', 0.52);
    drawPebble(painter, 214, 236, 10, 4, '#14557a', '#68e8ff', 0.52);
  }
}

// Backward-compatible combined helper
function renderReefDecor(painter, decorId, time, world) {
  renderReefDecorBack(painter, decorId, time, world);
  renderReefDecorFront(painter, decorId, time, world);
}

return {DECOR_THEMES, renderReefDecorBack, renderReefDecorFront, renderReefDecor};
})();

__M['engine/bio-lab.js'] = (() => {
'use strict';
// Bio-Lab Prototype Controller:
// - Orchestrates the 14-creature 3-layer representative ecosystem
// - Exposes A/B toggles: softMode (analytic|verlet), wakeMode (vortex|grid), glowMode (layered|offscreen)
// - Renders regular 240x240 view and 4-way Prism Quad view with anti-blowout energy budgeting
// - Draws Debug Overlay (intent tags, sense rings, interaction links, wake vectors, frame P95)
// - Provides 60-second automated telemetry & A/B benchmark sampler
const { TAU, clamp } = __M['engine/neon-renderer.js'];
const { BioWakeField } = __M['engine/bio-wake.js'];
const { BioPainter, renderPrismQuadCanvas } = __M['engine/bio-painter.js'];
const { renderAnatomicalEntity } = __M['engine/bio-anatomy-catalog.js'];
const { BioEcosystem, LAB_ROSTER_IDS } = __M['engine/bio-behavior.js'];
const { renderReefDecorBack, renderReefDecorFront } = __M['engine/reef-decor.js'];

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

function percentile(arr, p) {
  if (!arr.length) return 0;
  const sorted = [...arr].sort((a, b) => a - b);
  const idx = Math.min(sorted.length - 1, Math.floor((p / 100) * sorted.length));
  return sorted[idx];
}

class BioLabSession {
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

return {percentile, BioLabSession};
})();

__M['engine/holiday-tree.js'] = (() => {
'use strict';
// Exquisite jewelry-grade holographic 3D Christmas tree + silk-trail fireworks on pure black
const { TAU, clamp } = __M['engine/neon-renderer.js'];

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

class HolidayTreeScene {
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

return {HolidayTreeScene};
})();

__M['engine/vector-drawer.js'] = (() => {
'use strict';
// High-precision neon vector fish workshop -> exports directly to FluidSwimmer skeletal engine
const { NeonPainter } = __M['engine/neon-renderer.js'];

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

class VectorDrawer {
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

function loadSavedVectorFish() {
  try {
    const raw = JSON.parse(localStorage.getItem(STORAGE_KEY) || '[]');
    if (!Array.isArray(raw)) return [];
    return raw.filter((item) => (
      item && typeof item === 'object' &&
      typeof item.id === 'string' && item.id.length > 0 &&
      Array.isArray(item.vectors) && item.vectors.length > 0 &&
      item.vectors.every((v) => v && Array.isArray(v.points) && v.points.length >= 2)
    ));
  } catch {
    return [];
  }
}

function saveVectorFish(fishObj) {
  const list = loadSavedVectorFish().filter((f) => f.id !== fishObj.id);
  list.unshift(fishObj);
  localStorage.setItem(STORAGE_KEY, JSON.stringify(list.slice(0, 24)));
  return list;
}

function deleteVectorFish(id) {
  const list = loadSavedVectorFish().filter((f) => f.id !== id);
  localStorage.setItem(STORAGE_KEY, JSON.stringify(list));
  return list;
}

// --- .vfish Binary Compression & Serialization (< 500B for ESP32-S3) ---
const VFISH_MAX_STROKES = 12;
const VFISH_MAX_VERTS = 100;
const VFISH_COORD_RANGE = 100.0;

function perpDist(p, a, b) {
  const dx = b.x - a.x, dy = b.y - a.y;
  const lenSq = dx * dx + dy * dy;
  if (lenSq < 1e-9) return Math.hypot(p.x - a.x, p.y - a.y);
  const t = Math.max(0, Math.min(1, ((p.x - a.x) * dx + (p.y - a.y) * dy) / lenSq));
  return Math.hypot(p.x - (a.x + t * dx), p.y - (a.y + t * dy));
}

function douglasPeucker(pts, eps) {
  if (pts.length <= 2) return pts.slice();
  let maxD = -1, idx = 0;
  const end = pts.length - 1;
  for (let i = 1; i < end; i++) {
    const d = perpDist(pts[i], pts[0], pts[end]);
    if (d > maxD) { maxD = d; idx = i; }
  }
  if (maxD > eps) {
    const left = douglasPeucker(pts.slice(0, idx + 1), eps);
    const right = douglasPeucker(pts.slice(idx), eps);
    return left.slice(0, -1).concat(right);
  }
  return [pts[0], pts[end]];
}

// Closed-loop-safe simplification: split at farthest vertex so closed contours never collapse
function simplifyStroke(pts, eps, closed) {
  if (!closed || pts.length <= 4) return douglasPeucker(pts, eps);
  const isLoop = Math.hypot(pts[0].x - pts[pts.length - 1].x, pts[0].y - pts[pts.length - 1].y) < 3.0;
  if (!isLoop) return douglasPeucker(pts, eps);
  let farIdx = 1, maxD = -1;
  for (let i = 1; i < pts.length - 1; i++) {
    const d = Math.hypot(pts[i].x - pts[0].x, pts[i].y - pts[0].y);
    if (d > maxD) { maxD = d; farIdx = i; }
  }
  return douglasPeucker(pts.slice(0, farIdx + 1), eps).slice(0, -1).concat(douglasPeucker(pts.slice(farIdx), eps));
}

function hexToRgb565(hex) {
  const m = String(hex || '#3ee8ff').replace('#', '');
  const n = parseInt(m.length === 3 ? m.split('').map((c) => c + c).join('') : m, 16) || 0x3ee8ff;
  const r = (n >> 16) & 255, g = (n >> 8) & 255, b = n & 255;
  return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
}

function crc16Ccitt(bytes, startOffset) {
  let crc = 0xFFFF;
  for (let i = startOffset; i < bytes.length; i++) {
    crc ^= bytes[i] << 8;
    for (let b = 0; b < 8; b++) {
      crc = (crc & 0x8000) ? ((crc << 1) ^ 0x1021) & 0xFFFF : (crc << 1) & 0xFFFF;
    }
  }
  return crc;
}

/**
 * Compresses & packs a normalized vector fish into the .vfish binary protocol:
 * Header (28B): magic("VFSH") + ver(1) + flags(1) + layer(1) + strokeCount(1)
 *               + coordRange_x10(u16 LE) + name(16B UTF-8) + crc16(u16 LE over payload)
 * Stroke (4B + 2*N B): rgb565(u16 LE) + styleByte(width4b|closed1b|fill1b|glow2b) + ptCount(u8) + int8_t[x,y]...
 */
function packVfishBinary(fishObj) {
  const raw = Array.isArray(fishObj?.vectors) ? fishObj.vectors : [];
  if (!raw.length) throw new Error('手绘鱼不包含有效笔画');

  let kept = raw.filter((s) => s && Array.isArray(s.points) && s.points.length >= 2);
  if (kept.length > VFISH_MAX_STROKES) {
    const score = (s) => {
      let len = 0;
      for (let i = 1; i < s.points.length; i++) {
        len += Math.hypot(s.points[i].x - s.points[i - 1].x, s.points[i].y - s.points[i - 1].y);
      }
      return len + (s.style?.closed ? 50 : 0);
    };
    kept = [kept[0], ...kept.slice(1).sort((a, b) => score(b) - score(a)).slice(0, VFISH_MAX_STROKES - 1)];
  }

  let eps = 1.8;
  let packedStrokes = [];
  for (let iter = 0; iter < 12; iter++) {
    packedStrokes = kept.map((s) => {
      const closed = Boolean(s.style?.closed || s.style?.fill);
      const simp = simplifyStroke(s.points, eps, closed);
      const qpts = simp.map((p) => ({
        qx: Math.max(-127, Math.min(127, Math.round((p.x / VFISH_COORD_RANGE) * 127))),
        qy: Math.max(-127, Math.min(127, Math.round((p.y / VFISH_COORD_RANGE) * 127))),
      }));
      return { style: s.style || {}, closed, qpts };
    });
    const totalVerts = packedStrokes.reduce((a, s) => a + s.qpts.length, 0);
    if (totalVerts <= VFISH_MAX_VERTS) break;
    eps *= 1.32;
  }

  // Hard cap vertices in degenerate cases
  let totalVerts = 0;
  for (const s of packedStrokes) {
    const avail = Math.max(2, VFISH_MAX_VERTS - totalVerts);
    if (s.qpts.length > avail) s.qpts = s.qpts.slice(0, avail);
    totalVerts += s.qpts.length;
  }

  const totalBytes = 28 + packedStrokes.reduce((a, s) => a + 4 + s.qpts.length * 2, 0);
  const buf = new Uint8Array(totalBytes);
  const dv = new DataView(buf.buffer);

  // Header
  buf[0] = 0x56; buf[1] = 0x46; buf[2] = 0x53; buf[3] = 0x48; // "VFSH"
  buf[4] = 1; // version
  buf[5] = 0; // flags
  buf[6] = Math.min(2, Math.max(0, fishObj.layer || 0));
  buf[7] = packedStrokes.length;
  dv.setUint16(8, Math.round(VFISH_COORD_RANGE * 10), true);

  const nameBytes = new TextEncoder().encode(String(fishObj.name || '手绘鱼')).slice(0, 15);
  buf.set(nameBytes, 10);

  let off = 28;
  for (const s of packedStrokes) {
    const c565 = hexToRgb565(s.style.color);
    const wNibble = Math.max(1, Math.min(15, Math.round((s.style.width || 1.8) * 3)));
    const glowBits = Math.min(3, Math.round((s.style.glow ?? 8) / 4));
    const styleByte = (wNibble & 0x0F) | (s.closed ? 0x10 : 0) | (s.style.fill ? 0x20 : 0) | ((glowBits & 0x03) << 6);
    dv.setUint16(off, c565, true);
    buf[off + 2] = styleByte;
    buf[off + 3] = s.qpts.length;
    off += 4;
    for (const q of s.qpts) {
      dv.setInt8(off++, q.qx);
      dv.setInt8(off++, q.qy);
    }
  }

  const crc = crc16Ccitt(buf, 28);
  dv.setUint16(26, crc, true);

  let hex = '';
  for (let i = 0; i < buf.length; i++) hex += buf[i].toString(16).padStart(2, '0');

  return { bytes: buf, hex, byteLength: buf.length, strokeCount: packedStrokes.length, vertexCount: totalVerts, eps };
}

return {VectorDrawer, loadSavedVectorFish, saveVectorFish, deleteVectorFish, packVfishBinary};
})();

__M['app.js'] = (() => {
'use strict';
const { NeonPainter, TAU, clamp } = __M['engine/neon-renderer.js'];
const { SPECIES_CATALOG, CURATED_PRESETS, renderSpeciesThumbnail } = __M['engine/species-catalog.js'];
const { DECOR_THEMES } = __M['engine/reef-decor.js'];
const { HolidayTreeScene } = __M['engine/holiday-tree.js'];
const { VectorDrawer, loadSavedVectorFish, saveVectorFish, deleteVectorFish, packVfishBinary } = __M['engine/vector-drawer.js'];
const { BioLabSession } = __M['engine/bio-lab.js'];
const { LAB_ROSTER_IDS } = __M['engine/bio-behavior.js'];
const { renderCatalogThumbnail } = __M['engine/bio-anatomy-catalog.js'];

const $ = (id) => document.getElementById(id);

// Simulation state
let activeScene = 'reef'; // 'reef' | 'tree'
let viewMode = 'flat'; // 'flat' | 'prism' | 'quad'
let activeDecor = 'lush_grass';
let glowBoost = 1.05;
let speedBoost = 1.18;
let brightness = 1.0;
let showClock = true;
let showRain = false;
let holoStdMode = false;
let autoRotateMode = 'off';
let autoRotateTimer = 0;
let tapRipples = [];
let activeIds = [...LAB_ROSTER_IDS];
let savedVectors = loadSavedVectorFish();
let foods = [];
let bubbles = Array.from({ length: 14 }, () => ({
  x: 16 + Math.random() * 208,
  y: Math.random() * 230,
  vy: 7 + Math.random() * 11,
  r: 0.7 + Math.random() * 1.4,
}));
let rainDrops = [];
let fountainUntil = 0;

const world = { time: 0, cx: 0.15, cy: 0, tx: 0.25, nextCurrent: 5, meals: 0 };
const holidayScene = new HolidayTreeScene();
const bioLab = new BioLabSession();
window.__bioLab = bioLab;

function findSpec(token) {
  if (token.startsWith('vec_')) {
    return savedVectors.find((v) => v.id === token) || null;
  }
  return SPECIES_CATALOG.find((s) => s.id === token) || null;
}

function rebuildSwimmers() {
  const specs = activeIds.map((id) => findSpec(id)).filter(Boolean);
  bioLab.loadSpecs(specs);
  $('activeCount').textContent = bioLab.eco.agents.length;
  renderSpeciesGrid();
}

function renderNeonReefBackground(painter, time) {
  renderReefDecorBack(painter, activeDecor, time, world);

  // Rising glowing bubbles
  for (const b of bubbles) {
    const ring = [];
    for (let i = 0; i <= 10; i++) {
      const a = (TAU * i) / 10;
      ring.push({ x: b.x + Math.cos(a) * b.r, y: b.y + Math.sin(a) * b.r });
    }
    painter.drawStroke(ring, { color: '#7bf0ff', width: 0.75, alpha: 0.42, glow: 4, closed: true });
  }

  // Optional rain ripples at surface
  if (showRain) {
    for (const r of rainDrops) {
      if (r.y < 22) {
        painter.drawStroke([{ x: r.x, y: r.y - 4 }, { x: r.x, y: r.y }], { color: '#9cf5ff', width: 0.9, alpha: 0.7, glow: 4 });
      } else {
        const a = clamp(1 - r.ripple / 15, 0, 1);
        painter.drawStroke([{ x: r.x - r.ripple, y: 22 }, { x: r.x + r.ripple, y: 22 }], {
          color: '#7eeeff', width: 0.9, alpha: a * 0.65, glow: 5,
        });
      }
    }
  }
}

function updateReef(dt) {
  world.time += dt;
  if (world.time >= world.nextCurrent) {
    world.tx = (Math.random() - 0.5) * 0.85;
    world.nextCurrent = world.time + 7 + Math.random() * 10;
  }
  world.cx += (world.tx - world.cx) * (1 - Math.exp(-dt * 0.35));

  const fountain = world.time < fountainUntil;
  for (const b of bubbles) {
    b.y -= b.vy * (fountain ? 2.6 : 1.0) * dt;
    b.x += (world.cx * 5 + Math.sin(world.time * 2.5 + b.y * 0.08) * 3) * dt;
    if (b.y < 14) {
      b.y = 222 + Math.random() * 14;
      b.x = fountain ? (95 + Math.random() * 50) : (16 + Math.random() * 208);
    }
  }

  for (let i = foods.length - 1; i >= 0; i--) {
    const f = foods[i];
    if (!f.active) { foods.splice(i, 1); continue; }
    f.age += dt;
    f.y = Math.min(f.sinking ? 210 : 180, f.y + (f.sinking ? 28 : 7.5) * dt);
    f.x += Math.sin(world.time * 2.5 + f.age) * 3 * dt;
    if (f.age > 24) foods.splice(i, 1);
  }

  if (showRain && Math.random() < dt * 4.5 && rainDrops.length < 14) {
    rainDrops.push({ x: 18 + Math.random() * 204, y: 2, ripple: 0.5 });
  }
  for (let i = rainDrops.length - 1; i >= 0; i--) {
    const r = rainDrops[i];
    if (r.y < 22) r.y += 55 * dt;
    else { r.ripple += 18 * dt; if (r.ripple > 15) rainDrops.splice(i, 1); }
  }

  for (let i = tapRipples.length - 1; i >= 0; i--) {
    tapRipples[i].r += 68 * dt;
    tapRipples[i].alpha -= 1.25 * dt;
    if (tapRipples[i].alpha <= 0) tapRipples.splice(i, 1);
  }

  bioLab.step(dt, world, foods, speedBoost);
}

function triggerGlassTapAt(tx = 120, ty = 115) {
  tapRipples.push({ x: tx, y: ty, r: 4, alpha: 0.95 });
  tapRipples.push({ x: tx, y: ty, r: 1, alpha: 0.65 });
  bioLab.triggerGlassTap(tx, ty);
}

function renderStage() {
  const canvas = $('stageCanvas');
  const ctx = canvas.getContext('2d');
  ctx.save();
  if (holoStdMode) {
    ctx.translate(240, 0);
    ctx.scale(-1, 1);
  }
  const painter = new NeonPainter(ctx, glowBoost);

  if (activeScene === 'reef') {
    bioLab.setConfig({ prismQuad: viewMode === 'quad' });
    bioLab.render(ctx, world, activeDecor, foods, bubbles, tapRipples, glowBoost, showRain ? rainDrops : null);
  } else {
    holidayScene.render(painter);
  }
  ctx.restore();

  // Clock is rendered OUTSIDE mirror transform so time is always crisp and readable!
  if (showClock) {
    const now = new Date();
    const hh = String(now.getHours()).padStart(2, '0');
    const mm = String(now.getMinutes()).padStart(2, '0');
    ctx.save();
    ctx.globalCompositeOperation = 'source-over';
    ctx.fillStyle = 'rgba(180, 240, 255, 0.56)';
    ctx.font = '500 11px ui-monospace, SFMono-Regular, monospace';
    ctx.fillText(`${hh}:${mm}`, 196, 16);
    ctx.restore();
  }

  // Simulated GP1 PWM backlight brightness attenuation
  if (brightness < 0.99) {
    ctx.save();
    ctx.globalCompositeOperation = 'source-over';
    ctx.fillStyle = `rgba(0,0,0,${(1 - brightness).toFixed(2)})`;
    ctx.fillRect(0, 0, 240, 240);
    ctx.restore();
  }
}

// 60fps loop
let lastTs = performance.now(), fpsFrames = 0, fpsTimer = lastTs;
function loop(ts) {
  const dt = Math.min(0.05, (ts - lastTs) / 1000);
  lastTs = ts;
  if (autoRotateMode === 'demo') {
    autoRotateTimer += dt;
    if (autoRotateTimer >= 25) {
      autoRotateTimer = 0;
      setActiveScene(activeScene === 'reef' ? 'tree' : 'reef');
    }
  } else if (autoRotateMode === 'schedule') {
    const hr = new Date().getHours();
    const want = (hr >= 20 || hr < 6) ? 'tree' : 'reef';
    if (activeScene !== want) setActiveScene(want);
  }
  if (activeScene === 'reef') updateReef(dt);
  else holidayScene.update(dt);
  renderStage();

  fpsFrames++;
  if (ts - fpsTimer >= 500) {
    $('fpsLabel').textContent = `${((fpsFrames * 1000) / (ts - fpsTimer)).toFixed(1)} FPS`;
    fpsFrames = 0;
    fpsTimer = ts;
  }
  requestAnimationFrame(loop);
}

// UI Bindings
function renderDecorChips() {
  const box = $('decorChips');
  box.innerHTML = '';
  DECOR_THEMES.forEach((d) => {
    const b = document.createElement('button');
    b.className = 'chip' + (d.id === activeDecor ? ' on' : '');
    b.textContent = d.name;
    b.onclick = () => {
      activeDecor = d.id;
      setActiveScene('reef');
      renderDecorChips();
      if ($('espBadge').textContent.startsWith('在线')) {
        espCall('/api/eco/decor', 'POST', { decor_id: activeDecor }).catch(() => {});
      }
    };
    box.append(b);
  });
}

function renderPresets() {
  const box = $('presetChips');
  box.innerHTML = '';
  const allPresets = [
    { id: 'bio_flagship_14', name: '三层生态旗舰 (14)', items: LAB_ROSTER_IDS },
    ...CURATED_PRESETS,
  ];
  allPresets.forEach((p) => {
    const b = document.createElement('button');
    b.className = 'chip';
    b.textContent = p.name;
    b.onclick = () => {
      activeIds = [...p.items];
      setActiveScene('reef', true);
      rebuildSwimmers();
      syncRosterToEspLive();
    };
    box.append(b);
  });
}

function renderSpeciesGrid() {
  const grid = $('speciesGrid');
  grid.innerHTML = '';
  const all = [
    ...savedVectors.map((v) => ({ ...v, isCustom: true })),
    ...SPECIES_CATALOG.map((s) => ({ ...s, isCustom: false })),
  ];
  all.forEach((sp) => {
    const on = activeIds.includes(sp.id);
    const card = document.createElement('div');
    card.className = 'spCard' + (on ? ' on' : '') + (sp.isCustom ? ' custom' : '');
    card.style.cursor = 'pointer';

    const thumb = document.createElement('canvas');
    thumb.className = 'spThumb';
    thumb.width = 112;
    thumb.height = 64;
    renderCatalogThumbnail(thumb, sp, renderSpeciesThumbnail, NeonPainter);

    const meta = document.createElement('div');
    meta.className = 'spMeta';
    const tag = sp.isCustom ? '手绘' : (sp.predator ? '掠食' : (sp.large ? '大型' : (sp.layer === 1 ? '水母' : (sp.layer === 2 ? '底栖' : '游鱼'))));
    meta.innerHTML = `<span class="spName">${sp.name}</span><span class="spTag">${tag}</span>`;

    card.append(thumb, meta);

    if (sp.isCustom) {
      const del = document.createElement('button');
      del.className = 'spDel';
      del.title = '删除这条手绘鱼';
      del.textContent = '×';
      del.onclick = (e) => {
        e.stopPropagation();
        savedVectors = deleteVectorFish(sp.id);
        activeIds = activeIds.filter((x) => x !== sp.id);
        renderSavedVectors();
        rebuildSwimmers();
      };
      card.append(del);
    }

    card.onclick = () => {
      if (on) {
        if (activeIds.length <= 1) return;
        activeIds = activeIds.filter((x) => x !== sp.id);
      } else {
        if (activeIds.length >= 15) return;
        activeIds.push(sp.id);
      }
      setActiveScene('reef', true);
      rebuildSwimmers();
      syncRosterToEspLive();
    };
    grid.append(card);
  });
}

function setActiveScene(mode, pushEsp = false) {
  activeScene = mode === 'tree' ? 'tree' : 'reef';
  $('sceneReefBtn').classList.toggle('active', activeScene === 'reef');
  $('sceneTreeBtn').classList.toggle('active', activeScene === 'tree');
  $('reefQuickActions').style.display = activeScene === 'reef' ? 'flex' : 'none';
  $('treeQuickActions').style.display = activeScene === 'tree' ? 'flex' : 'none';
  $('stageHint').textContent = activeScene === 'reef'
    ? '全 25 种图鉴已升级解剖微动 + 连续状态生态引擎 · 单击投喂，双击轻敲玻璃触发惊吓波与 C-start'
    : '点击画面任意位置即可定点发射菊花 / 垂柳 / 双环物理拖尾烟花！';
  if (pushEsp && isEspOnline()) {
    espCall('/api/scene', 'POST', { scene_id: activeScene === 'reef' ? 'eco_reef' : 'holiday_tree' }).catch(() => {});
  }
}

function setPrismView(mode) {
  const resolved = typeof mode === 'boolean' ? (mode ? 'prism' : 'flat') : mode;
  viewMode = resolved;
  $('viewportWrap').classList.toggle('prism', resolved === 'prism');
  ['viewFlatBtn', 'viewFlatBtn2'].forEach((id) => $(id).classList.toggle('active', resolved === 'flat'));
  ['viewPrismBtn', 'viewPrismBtn2'].forEach((id) => $(id).classList.toggle('active', resolved === 'prism'));
  $('viewQuadBtn').classList.toggle('active', resolved === 'quad');
  bioLab.setConfig({ prismQuad: resolved === 'quad' });
}

$('sceneReefBtn').onclick = () => setActiveScene('reef', true);
$('sceneTreeBtn').onclick = () => setActiveScene('tree', true);
$('viewFlatBtn').onclick = $('viewFlatBtn2').onclick = () => setPrismView('flat');
$('viewPrismBtn').onclick = $('viewPrismBtn2').onclick = () => setPrismView('prism');
$('viewQuadBtn').onclick = () => {
  setActiveScene('reef');
  setPrismView('quad');
};

// Bio-Lab A/B controls & 60s automated benchmark (acts directly on live main reef!)
function bindAbChips(containerId, key) {
  document.querySelectorAll(`#${containerId} button`).forEach((btn) => {
    btn.onclick = () => {
      document.querySelectorAll(`#${containerId} button`).forEach((x) => x.classList.remove('on'));
      btn.classList.add('on');
      bioLab.setConfig({ [key]: btn.dataset.val });
    };
  });
}
bindAbChips('abSoftChips', 'softMode');
bindAbChips('abWakeChips', 'wakeMode');
bindAbChips('abGlowChips', 'glowMode');

$('labEnterBtn').onclick = () => {
  activeIds = [...LAB_ROSTER_IDS];
  setActiveScene('reef');
  rebuildSwimmers();
};
$('labResetBtn').onclick = () => { setActiveScene('reef'); rebuildSwimmers(); };
$('chkLabDebug').onchange = (e) => bioLab.setConfig({ debugOverlay: e.target.checked });
$('chkLabSense').onchange = (e) => bioLab.setConfig({ debugSense: e.target.checked });
$('chkLabLinks').onchange = (e) => bioLab.setConfig({ debugLinks: e.target.checked });
$('chkLabWake').onchange = (e) => bioLab.setConfig({ debugWake: e.target.checked });

$('labBenchBtn').onclick = () => {
  setActiveScene('reef');
  $('labReportBox').textContent = '正在执行当前阵容 60s (3600 帧) 渲染+物理采样…';
  setTimeout(() => {
    const rep = bioLab.runAutomatedReport({
      durationSec: 60,
      fps: 60,
      renderCtx: $('stageCanvas').getContext('2d'),
      activeDecor,
      glowBoost,
    });
    rebuildSwimmers();
    $('labReportBox').textContent = JSON.stringify(rep, null, 2);
  }, 30);
};
window.__setStudioScene = setActiveScene;
window.__setStudioView = setPrismView;

$('feedFloatBtn').onclick = () => {
  for (let i = 0; i < 4; i++) foods.push({ x: 40 + Math.random() * 160, y: 20 + Math.random() * 14, sinking: false, active: true, age: 0 });
  if (isEspOnline()) espCall('/api/feed', 'POST', { type: 'floating' }).catch(() => {});
};
$('feedSinkBtn').onclick = () => {
  for (let i = 0; i < 4; i++) foods.push({ x: 40 + Math.random() * 160, y: 26 + Math.random() * 14, sinking: true, active: true, age: 0 });
  if (isEspOnline()) espCall('/api/feed', 'POST', { type: 'sinking' }).catch(() => {});
};
$('tapGlassBtn').onclick = () => triggerGlassTapAt(120 + (Math.random() - 0.5) * 60, 110 + (Math.random() - 0.5) * 40);
$('bubbleBtn').onclick = () => {
  fountainUntil = world.time + 4.5;
  if (isEspOnline()) espCall('/api/eco/fountain', 'POST').catch(() => {});
};
$('launchFwBtn').onclick = () => {
  holidayScene.launchFirework();
  if (isEspOnline()) espCall('/api/holiday/firework', 'POST').catch(() => {});
};
$('salvoBtn').onclick = () => {
  setActiveScene('tree', true);
  holidayScene.launchFirework(52, 56);
  setTimeout(() => holidayScene.launchFirework(188, 52), 220);
  setTimeout(() => holidayScene.launchFirework(120, 34), 450);
  if (isEspOnline()) espCall('/api/holiday/firework', 'POST').catch(() => {});
};

let lastCanvasClick = 0;
$('stageCanvas').addEventListener('pointerdown', (e) => {
  const r = e.target.getBoundingClientRect();
  let x = ((e.clientX - r.left) * 240) / r.width;
  const y = ((e.clientY - r.top) * 240) / r.height;
  if (holoStdMode) x = 240 - x;
  if (activeScene === 'reef' || activeScene === 'lab') {
    const now = performance.now();
    if (now - lastCanvasClick < 320) {
      triggerGlassTapAt(x, y);
    } else {
      foods.push({ x, y, sinking: y > 170, active: true, age: 0 });
    }
    lastCanvasClick = now;
  } else {
    holidayScene.launchFirework(x, y);
  }
});

$('glowSlider').oninput = (e) => { glowBoost = parseFloat(e.target.value); $('glowVal').textContent = `${glowBoost.toFixed(2)}×`; };
$('speedSlider').oninput = (e) => { speedBoost = parseFloat(e.target.value); $('speedVal').textContent = `${speedBoost.toFixed(2)}×`; };
let brightSyncTimer = null;
$('brightSlider').oninput = (e) => {
  brightness = parseFloat(e.target.value);
  $('brightVal').textContent = `${Math.round(brightness * 100)}%`;
  if ($('espBadge').textContent.startsWith('在线')) {
    clearTimeout(brightSyncTimer);
    brightSyncTimer = setTimeout(() => {
      espCall('/api/brightness', 'POST', { value: Math.round(brightness * 100) }).catch(() => {});
    }, 150);
  }
};
$('chkClock').onchange = (e) => { showClock = e.target.checked; };
$('chkRain').onchange = (e) => { showRain = e.target.checked; };
$('chkHoloStd').onchange = (e) => { holoStdMode = e.target.checked; setPrismView(holoStdMode); };
$('autoRotateMode').onchange = (e) => { autoRotateMode = e.target.value; autoRotateTimer = 0; };

document.querySelectorAll('.tabs button').forEach((btn) => {
  btn.onclick = () => {
    document.querySelectorAll('.tabs button').forEach((x) => x.classList.remove('active'));
    document.querySelectorAll('.pane').forEach((x) => x.classList.remove('active'));
    btn.classList.add('active');
    $('pane-' + btn.dataset.tab).classList.add('active');
  };
});

document.querySelectorAll('#treeThemeChips button').forEach((btn) => {
  btn.onclick = () => {
    document.querySelectorAll('#treeThemeChips button').forEach((x) => x.classList.remove('on'));
    btn.classList.add('on');
    const th = parseInt(btn.dataset.th, 10);
    holidayScene.setTheme(th);
    setActiveScene('tree', true);
    if (isEspOnline()) espCall('/api/holiday/theme', 'POST', { theme: String(th) }).catch(() => {});
  };
});

// Neon Vector Fish Workshop
const drawer = new VectorDrawer($('vectorCanvas'));
const DRAW_COLORS = ['#3ee8ff', '#ff6f20', '#ffe066', '#ff5ec4', '#52f2a0', '#8c7bff', '#ff4757', '#ffffff'];
const palBox = $('drawPalette');
DRAW_COLORS.forEach((c, i) => {
  const b = document.createElement('button');
  b.className = 'swatch' + (i === 0 ? ' active' : '');
  b.style.background = c;
  b.style.boxShadow = `0 0 10px ${c}`;
  b.onclick = () => {
    drawer.color = c;
    document.querySelectorAll('#drawPalette .swatch').forEach((x) => x.classList.remove('active'));
    b.classList.add('active');
  };
  palBox.append(b);
});
$('traceTpl').onchange = (e) => drawer.setTemplate(e.target.value);
$('brushWidth').oninput = (e) => { drawer.width = parseFloat(e.target.value); };
$('fillMode').onchange = (e) => { drawer.fillMode = e.target.checked; };
$('undoBtn').onclick = () => drawer.undo();
$('clearVecBtn').onclick = () => drawer.clear();
$('fullscreenDrawBtn').onclick = () => {
  const box = $('canvasBox');
  const on = box.classList.toggle('fullscreen');
  $('fullscreenDrawBtn').textContent = on ? '退出全屏' : '全屏大画布';
};

function renderSavedVectors() {
  const box = $('savedVecGrid');
  box.innerHTML = '';
  if (!savedVectors.length) {
    box.innerHTML = '<small style="color:var(--muted)">暂无手绘荧光鱼，在上方画几笔即可入缸预览！</small>';
    return;
  }
  savedVectors.forEach((v) => {
    const div = document.createElement('div');
    div.className = 'savedCard';
    const thumb = document.createElement('canvas');
    thumb.className = 'spThumb';
    thumb.width = 112;
    thumb.height = 64;
    renderSpeciesThumbnail(thumb, v, NeonPainter);
    const title = document.createElement('strong');
    title.style.fontSize = '12px';
    let sizeTag = '';
    try {
      const pk = packVfishBinary(v);
      sizeTag = ` · ${pk.byteLength}B`;
    } catch {}
    title.textContent = v.name + sizeTag;
    const row = document.createElement('div');
    row.className = 'quickRow';
    row.innerHTML = `<button class="deploy primary">入缸</button><button class="pushEsp">推实体</button><button class="del">删除</button>`;
    div.append(thumb, title, row);
    div.querySelector('.deploy').onclick = () => {
      if (!activeIds.includes(v.id)) {
        if (activeIds.length >= 15) activeIds.pop();
        activeIds.push(v.id);
      }
      setActiveScene('reef');
      rebuildSwimmers();
    };
    div.querySelector('.pushEsp').onclick = async () => {
      try {
        const pk = packVfishBinary(v);
        const res = await espCall('/api/fish/custom', 'POST', {
          format: 'vfish',
          id: v.id,
          name: v.name,
          layer: String(v.layer || 0),
          vfish: pk.hex,
        });
        $('espLog').textContent = res.ok
          ? `已推送矢量鱼「${v.name}」到实体屏（${pk.strokeCount}笔 / ${pk.vertexCount}点 / ${pk.byteLength}B）`
          : `推送失败：${res.error || '未知错误'}`;
      } catch {
        $('espLog').textContent = '推送失败：请先在「ESP32 & OTA」页测试连接实体设备。';
      }
    };
    div.querySelector('.del').onclick = () => {
      savedVectors = deleteVectorFish(v.id);
      activeIds = activeIds.filter((x) => x !== v.id);
      renderSavedVectors();
      rebuildSwimmers();
    };
    box.append(div);
  });
}

$('saveDeployBtn').onclick = () => {
  const fish = drawer.exportNormalizedFish($('vecFishName').value.trim());
  if (!fish) return;
  savedVectors = saveVectorFish(fish);
  if (activeIds.length >= 15) activeIds.pop();
  activeIds.push(fish.id);
  setActiveScene('reef');
  renderSavedVectors();
  rebuildSwimmers();
};

// Live ESP32 Device Link (Real-time bidirectional sync)
const isEspOnline = () => $('espBadge').textContent.startsWith('在线');
let rosterSyncTimer = null;
function syncRosterToEspLive() {
  if (!isEspOnline()) return;
  clearTimeout(rosterSyncTimer);
  rosterSyncTimer = setTimeout(async () => {
    try {
      const tokens = [];
      for (const id of activeIds) {
        if (tokens.length >= 8) break;
        if (id.startsWith('vec_')) {
          const v = savedVectors.find((x) => x.id === id);
          if (!v) continue;
          const pk = packVfishBinary(v);
          await espCall('/api/fish/custom', 'POST', {
            format: 'vfish', id: v.id, name: v.name, layer: String(v.layer || 0), vfish: pk.hex,
          });
          tokens.push('custom:' + v.id);
        } else {
          tokens.push(id);
        }
      }
      if (tokens.length) {
        await espCall('/api/eco/roster', 'POST', { list: tokens.join(',') });
      }
    } catch {}
  }, 180);
}

async function espCall(path, method = 'GET', body = null) {
  const base = $('espHost').value.trim().replace(/\/+$/, '');
  const opt = { method, cache: 'no-store' };
  if (body) opt.body = new URLSearchParams(body);
  const res = await fetch(base + path, opt);
  return res.json();
}
$('espConnectBtn').onclick = async () => {
  try {
    const [d, cat] = await Promise.all([
      espCall('/api/status'),
      espCall('/api/eco/catalog').catch(() => null),
    ]);
    $('espBadge').textContent = `在线 (${d.ip})`;
    if (d.decor_id && DECOR_THEMES.some((t) => t.id === d.decor_id)) {
      activeDecor = d.decor_id;
      renderDecorChips();
    }
    if (typeof d.brightness === 'number') {
      brightness = clamp(d.brightness / 100, 0.15, 1.0);
      $('brightSlider').value = String(brightness);
      $('brightVal').textContent = `${Math.round(brightness * 100)}%`;
    }
    if (d.scene_id === 'holiday_tree') setActiveScene('tree', false);
    else setActiveScene('reef', false);

    // Pull live device roster into Studio so both sides match immediately on connect!
    if (cat && cat.active_list) {
      const pulled = String(cat.active_list).split(',').map((s) => s.trim()).filter(Boolean)
        .map((tk) => tk.startsWith('custom:') ? tk.slice(7) : tk)
        .filter((id) => Boolean(findSpec(id)));
      if (pulled.length) {
        activeIds = pulled;
        rebuildSwimmers();
      }
    }
    $('espLog').textContent = `已实时双向连接 ${d.board_name} · v${d.firmware_version} · ${d.scene_name} · ${d.fps.toFixed(1)} FPS（网页与实体屏已同步）`;
  } catch (e) {
    $('espBadge').textContent = '连接失败';
    $('espLog').textContent = `无法连接到 ${$('espHost').value}：请确认电脑与鱼缸在同一局域网（或热点），且浏览器允许访问局域网 HTTP。`;
  }
};
$('espInfoBtn').onclick = () => espCall('/api/info', 'POST').then(() => { $('espLog').textContent = '已触发实体屏幕显示连接信息 15 秒'; }).catch(() => {});
$('espSyncSceneBtn').onclick = async () => {
  try {
    const targetScene = activeScene === 'reef' ? 'eco_reef' : 'holiday_tree';
    await espCall('/api/scene', 'POST', { scene_id: targetScene });
    await espCall('/api/brightness', 'POST', { value: Math.round(brightness * 100) }).catch(() => {});
    if (targetScene === 'reef' || targetScene === 'eco_reef') {
      await espCall('/api/eco/decor', 'POST', { decor_id: activeDecor }).catch(() => {});
    }

    if (targetScene !== 'eco_reef') {
      $('espLog').textContent = '已同步圣诞树场景与背光亮度到实体 ESP32！';
      return;
    }

    // Merge mode: upload missing custom vector fish first, then merge Studio roster into device roster (max 8)
    const [catRes, customRes] = await Promise.all([
      espCall('/api/eco/catalog'),
      espCall('/api/fish/custom'),
    ]);
    const validBuiltin = new Set((catRes.species || []).map((s) => s.id));
    const existingCustom = new Set((customRes.items || []).map((c) => c.id));
    const existingRoster = String(catRes.active_list || '').split(',').map((s) => s.trim()).filter(Boolean);

    const studioTokens = [];
    let uploaded = 0;
    for (const id of activeIds) {
      if (id.startsWith('vec_')) {
        const v = savedVectors.find((x) => x.id === id);
        if (!v) continue;
        if (!existingCustom.has(v.id)) {
          const pk = packVfishBinary(v);
          const up = await espCall('/api/fish/custom', 'POST', {
            format: 'vfish', id: v.id, name: v.name, layer: String(v.layer || 0), vfish: pk.hex,
          });
          if (up.ok) { existingCustom.add(v.id); uploaded++; }
        }
        studioTokens.push('custom:' + v.id);
      } else if (validBuiltin.has(id)) {
        studioTokens.push(id);
      }
    }

    // Merge: keep existing device items, append new Studio items, cap at 8 (keep newest when overflowing)
    const merged = [...existingRoster];
    let addedCount = 0;
    for (const tk of studioTokens) {
      if (!merged.includes(tk)) {
        merged.push(tk);
        addedCount++;
      }
    }
    const trimmed = merged.length > 8 ? merged.slice(merged.length - 8) : merged;
    const rosterRes = await espCall('/api/eco/roster', 'POST', { list: trimmed.join(',') });
    $('espLog').textContent = rosterRes.ok
      ? `合并同步完成：上传 ${uploaded} 条手绘矢量鱼，新增 ${addedCount} 条入缸（当前实体同屏 ${trimmed.length} 条），已同步亮度 ${Math.round(brightness * 100)}%。`
      : `鱼群同步失败：${rosterRes.error || '未知错误'}`;
  } catch {
    $('espLog').textContent = '同步失败：请确认实体 ESP32 在线且已刷入支持 CORS 的新版固件。';
  }
};
$('espFeedBtn').onclick = () => espCall('/api/feed', 'POST').then(() => { $('espLog').textContent = '已遥控实体鱼缸投喂！'; }).catch(() => {});
$('espFwBtn').onclick = () => espCall('/api/holiday/firework', 'POST').then(() => { $('espLog').textContent = '已遥控实体屏幕放烟花！'; }).catch(() => {});
$('otaUploadBtn').onclick = async () => {
  const file = $('otaFile').files?.[0];
  if (!file) { $('espLog').textContent = '请先选择要无线刷入的 .bin 固件文件。'; return; }
  const base = $('espHost').value.trim().replace(/\/+$/, '');
  const fd = new FormData();
  fd.append('firmware', file, file.name);
  $('espLog').textContent = '正在通过 Wi-Fi 推送固件到实体 ESP32，请勿断电…';
  try {
    const r = await fetch(base + '/api/ota', { method: 'POST', body: fd });
    const d = await r.json();
    $('espLog').textContent = d.ok ? 'OTA 升级成功！设备正在自动重启…' : ('OTA 失败：' + (d.error || '未知错误'));
  } catch {
    $('espLog').textContent = '推送失败：请确认实体设备已刷入支持 Web OTA + CORS 的新版固件并在同一局域网。';
  }
};

// Boot
renderDecorChips();
renderPresets();
renderSavedVectors();
rebuildSwimmers();
if (location.protocol.startsWith('http') && !/^(localhost|127\.0\.0\.1)$/i.test(location.hostname)) {
  $('espHost').value = location.origin;
  $('espConnectBtn').click();
}
requestAnimationFrame(loop);

return {};
})();
</script>
</body>
</html>
)HTML";
