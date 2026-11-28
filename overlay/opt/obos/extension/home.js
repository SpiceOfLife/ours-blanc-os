// Floating Home button (top-left, out of the way) + Windows/Super key → launcher.
(() => {
  const HOME = "http://127.0.0.1:8080/";
  const host = document.createElement("div");
  const root = host.attachShadow({ mode: "closed" });
  root.innerHTML = `
    <style>
      button { position: fixed; left: 12px; bottom: 12px; z-index: 2147483647;
        width: 44px; height: 44px; border-radius: 22px; border: 0.5px solid rgba(255,255,255,.18);
        background: rgba(28,28,30,.72); backdrop-filter: blur(20px) saturate(180%);
        -webkit-backdrop-filter: blur(20px) saturate(180%); color: #fff; cursor: pointer;
        display: grid; place-items: center; opacity: .55; transition: opacity .2s, transform .1s;
        box-shadow: 0 4px 16px rgba(0,0,0,.35); touch-action: manipulation; }
      button:hover, button:focus-visible { opacity: 1; }
      button:active { transform: scale(.92); }
      svg { width: 22px; height: 22px; }
    </style>
    <button aria-label="Home" title="Home (Windows key)">
      <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">
        <path d="M3 10.5 12 3l9 7.5"/><path d="M5 9.5V21h14V9.5"/></svg>
    </button>`;
  root.querySelector("button").addEventListener("click", () => location.assign(HOME));
  document.documentElement.appendChild(host);
  addEventListener("keyup", (e) => { if (e.key === "Meta" || e.key === "OS") location.assign(HOME); }, true);
})();
