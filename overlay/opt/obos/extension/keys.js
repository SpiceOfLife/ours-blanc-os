// Windows button / Super key (or the on-screen buttons) → switch between the current app and Scores.
(() => {
  const send = () => { try { chrome.runtime.sendMessage({ type: "toggle" }); } catch {} };
  let down = false, other = false;
  addEventListener("keydown", (e) => {
    if (e.key === "Meta" || e.key === "OS") { down = true; other = false; e.preventDefault(); }
    else if (down) other = true;           // Win+<key> combos are not a toggle
  }, true);
  addEventListener("keyup", (e) => {
    if ((e.key === "Meta" || e.key === "OS") && down) { down = false; if (!other) send(); e.preventDefault(); }
  }, true);
  addEventListener("obos-toggle", send);
})();
