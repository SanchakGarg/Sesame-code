// ═══════════════════════════════════════════════════════════════
//  SESAME CONTROLLER — app.js
//  All animations/poses stored in localStorage.
//  ESP32 is a pure HTTP executor — no storage on device.
// ═══════════════════════════════════════════════════════════════

// ─── STATE ───────────────────────────────────────────────────
let sesameIP    = '';
let angles      = [90,90,90,90,90,90,90,90];
let frames      = [];
let loopingItem = null;   // name of currently looping animation, or null

const JOINTS = [
  { name:'R1', type:'body' }, { name:'R2', type:'body' },
  { name:'L1', type:'body' }, { name:'L2', type:'body' },
  { name:'R3', type:'foot' }, { name:'R4', type:'foot' },
  { name:'L3', type:'foot' }, { name:'L4', type:'foot' },
];

const LS_IP    = 'sesame_ip';
const LS_POSES = 'sesame_poses';
const LS_ANIMS = 'sesame_anims';

// ─── STORAGE HELPERS ─────────────────────────────────────────
function getPoses()      { return JSON.parse(localStorage.getItem(LS_POSES) || '{}'); }
function getAnims()      { return JSON.parse(localStorage.getItem(LS_ANIMS) || '{}'); }
function savePoses(obj)  { localStorage.setItem(LS_POSES, JSON.stringify(obj)); }
function saveAnims(obj)  { localStorage.setItem(LS_ANIMS, JSON.stringify(obj)); }

// ─── TOAST ───────────────────────────────────────────────────
let toastTimer;
function toast(msg, dur = 2000) {
  const t = document.getElementById('toast');
  t.textContent = msg;
  t.classList.add('show');
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => t.classList.remove('show'), dur);
}

// ─── HTTP HELPERS ─────────────────────────────────────────────
function url(path) { return `http://${sesameIP}${path}`; }

// Safe fetch with timeout (AbortSignal.timeout not on all browsers)
function fetchWithTimeout(resource, options = {}, ms = 5000) {
  const controller = new AbortController();
  const id = setTimeout(() => controller.abort(), ms);
  return fetch(resource, { ...options, signal: controller.signal })
    .finally(() => clearTimeout(id));
}

// Always consume the body to prevent Chrome socket exhaustion (max 6 connections)
async function get(path) {
  const r = await fetchWithTimeout(url(path), {}, 4000);
  const text = await r.text();
  try { return JSON.parse(text); } catch(e) { return text; }
}

async function post(path, body) {
  const r = await fetchWithTimeout(url(path), {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(body),
  }, 8000);
  const text = await r.text();
  try { return JSON.parse(text); } catch(e) { return text; }
}

// ─── CONNECTION ───────────────────────────────────────────────
async function connect() {
  const input = document.getElementById('ip-input').value.trim();
  const status = document.getElementById('connect-status');
  if (!input) { status.textContent = 'Enter an IP address.'; status.className = 'connect-status error'; return; }

  status.textContent = 'Connecting...'; status.className = 'connect-status';
  sesameIP = input;

  try {
    const d = await get('/status');
    localStorage.setItem(LS_IP, input);
    status.textContent = '✓ Connected!'; status.className = 'connect-status ok';
    angles = d.angles || angles;
    setTimeout(showController, 400);
  } catch(e) {
    status.textContent = '✗ Cannot reach Sesame at ' + input;
    status.className = 'connect-status error';
    sesameIP = '';
  }
}

function disconnect() {
  sesameIP = '';
  loopingItem = null;
  document.getElementById('controller').style.display = 'none';
  document.getElementById('connect-screen').style.display = 'flex';
  document.getElementById('connect-status').textContent = '';
  stopPolling();
}

function showController() {
  document.getElementById('connect-screen').style.display = 'none';
  document.getElementById('controller').style.display = 'flex';
  document.getElementById('topbar-ip').textContent = sesameIP;
  buildSliders();
  renderSaved();
  startPolling();
}

// ─── STATUS POLLING ───────────────────────────────────────────
let pollTimer;
let lastMoved      = 0;
let isSliderActive = false; // true while any slider pointer is held down

function startPolling() { pollTimer = setInterval(pollStatus, 1000); }
function stopPolling()  { clearInterval(pollTimer); }

