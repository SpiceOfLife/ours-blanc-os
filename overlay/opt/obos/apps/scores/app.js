// ours-blanc OS — Scores: a Google Drive–synced sheet-music viewer that works offline.
import * as pdfjsLib from "./vendor/pdfjs/pdf.min.mjs";
pdfjsLib.GlobalWorkerOptions.workerSrc = "./vendor/pdfjs/pdf.worker.min.mjs";

const $ = (s) => document.querySelector(s);
const REDIRECT = location.origin + "/";
const SCOPE = "https://www.googleapis.com/auth/drive.readonly";
const API = "https://www.googleapis.com/drive/v3";
const FOLDER = "application/vnd.google-apps.folder";

// ---------------------------------------------------------------- storage (IndexedDB)
const db = await new Promise((res, rej) => {
  const r = indexedDB.open("obos-scores", 1);
  r.onupgradeneeded = () => {
    const d = r.result;
    d.createObjectStore("files", { keyPath: "id" });   // metadata only (fast listing)
    d.createObjectStore("blobs");                       // id -> Blob
    d.createObjectStore("kv");                          // settings, sources, positions, bookmarks
  };
  r.onsuccess = () => res(r.result); r.onerror = () => rej(r.error);
});
const tx = (store, mode, fn) => new Promise((res, rej) => {
  const t = db.transaction(store, mode); const out = fn(t.objectStore(store));
  t.oncomplete = () => res(out instanceof IDBRequest ? out.result : out); t.onerror = () => rej(t.error);
});
const kvGet = (k, d) => tx("kv", "readonly", (s) => s.get(k)).then((v) => v ?? d);
const kvSet = (k, v) => tx("kv", "readwrite", (s) => s.put(v, k));
const allFiles = () => tx("files", "readonly", (s) => s.getAll());
const getBlob = (id) => tx("blobs", "readonly", (s) => s.get(id));

try { await navigator.storage?.persist?.(); } catch {}

let settings = Object.assign({ spread: true, turnTwo: false, night: false, clientId: "" }, await kvGet("settings", {}));
if (!settings.clientId) {
  try { settings.clientId = (await (await fetch("config.json")).json()).googleClientId || ""; } catch {}
}
const saveSettings = () => kvSet("settings", settings);

function toast(msg, ms = 2400) {
  const t = $("#toast"); t.textContent = msg; t.classList.add("show");
  clearTimeout(toast.t); toast.t = setTimeout(() => t.classList.remove("show"), ms);
}
const toggleApp = () => window.dispatchEvent(new CustomEvent("obos-toggle")); // handled by the OS extension

// ---------------------------------------------------------------- Google auth (OAuth implicit flow, full-page redirect)
function readTokenFromUrl() {
  if (!location.hash.includes("access_token") && !location.hash.includes("error")) return null;
  const p = new URLSearchParams(location.hash.slice(1));
  history.replaceState(null, "", location.pathname);
  if (p.get("error")) return { error: p.get("error"), state: p.get("state") };
  const tok = { token: p.get("access_token"), exp: Date.now() + (+p.get("expires_in") - 60) * 1000 };
  sessionStorage.setItem("obos-token", JSON.stringify(tok));
  return { ...tok, state: p.get("state") };
}
function token() {
  try { const t = JSON.parse(sessionStorage.getItem("obos-token")); return t && t.exp > Date.now() ? t.token : null; } catch { return null; }
}
// Can we reach Google? (navigator.onLine only says whether the Surface has an IP address; this asks the network.)
async function googleReachable() {
  const c = new AbortController(); const t = setTimeout(() => c.abort(), 6000);
  try { await fetch("https://www.gstatic.com/generate_204", { mode: "no-cors", cache: "no-store", signal: c.signal }); return true; }
  catch { return false; } finally { clearTimeout(t); }
}
async function signIn(next, prompt = "none") {
  if (!settings.clientId) { openSettings(); toast("Enter your Google OAuth client ID first (Settings → Advanced)", 4000); $("#clientId").focus(); return; }
  if (!(await googleReachable())) {
    toast(navigator.onLine ? "Can't reach Google — check the internet connection (launcher → System → Diagnostics)"
                           : "No internet: Wi-Fi has no IP address yet (launcher → System → Diagnostics)", 5000);
    return;
  }
  const u = new URL("https://accounts.google.com/o/oauth2/v2/auth");
  u.search = new URLSearchParams({ client_id: settings.clientId, redirect_uri: REDIRECT, response_type: "token",
    scope: SCOPE, include_granted_scopes: "true", state: next, prompt }).toString();
  location.assign(u);
}
async function api(path, params = {}, asBlob = false) {
  const t = token(); if (!t) throw Object.assign(new Error("auth"), { auth: true });
  const u = new URL(API + path); for (const [k, v] of Object.entries(params)) u.searchParams.set(k, v);
  const r = await fetch(u, { headers: { Authorization: "Bearer " + t } });
  if (r.status === 401) { sessionStorage.removeItem("obos-token"); throw Object.assign(new Error("auth"), { auth: true }); }
  if (!r.ok) throw new Error(`Drive error ${r.status}`);
  return asBlob ? r.blob() : r.json();
}
async function listChildren(folderId, foldersOnly) {
  const out = []; let pageToken = "";
  const mime = foldersOnly ? ` and mimeType='${FOLDER}'` : "";
  do {
    const j = await api("/files", { q: `'${folderId}' in parents and trashed=false${mime}`, pageSize: "1000",
      fields: "nextPageToken,files(id,name,mimeType,modifiedTime,size)", orderBy: "folder,name_natural",
      ...(pageToken && { pageToken }) });
    out.push(...j.files); pageToken = j.nextPageToken || "";
  } while (pageToken);
  return out;
}

