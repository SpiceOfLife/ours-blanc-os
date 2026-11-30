// Keeps Scores in its own tab so the music app in the other tab keeps running (metronome, synth…)
// while you read. The Windows button flips between the two tabs.
const SCORES = "http://127.0.0.1:8090/";
const HOME = "http://127.0.0.1:8080/";
const isScores = (t) => (t.url || t.pendingUrl || "").startsWith(SCORES);

async function toggle(from) {
  const tabs = await chrome.tabs.query({});
  const active = from || tabs.find((t) => t.active);
  if (active && isScores(active)) {
    const { lastApp } = await chrome.storage.session.get("lastApp");
    const target = tabs.find((t) => t.id === lastApp) || tabs.find((t) => !isScores(t));
    if (target) await chrome.tabs.update(target.id, { active: true });
    else await chrome.tabs.create({ url: HOME, active: true });
  } else {
    if (active) await chrome.storage.session.set({ lastApp: active.id });
    const scores = tabs.find(isScores);
    if (scores) await chrome.tabs.update(scores.id, { active: true });
    else await chrome.tabs.create({ url: SCORES, active: true });
  }
}

chrome.runtime.onMessage.addListener((msg, sender) => {
  if (msg?.type === "toggle") toggle(sender.tab);
});

// Pages that try to open new windows (links with target=_blank) stay in the kiosk's current tab.
chrome.tabs.onCreated.addListener(async (tab) => {
  if (tab.openerTabId && !isScores(tab) && !(tab.pendingUrl || "").startsWith("https://accounts.google.com")) {
    const url = tab.pendingUrl || tab.url;
    if (url && url !== "about:blank") { await chrome.tabs.update(tab.openerTabId, { url, active: true }); chrome.tabs.remove(tab.id); }
  }
});

// ---- system overlay (shell.js): state and commands through the launcher's local server
const LOCAL = "http://127.0.0.1:8080/cgi-bin/";
chrome.runtime.onMessage.addListener((msg, sender, reply) => {
  if (msg?.type === "shell") {
    fetch(LOCAL + "shell", { cache: "no-store" }).then((r) => r.json()).then(reply, () => reply(null));
    return true;
  }
  if (msg?.type === "ctl") {
    fetch(LOCAL + "control?" + new URLSearchParams(msg.params), { cache: "no-store" })
      .then((r) => r.json()).then(reply, () => reply({ ok: false }));
    return true;
  }
  if (msg?.type === "home") {
    if (sender.tab) chrome.tabs.update(sender.tab.id, { url: HOME });
    return false;
  }
});
