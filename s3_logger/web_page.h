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
  --series-1: #2a78d6; --series-2: #eb6834; --series-3: #1baf7a; --series-4: #eda100;
  --good: #0ca30c; --warning: #fab219; --critical: #d03b3b;
  --button: #2a78d6; --button-text: #ffffff;
}
@media (prefers-color-scheme: dark) {
  .viz-root {
    color-scheme: dark;
    --page: #0d0d0d; --surface-1: #1a1a19; --border: rgba(255,255,255,0.10);
    --text-primary: #ffffff; --text-secondary: #c3c2b7; --text-muted: #898781;
    --grid: #2c2c2a; --axis: #383835;
    --series-1: #3987e5; --series-2: #d95926; --series-3: #199e70; --series-4: #c98500;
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
.yaw-hero { display: flex; align-items: center; gap: 24px; flex-wrap: wrap; }
#compass { width: 140px; height: 140px; flex: none; }
.hero-label { color: var(--text-secondary); font-size: 13px; }
.hero { font-size: 48px; font-weight: 600; line-height: 1.1; }
.yaw-stats { width: auto; min-width: 300px; margin-left: auto; }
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

  <section class="card">
    <h2>IMU yaw</h2>
    <div class="yaw-hero">
      <canvas id="compass" aria-label="Compass showing the IMU yaw"></canvas>
      <div>
        <div class="hero-label">Current heading (clockwise +)</div>
        <div id="yawBig" class="hero">&ndash;</div>
        <div id="yawState" class="small"></div>
      </div>
      <table class="stats yaw-stats">
        <tr><td>Change since reset (right +)</td><td id="yawDelta">&ndash;</td></tr>
        <tr><td>Turn rate (IMU)</td><td id="yawRate">&ndash;</td></tr>
        <tr><td>Turn rate (encoders)</td><td id="yawEnc">&ndash;</td></tr>
      </table>
    </div>
    <div class="note">Needle: current yaw. Dashed line: the heading at the last trajectory reset.</div>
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
    </section>

    <div>
      <section class="card">
        <h2>Veer</h2>
        <table class="stats">
          <tr><td>Heading change since reset</td><td id="sHead">&ndash;</td></tr>
          <tr><td>Distance travelled</td><td id="sDist">&ndash;</td></tr>
          <tr><td>Veer, pure forward/back</td><td id="sVeerFb">&ndash;</td></tr>
          <tr><td>Veer, pure strafe</td><td id="sVeerSt">&ndash;</td></tr>
        </table>
        <div class="note">Veer = how much the heading turned during the latest pure forward/back
          or pure strafe movement (only that joystick axis pushed, no turn). It updates live
          while the movement lasts (marked &ldquo;now&rdquo;), then holds until the next one.</div>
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
        <div id="sourceNote" class="note" style="margin-top: 4px"></div>
        <div class="row" style="margin-top: 6px"><label for="speed">Speed at 100% motor power</label>
          <input id="speed" type="number" step="0.1" min="0.1"> <span class="muted">m/s</span></div>
        <div class="note" style="margin-top: 4px">Only used when Path from is &ldquo;Commanded speed&rdquo;.
          The commands are a share of full motor power (e.g. 45%), not a speed, so they're
          multiplied by this number to draw the path in metres. Enter how fast the chair goes, in
          m/s, at 100% power: drive straight and divide the measured Forward (vy) by the commanded
          forward, e.g. 0.50 m/s &divide; 0.45 &asymp; 1.11. It doesn't affect the encoder path, the
          CSV or the chair.</div>
        <div class="row" style="margin-top: 6px"><label><input id="flipStrafe" type="checkbox"> Flip strafe direction</label></div>
        <div class="row"><label><input id="flipYaw" type="checkbox"> Flip turn direction (IMU mounted reversed)</label></div>
        <div class="note">Either way, the path is that velocity integrated along the IMU heading;
          up on the map is the heading at the last reset. Check the flips by strafing right and
          turning right: both should draw to the right. Changing a setting redraws the path since
          the last reset.</div>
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
        <div class="note">Commanded strafe / forward are the CSV columns vx_cmd / vy_cmd, shown as
          % of full motor power: what the P4 tells the chair to do (joystick after deadband,
          smoothing and drive profile), not measured motion.</div>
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
    <h2>IMU yaw vs joystick</h2>
    <div class="note" style="margin: 0 0 8px">Both panels share the time axis: hover either one to read
      all four values. Shown whether or not heading hold is active.</div>
    <div class="legend">
      <span><span class="sw" style="background: var(--series-4)"></span>IMU yaw<b id="lYaw">&ndash;</b></span>
    </div>
    <div class="chart-wrap">
      <canvas id="yaw" class="series-chart"></canvas>
      <div id="yawTip" class="tooltip"></div>
    </div>
    <div class="legend" style="margin-top: 12px">
      <span><span class="sw" style="background: var(--series-1)"></span>x (right +)<b id="lX">&ndash;</b></span>
      <span><span class="sw" style="background: var(--series-2)"></span>y (forward +)<b id="lY">&ndash;</b></span>
      <span><span class="sw" style="background: var(--series-3)"></span>z (twist)<b id="lZ">&ndash;</b></span>
    </div>
    <div class="chart-wrap">
      <canvas id="joy" class="series-chart"></canvas>
      <div id="joyTip" class="tooltip"></div>
    </div>
  </section>

  <div class="grid-even">
    <section class="card">
      <h2>Measured velocity (m/s)</h2>
      <div class="legend">
        <span><span class="sw" style="background: var(--series-2)"></span>Forward<b id="lF">&ndash;</b></span>
        <span><span class="sw" style="background: var(--series-3)"></span>Strafe (right +)<b id="lR">&ndash;</b></span>
      </div>
      <div class="chart-wrap">
        <canvas id="vel" class="series-chart"></canvas>
        <div id="velTip" class="tooltip"></div>
      </div>
    </section>
    <section class="card">
      <h2>Overall speed (m/s)</h2>
      <div class="legend">
        <span><span class="sw" style="background: var(--series-1)"></span>Overall speed<b id="lS">&ndash;</b></span>
      </div>
      <div class="chart-wrap">
        <canvas id="spd" class="series-chart"></canvas>
        <div id="spdTip" class="tooltip"></div>
      </div>
    </section>
  </div>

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
  sourceNote();
  rebuildTrajectory();
  updateText();
}
function sourceNote() {
  // explains the selected "Path from" choice, under the drop-down
  $('sourceNote').textContent = settings.source === 'enc'
    ? 'Wheel encoders: what the chair actually did, worked out from the three wheel speeds ' +
      '(vx_meas, vy_meas). Wheel slip and a weak or lagging wheel show up in the path.'
    : 'Commanded speed: what the P4’s controller asked the motors to do, i.e. the strafe and ' +
      'forward command after the joystick deadband, filters, acceleration limits and drive profile ' +
      '(vx_cmd, vy_cmd, the same values as “Commanded strafe / forward” under Live values). ' +
      'They are a share of full motor power, so they are multiplied by the speed below to get m/s. ' +
      'The path shows where the chair would have gone if every wheel did exactly as told: wheel ' +
      'slip or a weak wheel don’t appear, only heading changes from the IMU do. Compare it ' +
      'with the encoder path to see how far the real motion differs from the command.';
}
sourceNote();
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
function resetTrajectory() { trajRows = []; veer = newVeer(); rebuildTrajectory(); updateText(); }

// ---------- veer: heading change during pure forward/back and pure strafe ----------
// "Pure" mirrors the P4's heading-hold test (pure_y / pure_x in apply_stick()), using the
// logged joystick with the same deadbands as kStick*Deadband in OmniChair_system.hpp.
const DB_X = 0.20, DB_Y = 0.20, DB_Z = 0.40;
let veer = newVeer();
function newVeer() { return { cur: null, fb: null, st: null }; } // current, latest fwd/back, latest strafe
function motionType(r) {
  const x = Math.abs(r.jx) >= DB_X, y = Math.abs(r.jy) >= DB_Y, z = Math.abs(r.jz) >= DB_Z;
  if (y && !x && !z) return 'fb';
  // Strafe is joy z in wheelchair mode and joy x in omni mode; the other one turns. Exactly
  // one of them, plus a strafe command (a pure turn has none), means a pure strafe.
  if (!y && x !== z && r.vx !== 0) return 'st';
  return null;
}
function stepVeer(r) {
  const type = motionType(r), c = veer.cur;
  // the movement ended, or rows were lost / the P4 restarted: close it
  if (c && (type !== c.type || r.t < c.lastT || r.t - c.lastT > 250)) veer.cur = null;
  if (!type) return;
  if (!veer.cur) {
    if (Number.isNaN(r.yaw)) return; // start on a good heading
    veer.cur = { type, yaw0: r.yaw, yawLast: r.yaw, lastT: r.t, dist: 0 };
    veer[type] = veer.cur;
  }
  const s = veer.cur;
  s.dist += Math.abs(r.sp) * (r.t - s.lastT) / 1000;
  s.lastT = r.t;
  if (!Number.isNaN(r.yaw)) s.yawLast = r.yaw;
}

function handleRow(line) {
  const f = line.split(',');
  if (f.length !== 17) return;
  const r = { line, t: +f[0], jx: +f[1], jy: +f[2], jz: +f[3], yaw: f[4] === '' ? NaN : +f[4], vx: +f[5], vy: +f[6],
    ef: +f[7], el: +f[8], er: +f[9], wf: +f[10], wl: +f[11], wr: +f[12],
    mvx: +f[13], mvy: +f[14], mw: +f[15], sp: +f[16] };
  if (trajRows.length < MAX_TRAJ_ROWS) trajRows.push(r);
  stepPose(pose, r);
  stepVeer(r);
  samples.push({ t: r.t, jx: r.jx, jy: r.jy, jz: r.jz, yaw: r.yaw, h: pose.h, sp: r.sp, fwd: r.mvy, right: right(r) });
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
// e.g. "2.3° right over 3.40 m (now)": heading change during one pure movement
function veerText(s) {
  if (!s) return '–';
  const off = wrap180(s.yawLast - s.yaw0) * (settings.flipYaw ? -1 : 1);
  return Math.abs(off).toFixed(1) + '° ' + (Math.abs(off) < 0.05 ? '' : off > 0 ? 'right ' : 'left ') +
    'over ' + f2(s.dist) + ' m' + (s === veer.cur ? ' (now)' : '');
}
const right = (r) => r.mvx * (settings.flipStrafe ? -1 : 1); // measured strafe, right +
function updateText() {
  $('sHead').textContent = pose.h.toFixed(1) + '°';
  $('sDist').textContent = f2(pose.dist) + ' m';
  $('sVeerFb').textContent = veerText(veer.fb);
  $('sVeerSt').textContent = veerText(veer.st);
  if (!latest) return;
  $('vT').textContent = latest.t;
  $('vX').textContent = latest.jx.toFixed(3); $('lX').textContent = latest.jx.toFixed(2);
  $('vY').textContent = latest.jy.toFixed(3); $('lY').textContent = latest.jy.toFixed(2);
  $('vZ').textContent = latest.jz.toFixed(3); $('lZ').textContent = latest.jz.toFixed(2);
  $('vYaw').textContent = Number.isNaN(latest.yaw) ? 'no reading' : latest.yaw.toFixed(1) + '°';
  const y = latest.yaw;
  $('yawBig').textContent = Number.isNaN(y) ? '\u2013' : y.toFixed(1) + '\u00b0';
  $('lYaw').textContent = Number.isNaN(y) ? '\u2013' : y.toFixed(1) + '\u00b0';
  $('yawState').innerHTML = Number.isNaN(y)
    ? '<span class="icon" style="color: var(--warning)">&#9650;</span> No IMU reading this tick' : '';
  $('yawDelta').textContent = (pose.h >= 0 ? '+' : '') + pose.h.toFixed(1) + '\u00b0';
  let old = null; // the last reading at least 0.5 s back, for the turn rate
  for (let i = samples.length - 1; i >= 0; i--) {
    const q = samples[i];
    if (latest.t - q.t >= 500 && !Number.isNaN(q.yaw)) { old = q; break; }
  }
  const rate = old && !Number.isNaN(y) ? wrap180(y - old.yaw) / ((latest.t - old.t) / 1000) : NaN;
  $('yawRate').textContent = Number.isFinite(rate) ? rate.toFixed(1) + '\u00b0/s' : '\u2013';
  $('yawEnc').textContent = (latest.mw * 180 / Math.PI).toFixed(1) + '\u00b0/s';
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
    axis: v('--axis'), s1: v('--series-1'), s2: v('--series-2'), s3: v('--series-3'), s4: v('--series-4') };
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

function drawCompass(C) {
  const c = $('compass');
  const { ctx, w, h } = setup(c);
  const cx = w / 2, cy = h / 2, r = Math.min(w, h) / 2 - 16;
  const at = (deg, rad) => [cx + rad * Math.sin(deg * Math.PI / 180), cy - rad * Math.cos(deg * Math.PI / 180)];
  ctx.strokeStyle = C.axis; ctx.lineWidth = 1.5;
  ctx.beginPath(); ctx.arc(cx, cy, r, 0, 2 * Math.PI); ctx.stroke();
  for (let d = 0; d < 360; d += 30) { // ticks, longer every 90 deg
    const [x1, y1] = at(d, d % 90 === 0 ? r - 9 : r - 5), [x2, y2] = at(d, r);
    ctx.beginPath(); ctx.moveTo(x1, y1); ctx.lineTo(x2, y2); ctx.stroke();
  }
  ctx.fillStyle = C.muted; ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
  for (const d of [0, 90, 180, 270]) { const [x, y] = at(d, r + 10); ctx.fillText(String(d), x, y); }
  if (pose.yaw0 !== null) { // heading at the last reset
    const [x, y] = at(pose.yaw0, r - 2);
    ctx.setLineDash([4, 4]); ctx.strokeStyle = C.muted; ctx.lineWidth = 1.5;
    ctx.beginPath(); ctx.moveTo(cx, cy); ctx.lineTo(x, y); ctx.stroke(); ctx.setLineDash([]);
  }
  if (latest && !Number.isNaN(latest.yaw)) {
    const [x, y] = at(latest.yaw, r - 12);
    ctx.strokeStyle = C.s4; ctx.lineWidth = 3; ctx.lineCap = 'round';
    ctx.beginPath(); ctx.moveTo(cx, cy); ctx.lineTo(x, y); ctx.stroke();
  }
  dot(ctx, cx, cy, latest && !Number.isNaN(latest.yaw) ? C.s4 : C.axis, C.surface);
}

// extra(p): more tooltip lines (another panel's values at the same time)
function drawSeries(id, series, yMin, yMax, ticks, fmt, C, extra) {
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
    for (const p of samples) {
      if (p.t < t0) continue;
      const v = s.get(p);
      if (!Number.isFinite(v)) { first = true; continue; } // no reading: leave a gap
      if (first) { ctx.moveTo(X(p.t), Y(v)); first = false; } else ctx.lineTo(X(p.t), Y(v));
    }
    ctx.stroke();
  }

  const hv = hover[id];
  tip.style.display = 'none';
  if (hv && samples.length && hv.x >= pad.l) {
    const tH = t0 + (hv.x - pad.l) / pw * WINDOW_MS;
    let p = samples[0];
    for (const q of samples) if (Math.abs(q.t - tH) < Math.abs(p.t - tH)) p = q;
    ctx.strokeStyle = C.axis; ctx.lineWidth = 1; vline(ctx, X(p.t), pad.t, h - pad.b);
    for (const s of series) if (Number.isFinite(s.get(p))) dot(ctx, X(p.t), Y(s.get(p)), s.color, C.surface);
    if (!hv.src || hv.src === id) // linked panels: the tooltip only in the one under the mouse
      showTip(tip, c, X(p.t), hv.y, ((p.t - tNow) / 1000).toFixed(2) + ' s<br>' +
        series.map((s) => sw(s.color) + s.name + ' <b>' +
          (Number.isFinite(s.get(p)) ? fmt(s.get(p), true) : 'no reading') + '</b>').join('<br>') +
        (extra ? '<br>' + extra(p) : ''));
  }
}

function drawAll() {
  const C = colors();
  drawTrajectory(C);
  drawCompass(C);

  // IMU yaw, unwrapped so passing 359 -> 0 stays one continuous line; labels read 0-360
  let prevRaw = null, prevU = 0, ymin = Infinity, ymax = -Infinity;
  const tw = samples.length ? samples[samples.length - 1].t - WINDOW_MS : 0;
  for (const p of samples) {
    if (Number.isNaN(p.yaw)) { p.yu = NaN; continue; }
    prevU = prevRaw === null ? p.yaw : prevU + wrap180(p.yaw - prevRaw);
    prevRaw = p.yaw; p.yu = prevU;
    if (p.t >= tw) { ymin = Math.min(ymin, prevU); ymax = Math.max(ymax, prevU); }
  }
  if (!Number.isFinite(ymin)) { ymin = 0; ymax = 360; }
  const ymid = (ymin + ymax) / 2, yspan = Math.max(ymax - ymin, 4) * 1.3; // at least a 4 deg window
  const ystep = niceStep(yspan / 4);
  const ylo = Math.floor((ymid - yspan / 2) / ystep) * ystep, yhi = Math.ceil((ymid + yspan / 2) / ystep) * ystep;
  const yticks = [];
  for (let v = ylo; v <= yhi + 1e-9; v += ystep) yticks.push(+v.toFixed(6));
  const deg360 = (v) => ((v % 360) + 360) % 360;
  const joyLines = (p) => sw(C.s1) + 'x <b>' + p.jx.toFixed(2) + '</b><br>' + sw(C.s2) + 'y <b>' +
    p.jy.toFixed(2) + '</b><br>' + sw(C.s3) + 'z <b>' + p.jz.toFixed(2) + '</b>';
  const yawLine = (p) => sw(C.s4) + 'yaw <b>' + (Number.isNaN(p.yaw) ? 'no reading' : p.yaw.toFixed(1) + '\u00b0') + '</b>';
  drawSeries('yaw', [{ name: 'yaw', color: C.s4, get: (p) => p.yu }], ylo, yhi, yticks,
    (v, exact) => (exact ? deg360(v).toFixed(1) : String(+deg360(v).toFixed(2))) + '\u00b0', C, joyLines);
  drawSeries('joy', [
    { name: 'x', color: C.s1, get: (p) => p.jx },
    { name: 'y', color: C.s2, get: (p) => p.jy },
    { name: 'z', color: C.s3, get: (p) => p.jz },
  ], -1, 1, [-1, -0.5, 0, 0.5, 1], (v, exact) => (exact ? v.toFixed(2) : String(v)), C, yawLine);

  // forward / strafe (left) and overall speed (right): same time axis, linked hover. Speed
  // has its own chart because driving straight it equals |forward| and would be hidden.
  const mps = (v, exact) => (exact ? v.toFixed(3) : String(v));
  let mv = 0.5; // m/s, grows with the data
  for (const p of samples) mv = Math.max(mv, Math.abs(p.fwd) * 1.2, Math.abs(p.right) * 1.2);
  const vstep = niceStep(mv / 2), vtop = Math.ceil(mv / vstep) * vstep, vticks = [];
  for (let v = -vtop; v <= vtop + 1e-9; v += vstep) vticks.push(+v.toFixed(6));
  const speedLine = (p) => sw(C.s1) + 'speed <b>' + p.sp.toFixed(3) + '</b>';
  const velLines = (p) => sw(C.s2) + 'forward <b>' + p.fwd.toFixed(3) + '</b><br>' +
    sw(C.s3) + 'strafe <b>' + p.right.toFixed(3) + '</b>';
  drawSeries('vel', [
    { name: 'forward', color: C.s2, get: (p) => p.fwd },
    { name: 'strafe', color: C.s3, get: (p) => p.right },
  ], -vtop, vtop, vticks, mps, C, speedLine);

  let ms = 0.5; // speed is never negative: 0 at the bottom
  for (const p of samples) ms = Math.max(ms, p.sp * 1.2);
  const sstep = niceStep(ms / 4), stop = Math.ceil(ms / sstep) * sstep, sticks = [];
  for (let v = 0; v <= stop + 1e-9; v += sstep) sticks.push(+v.toFixed(6));
  drawSeries('spd', [{ name: 'speed', color: C.s1, get: (p) => p.sp }], 0, stop, sticks, mps, C, velLines);

  let m = 5;
  for (const p of samples) m = Math.max(m, Math.abs(p.h) * 1.2);
  const step = niceStep(m / 2), top = Math.ceil(m / step) * step, ticks = [];
  for (let v = -top; v <= top + 1e-9; v += step) ticks.push(+v.toFixed(6));
  drawSeries('head', [{ name: 'heading', color: C.s1, get: (p) => p.h }], -top, top, ticks,
    (v, exact) => (exact ? v.toFixed(1) : String(v)) + '°', C);
}

// charts that share a time axis and width: hovering one shows the crosshair in both
const LINKED = [['yaw', 'joy'], ['vel', 'spd']];
for (const id of ['traj', 'yaw', 'joy', 'vel', 'spd', 'head']) {
  const c = $(id);
  const linked = LINKED.find((g) => g.includes(id)) || [id];
  c.addEventListener('mousemove', (e) => {
    const r = c.getBoundingClientRect();
    for (const k of linked) hover[k] = { x: e.clientX - r.left, y: e.clientY - r.top, src: id };
    dirty = true;
  });
  c.addEventListener('mouseleave', () => { for (const k of linked) hover[k] = null; dirty = true; });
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