async function pollStatus() {
  if (!sesameIP) return;
  try {
    const d = await get('/status');
    const dot = document.getElementById('status-dot');
    const txt = document.getElementById('status-text');

    if (d.busy) {
      dot.className = 'status-dot busy';
      txt.textContent = d.last || 'Running';
      document.title = loopingItem
        ? `🔁 ${loopingItem} — Sesame`
        : `▶ ${d.last || 'Playing'} — Sesame`;
    } else {
      dot.className = 'status-dot';
      txt.textContent = loopingItem ? `Looping: ${loopingItem}` : 'Idle';
      document.title = loopingItem
        ? `🔁 ${loopingItem} — Sesame`
        : '🕷️ Sesame Controller';
    }

    // Sync sliders:
    // - If ESP32 is busy with a built-in command (not a local custom animation)
    // - Or if idle and user hasn't touched sliders for 3s
    const isLocalPlaying = localPlayFrames !== null;
    const shouldSync = (d.busy && !isLocalPlaying) || (!isSliderActive && Date.now() - lastMoved > 3000);

    if (shouldSync && d.angles) {
      d.angles.forEach((v, i) => {
        angles[i] = v; // store real servo value
        const disp = bodyToDisplay(i, v); // convert to display value for UI
        const sl = document.getElementById('sl-'+i);
        const vl = document.getElementById('vl-'+i);
        if (sl) sl.value = disp;
        if (vl) vl.value = disp;
      });
    }
  } catch(e) {
    document.getElementById('status-dot').className = 'status-dot offline';
    document.getElementById('status-text').textContent = 'Offline';
    document.title = '⚠ Offline — Sesame';
  }
}

// ─── LOCAL UI ANIMATION PLAYBACK ──────────────────────────────
let localPlayTimer = null;
let localPlayFrames = null;
let localLooping = false;
let currentLocalFrame = 0;

function startLocalPlay(framesToPlay, loop) {
  stopLocalPlay();
  localPlayFrames = framesToPlay;
  localLooping = loop;
  currentLocalFrame = 0;
  playNextLocalFrame();
}

function playNextLocalFrame() {
  if (!localPlayFrames || localPlayFrames.length === 0) return;

  const frame = localPlayFrames[currentLocalFrame];

  // Update UI sliders immediately
  for (let i = 0; i < 8; i++) {
    angles[i] = frame[i];
    const sl = document.getElementById('sl-'+i);
    const vl = document.getElementById('vl-'+i);
    if (sl) sl.value = frame[i];
    if (vl) vl.value = frame[i];
  }

  const delay = frame[8] || 300;

  currentLocalFrame++;
  if (currentLocalFrame >= localPlayFrames.length) {
    if (localLooping) {
      currentLocalFrame = 0; // Wrap around for loop
    } else {
      localPlayFrames = null; // Finished
      return;
    }
  }

  localPlayTimer = setTimeout(playNextLocalFrame, delay);
}

function stopLocalPlay() {
  clearTimeout(localPlayTimer);
  localPlayFrames = null;
}

// ─── SERVO CONTROL ───────────────────────────────────────────
const pendingServoAngles = {}; // queues the latest dragged angle
const servoInFlight      = {}; // prevents overlapping requests per joint

async function flushServo(index) {
  if (servoInFlight[index]) return; // wait for current fetch to finish
  if (pendingServoAngles[index] == null) return; // nothing pending

  servoInFlight[index] = true;

  while (pendingServoAngles[index] != null) {
    const valToSend = pendingServoAngles[index];
    pendingServoAngles[index] = null; // consume it

    try {
      // 2-second timeout so it doesn't hang forever if ESP32 takes a moment
      const controller = new AbortController();
      const timeoutId = setTimeout(() => controller.abort(), 2000);
      const res = await fetch(url(`/servo?i=${index}&a=${valToSend}`), { signal: controller.signal });
      await res.text(); // CRITICAL: consume the body to free the TCP socket!
      clearTimeout(timeoutId);
    } catch (e) {} // ignore aborts/network errors
  }

  servoInFlight[index] = false;
}

function moveServo(index, val) {
  const maxDisp = JOINTS[index].type === 'body' ? 90 : 180;
  val = Math.max(0, Math.min(maxDisp, Math.round(+val)));
  if (isNaN(val)) return;
  lastMoved = Date.now();

  // angles[] always holds the real servo value (90–180 for body, 0–180 for foot)
  angles[index] = displayToServo(index, val);

  // Stop local playback if user manually moves a slider
  if (localPlayFrames) stopLocalPlay();

  const sl = document.getElementById('sl-'+index);
  const vl = document.getElementById('vl-'+index);

  // CRITICAL: Do NOT re-assign slider value if it already matches.
  // Doing so while the user is actively dragging breaks the browser's native drag and causes UI stutter!
  if (sl && sl.value != val) sl.value = val;
  if (vl && vl.value != val) vl.value = val;

  // Queue the servo value and process it sequentially
  pendingServoAngles[index] = angles[index];
  flushServo(index);
}