// ---------------------------------------------------------------- sync
let syncing = false;
async function sync() {
  if (syncing) return;
  if (!token()) return signIn("sync");
  const sources = await kvGet("sources", []);
  if (!sources.length) { openFolderPicker(); return; }
  syncing = true; $("#syncBtn").classList.add("on");
  const status = (s) => ($("#syncStatus").textContent = s);
  try {
    const remote = new Map();
    for (const src of sources) {                      // walk each source folder (breadth-first)
      const queue = [{ id: src.id, path: src.name, depth: 0 }];
      while (queue.length) {
        const f = queue.shift(); status(`Looking in ${f.path}…`);
        for (const c of await listChildren(f.id)) {
          if (c.mimeType === FOLDER) { if (f.depth < 8) queue.push({ id: c.id, path: `${f.path} / ${c.name}`, depth: f.depth + 1 }); }
          else if (c.mimeType === "application/pdf" || c.mimeType.startsWith("image/")) remote.set(c.id, { ...c, folder: f.path, source: src.id });
        }
      }
    }
    const local = new Map((await allFiles()).map((f) => [f.id, f]));
    const todo = [...remote.values()].filter((r) => local.get(r.id)?.modifiedTime !== r.modifiedTime);
    let done = 0, bytes = 0;
    for (const r of todo) {
      status(`Downloading ${++done} of ${todo.length}: ${r.name}`);
      const blob = await api(`/files/${r.id}`, { alt: "media" }, true);
      bytes += blob.size;
      await tx("blobs", "readwrite", (s) => s.put(blob, r.id));
      await tx("files", "readwrite", (s) => s.put({ id: r.id, name: r.name, mimeType: r.mimeType, modifiedTime: r.modifiedTime,
        size: blob.size, folder: r.folder, source: r.source, added: local.get(r.id)?.added || Date.now() }));
    }
    // files that disappeared from Drive (or whose folder was removed) are removed here too
    const gone = [...local.keys()].filter((id) => !remote.has(id) && local.get(id)?.source !== "usb");
    for (const id of gone) { await tx("files", "readwrite", (s) => s.delete(id)); await tx("blobs", "readwrite", (s) => s.delete(id)); }
    await kvSet("lastSync", Date.now());
    toast(todo.length || gone.length ? `Synced: ${todo.length} downloaded, ${gone.length} removed` : "Everything is up to date");
  } catch (e) {
    if (e.auth) { syncing = false; return signIn("sync"); }
    toast(e.message || "Sync failed"); console.error(e);
  } finally {
    syncing = false; $("#syncBtn").classList.remove("on"); renderLibrary();
  }
}

