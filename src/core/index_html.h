#pragma once

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Sesame Controller</title>
<style>
  @import url('https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700;800&display=swap');

  *, *::before, *::after { margin: 0; padding: 0; box-sizing: border-box; }

  :root {
    --bg:        #080810;
    --panel:     #0f0f1a;
    --surface:   #161625;
    --surface2:  #1e1e30;
    --border:    #252538;
    --border2:   #2e2e48;
    --text:      #e4e4f0;
    --text-dim:  #6666888;
    --muted:     #555570;
    --accent:    #7c5af0;
    --accent2:   #5a3fc8;
    --green:     #00c896;
    --red:       #f05060;
    --blue:      #4a9fff;
    --orange:    #ff9040;
    --radius-sm: 8px;
    --radius:    12px;
    --radius-lg: 18px;
  }

  body {
    font-family: 'Inter', system-ui, sans-serif;
    background: var(--bg);
    color: var(--text);
    height: 100vh;
    overflow: hidden;
    display: flex;
    flex-direction: column;
  }

  /* =========================================================
     TOP BAR
  ========================================================= */
  .topbar {
    display: flex;
    align-items: center;
    gap: 12px;
    padding: 10px 16px;
    background: var(--panel);
    border-bottom: 1px solid var(--border);
    flex-shrink: 0;
  }
  .topbar-logo { font-size: 22px; }
  .topbar-title { font-size: 15px; font-weight: 800; letter-spacing: -0.3px;
    background: linear-gradient(90deg, #a070ff, #4a9fff); -webkit-background-clip: text; -webkit-text-fill-color: transparent; }
  .topbar-status {
    display: flex; align-items: center; gap: 6px;
    background: var(--surface); border: 1px solid var(--border);
    border-radius: 20px; padding: 5px 12px; font-size: 12px; font-weight: 600;
    margin-left: 4px;
  }
  .dot { width: 7px; height: 7px; border-radius: 50%; background: var(--green); flex-shrink: 0; }
  .dot.busy { background: var(--orange); animation: pulse 1s infinite; }
  @keyframes pulse { 0%,100%{opacity:1} 50%{opacity:0.4} }

  .topbar-mem {
    display: flex; align-items: center; gap: 8px; font-size: 11px; color: var(--muted);
  }
  .mem-bar { width: 80px; height: 5px; background: var(--surface2); border-radius: 3px; overflow: hidden; }
  .mem-fill { height: 100%; background: var(--accent); transition: width 0.4s; width: 0%; }

  .spacer { flex: 1; }

  .stop-btn {
    background: rgba(240,80,96,0.15); color: var(--red); border: 1px solid rgba(240,80,96,0.3);
    border-radius: var(--radius-sm); padding: 7px 14px; font-size: 12px; font-weight: 700;
    cursor: pointer; letter-spacing: 0.5px; transition: all 0.15s;
  }
  .stop-btn:hover { background: rgba(240,80,96,0.28); }

  /* =========================================================
     MAIN LAYOUT
  ========================================================= */
  .controller {
    display: grid;
    grid-template-columns: 280px 1fr 260px;
    grid-template-rows: 1fr;
    flex: 1;
    overflow: hidden;
    gap: 0;
  }

  /* =========================================================
     LEFT PANEL — Poses & Animations
  ========================================================= */
  .left-panel {
    background: var(--panel);
    border-right: 1px solid var(--border);
    display: flex;
    flex-direction: column;
    overflow: hidden;
  }
  .panel-section {
    padding: 14px 14px 0;
    flex-shrink: 0;
  }
  .panel-section:last-child { padding-bottom: 14px; }
  .section-label {
    font-size: 10px; text-transform: uppercase; letter-spacing: 1.8px;
    color: var(--muted); font-weight: 700; margin-bottom: 8px;
    display: flex; align-items: center; gap: 6px;
  }
  .section-label::after { content:''; flex:1; height:1px; background: var(--border); }

  .pose-grid {
    display: grid; grid-template-columns: 1fr 1fr; gap: 6px; margin-bottom: 14px;
  }
  .pose-btn {
    background: var(--surface); border: 1px solid var(--border);
    border-radius: var(--radius-sm); padding: 10px 6px;
    font-size: 12px; font-weight: 600; color: var(--text);
    cursor: pointer; transition: all 0.15s;
    display: flex; flex-direction: column; align-items: center; gap: 4px;
  }
  .pose-btn .ico { font-size: 18px; }
  .pose-btn:hover { background: var(--surface2); border-color: var(--border2); transform: translateY(-1px); }
  .pose-btn:active { transform: scale(0.96); }

  /* Custom items list */
  .custom-list { overflow-y: auto; flex: 1; padding: 0 14px 14px; }
  .custom-item {
    display: flex; align-items: center; gap: 6px;
    background: var(--surface); border: 1px solid var(--border);
    border-radius: var(--radius-sm); padding: 8px 10px; margin-bottom: 6px;
    cursor: pointer; transition: all 0.15s;
  }
  .custom-item:hover { background: var(--surface2); border-color: var(--border2); }
  .custom-item .item-name { flex: 1; font-size: 13px; font-weight: 600; }
  .custom-item .item-type { font-size: 10px; color: var(--muted); }
  .ci-btn {
    border: none; border-radius: 50%; width: 24px; height: 24px;
    cursor: pointer; font-size: 12px; display: flex; align-items: center; justify-content: center;
    flex-shrink: 0; transition: all 0.15s;
  }
  .ci-play  { background: rgba(122,90,240,0.2); color: var(--accent); }
  .ci-loop  { background: rgba(74,159,255,0.15); color: var(--blue); }
  .ci-loop.active { background: var(--green); color: #000; }
  .ci-del   { background: rgba(240,80,96,0.12); color: var(--red); }
  .ci-btn:hover { filter: brightness(1.3); }

  .empty-state { color: var(--muted); font-size: 12px; text-align: center; padding: 20px 0; }

  /* =========================================================
     CENTER PANEL — Joint Sliders
  ========================================================= */
  .center-panel {
    background: var(--bg);
    display: flex;
    flex-direction: column;
    overflow: hidden;
    padding: 16px;
    gap: 10px;
  }

  .joints-header {
    display: flex; align-items: center; justify-content: space-between;
  }
  .joints-title { font-size: 13px; font-weight: 700; }
  .home-btn {
    background: var(--surface); border: 1px solid var(--border);
    border-radius: var(--radius-sm); padding: 5px 12px; font-size: 11px;
    font-weight: 600; color: var(--text-dim); cursor: pointer;
  }
  .home-btn:hover { background: var(--surface2); }

  .joints-grid {
    display: flex; flex-direction: column; gap: 8px; flex: 1; overflow-y: auto;
  }

  .joint-row {
    display: grid; grid-template-columns: 36px 1fr 52px;
    align-items: center; gap: 10px;
    background: var(--panel); border: 1px solid var(--border);
    border-radius: var(--radius-sm); padding: 10px 14px;
    transition: border-color 0.15s;
  }
  .joint-row:hover { border-color: var(--border2); }
  .joint-row.foot { border-left: 3px solid rgba(74,159,255,0.4); }
  .joint-row.body { border-left: 3px solid rgba(122,90,240,0.4); }

  .joint-name { font-size: 13px; font-weight: 700; color: var(--text-dim); }
  .joint-name.foot { color: var(--blue); }
  .joint-name.body { color: var(--accent); }

  input[type="range"] {
    -webkit-appearance: none; width: 100%; height: 4px;
    background: var(--surface2); border-radius: 2px; outline: none; cursor: pointer;
    touch-action: none;   /* prevent mobile scroll hijacking drag */
    user-select: none;
  }
  input[type="range"]::-webkit-slider-thumb {
    -webkit-appearance: none; width: 16px; height: 16px;
    background: var(--accent); border-radius: 50%; cursor: pointer;
    box-shadow: 0 0 6px rgba(122,90,240,0.5);
    transition: box-shadow 0.15s;
  }
  input[type="range"].foot::-webkit-slider-thumb { background: var(--blue); box-shadow: 0 0 6px rgba(74,159,255,0.5); }
  input[type="range"]:active::-webkit-slider-thumb { box-shadow: 0 0 12px rgba(122,90,240,0.8); }

  input[type="number"] {
    width: 100%; background: var(--surface2); border: 1px solid var(--border);
    color: var(--text); border-radius: 6px; padding: 4px 6px; text-align: center;
    font-size: 12px; font-weight: 600;
  }
  input[type="number"]:focus { outline: none; border-color: var(--accent); }

  /* =========================================================
     RIGHT PANEL — Builder + Studio
  ========================================================= */
  .right-panel {
    background: var(--panel);
    border-left: 1px solid var(--border);
    display: flex;
    flex-direction: column;
    overflow: hidden;
    padding: 14px;
    gap: 14px;
  }

  .rp-label { font-size: 10px; text-transform: uppercase; letter-spacing: 1.8px; color: var(--muted); font-weight: 700; margin-bottom: 8px; }

  input[type="text"] {
    width: 100%; background: var(--surface); border: 1px solid var(--border);
    color: var(--text); border-radius: var(--radius-sm); padding: 9px 12px;
    font-size: 12px; font-weight: 500;
  }
  input[type="text"]:focus { outline: none; border-color: var(--accent); }

  .action-btn {
    width: 100%; padding: 10px; border: none; border-radius: var(--radius-sm);
    font-size: 12px; font-weight: 700; cursor: pointer; transition: all 0.15s;
    display: flex; align-items: center; justify-content: center; gap: 6px;
  }
  .action-btn.primary { background: var(--accent); color: white; }
  .action-btn.primary:hover { background: var(--accent2); }
  .action-btn.secondary { background: var(--surface); border: 1px solid var(--border); color: var(--text); }
  .action-btn.secondary:hover { background: var(--surface2); }
  .action-btn.danger { background: rgba(240,80,96,0.1); border: 1px solid rgba(240,80,96,0.3); color: var(--red); }
  .action-btn.danger:hover { background: rgba(240,80,96,0.2); }

  .frames-counter {
    text-align: center; font-size: 28px; font-weight: 800; color: var(--accent);
    background: var(--surface); border: 1px solid var(--border);
    border-radius: var(--radius-sm); padding: 8px;
  }
  .frames-counter span { display: block; font-size: 10px; font-weight: 600; color: var(--muted); margin-top: 2px; }

  .btn-row { display: grid; grid-template-columns: 1fr 1fr; gap: 6px; }

  .divider { height: 1px; background: var(--border); margin: 0; }

  /* =========================================================
     TOAST
  ========================================================= */
  #toast {
    position: fixed; bottom: -60px; left: 50%; transform: translateX(-50%);
    background: var(--surface2); color: var(--text); padding: 10px 22px;
    border-radius: 30px; font-size: 12px; font-weight: 600;
    box-shadow: 0 8px 24px rgba(0,0,0,0.6); border: 1px solid var(--border2);
    transition: bottom 0.35s cubic-bezier(0.175, 0.885, 0.32, 1.275); z-index: 999;
  }
  #toast.show { bottom: 16px; }

  /* =========================================================
     SCROLLBAR
  ========================================================= */
  ::-webkit-scrollbar { width: 4px; }
  ::-webkit-scrollbar-track { background: transparent; }
  ::-webkit-scrollbar-thumb { background: var(--border2); border-radius: 4px; }

  @media (max-width: 768px) {
    body { overflow: auto; }
    .controller { grid-template-columns: 1fr; grid-template-rows: auto; overflow: auto; }
    .center-panel { height: auto; }
    .left-panel, .right-panel { border: none; border-bottom: 1px solid var(--border); }
    .custom-list { max-height: 200px; }
  }
</style>
</head>
<body>

<!-- TOP BAR -->
<div class="topbar">
  <div class="topbar-logo">&#128375;</div>
  <div class="topbar-title">Sesame Controller</div>
  <div class="topbar-status">
    <div class="dot" id="status-dot"></div>
    <span id="status-text">Idle</span>
  </div>
  <div class="spacer"></div>
  <div class="topbar-mem">
    <div class="mem-bar"><div class="mem-fill" id="mem-fill"></div></div>
    <span id="mem-text">0%</span>
  </div>
  <button class="stop-btn" onclick="sendCmd('stop')">&#9209; STOP</button>
</div>

<!-- MAIN CONTROLLER -->
<div class="controller">

  <!-- LEFT: Poses & Animations -->
  <div class="left-panel">
    <div class="panel-section">
      <div class="section-label">Quick Poses</div>
      <div class="pose-grid">
        <button class="pose-btn" onclick="sendCmd('home')"><span class="ico">&#127968;</span>Home</button>
        <button class="pose-btn" onclick="sendCmd('x')"><span class="ico">&#10060;</span>Flat X</button>
      </div>
    </div>

    <div class="panel-section">
      <div class="section-label">Saved</div>
    </div>
    <div class="custom-list" id="custom-list">
      <div class="empty-state">Nothing saved yet.<br>Build poses & animations →</div>
    </div>
  </div>

  <!-- CENTER: Joint Sliders -->
  <div class="center-panel">
    <div class="joints-header">
      <div class="joints-title">Joint Control</div>
      <button class="home-btn" onclick="sendCmd('home')">Reset All</button>
    </div>
    <div class="joints-grid" id="sliders"></div>
  </div>

  <!-- RIGHT: Builder -->
  <div class="right-panel">

    <!-- Save Pose -->
    <div>
      <div class="rp-label">Save Pose</div>
      <input type="text" id="poseName" placeholder="Pose name..." style="margin-bottom:6px;">
      <button class="action-btn primary" onclick="savePose()">&#128190; Save Current Pose</button>
    </div>

    <div class="divider"></div>

    <!-- Animation Builder -->
    <div>
      <div class="rp-label">Animation Builder</div>
      <div class="frames-counter" id="frameCount">0 <span>frames</span></div>
      <div class="btn-row" style="margin-top:8px;">
        <button class="action-btn secondary" onclick="addFrame()">&#10133; Add Frame</button>
        <button class="action-btn danger" onclick="clearFrames()">&#128465; Clear</button>
      </div>
    </div>

    <div>
      <input type="text" id="animName" placeholder="Animation name..." style="margin-bottom:6px;">
      <button class="action-btn primary" onclick="saveAnim()">&#128190; Save Animation</button>
    </div>

    <div class="divider"></div>

    <!-- Memory -->
    <div style="margin-top:auto;">
      <div class="rp-label">Flash Memory</div>
      <div style="display:flex; justify-content:space-between; font-size:11px; color:var(--muted); margin-bottom:6px;">
        <span>Storage used</span><span id="mem-text2">0%</span>
      </div>
      <div class="mem-bar" style="width:100%; height:8px; border-radius:4px; background:var(--surface2);">
        <div class="mem-fill" id="mem-fill2" style="height:100%; border-radius:4px;"></div>
      </div>
      <button class="action-btn danger" style="margin-top:10px;" onclick="wipeAll()">&#128293; Force Wipe Storage</button>
    </div>

  </div>
</div>

<div id="toast"></div>

<script>
  let angles = [90,90,90,90,90,90,90,90];
  let frames = [];
  let loopingAnim = null;

  const JOINTS = [
    {name:'R1', type:'body'}, {name:'R2', type:'body'},
    {name:'L1', type:'body'}, {name:'L2', type:'body'},
    {name:'R3', type:'foot'}, {name:'R4', type:'foot'},
    {name:'L3', type:'foot'}, {name:'L4', type:'foot'},
  ];

  // --- TOAST ---
  function toast(msg) {
    const t = document.getElementById('toast');
    t.innerText = msg; t.classList.add('show');
    clearTimeout(t._t);
    t._t = setTimeout(() => t.classList.remove('show'), 2000);
  }

  // --- API ---
  async function sendCmd(cmd) {
    toast(cmd === 'stop' ? 'Stopped!' : 'Command: ' + cmd);
    await fetch('/cmd?c=' + encodeURIComponent(cmd));
  }

  // Per-joint throttle timers
  const servoTimer = {};
  // Timestamp of last user interaction with any slider/number input
  let lastMoved = 0;

  function moveServo(index, val) {
    val = Math.max(0, Math.min(180, Math.round(+val)));
    if (isNaN(val)) return;
    lastMoved = Date.now(); // stamp every interaction
    angles[index] = val;
    const sl = document.getElementById(`sl-${index}`);
    const vl = document.getElementById(`vl-${index}`);
    if (sl) sl.value = val;
    if (vl) vl.value = val;
    // Throttle HTTP: max 1 request per 60ms per joint
    clearTimeout(servoTimer[index]);
    servoTimer[index] = setTimeout(() => {
      fetch(`/servo?i=${index}&a=${val}`);
    }, 60);
  }

  async function savePose() {
    const name = document.getElementById('poseName').value.trim();
    if (!name) return toast('Enter a pose name!');
    await fetch('/save_pose', {
      method: 'POST',
      headers: {'Content-Type': 'application/x-www-form-urlencoded'},
      body: `name=${encodeURIComponent(name)}`
    });
    toast('Pose saved: ' + name);
    document.getElementById('poseName').value = '';
    fetchCustom(); fetchMem();
  }

  function addFrame() {
    frames.push([...angles, 300]);
    document.getElementById('frameCount').innerHTML = frames.length + ' <span>frames</span>';
    toast('Frame ' + frames.length + ' added');
  }

  function clearFrames() {
    frames = [];
    document.getElementById('frameCount').innerHTML = '0 <span>frames</span>';
    toast('Frames cleared');
  }

  async function saveAnim() {
    const name = document.getElementById('animName').value.trim();
    if (!name || frames.length === 0) return toast('Name + frames required!');
    const payload = JSON.stringify(frames);
    if (payload.length > 20000) return toast('Too many frames! Max ~30 frames.');
    await fetch('/save_anim', {
      method: 'POST',
      headers: {'Content-Type': 'application/x-www-form-urlencoded'},
      body: `name=${encodeURIComponent(name)}&frames=${encodeURIComponent(payload)}`
    });
    toast('Animation saved: ' + name);
    clearFrames();
    document.getElementById('animName').value = '';
    fetchCustom(); fetchMem();
  }

  async function playItem(name, type) {
    toast('Playing: ' + name);
    await fetch(`/play_custom?name=${encodeURIComponent(name)}&type=${encodeURIComponent(type)}`, {method:'POST'});
  }

  async function toggleLoop(name, btn) {
    if (loopingAnim === name) {
      loopingAnim = null;
      btn.classList.remove('active');
      btn.title = 'Loop';
      await fetch('/cmd?c=stop');
      toast('Loop stopped');
    } else {
      if (loopingAnim) {
        // Deactivate previous loop button
        const prev = document.querySelector('.ci-loop.active');
        if (prev) prev.classList.remove('active');
        await fetch('/cmd?c=stop');
      }
      loopingAnim = name;
      btn.classList.add('active');
      btn.title = 'Stop loop';
      await fetch(`/play_custom?name=${encodeURIComponent(name)}&type=${encodeURIComponent('loop:animation')}`, {method:'POST'});
      toast('Looping: ' + name);
    }
  }

  async function deleteItem(name, type) {
    if (!confirm('Delete "' + name + '"?')) return;
    await fetch(`/delete_custom?name=${encodeURIComponent(name)}&type=${encodeURIComponent(type)}`);
    if (loopingAnim === name) { loopingAnim = null; await fetch('/cmd?c=stop'); }
    toast('Deleted: ' + name);
    fetchCustom(); fetchMem();
  }

  // --- FETCH STATUS ---
  async function fetchStatus() {
    try {
      const d = await (await fetch('/status')).json();
      const dot = document.getElementById('status-dot');
      const txt = document.getElementById('status-text');
      if (d.busy) { dot.classList.add('busy'); txt.innerText = d.last || 'Running'; }
      else { dot.classList.remove('busy'); txt.innerText = 'Idle'; }

      // Only sync sliders if user hasn't touched anything in the last 2 seconds
      if (Date.now() - lastMoved > 2000) {
        d.angles.forEach((v, i) => {
          angles[i] = v;
          const sl = document.getElementById('sl-'+i);
          const vl = document.getElementById('vl-'+i);
          if (sl) sl.value = v;
          if (vl) vl.value = v;
        });
      }
    } catch(e) {}
    setTimeout(fetchStatus, 800);
  }

  // --- FETCH MEMORY ---
  async function fetchMem() {
    try {
      const d = await (await fetch('/storage')).json();
      const pct = d.used.toFixed(1);
      document.getElementById('mem-fill').style.width = pct + '%';
      document.getElementById('mem-text').innerText = pct + '%';
      document.getElementById('mem-fill2').style.width = pct + '%';
      document.getElementById('mem-text2').innerText = pct + '%';
    } catch(e) {}
  }

  // --- FETCH CUSTOM ITEMS ---
  async function fetchCustom() {
    try {
      const d = await (await fetch('/custom')).json();
      const list = document.getElementById('custom-list');

      if (!d.poses.length && !d.animations.length) {
        list.innerHTML = '<div class="empty-state">Nothing saved yet.<br>Build poses &amp; animations &#8594;</div>';
        return;
      }

      let html = '';

      if (d.poses.length) {
        html += '<div style="font-size:10px;text-transform:uppercase;letter-spacing:1.5px;color:var(--muted);font-weight:700;padding:6px 0 4px;">Poses</div>';
        d.poses.forEach(p => {
          html += `
            <div class="custom-item" onclick="playItem('${p}','pose')">
              <span style="font-size:14px;">&#128059;</span>
              <span class="item-name">${p}</span>
              <button class="ci-btn ci-del" onclick="event.stopPropagation();deleteItem('${p}','pose')" title="Delete">&times;</button>
            </div>`;
        });
      }

      if (d.animations.length) {
        html += '<div style="font-size:10px;text-transform:uppercase;letter-spacing:1.5px;color:var(--muted);font-weight:700;padding:10px 0 4px;">Animations</div>';
        d.animations.forEach(a => {
          const isLooping = loopingAnim === a;
          html += `
            <div class="custom-item" onclick="playItem('${a}','animation')">
              <span style="font-size:14px;">&#127916;</span>
              <span class="item-name">${a}</span>
              <button class="ci-btn ci-loop ${isLooping ? 'active' : ''}" onclick="event.stopPropagation();toggleLoop('${a}',this)" title="${isLooping ? 'Stop loop' : 'Loop'}">&#128257;</button>
              <button class="ci-btn ci-del" onclick="event.stopPropagation();deleteItem('${a}','animation')" title="Delete">&times;</button>
            </div>`;
        });
      }

      list.innerHTML = html;
    } catch(e) {}
  }

  // --- BUILD SLIDERS ---
  function buildSliders() {
    const container = document.getElementById('sliders');
    container.innerHTML = JOINTS.map((j, i) => `
      <div class="joint-row ${j.type}">
        <div class="joint-name ${j.type}">${j.name}</div>
        <input type="range" id="sl-${i}" class="${j.type}" min="0" max="180" value="90"
          onmousedown="lastMoved=Date.now()"
          ontouchstart="lastMoved=Date.now()"
          oninput="moveServo(${i}, this.value)">
        <input type="number" id="vl-${i}" min="0" max="180" value="90"
          onfocus="lastMoved=Date.now()"
          oninput="lastMoved=Date.now()"
          onchange="moveServo(${i}, this.value)"
          onkeydown="if(event.key==='Enter'){moveServo(${i},this.value);this.blur();}">
      </div>
    `).join('');
  }

  async function wipeAll() {
    if (!confirm('⚠️ This will delete ALL saved poses and animations permanently. Are you sure?')) return;
    await fetch('/wipe');
    loopingAnim = null;
    toast('Storage wiped!');
    fetchCustom();
    fetchMem();
  }

  buildSliders();
  fetchCustom();
  fetchStatus();
  fetchMem();
</script>
</body>
</html>
)rawliteral";