// ─── BUILT-IN COMMANDS ────────────────────────────────────────
async function sendCmd(cmd) {
  try {
    await get('/cmd?c=' + encodeURIComponent(cmd));
    toast('▶ ' + cmd);
  } catch(e) { toast('⚠ Command failed'); }
}

async function stopRobot() {
  loopingItem = null;
  stopLocalPlay();
  renderSaved(); // update loop button state
  try { await get('/stop'); } catch(e) {}
  toast('⏹ Stopped');
}

async function disengageServos() {
  loopingItem = null;
  stopLocalPlay();
  renderSaved();
  try { await get('/cmd?c=disengage'); } catch(e) {}
  toast('💤 Servos disengaged');
}

// ─── SAVE POSE ────────────────────────────────────────────────
function savePose() {
  const name = document.getElementById('pose-name').value.trim();
  if (!name) return toast('Enter a pose name!');
  const poses = getPoses();
  poses[name] = [...angles];
  savePoses(poses);
  document.getElementById('pose-name').value = '';
  renderSaved();
  toast('💾 Pose saved: ' + name);
}

// ─── FRAME BUILDER ────────────────────────────────────────────
function addFrame() {
  const delay = parseInt(document.getElementById('frame-delay').value) || 300;
  frames.push([...angles, delay]);
  updateFrameCount();
  toast('+ Frame ' + frames.length);
}

function clearFrames() {
  frames = [];
  updateFrameCount();
}

function updateFrameCount() {
  document.getElementById('frame-count').innerHTML =
    frames.length + '<small>frames</small>';
}

function saveAnimation() {
  const name = document.getElementById('anim-name').value.trim();
  if (!name)           return toast('Enter an animation name!');
  if (!frames.length)  return toast('Add some frames first!');
  const payload = JSON.stringify(frames);
  if (payload.length > 20000) return toast('Too many frames (max ~30)!');
  const anims = getAnims();
  anims[name] = { frames: JSON.parse(payload), created: Date.now() };
  saveAnims(anims);
  document.getElementById('anim-name').value = '';
  clearFrames();
  renderSaved();
  toast('💾 Animation saved: ' + name);
}

// ─── PLAY ─────────────────────────────────────────────────────
async function playPose(name) {
  const poses = getPoses();
  if (!poses[name]) return;
  // A pose is a single frame, we send it with a 500ms hold
  const frame = [...poses[name], 500];
  try {
    await post('/play', [frame]);
    toast('▶ ' + name);
    startLocalPlay([frame], false);
  } catch(e) { toast('⚠ Play failed'); }
}

async function playAnimation(name) {
  const anims = getAnims();
  if (!anims[name]) return;
  try {
    await post('/play', anims[name].frames);
    toast('▶ ' + name);
    startLocalPlay(anims[name].frames, false);
  } catch(e) { toast('⚠ Play failed'); }
}

async function toggleLoop(name) {
  if (loopingItem === name) {
    // Stop loop
    loopingItem = null;
    stopLocalPlay();
    renderSaved();
    try { await get('/stop'); } catch(e) {}
    toast('⏹ Loop stopped');
  } else {
    const anims = getAnims();
    if (!anims[name]) return;
    // Stop any current loop first
    if (loopingItem) {
      stopLocalPlay();
      try { await get('/stop'); } catch(e) {}
    }
    loopingItem = name;
    renderSaved();
    try {
      await post('/loop', anims[name].frames);
      toast('🔁 Looping: ' + name);
      startLocalPlay(anims[name].frames, true);
    } catch(e) {
      loopingItem = null;
      stopLocalPlay();
      renderSaved();
      toast('⚠ Loop failed');
    }
  }
}

// ─── DELETE ───────────────────────────────────────────────────
function deleteItem(name, type) {
  if (!confirm(`Delete "${name}"?`)) return;
  if (type === 'pose') {
    const p = getPoses(); delete p[name]; savePoses(p);
  } else {
    const a = getAnims(); delete a[name]; saveAnims(a);
    if (loopingItem === name) { loopingItem = null; get('/stop').catch(()=>{}); }
  }
  renderSaved();
  toast('🗑 Deleted: ' + name);
}

// ─── EXPORT / IMPORT ─────────────────────────────────────────
function exportData() {
  const data = { poses: getPoses(), animations: getAnims() };
  const blob = new Blob([JSON.stringify(data, null, 2)], { type:'application/json' });
  const a = document.createElement('a');
  a.href = URL.createObjectURL(blob);
  a.download = 'sesame-animations.json';
  a.click();
  toast('📁 Exported!');
}

function importData(e) {
  const file = e.target.files[0];
  if (!file) return;
  const reader = new FileReader();
  reader.onload = ev => {
    try {
      const data = JSON.parse(ev.target.result);
      if (data.poses)      savePoses(data.poses);
      if (data.animations) saveAnims(data.animations);
      renderSaved();
      toast('📁 Imported!');
    } catch(_) { toast('⚠ Invalid file'); }
  };
  reader.readAsText(file);
  e.target.value = '';
}

