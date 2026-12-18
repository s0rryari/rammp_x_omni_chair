#pragma once

// The page served at http://192.168.5.1. The S3's Wi-Fi has no internet, so
// everything is inline: no chart libraries from a CDN.
static const char kWebPage[] = R"rawpage(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>OmniChair debug logger</title>
<style>
.viz-root {
  color-scheme: light;
  --page: #f9f9f7; --surface-1: #fcfcfb; --border: rgba(11,11,11,0.10);
  --text-primary: #0b0b0b; --text-secondary: #52514e; --text-muted: #898781;
  --grid: #e1e0d9; --axis: #c3c2b7;
  --series-1: #2a78d6; --series-2: #eb6834; --series-3: #1baf7a;
  --good: #0ca30c; --warning: #fab219; --critical: #d03b3b;
  --button: #2a78d6; --button-text: #ffffff;
}
@media (prefers-color-scheme: dark) {
  .viz-root {
    color-scheme: dark;
    --page: #0d0d0d; --surface-1: #1a1a19; --border: rgba(255,255,255,0.10);
    --text-primary: #ffffff; --text-secondary: #c3c2b7; --text-muted: #898781;
    --grid: #2c2c2a; --axis: #383835;
    --series-1: #3987e5; --series-2: #d95926; --series-3: #199e70;
    --button: #3987e5;
  }
}
* { box-sizing: border-box; }
[hidden] { display: none !important; }
body { margin: 0; background: var(--page); color: var(--text-primary);
  font: 14px/1.4 system-ui, -apple-system, "Segoe UI", sans-serif; }
main { max-width: 1200px; margin: 0 auto; padding: 16px; }
header { display: flex; align-items: center; justify-content: space-between; gap: 12px; margin-bottom: 12px; }
h1 { font-size: 20px; margin: 0; }
h2 { font-size: 15px; margin: 0 0 8px; }
.card { background: var(--surface-1); border: 1px solid var(--border); border-radius: 8px; padding: 14px; margin-bottom: 16px; }
.grid2 { display: grid; grid-template-columns: minmax(0, 1.5fr) minmax(0, 1fr); gap: 16px; }
@media (max-width: 900px) { .grid2 { grid-template-columns: minmax(0, 1fr); } }
.row { display: flex; flex-wrap: wrap; align-items: center; gap: 8px; }
input[type=text], input[type=number] { font: inherit; padding: 7px 9px; border-radius: 6px;
  border: 1px solid var(--axis); background: var(--surface-1); color: var(--text-primary); }
input[type=text] { min-width: 260px; }
input[type=number] { width: 80px; }
button { font: inherit; padding: 7px 14px; border-radius: 6px; border: 1px solid var(--axis);
  background: var(--surface-1); color: var(--text-primary); cursor: pointer; }
button.primary { background: var(--button); border-color: var(--button); color: var(--button-text); }
button:disabled { opacity: 0.45; cursor: default; }
.pill { display: inline-flex; align-items: center; gap: 6px; padding: 3px 10px; border-radius: 999px;
  border: 1px solid var(--border); color: var(--text-secondary); font-size: 13px; white-space: nowrap; }
.icon { font-size: 11px; }
.msg { min-height: 20px; margin-top: 8px; color: var(--text-secondary); }
.msg.error { color: var(--critical); }
.muted { color: var(--text-muted); }
.small { font-size: 12px; }
table { border-collapse: collapse; width: 100%; font-variant-numeric: tabular-nums; }
th, td { text-align: right; padding: 3px 8px; border-bottom: 1px solid var(--grid); white-space: nowrap; }
th:first-child, td:first-child { text-align: left; }
th { color: var(--text-secondary); font-weight: 600; }
.stats td:last-child { font-weight: 600; }
.chart-wrap { position: relative; }
canvas { display: block; width: 100%; }
#traj { aspect-ratio: 1 / 1; }
.series-chart { height: 180px; }
.legend { display: flex; flex-wrap: wrap; gap: 14px; margin-bottom: 6px; color: var(--text-secondary); font-size: 13px; }
.legend span.sw { display: inline-block; width: 14px; height: 2px; border-radius: 1px; vertical-align: middle; margin-right: 6px; }
.legend b { color: var(--text-primary); font-weight: 600; font-variant-numeric: tabular-nums; margin-left: 4px; }
.tooltip { position: absolute; pointer-events: none; background: var(--surface-1); border: 1px solid var(--border);
  border-radius: 6px; padding: 6px 8px; font-size: 12px; box-shadow: 0 2px 8px rgba(0,0,0,0.15);
  display: none; white-space: nowrap; font-variant-numeric: tabular-nums; z-index: 2; }
