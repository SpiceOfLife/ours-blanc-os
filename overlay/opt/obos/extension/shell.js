// ours-blanc OS system overlay, on every page of the kiosk (top frame only):
//   * status pill (battery, CPU, time)           * volume indicator when the volume changes
//   * control panel: swipe in from the right edge (or Win+A)   * lock screen (after sleep / power button)
// State comes from obos-inputd through the launcher's /cgi-bin/shell, via the extension's background worker.
(() => {
  if (window !== window.top || window.__obosShell) return;
  window.__obosShell = true;

  const host = document.createElement("obos-shell");
  host.style.cssText = "all:initial; position:fixed; inset:0; pointer-events:none; z-index:2147483646;";
  const root = host.attachShadow({ mode: "closed" });
  root.innerHTML = `
<style>
  :host { all: initial; }
  * { box-sizing: border-box; font-family: -apple-system, "Inter", "Noto Sans CJK JP", system-ui, sans-serif; }
  .pill { position: fixed; top: 6px; right: 8px; display: flex; gap: 10px; align-items: center;
    padding: 4px 10px; border-radius: 999px; background: rgba(28,28,30,.55); color: #fff; font-size: 12px;
    font-weight: 600; letter-spacing: .2px; backdrop-filter: blur(12px); -webkit-backdrop-filter: blur(12px);
    pointer-events: none; font-variant-numeric: tabular-nums; }
  .pill .low { color: #ff453a; } .pill .chg { color: #30d158; }
  .bat { display: inline-flex; align-items: center; gap: 4px; }
  .bat i { display: inline-block; width: 20px; height: 10px; border: 1.5px solid currentColor; border-radius: 3px; position: relative; }
  .bat i::after { content: ""; position: absolute; right: -4px; top: 2px; width: 2px; height: 4px; background: currentColor; border-radius: 0 1px 1px 0; }
  .bat i b { position: absolute; left: 1px; top: 1px; bottom: 1px; background: currentColor; border-radius: 1px; }
  .osd { position: fixed; top: 48px; left: 50%; transform: translateX(-50%) scale(.96); opacity: 0; transition: opacity .18s, transform .18s;
    width: 260px; padding: 14px 18px; border-radius: 16px; background: rgba(28,28,30,.82); color: #fff;
    backdrop-filter: blur(20px); -webkit-backdrop-filter: blur(20px); pointer-events: none; }
  .osd.show { opacity: 1; transform: translateX(-50%) scale(1); }
  .osd .row { display: flex; align-items: center; gap: 12px; font-size: 15px; font-weight: 600; }
  .osd .bar { flex: 1; height: 6px; border-radius: 3px; background: rgba(255,255,255,.2); overflow: hidden; }
  .osd .bar b { display: block; height: 100%; background: #fff; border-radius: 3px; transition: width .12s; }
  .osd .n { width: 40px; text-align: right; font-variant-numeric: tabular-nums; }
  .scrim { position: fixed; inset: 0; background: rgba(0,0,0,.25); opacity: 0; transition: opacity .2s; pointer-events: none; }
  .scrim.open { opacity: 1; pointer-events: auto; }
  .panel { position: fixed; top: 8px; right: 8px; bottom: 8px; width: min(380px, calc(100vw - 16px)); border-radius: 20px;
    background: rgba(28,28,30,.92); color: #fff; padding: 18px; overflow-y: auto; transform: translateX(110%);
    transition: transform .26s cubic-bezier(.2,.8,.2,1); pointer-events: auto; backdrop-filter: blur(30px); -webkit-backdrop-filter: blur(30px);
    box-shadow: 0 12px 40px rgba(0,0,0,.45); }
  .panel.open { transform: none; }
  .panel h1 { font-size: 34px; font-weight: 700; margin: 0; font-variant-numeric: tabular-nums; }
  .panel .date { color: rgba(235,235,245,.6); font-size: 15px; margin: 2px 0 16px; }
  .grid { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin-bottom: 14px; }
  .tile { background: rgba(118,118,128,.24); border-radius: 14px; padding: 12px 14px; min-height: 64px; border: 0; color: #fff;
    text-align: left; font-size: 13px; cursor: pointer; }
  .tile b { display: block; font-size: 15px; margin-top: 4px; }
  .tile.on { background: #0a84ff; }
  .slider { background: rgba(118,118,128,.24); border-radius: 14px; padding: 12px 14px; margin-bottom: 10px; }
  .slider label { display: flex; justify-content: space-between; font-size: 13px; color: rgba(235,235,245,.7); margin-bottom: 8px; }
  input[type=range] { width: 100%; height: 34px; -webkit-appearance: none; appearance: none; background: transparent; margin: 0; }
  input[type=range]::-webkit-slider-runnable-track { height: 8px; border-radius: 4px; background: rgba(255,255,255,.25); }
  input[type=range]::-webkit-slider-thumb { -webkit-appearance: none; width: 28px; height: 28px; margin-top: -10px; border-radius: 50%;
    background: #fff; box-shadow: 0 1px 4px rgba(0,0,0,.4); }
  select { width: 100%; font-size: 15px; padding: 8px; border-radius: 10px; border: 0; background: rgba(118,118,128,.3); color: #fff; }
  .btns { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin-top: 14px; }
  .btn { border: 0; border-radius: 14px; padding: 14px; font-size: 15px; font-weight: 600; color: #fff; background: rgba(118,118,128,.24); cursor: pointer; }
  .btn.red { color: #ff453a; } .btn.blue { color: #0a84ff; } .btn.armed { background: #ff453a; color: #fff; }
  .edge { position: fixed; top: 0; right: 0; width: 18px; height: 100%; pointer-events: auto; touch-action: none; }
  .lock { position: fixed; inset: 0; background: radial-gradient(120% 90% at 50% 0%, #2c2c2e 0%, #000 70%); color: #fff;
    display: none; flex-direction: column; align-items: center; pointer-events: auto; touch-action: none; user-select: none; }
  .lock.show { display: flex; }
  .lock .t { margin-top: 14vh; font-size: min(18vw, 140px); font-weight: 200; letter-spacing: -2px; font-variant-numeric: tabular-nums; }
  .lock .d { font-size: 22px; color: rgba(235,235,245,.75); }
  .lock .b { margin-top: 10px; font-size: 15px; color: rgba(235,235,245,.6); }
  .lock .hint { position: absolute; bottom: 6vh; font-size: 15px; color: rgba(235,235,245,.7); animation: bob 2s infinite; }
  .lock .bar { position: absolute; bottom: 3vh; width: 140px; height: 5px; border-radius: 3px; background: rgba(255,255,255,.8); }
  @keyframes bob { 50% { transform: translateY(-6px); } }
</style>
<div class="pill" id="pill"><span class="bat" id="bat"></span><span id="cpu"></span><span id="clock"></span></div>
<div class="osd" id="osd"><div class="row"><span id="osdIcon"></span><div class="bar"><b id="osdBar"></b></div><span class="n" id="osdN"></span></div></div>
<div class="edge" id="edge" title="Control panel"></div>
<div class="scrim" id="scrim"></div>
<div class="panel" id="panel" role="dialog" aria-label="Control panel">
  <h1 id="pTime">--:--</h1><div class="date" id="pDate"></div>
  <div class="grid">
    <button class="tile" id="tWifi">Wi-Fi<b id="tWifiV">—</b></button>
    <button class="tile" id="tRot">Rotation<b id="tRotV">Auto</b></button>
    <div class="tile">Battery<b id="tBat">—</b></div>
    <div class="tile">CPU<b id="tCpu">—</b></div>
  </div>
  <div class="slider"><label><span>Volume</span><span id="vVol">—</span></label><input type="range" id="sVol" min="0" max="100" step="1"></div>
  <div class="slider"><label><span>Brightness</span><span id="vBri">—</span></label><input type="range" id="sBri" min="3" max="100" step="1"></div>
  <div class="slider"><label><span>Screen off after</span></label>
    <select id="sSleep"><option value="2">2 minutes</option><option value="5">5 minutes</option><option value="10">10 minutes</option>
      <option value="30">30 minutes</option><option value="0">Never</option></select></div>
  <div class="btns">
    <button class="btn blue" id="bHome">Home</button>
    <button class="btn" id="bLock">Lock</button>
    <button class="btn" id="bRestart">Restart</button>
    <button class="btn red" id="bOff">Shut Down</button>
    <button class="btn" id="bWin" style="grid-column: span 2">Restart in Windows</button>
  </div>
</div>
<div class="lock" id="lock"><div class="t" id="lTime">--:--</div><div class="d" id="lDate"></div><div class="b" id="lBat"></div>
  <div class="hint">Swipe up to unlock</div><div class="bar"></div></div>`;
  const $ = (id) => root.getElementById(id);
  const mount = () => { if (!host.isConnected) (document.body || document.documentElement).appendChild(host); };
  if (document.readyState === "loading") document.addEventListener("DOMContentLoaded", mount); else mount();
  setInterval(mount, 3000);   // some apps replace <body>

  const send = (msg) => new Promise((res) => { try { chrome.runtime.sendMessage(msg, (r) => { void chrome.runtime.lastError; res(r); }); } catch { res(null); } });
  const ctl = (params) => send({ type: "ctl", params });
  const two = (n) => String(n).padStart(2, "0");

  // ---- state
  let st = null, lastVolSeq = null, osdTimer = 0, dragging = { vol: false, bri: false };
  function clockText(d) { return `${d.getHours()}:${two(d.getMinutes())}`; }
  function dateText(d) { return d.toLocaleDateString("en-US", { weekday: "long", month: "long", day: "numeric" }); }
  function render() {
    const d = new Date();
    $("clock").textContent = clockText(d);
    $("pTime").textContent = clockText(d); $("pDate").textContent = dateText(d);
    $("lTime").textContent = clockText(d); $("lDate").textContent = dateText(d);
    if (!st || st.none) return;
    const b = st.battery;
    if (b >= 0) {
      const cls = st.charging ? "chg" : b <= 15 ? "low" : "";
      $("bat").className = "bat " + cls;
      $("bat").innerHTML = `<i><b style="width:${Math.max(2, Math.round(b * 0.16))}px"></b></i>${b}%`;
      $("tBat").textContent = `${b}%${st.charging ? " · charging" : ""}`;
      $("lBat").textContent = `${st.charging ? "Charging · " : ""}${b}%`;
    } else { $("bat").textContent = ""; $("tBat").textContent = "No battery"; $("lBat").textContent = ""; }
    $("cpu").textContent = `CPU ${st.cpu}%`;
    $("tCpu").textContent = `${st.cpu}%`;
    $("tWifiV").textContent = st.wifi ? "Online" : "Offline";
    $("tWifi").classList.toggle("on", !!st.wifi);
    $("tRotV").textContent = st.rotationLock ? "Locked" : "Auto";
    $("tRot").classList.toggle("on", !st.rotationLock);
    if (!dragging.vol && st.volume >= 0) { $("sVol").value = st.volume; }
    $("vVol").textContent = st.volume >= 0 ? (st.muted ? "Muted" : st.volume + "%") : "—";
    if (!dragging.bri && st.brightness >= 0) { $("sBri").value = st.brightness; }
    $("vBri").textContent = st.brightness >= 0 ? st.brightness + "%" : "—";
    if (document.activeElement !== host) $("sSleep").value = String(st.sleepAfter ?? 10);
    $("lock").classList.toggle("show", !!st.locked);
  }
  function showOsd() {
    if (!st || st.volume < 0) return;
    const waves = st.muted || st.volume === 0 ? '<path d="M16 9l5 6M21 9l-5 6" stroke="#fff" stroke-width="2" stroke-linecap="round"/>'
      : (st.volume >= 34 ? '<path d="M16 8.5a5 5 0 0 1 0 7" stroke="#fff" stroke-width="2" fill="none" stroke-linecap="round"/>' : "")
        + (st.volume >= 67 ? '<path d="M18.5 6a8.5 8.5 0 0 1 0 12" stroke="#fff" stroke-width="2" fill="none" stroke-linecap="round"/>' : "");
    $("osdIcon").innerHTML = `<svg width="24" height="24" viewBox="0 0 24 24"><path d="M3 9h4l5-4v14l-5-4H3z" fill="#fff"/>${waves}</svg>`;
    $("osdBar").style.width = (st.muted ? 0 : st.volume) + "%";
    $("osdN").textContent = st.muted ? "Mute" : st.volume;
    $("osd").classList.add("show");
    clearTimeout(osdTimer); osdTimer = setTimeout(() => $("osd").classList.remove("show"), 1500);
  }
  async function poll() {
    if (document.hidden) return;
    const s = await send({ type: "shell" });
    if (!s) return;
    st = s;
    if (lastVolSeq !== null && s.volSeq !== lastVolSeq) showOsd();
    lastVolSeq = s.volSeq;
    render();
  }
  setInterval(poll, 1000); poll();
  document.addEventListener("visibilitychange", poll);

  // ---- panel
  const panel = $("panel"), scrim = $("scrim");
  function open() { panel.classList.add("open"); scrim.classList.add("open"); poll(); }
  function close() { panel.classList.remove("open"); scrim.classList.remove("open"); disarm(); }
  scrim.addEventListener("pointerdown", close);
  addEventListener("keydown", (e) => {
    if (e.metaKey && (e.key === "a" || e.key === "A")) { e.preventDefault(); panel.classList.contains("open") ? close() : open(); }
    else if (e.key === "Escape" && panel.classList.contains("open")) close();
  }, true);

  // swipe in from the right edge (the 18 px strip catches it before the app does)
  let sx = null, sy = 0;
  const edge = $("edge");
  edge.addEventListener("pointerdown", (e) => { sx = e.clientX; sy = e.clientY; edge.setPointerCapture(e.pointerId); });
  edge.addEventListener("pointermove", (e) => { if (sx !== null && sx - e.clientX > 40 && Math.abs(e.clientY - sy) < 120) { sx = null; open(); } });
  edge.addEventListener("pointerup", () => { sx = null; });
  // swipe the panel back to the right to close it
  let px = null;
  panel.addEventListener("pointerdown", (e) => { if (e.target.tagName !== "INPUT" && e.target.tagName !== "SELECT") px = e.clientX; });
  panel.addEventListener("pointermove", (e) => { if (px !== null && e.clientX - px > 70) { px = null; close(); } });
  panel.addEventListener("pointerup", () => { px = null; });

  const vol = $("sVol"), bri = $("sBri");
  let vt = 0, bt = 0;
  vol.addEventListener("input", () => { dragging.vol = true; $("vVol").textContent = vol.value + "%"; clearTimeout(vt); vt = setTimeout(() => ctl({ action: "volume", value: vol.value }), 60); });
  vol.addEventListener("change", () => { dragging.vol = false; ctl({ action: "volume", value: vol.value }); });
  bri.addEventListener("input", () => { dragging.bri = true; $("vBri").textContent = bri.value + "%"; clearTimeout(bt); bt = setTimeout(() => ctl({ action: "brightness", value: bri.value }), 60); });
  bri.addEventListener("change", () => { dragging.bri = false; ctl({ action: "brightness", value: bri.value }); });
  $("sSleep").addEventListener("change", (e) => ctl({ action: "sleepafter", value: e.target.value }));
  $("tRot").addEventListener("click", () => ctl({ action: "rotlock", value: st?.rotationLock ? "0" : "1" }).then(poll));
  $("tWifi").addEventListener("click", () => { close(); location.href = "http://127.0.0.1:8080/#wifi"; });
  $("bHome").addEventListener("click", () => { close(); location.href = "http://127.0.0.1:8080/"; });
  $("bLock").addEventListener("click", () => { close(); ctl({ action: "sleep" }); });

  // power actions: tap once to arm (turns red), again to confirm
  let armed = null, armTimer = 0;
  function disarm() { if (armed) { armed.classList.remove("armed"); armed.textContent = armed.dataset.label; } armed = null; }
  function confirmTap(btn, label, action) {
    btn.dataset.label = btn.dataset.label || btn.textContent;
    btn.addEventListener("click", () => {
      if (armed === btn) { disarm(); close(); ctl({ action }); return; }
      disarm(); armed = btn; btn.classList.add("armed"); btn.textContent = label;
      clearTimeout(armTimer); armTimer = setTimeout(disarm, 3000);
    });
  }
  confirmTap($("bRestart"), "Tap to restart", "reboot");
  confirmTap($("bOff"), "Tap to shut down", "poweroff");
  confirmTap($("bWin"), "Tap to restart in Windows", "windows");

  // ---- lock screen: swipe up (or any key) to unlock
  const lock = $("lock");
  let ly = null;
  lock.addEventListener("pointerdown", (e) => { ly = e.clientY; lock.setPointerCapture(e.pointerId); });
  lock.addEventListener("pointermove", (e) => {
    if (ly === null) return;
    const dy = Math.min(0, e.clientY - ly);
    lock.style.transform = `translateY(${dy}px)`; lock.style.opacity = String(1 + dy / 600);
    if (dy < -140) { ly = null; unlock(); }
  });
  lock.addEventListener("pointerup", () => { ly = null; lock.style.transform = ""; lock.style.opacity = ""; });
  addEventListener("keydown", (e) => { if (st?.locked) { e.preventDefault(); e.stopPropagation(); unlock(); } }, true);
  function unlock() {
    lock.style.transform = ""; lock.style.opacity = "";
    lock.classList.remove("show"); if (st) st.locked = false;
    ctl({ action: "unlock" });
  }
  // the launcher opens the Wi-Fi sheet for #wifi
  setInterval(render, 15000);
})();
