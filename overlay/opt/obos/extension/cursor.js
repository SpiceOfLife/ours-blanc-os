// Hide the mouse cursor while the screen is used by touch or pen; show it again when a real mouse/trackpad moves.
(() => {
  if (window.__obosCursor) return; window.__obosCursor = true;
  const STYLE_ID = "obos-hide-cursor";
  let hidden = false, lastX = -1, lastY = -1;
  const css = "*, *::before, *::after { cursor: none !important; }";
  function hide() {
    if (hidden) return; hidden = true;
    let s = document.getElementById(STYLE_ID);
    if (!s) { s = document.createElement("style"); s.id = STYLE_ID; s.textContent = css; }
    (document.head || document.documentElement).appendChild(s);
    try { chrome.storage?.local?.set({ obosCursorHidden: true }); } catch {}
  }
  function show() {
    if (!hidden) return; hidden = false;
    document.getElementById(STYLE_ID)?.remove();
    try { chrome.storage?.local?.set({ obosCursorHidden: false }); } catch {}
  }
  const touchy = (e) => e.pointerType === "touch" || e.pointerType === "pen";
  addEventListener("pointerdown", (e) => { if (touchy(e)) hide(); }, true);
  addEventListener("touchstart", hide, { capture: true, passive: true });
  addEventListener("pointermove", (e) => {
    if (e.pointerType !== "mouse") return;
    // (a tap can be followed by a synthetic move at the same spot: only a real movement shows the cursor)
    if (hidden && Math.abs(e.screenX - lastX) + Math.abs(e.screenY - lastY) > 2 && lastX >= 0) show();
    lastX = e.screenX; lastY = e.screenY;
  }, true);
  // A page opened by a tap starts with the cursor hidden as well.
  try { chrome.storage?.local?.get("obosCursorHidden", (v) => { if (v && v.obosCursorHidden) hide(); }); } catch {}
})();