.tooltip .sw { display: inline-block; width: 10px; height: 2px; vertical-align: middle; margin-right: 5px; }
.note { font-size: 12px; color: var(--text-muted); margin-top: 8px; }
.settings label { color: var(--text-secondary); }
.grid-even { display: grid; grid-template-columns: minmax(0, 1fr) minmax(0, 1fr); gap: 16px; }
@media (max-width: 900px) { .grid-even { grid-template-columns: minmax(0, 1fr); } }
.scroll-x { overflow-x: auto; }
select { font: inherit; padding: 6px 8px; border-radius: 6px; border: 1px solid var(--axis);
  background: var(--surface-1); color: var(--text-primary); }
</style>
</head>
<body class="viz-root">
<main>
  <header>
    <h1>OmniChair debug logger</h1>
    <span id="link" class="pill"><span class="icon">&#9675;</span><span>Connecting&hellip;</span></span>
  </header>

  <section class="card">
    <h2>Debugging session</h2>
    <div class="row">
      <input id="title" type="text" maxlength="32" placeholder="Session title, e.g. forward test 1">
      <button id="start" class="primary">Enable debugging</button>
      <button id="stop" disabled>Disable &amp; download CSV</button>
      <span id="rec" class="pill" hidden><span class="icon" style="color: var(--critical)">&#9679;</span><span id="recText">REC</span></span>
    </div>
    <div id="msg" class="msg"></div>
    <div class="note">The session is recorded in this page only: keep the tab open until it
      downloads. Rows sent while the Wi-Fi is down are lost.</div>
    <div id="linkNote" class="note"></div>
  </section>

  <div class="grid2">
    <section class="card">
      <h2>Trajectory</h2>
      <div class="legend">
        <span><span class="sw" style="background: var(--series-1)"></span>Path since reset</span>
        <span><span class="sw" style="background: var(--axis)"></span>Straight-line reference (start heading)</span>
      </div>
      <div class="chart-wrap">
        <canvas id="traj"></canvas>
        <div id="trajTip" class="tooltip"></div>
      </div>
      <div id="trajNote" class="note"></div>
    </section>

    <div>
      <section class="card">
        <h2>Veer</h2>
        <table class="stats">
          <tr><td>Forward</td><td id="sFwd">&ndash;</td></tr>
          <tr><td>Right</td><td id="sRight">&ndash;</td></tr>
          <tr><td>Heading change</td><td id="sHead">&ndash;</td></tr>
          <tr><td>Distance travelled</td><td id="sDist">&ndash;</td></tr>
          <tr><td>Veer</td><td id="sVeer">&ndash;</td></tr>
        </table>
        <div class="row" style="margin-top: 10px">
          <button id="reset">Reset trajectory</button>
          <span class="muted small">Also resets when debugging is enabled.</span>
        </div>
      </section>

      <section class="card settings">
        <h2>Trajectory settings</h2>
        <div class="row"><label for="source">Path from</label>
          <select id="source">
            <option value="enc">Wheel encoders (measured)</option>
            <option value="cmd">Commanded speed (estimate)</option>
          </select></div>
        <div class="row" style="margin-top: 6px"><label for="speed">Speed at 100% motor power</label>
          <input id="speed" type="number" step="0.1" min="0.1"> <span class="muted">m/s, commanded path only</span></div>
        <div class="row" style="margin-top: 6px"><label><input id="flipStrafe" type="checkbox"> Flip strafe direction</label></div>
        <div class="row"><label><input id="flipYaw" type="checkbox"> Flip turn direction (IMU mounted reversed)</label></div>
        <div class="note">Check the flips by strafing right and turning right: both should draw to
          the right. Changing a setting redraws the path since the last reset.</div>
      </section>

      <section class="card">
        <h2>Live values</h2>
        <table class="stats">
          <tr><td>t_ms (P4 clock)</td><td id="vT">&ndash;</td></tr>
          <tr><td>Joystick x (right +)</td><td id="vX">&ndash;</td></tr>
          <tr><td>Joystick y (forward +)</td><td id="vY">&ndash;</td></tr>
          <tr><td>Joystick z (twist, clockwise +)</td><td id="vZ">&ndash;</td></tr>
          <tr><td>IMU yaw</td><td id="vYaw">&ndash;</td></tr>
          <tr><td>Commanded strafe / forward</td><td id="vCmd">&ndash;</td></tr>
        </table>
      </section>
    </div>
  </div>

  <div class="grid-even">
    <section class="card">
      <h2>Measured chair velocity (wheel encoders)</h2>
      <table class="stats">
        <tr><td>Overall speed</td><td id="mSpeed">&ndash;</td></tr>
        <tr><td>Forward (vy)</td><td id="mFwd">&ndash;</td></tr>
        <tr><td>Strafe (vx, right +)</td><td id="mRight">&ndash;</td></tr>
        <tr><td>Direction of travel</td><td id="mDir">&ndash;</td></tr>
        <tr><td>Turn rate (encoders)</td><td id="mTurn">&ndash;</td></tr>
      </table>
    </section>
    <section class="card">
      <h2>Wheels</h2>
      <table>
        <thead><tr><th>Wheel</th><th>Encoder (counts)</th><th>Speed (m/s)</th></tr></thead>
        <tbody>
          <tr><td>Front (MCP1 M2)</td><td id="eF">&ndash;</td><td id="wF">&ndash;</td></tr>
          <tr><td>Rear left (MCP2 M1)</td><td id="eL">&ndash;</td><td id="wL">&ndash;</td></tr>
          <tr><td>Rear right (MCP1 M1)</td><td id="eR">&ndash;</td><td id="wR">&ndash;</td></tr>
        </tbody>
      </table>
      <div class="note">As the RoboClaws report them: + = that motor's forward direction.</div>
    </section>
  </div>

  <section class="card">
    <h2>Joystick</h2>
    <div class="legend">
      <span><span class="sw" style="background: var(--series-1)"></span>x (right +)<b id="lX">&ndash;</b></span>
      <span><span class="sw" style="background: var(--series-2)"></span>y (forward +)<b id="lY">&ndash;</b></span>
      <span><span class="sw" style="background: var(--series-3)"></span>z (twist)<b id="lZ">&ndash;</b></span>
    </div>
    <div class="chart-wrap">
      <canvas id="joy" class="series-chart"></canvas>
      <div id="joyTip" class="tooltip"></div>
    </div>
  </section>

  <section class="card">
    <h2>Measured velocity (m/s)</h2>
    <div class="legend">
      <span><span class="sw" style="background: var(--series-1)"></span>Overall speed<b id="lS">&ndash;</b></span>
      <span><span class="sw" style="background: var(--series-2)"></span>Forward<b id="lF">&ndash;</b></span>
      <span><span class="sw" style="background: var(--series-3)"></span>Strafe (right +)<b id="lR">&ndash;</b></span>
    </div>
    <div class="chart-wrap">
      <canvas id="vel" class="series-chart"></canvas>
      <div id="velTip" class="tooltip"></div>
    </div>
  </section>

  <section class="card">
    <h2>Heading change since reset (&deg;, right +)</h2>
    <div class="chart-wrap">
      <canvas id="head" class="series-chart"></canvas>
      <div id="headTip" class="tooltip"></div>
    </div>
  </section>

  <section class="card">
    <h2>Latest rows</h2>
    <div class="scroll-x">
      <table>
        <thead><tr id="rowsHead"></tr></thead>
        <tbody id="rows"></tbody>
      </table>
    </div>
  </section>