// ─── RENDER SAVED ITEMS ───────────────────────────────────────
function renderSaved() {
  const container = document.getElementById('saved-list');
  const poses = getPoses();
  const anims = getAnims();
  const pNames = Object.keys(poses);
  const aNames = Object.keys(anims);

  if (!pNames.length && !aNames.length) {
    container.innerHTML = '<div class="empty-msg">Nothing saved yet.<br>Build poses &amp; animations →</div>';
    return;
  }

  let html = '';

  if (pNames.length) {
    html += '<div class="saved-section-label">Poses</div>';
    pNames.forEach(name => {
      html += `<div class="saved-item" onclick="playPose('${esc(name)}')">
        <span class="item-icon">🐻</span>
        <span class="item-name">${esc(name)}</span>
        <span class="item-type">POSE</span>
        <button class="ic-btn" onclick="event.stopPropagation();deleteItem('${esc(name)}','pose')" title="Delete">✕</button>
      </div>`;
    });
  }

  if (aNames.length) {
    html += '<div class="saved-section-label">Animations</div>';
    aNames.forEach(name => {
      const isLooping = loopingItem === name;
      html += `<div class="saved-item" onclick="playAnimation('${esc(name)}')">
        <span class="item-icon">🎬</span>
        <span class="item-name">${esc(name)}</span>
        <span class="item-type">ANIM</span>
        <button class="ic-btn ${isLooping ? 'loop-active' : ''}"
          onclick="event.stopPropagation();toggleLoop('${esc(name)}')"
          title="${isLooping ? 'Stop loop' : 'Loop'}">🔁</button>
        <button class="ic-btn" onclick="event.stopPropagation();deleteItem('${esc(name)}','animation')" title="Delete">✕</button>
      </div>`;
    });
  }

  container.innerHTML = html;
}

// escape for use in onclick attrs
function esc(s) { return s.replace(/'/g, "\\'").replace(/"/g, '&quot;'); }

// ─── BUILD SLIDERS ────────────────────────────────────────────
// Body joints: slider shows 0–90, wire value is display+90 (so 0→90, 90→180)
function bodyToDisplay(i, servoVal) { return JOINTS[i].type === 'body' ? servoVal - 90 : servoVal; }
function displayToServo(i, dispVal) { return JOINTS[i].type === 'body' ? +dispVal + 90 : +dispVal; }

function buildSliders() {
  const container = document.getElementById('sliders');
  container.innerHTML = JOINTS.map((j, i) => {
    const max  = j.type === 'body' ? 90 : 180;
    const disp = bodyToDisplay(i, angles[i]);
    return `
    <div class="joint-row">
      <div class="joint-label ${j.type}">${j.name}</div>
      <input type="range" id="sl-${i}" class="${j.type}" min="0" max="${max}" value="${disp}"
        oninput="moveServo(${i},this.value)">
      <input type="number" id="vl-${i}" min="0" max="${max}" value="${disp}"
        onfocus="lastMoved=Date.now()" oninput="lastMoved=Date.now()"
        onchange="moveServo(${i},this.value)"
        onkeydown="if(event.key==='Enter'){moveServo(${i},this.value);this.blur();}">
    </div>`;
  }).join('');

  // Use proper event listeners for drag tracking — more reliable than inline handlers
  container.querySelectorAll('input[type=range]').forEach(sl => {
    sl.addEventListener('pointerdown', (e) => {
      isSliderActive = true;
      lastMoved = Date.now();
      // NOTE: do NOT call setPointerCapture on native range inputs —
      // the browser already handles pointer capture internally for drag.
      // Calling it manually fights with the browser and breaks the drag.
    });
    sl.addEventListener('pointermove', (e) => {
      if (isSliderActive) lastMoved = Date.now();
    });
  });

  document.addEventListener('pointerup', () => {
    if (isSliderActive) {
      isSliderActive = false;
      lastMoved = Date.now();
    }
  });

  document.addEventListener('pointercancel', () => {
    if (isSliderActive) {
      isSliderActive = false;
      lastMoved = Date.now();
    }
  });
}

// ─── INIT ─────────────────────────────────────────────────────
window.addEventListener('DOMContentLoaded', () => {
  // Pre-fill saved IP
  const savedIP = localStorage.getItem(LS_IP);
  if (savedIP) document.getElementById('ip-input').value = savedIP;

  // Enter key on IP input
  document.getElementById('ip-input').addEventListener('keydown', e => {
    if (e.key === 'Enter') connect();
  });
});