// ---------------------------------------------------------------- library
let filter = "all";
const fmtDate = (t) => new Date(t).toLocaleDateString("en-GB", { day: "numeric", month: "short", year: "numeric" });
const norm = (s) => s.normalize("NFKC").toLowerCase();

async function renderLibrary() {
  const files = await allFiles();
  const recent = await kvGet("recent", []);
  const marks = await kvGet("bookmarks", {});
  const q = norm($("#q").value.trim());
  const list = $("#list"); list.innerHTML = "";
  const lastSync = await kvGet("lastSync", 0);
  if (!syncing) $("#syncStatus").textContent = lastSync ? `${files.length} score${files.length === 1 ? "" : "s"} · last synced ${fmtDate(lastSync)}` : "";
  $("#empty").hidden = files.length > 0;

  const byId = new Map(files.map((f) => [f.id, f]));
  const row = (title, sub, onClick, extra = "") => {
    const r = document.createElement("div"); r.className = "row btn";
    r.innerHTML = `<div class="thumb"><svg viewBox="0 0 24 24"><path d="M14 3H6a2 2 0 0 0-2 2v14a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V9z"/><path d="M14 3v6h6"/></svg></div>
      <div class="t"><b></b><small></small></div>${extra}<svg class="chev" viewBox="0 0 24 24"><path d="M9 5l7 7-7 7"/></svg>`;
    r.querySelector("b").textContent = title; r.querySelector("small").textContent = sub; r.onclick = onClick;
    return r;
  };
  const section = (title) => { const h = document.createElement("div"); h.className = "section-h"; h.textContent = title; list.appendChild(h);
    const g = document.createElement("div"); g.className = "group"; list.appendChild(g); return g; };

  // bookmarks (tune names inside big books) — shown when searching or in the Bookmarks tab
  const markRows = [];
  for (const [fid, arr] of Object.entries(marks)) for (const m of arr) {
    if (byId.has(fid) && (!q || norm(m.name).includes(q))) markRows.push({ ...m, fid });
  }
  markRows.sort((a, b) => a.name.localeCompare(b.name, "ja"));
  if (filter === "marks" || (q && markRows.length)) {
    const g = section("Bookmarks");
    for (const m of markRows) g.appendChild(row(m.name, `${byId.get(m.fid).name} · page ${m.page}`, () => openScore(m.fid, m.page)));
    if (!markRows.length) g.innerHTML = `<div class="row"><div class="t"><small>Open a score, go to a tune and tap the bookmark button.</small></div></div>`;
    if (filter === "marks") return;
  }
  let shown = files.filter((f) => !q || norm(f.name).includes(q) || norm(f.folder).includes(q));
  if (filter === "recent") {
    shown = recent.map((id) => byId.get(id)).filter(Boolean).filter((f) => shown.includes(f));
    const g = section("Recently opened");
    for (const f of shown) g.appendChild(row(f.name.replace(/\.pdf$/i, ""), f.folder, () => openScore(f.id)));
    return;
  }
  const groups = new Map();
  for (const f of shown.sort((a, b) => a.name.localeCompare(b.name, "ja", { numeric: true }))) {
    if (!groups.has(f.folder)) groups.set(f.folder, []); groups.get(f.folder).push(f);
  }
  for (const [folder, fs] of [...groups].sort((a, b) => a[0].localeCompare(b[0], "ja"))) {
    const g = section(folder);
    for (const f of fs) g.appendChild(row(f.name.replace(/\.pdf$/i, ""), `${(f.size / 1048576).toFixed(1)} MB`, () => openScore(f.id),
      marks[f.id]?.length ? `<span class="pill">${marks[f.id].length} bookmarks</span>` : ""));
  }
  if (files.length && !shown.length && !markRows.length) list.innerHTML = `<p class="footnote">No results for “${$("#q").value}”.</p>`;
}
$("#q").oninput = () => renderLibrary();
$("#filter").onclick = (e) => {
  const b = e.target.closest("button"); if (!b) return; filter = b.dataset.f;
  $("#filter").querySelectorAll("button").forEach((x) => x.setAttribute("aria-pressed", String(x === b))); renderLibrary();
};
$("#syncBtn").onclick = sync;
$("#emptyConnect").onclick = () => (token() ? openFolderPicker() : signIn("pick", "select_account"));
$("#backToApp").onclick = toggleApp;