</main>

<script>
const $ = (id) => document.getElementById(id);
const WINDOW_MS = 10000;     // time-series charts show the last 10 s
const MAX_TRAJ_ROWS = 180000; // ~1 h at 50 Hz kept for redrawing after a settings change

// ---------- settings (kept in the browser) ----------
const settings = { source: 'enc', speed: 1.0, flipStrafe: false, flipYaw: false };
try { Object.assign(settings, JSON.parse(localStorage.getItem('omnichair-settings') || '{}')); } catch (e) {}
$('source').value = settings.source;
$('speed').value = settings.speed;
$('flipStrafe').checked = settings.flipStrafe;
$('flipYaw').checked = settings.flipYaw;
function saveSettings() {
  settings.source = $('source').value;
  settings.speed = parseFloat($('speed').value) > 0 ? parseFloat($('speed').value) : 1.0;
  settings.flipStrafe = $('flipStrafe').checked;
  settings.flipYaw = $('flipYaw').checked;
  localStorage.setItem('omnichair-settings', JSON.stringify(settings));
  trajNote();
  rebuildTrajectory();
  updateText();
}
function trajNote() {
  $('trajNote').textContent = settings.source === 'enc'
    ? 'Measured wheel velocity integrated along the IMU heading. Up = the heading at reset.'
    : 'Estimated by integrating the commanded speed along the IMU heading: shows veer from the ' +
      'chair rotating, not wheel slip. Up = the heading at reset.';
}
trajNote();
['source', 'speed', 'flipStrafe', 'flipYaw'].forEach((id) => $(id).addEventListener('change', saveSettings));

