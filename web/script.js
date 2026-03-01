(function () {
  const API_BASE = 'http://localhost:8080';
  const MAX_LOG = 20;
  const logEl = document.getElementById('log');
  const clockEl = document.getElementById('clock');

  function updateClock() {
    if (clockEl) {
      const d = new Date();
      clockEl.textContent = d.toLocaleString('ja-JP', {
        year: 'numeric', month: '2-digit', day: '2-digit',
        hour: '2-digit', minute: '2-digit', second: '2-digit',
        hour12: false
      });
    }
  }
  updateClock();
  setInterval(updateClock, 1000);

  function nowStr() {
    const d = new Date();
    return d.toLocaleTimeString('ja-JP', { hour12: false }) + '.' + String(d.getMilliseconds()).padStart(3, '0');
  }

  function addLog(label, ok, rawText, prettyText) {
    const entry = document.createElement('div');
    entry.className = 'log-entry ' + (ok ? 'ok' : 'err');
    const line = document.createElement('div');
    line.className = 'log-line';
    line.innerHTML = '<span class="ts">[' + nowStr() + '] ' + label + '</span>' + rawText;
    const pretty = document.createElement('pre');
    pretty.className = 'log-pretty';
    pretty.textContent = prettyText;
    entry.appendChild(line);
    entry.appendChild(pretty);
    entry.addEventListener('click', function () {
      entry.classList.toggle('expanded');
    });
    logEl.insertBefore(entry, logEl.firstChild);
    while (logEl.children.length > MAX_LOG) logEl.removeChild(logEl.lastChild);
  }

  function setButtons(disabled) {
    document.querySelectorAll('.btn').forEach(function (b) { b.disabled = disabled; });
  }

  async function fetchApi(path, params) {
    const url = new URL(path, API_BASE);
    if (params) Object.keys(params).forEach(function (k) { url.searchParams.set(k, params[k]); });
    const res = await fetch(url.toString());
    const text = await res.text();
    let data;
    try { data = JSON.parse(text); } catch (_) { data = text; }
    return { ok: res.ok, status: res.status, data: data, raw: text };
  }

  function run(label, fn) {
    setButtons(true);
    fn()
      .then(function (r) {
        const ok = r.ok;
        const raw = typeof r.data === 'object' && r.data !== null
          ? JSON.stringify(r.data)
          : r.raw;
        const pretty = typeof r.data === 'object' && r.data !== null
          ? JSON.stringify(r.data, null, 2)
          : r.raw;
        addLog(label, ok, raw, pretty);
      })
      .catch(function (err) {
        const msg = err.message || String(err);
        addLog(label, false, msg, msg);
      })
      .finally(function () { setButtons(false); });
  }

  document.getElementById('btn-health').addEventListener('click', function () {
    run('GET /health', function () { return fetchApi('/health'); });
  });
  document.getElementById('btn-hk').addEventListener('click', function () {
    run('GET /api/hk', function () { return fetchApi('/api/hk'); });
  });
})();