// ---------------------------------------------------------------- settings & sources
const sheet = (id, open = true) => $(id).classList.toggle("open", open);
document.querySelectorAll("[data-close]").forEach((b) => (b.onclick = () => b.closest(".scrim").classList.remove("open")));

async function openSettings() {
  $("#clientId").value = settings.clientId;
  $("#optSpread").checked = settings.spread; $("#optTurnTwo").checked = settings.turnTwo; $("#optNight").checked = settings.night;
  $("#acct").textContent = token() ? "Connected (read-only access)" : "Not connected";
  $("#connectBtn").textContent = token() ? "Reconnect" : "Connect";
  const sources = await kvGet("sources", []);
  const sl = $("#sourceList"); sl.innerHTML = ""; sl.hidden = !sources.length; sl.style.marginTop = "12px";
  for (const s of sources) {
    const r = document.createElement("div"); r.className = "row";
    r.innerHTML = `<div class="t"><b></b><small>Synced folder</small></div><button class="link del">Remove</button>`;
    r.querySelector("b").textContent = s.name;
    r.querySelector("button").onclick = async () => { await kvSet("sources", sources.filter((x) => x.id !== s.id)); openSettings(); toast("Removed. Sync to delete its downloaded files."); };
    sl.appendChild(r);
  }
  const files = await allFiles(); const est = await navigator.storage?.estimate?.();
  $("#storageInfo").textContent = `${files.length} files · ${(files.reduce((a, f) => a + f.size, 0) / 1048576).toFixed(0)} MB` +
    (est ? ` · ${(est.quota / 1073741824).toFixed(0)} GB available` : "");
  sheet("#settingsSheet");
}
$("#settingsBtn").onclick = openSettings;
$("#connectBtn").onclick = () => { saveClientId(); signIn("settings", "select_account"); };
$("#addFolder").onclick = () => { saveClientId(); token() ? openFolderPicker() : signIn("pick", "select_account"); };
function saveClientId() { settings.clientId = $("#clientId").value.trim(); saveSettings(); }
$("#clientId").onchange = saveClientId;
$("#optSpread").onchange = (e) => { settings.spread = e.target.checked; saveSettings(); };
$("#optTurnTwo").onchange = (e) => { settings.turnTwo = e.target.checked; saveSettings(); };
$("#optNight").onchange = (e) => { settings.night = e.target.checked; saveSettings(); };
$("#clearAll").onclick = async () => {
  if (!confirm("Remove all downloaded scores from this Surface? Your files in Google Drive are not touched.")) return;
  await tx("files", "readwrite", (s) => s.clear()); await tx("blobs", "readwrite", (s) => s.clear());
  toast("Removed"); openSettings(); renderLibrary();
};

let crumbs = [];
async function openFolderPicker(stack) {
  crumbs = stack || [{ id: "root", name: "My Drive" }];
  sheet("#settingsSheet", false); sheet("#folderSheet");
  const here = crumbs.at(-1);
  $("#folderTitle").textContent = here.name;
  $("#folderUse").disabled = here.id === "root";
  const cr = $("#crumbs"); cr.innerHTML = "";
  crumbs.forEach((c, i) => { const b = document.createElement("button"); b.textContent = c.name; b.onclick = () => openFolderPicker(crumbs.slice(0, i + 1));
    cr.appendChild(b); if (i < crumbs.length - 1) cr.append(" › "); });
  const fl = $("#folderList"); fl.innerHTML = `<div class="row"><div class="t"><small>Loading…</small></div></div>`;
  try {
    const kids = await listChildren(here.id, true);
    fl.innerHTML = "";
    for (const k of kids) {
      const r = document.createElement("div"); r.className = "row btn";
      r.innerHTML = `<svg viewBox="0 0 24 24" style="color:var(--accent)"><path d="M3 7a2 2 0 0 1 2-2h4l2 2h8a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z"/></svg><div class="t"><b></b></div><svg class="chev" viewBox="0 0 24 24"><path d="M9 5l7 7-7 7"/></svg>`;
      r.querySelector("b").textContent = k.name;
      r.onclick = () => openFolderPicker([...crumbs, { id: k.id, name: k.name }]);
      fl.appendChild(r);
    }
    if (!kids.length) fl.innerHTML = `<div class="row"><div class="t"><small>No sub-folders. Tap Add to sync this folder.</small></div></div>`;
  } catch (e) { if (e.auth) return signIn("pick"); fl.innerHTML = `<div class="row"><div class="t"><small>${e.message}</small></div></div>`; }
}
$("#folderUse").onclick = async () => {
  const here = crumbs.at(-1); const sources = await kvGet("sources", []);
  if (!sources.some((s) => s.id === here.id)) sources.push({ id: here.id, name: crumbs.slice(1).map((c) => c.name).join(" / ") });
  await kvSet("sources", sources); sheet("#folderSheet", false); toast(`Added “${here.name}”. Syncing…`); sync();
};