// ---------- data ----------
let trajRows = [];   // rows since the last reset, to redraw the path when settings change
let pose = newPose();
let samples = [];    // last ~12 s for the time-series charts
let recent = [];     // last rows for the table
let latest = null;
let dirty = true;

function wrap180(d) { while (d > 180) d -= 360; while (d < -180) d += 360; return d; }
function newPose() { return { x: 0, y: 0, h: 0, dist: 0, yaw0: null, lastT: null, t0: null, pts: [{ x: 0, y: 0, t: 0, h: 0 }] }; }

// Dead reckoning: heading from the IMU (relative to the first reading), velocity from the
// wheel encoders or the commanded speed. x = right, y = forward, relative to the pose at reset.
function stepPose(p, r) {
  if (p.t0 === null) p.t0 = r.t;
  if (!Number.isNaN(r.yaw)) {
    if (p.yaw0 === null) p.yaw0 = r.yaw;
    p.h = wrap180((r.yaw - p.yaw0) * (settings.flipYaw ? -1 : 1));
  }
  if (p.lastT !== null) {
    let dt = (r.t - p.lastT) / 1000;
    if (dt < 0 || dt > 0.25) dt = 0; // P4 restarted or rows were lost: don't jump
    const enc = settings.source === 'enc';
    const fwd = enc ? r.mvy : r.vy * settings.speed;
    const right = (enc ? r.mvx : r.vx * settings.speed) * (settings.flipStrafe ? -1 : 1);
    const a = p.h * Math.PI / 180;
    const dx = (fwd * Math.sin(a) + right * Math.cos(a)) * dt;
    const dy = (fwd * Math.cos(a) - right * Math.sin(a)) * dt;
    p.x += dx; p.y += dy; p.dist += Math.hypot(dx, dy);
    const last = p.pts[p.pts.length - 1];
    if (Math.hypot(p.x - last.x, p.y - last.y) > 0.005)
      p.pts.push({ x: p.x, y: p.y, t: (r.t - p.t0) / 1000, h: p.h });
  }
  p.lastT = r.t;
}
function rebuildTrajectory() { pose = newPose(); for (const r of trajRows) stepPose(pose, r); dirty = true; }
function resetTrajectory() { trajRows = []; rebuildTrajectory(); }

function handleRow(line) {
  const f = line.split(',');
  if (f.length !== 17) return;
  const r = { line, t: +f[0], jx: +f[1], jy: +f[2], jz: +f[3], yaw: f[4] === '' ? NaN : +f[4], vx: +f[5], vy: +f[6],
    ef: +f[7], el: +f[8], er: +f[9], wf: +f[10], wl: +f[11], wr: +f[12],
    mvx: +f[13], mvy: +f[14], mw: +f[15], sp: +f[16] };
  if (trajRows.length < MAX_TRAJ_ROWS) trajRows.push(r);
  stepPose(pose, r);
  samples.push({ t: r.t, jx: r.jx, jy: r.jy, jz: r.jz, h: pose.h, sp: r.sp, fwd: r.mvy, right: right(r) });
  while (samples.length && (samples[0].t < r.t - WINDOW_MS - 2000 || samples[0].t > r.t)) samples.shift();
  recent.push(r);
  if (recent.length > 12) recent.shift();
  if (rec) {
    if (rec.t0 === null) rec.t0 = r.t;
    else if (r.t - rec.lastT > 200) rec.gaps++; // rows missing: Wi-Fi or UART dropped them
    rec.lastT = r.t;
    rec.lines.push((r.t - rec.t0) + line.slice(line.indexOf(','))); // t_ms from session start
  }
  latest = r;
}

// ---------- server events ----------
function connect() {
  const es = new EventSource('/events');
  es.addEventListener('rows', (e) => {
    for (const line of e.data.split(';')) handleRow(line);
    dirty = true;
    updateText();
    updateRec();
  });
  es.addEventListener('status', (e) => applyStatus(JSON.parse(e.data)));
  es.onerror = () => setLink('critical', '&#9650;', 'Logger not reachable, retrying');
}
function setLink(level, icon, text) {
  $('link').innerHTML = '<span class="icon" style="color: var(--' + level + ')">' + icon + '</span><span>' + text + '</span>';
}
function applyStatus(s) {
  if (s.link_age_ms < 1000) setLink('good', '&#9679;', 'Chair data live');
  else setLink('warning', '&#9650;', 'No data from the chair');
  $('linkNote').textContent = s.bad_rows ? s.bad_rows + ' malformed lines from the P4 (check wiring / baud)' : '';
}

