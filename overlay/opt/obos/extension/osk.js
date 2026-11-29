// On-screen keyboard for touch use (Surface without the Type Cover).
// Opens automatically when a text field is tapped, or with the keyboard button (bottom-right).
// Types into the focused field and also sends key events, so apps that listen to keys work too.
(() => {
  if (window.top !== window) return;

  const LAYOUTS = {
    abc: [
      ["q", "w", "e", "r", "t", "y", "u", "i", "o", "p"],
      ["a", "s", "d", "f", "g", "h", "j", "k", "l"],
      ["⇧", "z", "x", "c", "v", "b", "n", "m", "⌫"],
      ["123", "space", ".", "↵", "hide"],
    ],
    num: [
      ["1", "2", "3", "4", "5", "6", "7", "8", "9", "0"],
      ["-", "/", ":", ";", "(", ")", "$", "&", "@", "\""],
      ["#+=", ".", ",", "?", "!", "'", "_", "⌫"],
      ["ABC", "space", "↵", "hide"],
    ],
    sym: [
      ["[", "]", "{", "}", "#", "%", "^", "*", "+", "="],
      ["_", "\\", "|", "~", "<", ">", "€", "£", "¥", "•"],
      ["123", ".", ",", "?", "!", "'", "`", "⌫"],
      ["ABC", "space", "↵", "hide"],
    ],
  };
  const CODES = { "↵": ["Enter", "Enter"], "⌫": ["Backspace", "Backspace"], space: [" ", "Space"] };

  let layout = "abc", shift = 0, open = false, lastPointer = "mouse", lastShiftTap = 0, field = null;

  const host = document.createElement("div");
  host.id = "obos-osk";
  const root = host.attachShadow({ mode: "closed" });
  root.innerHTML = `
    <style>
      :host { all: initial; }
      .toggle { position: fixed; right: 12px; bottom: 12px; z-index: 2147483647; width: 44px; height: 44px;
        border-radius: 22px; border: 0.5px solid rgba(255,255,255,.18); background: rgba(28,28,30,.72);
        backdrop-filter: blur(20px) saturate(180%); -webkit-backdrop-filter: blur(20px) saturate(180%);
        color: #fff; display: grid; place-items: center; opacity: .55; cursor: pointer;
        box-shadow: 0 4px 16px rgba(0,0,0,.35); touch-action: manipulation; transition: opacity .2s, transform .1s; }
      .toggle:hover { opacity: 1; } .toggle:active { transform: scale(.92); }
      .toggle svg { width: 24px; height: 24px; }
      .kb { position: fixed; left: 0; right: 0; bottom: 0; z-index: 2147483647; padding: 8px 6px 10px;
        background: rgba(44,44,46,.92); backdrop-filter: blur(30px) saturate(180%); -webkit-backdrop-filter: blur(30px) saturate(180%);
        border-top: 0.5px solid rgba(255,255,255,.12); font: 22px -apple-system, "Inter", "Noto Sans CJK JP", system-ui, sans-serif;
        transform: translateY(105%); transition: transform .22s cubic-bezier(.2,.8,.2,1); user-select: none; -webkit-user-select: none; }
      .kb.open { transform: none; }
      .row { display: flex; justify-content: center; gap: 6px; margin: 6px auto; max-width: 1100px; }
      .k { flex: 1 1 0; user-select: none; -webkit-user-select: none; -webkit-tap-highlight-color: transparent; max-width: 96px; height: 58px; border-radius: 9px; border: 0; color: #fff;
        background: rgba(118,118,128,.42); font: inherit; display: grid; place-items: center; cursor: pointer;
        box-shadow: 0 1px 0 rgba(0,0,0,.35); touch-action: manipulation; padding: 0; }
      .k:active, .k.down { background: rgba(170,170,180,.6); }
      .k.fn { background: rgba(72,72,74,.9); font-size: 17px; max-width: 132px; flex-grow: 1.5; }
      .k.space { flex-grow: 6; max-width: 520px; font-size: 16px; color: rgba(235,235,245,.6); }
      .k.ret { background: #0a84ff; max-width: 150px; flex-grow: 1.6; }
      .k.on { background: #f2f2f7; color: #000; }
      .k.caps { background: #f2f2f7; color: #000; text-decoration: underline; }
    </style>
    <button class="toggle" aria-label="Keyboard" title="On-screen keyboard">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">
        <rect x="2.5" y="6" width="19" height="12" rx="2"/><path d="M6 10h.01M9 10h.01M12 10h.01M15 10h.01M18 10h.01M7 14h10"/></svg>
    </button>
    <div class="kb" role="group" aria-label="On-screen keyboard"></div>`;
  const kb = root.querySelector(".kb"), toggleBtn = root.querySelector(".toggle");

  const editable = (el) => {
    if (!el || el === document.body) return false;
    if (el.isContentEditable) return true;
    if (el.tagName === "TEXTAREA") return !el.readOnly && !el.disabled;
    if (el.tagName !== "INPUT" || el.readOnly || el.disabled) return false;
    return /^(text|search|email|url|tel|password|number|)$/i.test(el.type || "");
  };
  const active = () => { let a = document.activeElement; while (a && a.shadowRoot && a.shadowRoot.activeElement) a = a.shadowRoot.activeElement; return a; };
  // The field being typed into: the focused one, else the last text field that had focus
  // (on a touch screen a tap on a key can move focus away from the field).
  const target = () => {
    const a = active();
    if (editable(a)) return a;
    if (field && field.isConnected && editable(field)) { field.focus({ preventScroll: true }); return field; }
    return a;
  };

  function render() {
    const rows = LAYOUTS[layout];
    kb.innerHTML = "";
    for (const r of rows) {
      const row = document.createElement("div"); row.className = "row";
      for (const key of r) {
        const b = document.createElement("div"); b.className = "k"; b.dataset.key = key; b.setAttribute("role", "button");
        if (key === "space") { b.classList.add("space"); b.textContent = "space"; }
        else if (key === "↵") { b.classList.add("ret"); b.textContent = "return"; }
        else if (key === "hide") { b.classList.add("fn"); b.textContent = "⌄"; b.setAttribute("aria-label", "Hide keyboard"); }
        else if (["⇧", "⌫", "123", "ABC", "#+="].includes(key)) {
          b.classList.add("fn"); b.textContent = key;
          if (key === "⇧" && shift) b.classList.add(shift === 2 ? "caps" : "on");
        } else b.textContent = layout === "abc" && shift ? key.toUpperCase() : key;
        row.appendChild(b);
      }
      kb.appendChild(row);
    }
  }

  function keyEvents(key, code) {
    const t = target() || document.body;
    const init = { key, code, bubbles: true, cancelable: true, composed: true };
    const ok = t.dispatchEvent(new KeyboardEvent("keydown", init));
    t.dispatchEvent(new KeyboardEvent("keyup", init));
    return ok;
  }

  function insert(text) {
    const t = target();
    if (!editable(t)) return;
    if (document.activeElement !== t && !(t.getRootNode() instanceof ShadowRoot)) t.focus({ preventScroll: true });
    if (!document.execCommand("insertText", false, text) && "setRangeText" in t) {
      t.setRangeText(text, t.selectionStart ?? t.value.length, t.selectionEnd ?? t.value.length, "end");
      t.dispatchEvent(new InputEvent("input", { bubbles: true, data: text, inputType: "insertText" }));
    }
  }

  function press(key) {
    switch (key) {
      case "hide": return show(false);
      case "⇧": {
        const now = Date.now();
        shift = shift === 0 ? (now - lastShiftTap < 350 ? 2 : 1) : (shift === 1 && now - lastShiftTap < 350 ? 2 : 0);
        lastShiftTap = now; return render();
      }
      case "123": layout = "num"; return render();
      case "#+=": layout = "sym"; return render();
      case "ABC": layout = "abc"; return render();
      case "⌫": {
        const t = target();
        if (!keyEvents("Backspace", "Backspace") || !editable(t)) return;
        if (!document.execCommand("delete") && "setRangeText" in t) {
          const s = t.selectionStart ?? t.value.length, e = t.selectionEnd ?? s;
          if (s === e && s > 0) t.setRangeText("", s - 1, s, "end"); else t.setRangeText("", s, e, "end");
          t.dispatchEvent(new InputEvent("input", { bubbles: true, inputType: "deleteContentBackward" }));
        }
        return;
      }
      case "↵": {
        const t = target();
        if (!keyEvents("Enter", "Enter")) return;
        if (t && t.tagName === "TEXTAREA") insert("\n");
        else if (t && t.isContentEditable) document.execCommand("insertParagraph");
        else if (t && t.form) { try { t.form.requestSubmit(); } catch { t.form.submit(); } }
        return;
      }
      default: {
        const ch = key === "space" ? " " : (layout === "abc" && shift ? key.toUpperCase() : key);
        const code = key === "space" ? "Space" : /^[a-z]$/i.test(ch) ? "Key" + ch.toUpperCase() : /^\d$/.test(ch) ? "Digit" + ch : "";
        if (keyEvents(ch, code)) insert(ch);
        if (layout === "abc" && shift === 1) { shift = 0; render(); }
      }
    }
  }

  function show(v) {
    open = v; kb.classList.toggle("open", v); toggleBtn.style.display = v ? "none" : "";
    if (v) { const t = target(); if (editable(t)) setTimeout(() => t.scrollIntoView({ block: "center", behavior: "smooth" }), 230); }
  }

  // Keys: act on press (fast typing); keep the page's focus; Backspace repeats while held.
  let repeat = 0;
  // Never let a tap on the keyboard take focus away from the text field.
  for (const ev of ["mousedown", "touchstart", "focusin"]) kb.addEventListener(ev, (e) => { if (e.cancelable) e.preventDefault(); }, { passive: false });
  kb.addEventListener("pointerdown", (e) => {
    e.preventDefault();
    const b = e.target.closest(".k"); if (!b) return;
    b.classList.add("down"); press(b.dataset.key);
    if (b.dataset.key === "⌫") repeat = setTimeout(function rep() { press("⌫"); repeat = setTimeout(rep, 70); }, 450);
  });
  const up = (e) => { clearTimeout(repeat); root.querySelectorAll(".k.down").forEach((k) => k.classList.remove("down")); };
  kb.addEventListener("pointerup", up); kb.addEventListener("pointercancel", up); kb.addEventListener("pointerleave", up);
  toggleBtn.addEventListener("pointerdown", (e) => e.preventDefault());
  toggleBtn.addEventListener("click", () => { if (!visible(field)) field = null; show(true); });

  // Open automatically when a text field is tapped (touch/pen); close when focus leaves text fields.
  addEventListener("pointerdown", (e) => { if (!e.composedPath().includes(host)) lastPointer = e.pointerType; }, true);
  // Tapping a text field (even one that already has focus) opens the keyboard.
  addEventListener("click", (e) => {
    if (e.composedPath().includes(host)) return;
    const el = e.composedPath().find((n) => n instanceof Element && editable(n));
    if (el) { field = el; if (lastPointer === "touch" || lastPointer === "pen") show(true); }
  }, true);
  addEventListener("focusin", () => {
    const a = active();
    if (editable(a)) { field = a; if (lastPointer === "touch" || lastPointer === "pen") show(true); }
  }, true);
  // Close when the text field is gone (e.g. its sheet closed) — not merely because focus moved.
  const visible = (el) => el && el.isConnected && el.offsetParent !== null;
  setInterval(() => { if (open && field && !visible(field)) { field = null; show(false); } }, 500);
  // A physical key press means a real keyboard is attached: get out of the way.
  addEventListener("keydown", (e) => { if (e.isTrusted && open && e.key.length === 1) show(false); }, true);

  render();
  const attach = () => document.documentElement.appendChild(host);
  if (document.documentElement) attach(); else addEventListener("DOMContentLoaded", attach);
})();