// ---------------------------------------------------------------- reader
const R = { id: null, doc: null, img: null, n: 1, page: 1, cache: new Map(), outline: [], name: "" };
const canvases = [$("#c0"), $("#c1")];

const isSpread = () => settings.spread && innerWidth > innerHeight && R.n > 1;
const step = () => (isSpread() && settings.turnTwo ? 2 : 1);

async function openScore(id, page) {
  const meta = (await allFiles()).find((f) => f.id === id); const blob = await getBlob(id);
  if (!meta || !blob) return toast("This score is not downloaded yet — sync first");
  R.cache.forEach((b) => b.close?.()); R.cache.clear();
  R.doc?.destroy(); R.doc = null; R.img = null; R.id = id; R.name = meta.name.replace(/\.pdf$/i, "");
  if (meta.mimeType === "application/pdf") {
    R.doc = await pdfjsLib.getDocument({ data: await blob.arrayBuffer(), cMapUrl: "./vendor/pdfjs/cmaps/", cMapPacked: true,
      standardFontDataUrl: "./vendor/pdfjs/standard_fonts/" }).promise;
    R.n = R.doc.numPages;
    R.outline = await flattenOutline(await R.doc.getOutline().catch(() => null));
  } else { R.img = await createImageBitmap(blob); R.n = 1; R.outline = []; }
  const positions = await kvGet("positions", {});
  R.page = Math.min(Math.max(1, page || positions[id] || 1), R.n);
  const recent = (await kvGet("recent", [])).filter((x) => x !== id); recent.unshift(id); kvSet("recent", recent.slice(0, 30));
  $("#rTitle").textContent = R.name; $("#scrub").max = R.n;
  $("#reader").classList.toggle("night", settings.night);
  $("#spreadBtn").classList.toggle("on", settings.spread);
  $("#library").hidden = true; $("#reader").hidden = false; showChrome(false);
  await show();
}
async function flattenOutline(items, depth = 0, out = []) {
  for (const it of items || []) {
    let page = null;
    try {
      const dest = typeof it.dest === "string" ? await R.doc.getDestination(it.dest) : it.dest;
      if (dest) page = (await R.doc.getPageIndex(dest[0])) + 1;
    } catch {}
    out.push({ title: it.title, page, depth });
    await flattenOutline(it.items, depth + 1, out);
  }
  return out;
}