// ---------- debugging session: recorded in this page only, nothing is kept on the S3 ----------
const CSV_HEADER = 't_ms,joy_x,joy_y,joy_z,yaw_deg,vx_cmd,vy_cmd,' +
  'enc_front,enc_rl,enc_rr,spd_front,spd_rl,spd_rr,vx_meas,vy_meas,omega_meas,speed';
$('rowsHead').innerHTML = CSV_HEADER.split(',').map((h) => '<th>' + h + '</th>').join('');
let rec = null; // { name, lines, t0, lastT, gaps } while debugging is enabled

function showMsg(text, error) { $('msg').textContent = text; $('msg').className = error ? 'msg error' : 'msg'; }
// Title -> file name: letters, digits, '-' and '_' only ("forward test 1" -> forward_test_1.csv)
function fileName(title) {
  const base = title.replace(/\s+/g, '_').replace(/[^A-Za-z0-9_-]/g, '').replace(/^_+|_+$/g, '').slice(0, 32);
  return base ? base + '.csv' : '';
}
function updateRec() {
  $('rec').hidden = !rec;
  $('start').disabled = !!rec;
  $('title').disabled = !!rec;
  $('stop').disabled = !rec;
  if (rec) $('recText').textContent = 'REC ' + rec.name + ' · ' + rec.lines.length.toLocaleString() + ' rows' +
    (rec.gaps ? ' · ' + rec.gaps + (rec.gaps === 1 ? ' gap' : ' gaps') : '');
}
function startDebug() {
  const title = $('title').value.trim();
  if (!title) { showMsg('Enter a title for this session first.', true); $('title').focus(); return; }
  const name = fileName(title);
  if (!name) { showMsg('The title needs at least one letter or number.', true); return; }
  rec = { name, lines: [], t0: null, lastT: null, gaps: 0 };
  resetTrajectory();
  showMsg('Recording ' + name + '. Disable debugging to download it.');
  updateRec();
}
function stopDebug() {
  if (!rec) return;
  const blob = new Blob([CSV_HEADER + '\n' + rec.lines.join('\n') + '\n'], { type: 'text/csv' });
  const a = document.createElement('a');
  a.href = URL.createObjectURL(blob);
  a.download = rec.name;
  document.body.appendChild(a); a.click(); a.remove();
  setTimeout(() => URL.revokeObjectURL(a.href), 10000);
  showMsg('Downloaded ' + rec.name + ' (' + rec.lines.length.toLocaleString() + ' rows' +
    (rec.gaps ? ', ' + rec.gaps + (rec.gaps === 1 ? ' gap' : ' gaps') + ' where rows were lost' : '') + ').');
  rec = null;
  $('title').value = '';
  updateRec();
}
// Closing or reloading the tab would lose the session: ask first.
window.addEventListener('beforeunload', (e) => { if (rec) { e.preventDefault(); e.returnValue = ''; } });
$('start').onclick = startDebug;
$('stop').onclick = stopDebug;
$('title').addEventListener('keydown', (e) => { if (e.key === 'Enter') startDebug(); });
$('reset').onclick = resetTrajectory;