// Render a page to an ImageBitmap sized for the screen; neighbours are pre-rendered so turns are instant.
async function bitmap(p, w, h) {
  const key = `${p}@${w}x${h}`;
  if (R.cache.has(key)) return R.cache.get(key);
  let bmp;
  if (R.img) bmp = R.img;
  else {
    const page = await R.doc.getPage(p);
    const vp1 = page.getViewport({ scale: 1 });
    const scale = Math.min(w / vp1.width, h / vp1.height);
    const vp = page.getViewport({ scale });
    const oc = new OffscreenCanvas(Math.floor(vp.width), Math.floor(vp.height));
    const ctx = oc.getContext("2d"); ctx.fillStyle = "#fff"; ctx.fillRect(0, 0, oc.width, oc.height);
    await page.render({ canvasContext: ctx, viewport: vp }).promise;
    bmp = oc.transferToImageBitmap(); page.cleanup();
  }
  R.cache.set(key, bmp);
  if (R.cache.size > 10) { const k = R.cache.keys().next().value; if (!R.img) R.cache.get(k).close?.(); R.cache.delete(k); }
  return bmp;
}
let renderSeq = 0;
async function show() {
  const seq = ++renderSeq;
  const two = isSpread();
  const dpr = devicePixelRatio || 1;
  const W = Math.floor((two ? innerWidth / 2 : innerWidth) * dpr), H = Math.floor(innerHeight * dpr);
  const pages = two ? [R.page, R.page + 1].filter((p) => p <= R.n) : [R.page];
  const bmps = await Promise.all(pages.map((p) => bitmap(p, W, H)));
  if (seq !== renderSeq) return;
  canvases.forEach((c, i) => {
    const b = bmps[i]; c.hidden = !b; if (!b) return;
    const s = Math.min(W / b.width, H / b.height);
    c.width = Math.round(b.width * s); c.height = Math.round(b.height * s);
    c.style.width = c.width / dpr + "px"; c.style.height = c.height / dpr + "px";
    c.getContext("2d").drawImage(b, 0, 0, c.width, c.height);
  });
  $("#pageLabel").textContent = pages.length > 1 ? `${pages[0]}–${pages[1]} / ${R.n}` : `${R.page} / ${R.n}`;
  $("#scrub").value = R.page;
  const pos = await kvGet("positions", {}); pos[R.id] = R.page; kvSet("positions", pos);
  // warm the cache for the next and previous turn while the musician is reading
  const ahead = two ? [R.page + 2, R.page + 3, R.page - 2, R.page - 1] : [R.page + 1, R.page + 2, R.page - 1];
  for (const p of ahead) if (p >= 1 && p <= R.n) await bitmap(p, W, H);
}
function go(delta) {
  const np = Math.min(Math.max(1, R.page + delta), R.n);
  if (np === R.page) { flash(delta > 0 ? "Last page" : "First page"); return; }
  R.page = np; show();
}
function goto(p) { R.page = Math.min(Math.max(1, p), R.n); show(); }
function flash(text) { const f = $("#pageFlash"); f.textContent = text; f.classList.add("show"); clearTimeout(flash.t); flash.t = setTimeout(() => f.classList.remove("show"), 900); }
function showChrome(on) { $("#chrome").classList.toggle("show", on); }

$("#zl").onclick = () => { showChrome(false); go(-step()); };
$("#zr").onclick = () => { showChrome(false); go(step()); };
$("#zm").onclick = () => showChrome(!$("#chrome").classList.contains("show"));
$("#scrub").oninput = (e) => { $("#pageLabel").textContent = `${e.target.value} / ${R.n}`; };
$("#scrub").onchange = (e) => goto(+e.target.value);
$("#closeReader").onclick = () => { $("#reader").hidden = true; $("#library").hidden = false; renderLibrary(); };
$("#spreadBtn").onclick = () => { settings.spread = !settings.spread; saveSettings(); $("#spreadBtn").classList.toggle("on", settings.spread); R.cache.clear(); show(); };
addEventListener("resize", () => { if (!$("#reader").hidden) { R.cache.clear(); show(); } });

// swipe
let sx = null;
$("#reader").addEventListener("pointerdown", (e) => (sx = e.clientX));
$("#reader").addEventListener("pointerup", (e) => {
  if (sx === null) return; const dx = e.clientX - sx; sx = null;
  if (Math.abs(dx) > 80) { e.stopPropagation(); go(dx < 0 ? step() : -step()); }
}, true);

// keyboard & USB page-turner pedals
addEventListener("keydown", (e) => {
  if ($("#reader").hidden || document.querySelector(".scrim.open") || e.target.tagName === "INPUT") return;
  const next = ["ArrowRight", "ArrowDown", "PageDown", " ", "Enter"], prev = ["ArrowLeft", "ArrowUp", "PageUp", "Backspace"];
  if (next.includes(e.key)) { e.preventDefault(); go(step()); }
  else if (prev.includes(e.key)) { e.preventDefault(); go(-step()); }
  else if (e.key === "Home") goto(1); else if (e.key === "End") goto(R.n);
  else if (e.key === "Escape") $("#closeReader").click();
});

// contents (PDF outline + your bookmarks)
$("#tocBtn").onclick = async () => {
  const marks = (await kvGet("bookmarks", {}))[R.id] || [];
  const tl = $("#tocList"); tl.innerHTML = "";
  const add = (title, page, depth = 0, removable = false) => {
    const r = document.createElement("div"); r.className = "row btn";
    r.innerHTML = `<div class="t" style="padding-left:${depth * 16}px"><b></b></div><span class="pill"></span>${removable ? '<button class="link del">Delete</button>' : ""}`;
    r.querySelector("b").textContent = title; r.querySelector(".pill").textContent = page ?? "—";
    r.onclick = () => { if (page) { sheet("#tocSheet", false); showChrome(false); goto(page); } };
    if (removable) r.querySelector(".del").onclick = async (ev) => {
      ev.stopPropagation(); const all = await kvGet("bookmarks", {});
      all[R.id] = (all[R.id] || []).filter((m) => !(m.name === title && m.page === page)); await kvSet("bookmarks", all); $("#tocBtn").click();
    };
    tl.appendChild(r);
  };
  if (marks.length) { tl.insertAdjacentHTML("beforeend", '<div class="row"><div class="t"><small>YOUR BOOKMARKS</small></div></div>');
    marks.slice().sort((a, b) => a.page - b.page).forEach((m) => add(m.name, m.page, 0, true)); }
  if (R.outline.length) { tl.insertAdjacentHTML("beforeend", '<div class="row"><div class="t"><small>CONTENTS</small></div></div>');
    R.outline.forEach((o) => add(o.title, o.page, o.depth)); }
  if (!tl.children.length) tl.innerHTML = '<div class="row"><div class="t"><small>This file has no contents. Add bookmarks for the tunes you need.</small></div></div>';
  sheet("#tocSheet");
};
$("#markBtn").onclick = () => { $("#markName").value = ""; $("#markHint").textContent = `Page ${R.page} of ${R.name}`; sheet("#markSheet"); setTimeout(() => $("#markName").focus(), 50); };
$("#markSave").onclick = async () => {
  const name = $("#markName").value.trim(); if (!name) return;
  const all = await kvGet("bookmarks", {}); (all[R.id] ||= []).push({ name, page: R.page }); await kvSet("bookmarks", all);
  sheet("#markSheet", false); toast(`Bookmarked “${name}”`);
};
$("#markName").addEventListener("keydown", (e) => { if (e.key === "Enter") $("#markSave").click(); });

// ---------------------------------------------------------------- start
const back = readTokenFromUrl();
renderLibrary();
if (back?.error) {
  if (back.error === "interaction_required" || back.error === "login_required" || back.error === "consent_required") signIn(back.state || "sync", "select_account");
  else toast("Google sign-in was cancelled");
} else if (back?.token) {
  if (back.state === "sync") sync();
  else if (back.state === "pick") openFolderPicker();
  else if (back.state === "settings") openSettings();
}