// ---------- text readouts ----------
const f2 = (v) => (Number.isFinite(v) ? v.toFixed(2) : '–');
function veerText(p) {
  if (p.dist < 0.05) return '–';
  const fwd = p.y, right = p.x;
  if (Math.abs(fwd) >= Math.abs(right)) { // forward / back run: sideways offset is the veer
    const ang = Math.abs(Math.atan2(right, Math.abs(fwd)) * 180 / Math.PI);
    return f2(Math.abs(right)) + ' m ' + (right >= 0 ? 'right' : 'left') + ' over ' + f2(Math.abs(fwd)) + ' m (' + ang.toFixed(1) + '°)';
  }
  // strafe run: forward / back offset is the veer
  const ang = Math.abs(Math.atan2(fwd, Math.abs(right)) * 180 / Math.PI);
  return f2(Math.abs(fwd)) + ' m ' + (fwd >= 0 ? 'forward' : 'back') + ' over ' + f2(Math.abs(right)) + ' m (' + ang.toFixed(1) + '°)';
}
const right = (r) => r.mvx * (settings.flipStrafe ? -1 : 1); // measured strafe, right +
function updateText() {
  $('sFwd').textContent = f2(pose.y) + ' m';
  $('sRight').textContent = f2(pose.x) + ' m';
  $('sHead').textContent = pose.h.toFixed(1) + '°';
  $('sDist').textContent = f2(pose.dist) + ' m';
  $('sVeer').textContent = veerText(pose);
  if (!latest) return;
  $('vT').textContent = latest.t;
  $('vX').textContent = latest.jx.toFixed(3); $('lX').textContent = latest.jx.toFixed(2);
  $('vY').textContent = latest.jy.toFixed(3); $('lY').textContent = latest.jy.toFixed(2);
  $('vZ').textContent = latest.jz.toFixed(3); $('lZ').textContent = latest.jz.toFixed(2);
  $('vYaw').textContent = Number.isNaN(latest.yaw) ? 'no reading' : latest.yaw.toFixed(1) + '°';
  $('vCmd').textContent = (latest.vx * 100).toFixed(0) + '% / ' + (latest.vy * 100).toFixed(0) + '%';
  const rt = right(latest), f3 = (v) => v.toFixed(3);
  $('mSpeed').textContent = f3(latest.sp) + ' m/s';
  $('mFwd').textContent = f3(latest.mvy) + ' m/s';
  $('mRight').textContent = f3(rt) + ' m/s';
  if (latest.sp < 0.02) $('mDir').textContent = 'stopped';
  else {
    const dir = Math.atan2(rt, latest.mvy) * 180 / Math.PI; // 0 = straight ahead
    $('mDir').textContent = Math.abs(dir).toFixed(1) + '\u00b0 ' + (dir >= 0 ? 'right' : 'left') + ' of straight ahead';
  }
  $('mTurn').textContent = (latest.mw * 180 / Math.PI).toFixed(1) + '\u00b0/s';
  $('eF').textContent = latest.ef.toLocaleString(); $('wF').textContent = f3(latest.wf);
  $('eL').textContent = latest.el.toLocaleString(); $('wL').textContent = f3(latest.wl);
  $('eR').textContent = latest.er.toLocaleString(); $('wR').textContent = f3(latest.wr);
  $('lS').textContent = latest.sp.toFixed(2); $('lF').textContent = latest.mvy.toFixed(2); $('lR').textContent = rt.toFixed(2);
  $('rows').innerHTML = recent.slice().reverse().map((r) =>
    '<tr>' + r.line.split(',').map((v) => '<td>' + v + '</td>').join('') + '</tr>').join('');
}

// ---------- drawing ----------
const hover = {};
function colors() {
  const cs = getComputedStyle(document.body);
  const v = (n) => cs.getPropertyValue(n).trim();
  return { surface: v('--surface-1'), text: v('--text-secondary'), muted: v('--text-muted'), grid: v('--grid'),
    axis: v('--axis'), s1: v('--series-1'), s2: v('--series-2'), s3: v('--series-3') };
}
function setup(c) {
  const dpr = window.devicePixelRatio || 1;
  const w = c.clientWidth, h = c.clientHeight;
  if (c.width !== Math.round(w * dpr) || c.height !== Math.round(h * dpr)) { c.width = Math.round(w * dpr); c.height = Math.round(h * dpr); }
  const ctx = c.getContext('2d');
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  ctx.clearRect(0, 0, w, h);
  ctx.font = '11px system-ui, -apple-system, "Segoe UI", sans-serif';
  return { ctx, w, h };
}
function hline(ctx, x1, x2, y) { ctx.beginPath(); ctx.moveTo(x1, Math.round(y) + 0.5); ctx.lineTo(x2, Math.round(y) + 0.5); ctx.stroke(); }
function vline(ctx, x, y1, y2) { ctx.beginPath(); ctx.moveTo(Math.round(x) + 0.5, y1); ctx.lineTo(Math.round(x) + 0.5, y2); ctx.stroke(); }
function niceStep(x) { const p = Math.pow(10, Math.floor(Math.log10(x))); const n = x / p; return (n <= 1 ? 1 : n <= 2 ? 2 : n <= 5 ? 5 : 10) * p; }
function dot(ctx, x, y, color, surface) {
  ctx.beginPath(); ctx.arc(x, y, 4, 0, 2 * Math.PI);
  ctx.fillStyle = color; ctx.fill(); ctx.lineWidth = 2; ctx.strokeStyle = surface; ctx.stroke();
}
function showTip(tip, canvas, x, y, html) {
  tip.innerHTML = html; tip.style.display = 'block';
  const w = tip.offsetWidth, h = tip.offsetHeight;
  tip.style.left = Math.min(Math.max(0, x + 12), canvas.clientWidth - w) + 'px';
  tip.style.top = Math.max(0, y - h - 8) + 'px';
}
const sw = (color) => '<span class="sw" style="background:' + color + '"></span>';