// ---------------------------------------------------------------- import from USB sticks / SD cards (via the launcher's server)
const FILES = "http://127.0.0.1:8080/cgi-bin/files";
const isScore = (n) => /\.(pdf|png|jpe?g)$/i.test(n);
let usbStack = [];
async function filesApi(params) {
  const r = await fetch(FILES + "?" + new URLSearchParams(params), { cache: "no-store" });
  return r.json();
}
async function usbId(path) {   // stable id per file on a drive (re-importing replaces it)
  const h = await crypto.subtle.digest("SHA-1", new TextEncoder().encode(path));
  return "usb:" + [...new Uint8Array(h)].slice(0, 10).map((b) => b.toString(16).padStart(2, "0")).join("");
}
async function importUsbFile(path, name, folderLabel) {
  const r = await fetch(FILES + "?" + new URLSearchParams({ op: "get", path }), { cache: "no-store" });
  if (!r.ok) throw new Error("read failed");
  const blob = await r.blob();
  const id = await usbId(path);
  const mimeType = /\.pdf$/i.test(name) ? "application/pdf" : blob.type || "image/jpeg";
  await tx("blobs", "readwrite", (s) => s.put(blob, id));
  await tx("files", "readwrite", (s) => s.put({ id, name, mimeType, modifiedTime: new Date().toISOString(), size: blob.size,
    folder: folderLabel, source: "usb", added: Date.now() }));
}
async function openUsb(stack) {
  usbStack = stack || [];
  sheet("#usbSheet");
  const list = $("#usbList"), cr = $("#usbCrumbs");
  list.innerHTML = `<div class="row"><div class="t"><small>Looking for drives…</small></div></div>`;
  cr.innerHTML = ""; $("#usbAll").hidden = true;
  const crumb = (label, i) => { const b = document.createElement("button"); b.textContent = label; b.onclick = () => openUsb(usbStack.slice(0, i)); cr.appendChild(b); };
  crumb("Drives", 0);
  usbStack.forEach((c, i) => { cr.append(" › "); crumb(c.name, i + 1); });
  const row = (html, onClick) => { const r = document.createElement("div"); r.className = "row" + (onClick ? " btn" : ""); r.innerHTML = html; if (onClick) r.onclick = onClick; return r; };
  try {
    if (!usbStack.length) {
      const j = await filesApi({ op: "drives" });
      list.innerHTML = "";
      if (!j.drives?.length) { list.appendChild(row(`<div class="t"><small>No USB stick or SD card found. Plug one in and wait a few seconds.</small></div>`)); setTimeout(() => $("#usbSheet").classList.contains("open") && !usbStack.length && openUsb([]), 3000); return; }
      for (const d of j.drives) {
        const r = row(`<div class="t"><b></b><small>${d.kind} · ${(d.free / 1073741824).toFixed(1)} GB free of ${(d.size / 1073741824).toFixed(1)} GB</small></div><svg class="chev" viewBox="0 0 24 24"><path d="M9 5l7 7-7 7"/></svg>`,
          () => openUsb([{ name: d.label, path: d.path }]));
        r.querySelector("b").textContent = d.label; list.appendChild(r);
      }
      return;
    }
    const here = usbStack.at(-1);
    const j = await filesApi({ op: "list", path: here.path });
    if (!j.ok) throw new Error(j.error);
    list.innerHTML = "";
    const label = usbStack.map((c) => c.name).join(" / ");
    for (const d of j.dirs.sort((a, b) => a.localeCompare(b, "ja", { numeric: true }))) {
      const r = row(`<div class="t"><b></b><small>Folder</small></div><svg class="chev" viewBox="0 0 24 24"><path d="M9 5l7 7-7 7"/></svg>`,
        () => openUsb([...usbStack, { name: d, path: here.path + "/" + d }]));
      r.querySelector("b").textContent = d; list.appendChild(r);
    }
    const scores = j.files.filter((f) => isScore(f.name)).sort((a, b) => a.name.localeCompare(b.name, "ja", { numeric: true }));
    for (const f of scores) {
      const r = row(`<div class="t"><b></b><small>${(f.size / 1048576).toFixed(1)} MB · tap to import</small></div>`, async () => {
        r.querySelector("small").textContent = "Importing…";
        try { await importUsbFile(here.path + "/" + f.name, f.name, "USB · " + label); r.querySelector("small").textContent = "Imported ✓"; renderLibrary(); }
        catch { r.querySelector("small").textContent = "Could not read the file"; }
      });
      r.querySelector("b").textContent = f.name.replace(/\.pdf$/i, ""); list.appendChild(r);
    }
    if (!j.dirs.length && !scores.length) list.appendChild(row(`<div class="t"><small>No PDF scores in this folder.</small></div>`));
    $("#usbAll").hidden = !scores.length;
    $("#usbAll").onclick = async () => {
      $("#usbAll").hidden = true; let n = 0;
      for (const f of scores) {
        toast(`Importing ${++n} of ${scores.length}…`, 60000);
        try { await importUsbFile(here.path + "/" + f.name, f.name, "USB · " + label); } catch {}
      }
      toast(`Imported ${scores.length} score${scores.length === 1 ? "" : "s"}`); renderLibrary(); openUsb(usbStack);
    };
  } catch (e) {
    list.innerHTML = ""; list.appendChild(row(`<div class="t"><small>Could not read the drive. Unplug it, plug it in again, and retry.</small></div>`));
  }
}
$("#importUsb").onclick = () => { $("#settingsSheet").classList.remove("open"); openUsb([]); };
$("#emptyUsb").onclick = () => openUsb([]);