function drawTrajectory(C) {
  const c = $('traj'), tip = $('trajTip');
  const { ctx, w, h } = setup(c);
  const pts = pose.pts.concat([{ x: pose.x, y: pose.y }]);
  let minX = 0, maxX = 0, minY = 0, maxY = 0;
  for (const p of pts) { minX = Math.min(minX, p.x); maxX = Math.max(maxX, p.x); minY = Math.min(minY, p.y); maxY = Math.max(maxY, p.y); }
  const span = Math.max(maxX - minX, maxY - minY, 2) * 1.2; // same scale on both axes, at least 2 m
  const cx = (minX + maxX) / 2, cy = (minY + maxY) / 2;
  const pad = 28, size = Math.min(w, h) - 2 * pad, k = size / span;
  const X = (x) => w / 2 + (x - cx) * k;
  const Y = (y) => h / 2 - (y - cy) * k;

  // grid in metres
  const step = niceStep(span / 6);
  ctx.lineWidth = 1; ctx.strokeStyle = C.grid; ctx.fillStyle = C.muted;
  ctx.textAlign = 'center'; ctx.textBaseline = 'top';
  for (let gx = Math.ceil((cx - span / 2) / step) * step; gx <= cx + span / 2; gx += step) {
    vline(ctx, X(gx), 0, h - 16); ctx.fillText(+gx.toFixed(2) + ' m', X(gx), h - 13);
  }
  ctx.textAlign = 'left'; ctx.textBaseline = 'middle';
  for (let gy = Math.ceil((cy - span / 2) / step) * step; gy <= cy + span / 2; gy += step) {
    hline(ctx, 0, w, Y(gy)); ctx.fillText(+gy.toFixed(2) + ' m', 4, Y(gy) - 7);
  }

  // straight-line references through the start: start heading (vertical) and strafe axis
  ctx.strokeStyle = C.axis; ctx.lineWidth = 1.5; ctx.setLineDash([6, 5]);
  vline(ctx, X(0), 0, h - 16); hline(ctx, 0, w, Y(0));
  ctx.setLineDash([]);

  // path
  ctx.strokeStyle = C.s1; ctx.lineWidth = 2; ctx.lineJoin = 'round'; ctx.lineCap = 'round';
  ctx.beginPath();
  pts.forEach((p, i) => (i ? ctx.lineTo(X(p.x), Y(p.y)) : ctx.moveTo(X(p.x), Y(p.y))));
  ctx.stroke();

  // start (hollow) and current position with a heading arrow
  ctx.beginPath(); ctx.arc(X(0), Y(0), 5, 0, 2 * Math.PI);
  ctx.fillStyle = C.surface; ctx.fill(); ctx.lineWidth = 2; ctx.strokeStyle = C.text; ctx.stroke();
  const a = pose.h * Math.PI / 180, px = X(pose.x), py = Y(pose.y);
  ctx.strokeStyle = C.s1; ctx.lineWidth = 2;
  ctx.beginPath(); ctx.moveTo(px, py); ctx.lineTo(px + 22 * Math.sin(a), py - 22 * Math.cos(a)); ctx.stroke();
  dot(ctx, px, py, C.s1, C.surface);

  // hover: nearest recorded point
  const hv = hover.traj;
  tip.style.display = 'none';
  if (hv && pose.pts.length > 1) {
    let best = null, bestD = 16;
    for (const p of pose.pts) { const d = Math.hypot(X(p.x) - hv.x, Y(p.y) - hv.y); if (d < bestD) { bestD = d; best = p; } }
    if (best) {
      dot(ctx, X(best.x), Y(best.y), C.s1, C.surface);
      showTip(tip, c, X(best.x), Y(best.y), 't = ' + best.t.toFixed(1) + ' s<br>forward ' + f2(best.y) +
        ' m<br>right ' + f2(best.x) + ' m<br>heading ' + best.h.toFixed(1) + '°');
    }
  }
}

function drawSeries(id, series, yMin, yMax, ticks, fmt, C) {
  const c = $(id), tip = $(id + 'Tip');
  const { ctx, w, h } = setup(c);
  const pad = { l: 44, r: 10, t: 8, b: 20 };
  const pw = w - pad.l - pad.r, ph = h - pad.t - pad.b;
  const tNow = samples.length ? samples[samples.length - 1].t : 0;
  const t0 = tNow - WINDOW_MS;
  const X = (t) => pad.l + (t - t0) / WINDOW_MS * pw;
  const Y = (v) => pad.t + (yMax - Math.max(yMin, Math.min(yMax, v))) / (yMax - yMin) * ph;

  ctx.lineWidth = 1; ctx.fillStyle = C.muted; ctx.textAlign = 'right'; ctx.textBaseline = 'middle';
  for (const v of ticks) { ctx.strokeStyle = v === 0 ? C.axis : C.grid; hline(ctx, pad.l, w - pad.r, Y(v)); ctx.fillText(fmt(v), pad.l - 6, Y(v)); }
  ctx.textAlign = 'center'; ctx.textBaseline = 'top';
  for (let s = -10; s <= 0; s += 2) ctx.fillText(s === 0 ? 'now' : s + ' s', X(tNow + s * 1000), h - pad.b + 5);

  for (const s of series) {
    ctx.strokeStyle = s.color; ctx.lineWidth = 2; ctx.lineJoin = 'round'; ctx.beginPath();
    let first = true;
    for (const p of samples) { if (p.t < t0) continue; const x = X(p.t), y = Y(s.get(p)); if (first) { ctx.moveTo(x, y); first = false; } else ctx.lineTo(x, y); }
    ctx.stroke();
  }

  const hv = hover[id];
  tip.style.display = 'none';
  if (hv && samples.length && hv.x >= pad.l) {
    const tH = t0 + (hv.x - pad.l) / pw * WINDOW_MS;
    let p = samples[0];
    for (const q of samples) if (Math.abs(q.t - tH) < Math.abs(p.t - tH)) p = q;
    ctx.strokeStyle = C.axis; ctx.lineWidth = 1; vline(ctx, X(p.t), pad.t, h - pad.b);
    for (const s of series) dot(ctx, X(p.t), Y(s.get(p)), s.color, C.surface);
    showTip(tip, c, X(p.t), hv.y, ((p.t - tNow) / 1000).toFixed(2) + ' s<br>' +
      series.map((s) => sw(s.color) + s.name + ' <b>' + fmt(s.get(p), true) + '</b>').join('<br>'));
  }
}

function drawAll() {
  const C = colors();
  drawTrajectory(C);
  drawSeries('joy', [
    { name: 'x', color: C.s1, get: (p) => p.jx },
    { name: 'y', color: C.s2, get: (p) => p.jy },
    { name: 'z', color: C.s3, get: (p) => p.jz },
  ], -1, 1, [-1, -0.5, 0, 0.5, 1], (v, exact) => (exact ? v.toFixed(2) : String(v)), C);

  let mv = 0.5; // m/s, grows with the data
  for (const p of samples) mv = Math.max(mv, Math.abs(p.sp) * 1.2, Math.abs(p.fwd) * 1.2, Math.abs(p.right) * 1.2);
  const vstep = niceStep(mv / 2), vtop = Math.ceil(mv / vstep) * vstep, vticks = [];
  for (let v = -vtop; v <= vtop + 1e-9; v += vstep) vticks.push(+v.toFixed(6));
  drawSeries('vel', [
    { name: 'speed', color: C.s1, get: (p) => p.sp },
    { name: 'forward', color: C.s2, get: (p) => p.fwd },
    { name: 'strafe', color: C.s3, get: (p) => p.right },
  ], -vtop, vtop, vticks, (v, exact) => (exact ? v.toFixed(3) : String(v)), C);

  let m = 5;
  for (const p of samples) m = Math.max(m, Math.abs(p.h) * 1.2);
  const step = niceStep(m / 2), top = Math.ceil(m / step) * step, ticks = [];
  for (let v = -top; v <= top + 1e-9; v += step) ticks.push(+v.toFixed(6));
  drawSeries('head', [{ name: 'heading', color: C.s1, get: (p) => p.h }], -top, top, ticks,
    (v, exact) => (exact ? v.toFixed(1) : String(v)) + '°', C);
}

for (const id of ['traj', 'joy', 'vel', 'head']) {
  const c = $(id);
  c.addEventListener('mousemove', (e) => { const r = c.getBoundingClientRect(); hover[id] = { x: e.clientX - r.left, y: e.clientY - r.top }; dirty = true; });
  c.addEventListener('mouseleave', () => { hover[id] = null; dirty = true; });
}
window.addEventListener('resize', () => (dirty = true));
window.matchMedia('(prefers-color-scheme: dark)').addEventListener('change', () => (dirty = true));
(function frame() { if (dirty) { dirty = false; drawAll(); } requestAnimationFrame(frame); })();

updateText();
updateRec();
connect();
</script>
</body>
</html>
)rawpage";
