const $ = (s, r = document) => r.querySelector(s);
const esc = s => String(s).replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
const pid = id => 'RM-' + String(id).padStart(3, '0');
const fmt = n => Number(n).toLocaleString('en-US');
const PALETTE = ['#e8a93e', '#58b4c2', '#b794d4', '#8fb573', '#d9654f', '#9aa5b1'];

const S = {
  papers: {}, order: [], graph: { nodes: [], edges: [], groups: 0 },
  sel: null, view: 'library', query: '', sort: { key: 'id', dir: 1 },
  tag: null, from: null, to: null, topN: 5,
  pos: {}, hi: null, path: null, mode: null, level: 1
};

const VIEWS = {
  library:   { no: '01', name: 'Library',   sub: 'Hash table  /  paper store', fn: vLibrary },
  tags:      { no: '02', name: 'Topics',    sub: 'Hash table  /  tag index', fn: vTags },
  timeline:  { no: '03', name: 'Timeline',  sub: 'Binary search tree  /  by year', fn: vTimeline },
  graph:     { no: '04', name: 'Network',   sub: 'Graph  /  BFS  /  DFS', fn: vGraph },
  rankings:  { no: '05', name: 'Rankings',  sub: 'Max heap  /  top cited and recommendations', fn: vRankings },
  inspector: { no: '06', name: 'Inspector', sub: 'Live data structure internals', fn: vInspector }
};

async function api(path, data) {
  const opt = data ? { method: 'POST', headers: { 'Content-Type': 'application/x-www-form-urlencoded' }, body: new URLSearchParams(data) } : {};
  const res = await fetch(path, opt);
  const json = await res.json();
  if (!res.ok) throw new Error(json.error || 'Request failed');
  return json;
}

let toastTimer;
function toast(msg, bad) {
  const t = $('#toast');
  t.textContent = msg;
  t.className = 'show' + (bad ? ' err' : '');
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => t.className = '', 2600);
}

function tip(e, html) {
  const t = $('#tip');
  if (!html) { t.style.display = 'none'; return; }
  t.innerHTML = html;
  t.style.display = 'block';
  t.style.left = Math.min(e.clientX + 14, innerWidth - 340) + 'px';
  t.style.top = (e.clientY + 14) + 'px';
}

const P = id => S.papers[id];
const chips = tags => tags.map(t => `<button class="chip" data-tag="${esc(t)}">${esc(t)}</button>`).join('');

async function loadAll() {
  const list = await api('/api/papers');
  S.papers = {};
  list.forEach(p => S.papers[p.id] = p);
  S.order = list.map(p => p.id).sort((a, b) => a - b);
  S.graph = await api('/api/graph');
  if (S.sel && !P(S.sel)) S.sel = null;
  S.hi = null; S.path = null; S.mode = null;
  $('#stats').innerHTML = `<div><b>${S.order.length}</b>Papers</div><div><b>${S.graph.edges.length}</b>Links</div><div><b>${S.graph.groups}</b>Groups</div>`;
  renderPanel();
  render();
}

function buildNav() {
  $('#nav').innerHTML = Object.entries(VIEWS).map(([k, v]) =>
    `<button data-view="${k}" class="${k === S.view ? 'on' : ''}"><span class="no">${v.no}</span><span>${v.name}</span></button>`).join('');
}

async function render() {
  const v = VIEWS[S.view];
  $('#eyebrow').textContent = v.sub;
  $('#title').textContent = v.name;
  document.querySelectorAll('#nav button').forEach(b => b.classList.toggle('on', b.dataset.view === S.view));
  const el = $('#view');
  try { await v.fn(el); } catch (e) { el.innerHTML = `<div class="empty">${esc(e.message)}</div>`; }
}

function setView(v) { S.view = v; render(); }

function select(id) {
  S.sel = id;
  renderPanel();
  document.querySelectorAll('tbody tr[data-id]').forEach(r => r.classList.toggle('sel', +r.dataset.id === id));
  if (S.view === 'graph') drawGraph();
  if (S.view === 'rankings') vRankings($('#view'));
}

/* ---------- detail panel ---------- */
async function renderPanel() {
  const el = $('#panel');
  const p = P(S.sel);
  if (!p) { el.hidden = true; return; }
  el.hidden = false;
  el.innerHTML = `
    <button class="close" id="closePanel" title="Close">&times;</button>
    <div class="pid">${pid(p.id)}</div>
    <h2>${esc(p.title)}</h2>
    <div class="muted">${esc(p.author)}</div>
    <div class="facts"><div><b>${p.year}</b>Year</div><div><b>${fmt(p.citations)}</b>Cited</div><div><b>${p.neighbors.length}</b>Links</div></div>
    <div>${chips(p.tags)}</div>
    <div class="sect"><div class="label">Connected papers</div>
      <div class="linklist">${p.neighbors.length ? p.neighbors.map(n => `<button data-go="${n}"><span class="lm">${pid(n)}</span><span class="lt">${esc(P(n).title)}</span></button>`).join('') : '<div class="muted">No connections yet.</div>'}</div>
    </div>
    <div class="sect"><div class="label">Add connection</div>
      <div class="row"><input id="linkTo" type="number" min="1" max="100" placeholder="Paper ID" style="width:110px"><button class="btn sm" id="linkBtn">Connect</button></div>
    </div>
    <div class="sect"><div class="label">Recommended next</div><div class="linklist" id="recs"><div class="muted">Loading...</div></div></div>
    <div class="sect"><button class="btn danger sm" id="delBtn">Remove paper</button></div>`;
  try {
    const recs = await api('/api/recommend?id=' + p.id);
    if (S.sel !== p.id) return;
    $('#recs').innerHTML = recs.length ? recs.map(r => `<button data-go="${r.id}"><span class="lm">${r.shared} tag${r.shared === 1 ? '' : 's'}</span><span class="lt">${esc(P(r.id).title)}</span></button>`).join('') : '<div class="muted">No recommendations yet.</div>';
  } catch (e) { /* panel closed */ }
}

/* ---------- 01 library ---------- */
async function vLibrary(el) {
  let ids = S.order.slice();
  if (S.query) ids = await api('/api/search?q=' + encodeURIComponent(S.query));
  const { key, dir } = S.sort;
  const val = id => key === 'title' ? P(id).title.toLowerCase() : key === 'links' ? P(id).neighbors.length : P(id)[key];
  ids.sort((a, b) => (val(a) > val(b) ? 1 : val(a) < val(b) ? -1 : 0) * dir);
  if (!ids.length) { el.innerHTML = `<div class="empty">${S.query ? 'No title contains "' + esc(S.query) + '"' : 'The library is empty. Add a paper to begin.'}</div>`; return; }
  const max = Math.max(...S.order.map(i => P(i).citations), 1);
  const th = (k, name) => `<th data-sort="${k}" class="${key === k ? 'on' : ''}">${name}${key === k ? (dir > 0 ? ' &uarr;' : ' &darr;') : ''}</th>`;
  el.innerHTML = `<table><thead><tr>${th('id', 'ID')}${th('title', 'Paper')}${th('year', 'Year')}${th('citations', 'Citations')}<th style="cursor:default">Tags</th>${th('links', 'Links')}</tr></thead><tbody>` +
    ids.map(id => { const p = P(id); return `<tr data-id="${id}" class="${id === S.sel ? 'sel' : ''}">
      <td class="pid">${pid(id)}</td>
      <td><div class="t">${esc(p.title)}</div><div class="a">${esc(p.author)}</div></td>
      <td class="mono">${p.year}</td>
      <td><div class="bar"><i style="width:${Math.max(3, p.citations / max * 100)}%"></i><span>${fmt(p.citations)}</span></div></td>
      <td>${chips(p.tags)}</td><td class="mono">${p.neighbors.length}</td></tr>`; }).join('') +
    `</tbody></table><div class="info">${ids.length} of ${S.order.length} papers</div>`;
}

/* ---------- 02 topics ---------- */
async function vTags(el) {
  const tags = await api('/api/tags');
  tags.sort((a, b) => b.ids.length - a.ids.length || a.tag.localeCompare(b.tag));
  if (!tags.length) { el.innerHTML = '<div class="empty">No tags yet.</div>'; return; }
  if (!S.tag || !tags.find(t => t.tag === S.tag)) S.tag = tags[0].tag;
  const cur = tags.find(t => t.tag === S.tag);
  const max = tags[0].ids.length;
  el.innerHTML = `<div class="split">
    <div><div class="label">${tags.length} tags  /  hash bucket in brackets</div><div class="taglist">${tags.map(t =>
      `<button data-pick="${esc(t.tag)}" class="${t.tag === S.tag ? 'on' : ''}"><span class="n">${esc(t.tag)}</span><span class="c">${t.ids.length}  [${t.bucket}]</span><div class="meter"><i style="width:${t.ids.length / max * 100}%"></i></div></button>`).join('')}</div></div>
    <div><div class="label">Papers tagged "${esc(cur.tag)}"</div><table><tbody>${cur.ids.map(id => `<tr data-id="${id}" class="${id === S.sel ? 'sel' : ''}"><td class="pid">${pid(id)}</td><td><div class="t">${esc(P(id).title)}</div><div class="a">${esc(P(id).author)}</div></td><td class="mono">${P(id).year}</td></tr>`).join('')}</tbody></table></div></div>`;
}

/* ---------- 03 timeline ---------- */
async function vTimeline(el) {
  const years = S.order.map(i => P(i).year);
  const lo = Math.min(...years), hi = Math.max(...years);
  if (S.from === null) { S.from = lo; S.to = hi; }
  const ids = await api(`/api/timeline?from=${S.from}&to=${S.to}`);
  const by = {};
  ids.forEach(id => (by[P(id).year] = by[P(id).year] || []).push(id));
  const ys = Object.keys(by).map(Number).sort((a, b) => a - b);
  const colW = 64, cell = 26, base = 40;
  const height = Math.max(...ys.map(y => by[y].length), 1) * (cell + 4) + base + 30;
  const span = ys.length ? ys[ys.length - 1] - ys[0] + 1 : 1;
  const x = y => 40 + (y - ys[0]) * 30;
  const width = ys.length ? x(ys[ys.length - 1]) + 80 : 300;
  let svg = `<svg width="${width}" height="${height}">`;
  svg += `<line x1="20" x2="${width - 20}" y1="${height - base}" y2="${height - base}" stroke="#2c3b4b"/>`;
  ys.forEach(y => {
    svg += `<line x1="${x(y)}" x2="${x(y)}" y1="${height - base}" y2="${height - base + 6}" stroke="#566272"/><text x="${x(y)}" y="${height - base + 22}" fill="#8c96a2" font-size="11" text-anchor="middle">${y}</text>`;
    by[y].forEach((id, i) => {
      const yy = height - base - (i + 1) * (cell + 4);
      svg += `<g class="tl" data-id="${id}" style="cursor:pointer"><rect x="${x(y) - cell / 2}" y="${yy}" width="${cell}" height="${cell}" fill="${id === S.sel ? '#e8a93e' : '#151d27'}" stroke="${id === S.sel ? '#e8a93e' : '#58b4c2'}"/><text x="${x(y)}" y="${yy + 17}" font-size="10" text-anchor="middle" fill="${id === S.sel ? '#15110a' : '#e9e4d4'}">${id}</text></g>`;
    });
  });
  svg += '</svg>';
  el.innerHTML = `<div class="row" style="margin-bottom:16px"><span class="label" style="margin:0">Range</span>
    <input id="yFrom" type="number" value="${S.from}" style="width:90px"><span class="muted">to</span><input id="yTo" type="number" value="${S.to}" style="width:90px">
    <button class="btn sm" id="yGo">Apply</button><button class="btn sm" id="yAll">Full range</button><span class="spacer"></span><span class="muted mono">${ids.length} papers, ${span} years</span></div>
    <div class="scroll">${ids.length ? svg : '<div class="empty">No papers in this range.</div>'}</div>
    <div class="label" style="margin-top:24px">In-order traversal (oldest to newest)</div>
    <div class="linklist">${ids.map(id => `<button data-go="${id}"><span class="lm">${P(id).year}</span><span class="lt">${esc(P(id).title)}</span><span class="lm">${pid(id)}</span></button>`).join('')}</div>`;
}

/* ---------- 04 network ---------- */
function clusters() {
  const parent = {};
  S.graph.nodes.forEach(n => parent[n] = n);
  const find = a => parent[a] === a ? a : (parent[a] = find(parent[a]));
  S.graph.edges.forEach(([a, b]) => parent[find(a)] = find(b));
  const size = {};
  S.graph.nodes.forEach(n => size[find(n)] = (size[find(n)] || 0) + 1);
  const roots = Object.keys(size).sort((a, b) => size[b] - size[a]);
  const idx = {};
  S.graph.nodes.forEach(n => idx[n] = roots.indexOf(String(find(n))));
  return idx;
}

function layout() {
  const ids = S.graph.nodes, n = ids.length;
  ids.forEach((id, i) => { if (!S.pos[id]) { const a = i / n * Math.PI * 2; S.pos[id] = { x: Math.cos(a) * .4 + Math.random() * .05, y: Math.sin(a) * .4 + Math.random() * .05 }; } });
  const k = Math.sqrt(1 / Math.max(n, 1)) * 1.05;
  let t = .08;
  for (let it = 0; it < 320; it++) {
    const F = {};
    ids.forEach(id => F[id] = { x: 0, y: 0 });
    for (let i = 0; i < n; i++) for (let j = i + 1; j < n; j++) {
      const a = S.pos[ids[i]], b = S.pos[ids[j]];
      let dx = a.x - b.x, dy = a.y - b.y, d = Math.hypot(dx, dy) || .001;
      const f = k * k / d;
      F[ids[i]].x += dx / d * f; F[ids[i]].y += dy / d * f;
      F[ids[j]].x -= dx / d * f; F[ids[j]].y -= dy / d * f;
    }
    S.graph.edges.forEach(([u, v]) => {
      const a = S.pos[u], b = S.pos[v];
      let dx = a.x - b.x, dy = a.y - b.y, d = Math.hypot(dx, dy) || .001;
      const f = d * d / k * .6;
      F[u].x -= dx / d * f; F[u].y -= dy / d * f;
      F[v].x += dx / d * f; F[v].y += dy / d * f;
    });
    ids.forEach(id => {
      const p = S.pos[id];
      F[id].x -= p.x * .9; F[id].y -= p.y * .9;
      const m = Math.hypot(F[id].x, F[id].y) || 1, s = Math.min(m, t);
      p.x += F[id].x / m * s; p.y += F[id].y / m * s;
    });
    t *= .985;
  }
}

async function vGraph(el) {
  el.innerHTML = `<div class="row" style="margin-bottom:14px">
      <button class="btn sm" id="gNear">Nearby (BFS)</button>
      <select id="gLevel">${[1, 2, 3].map(l => `<option value="${l}" ${l === S.level ? 'selected' : ''}>${l} link${l > 1 ? 's' : ''}</option>`).join('')}</select>
      <button class="btn sm ${S.mode === 'path' ? 'on' : ''}" id="gPath">Shortest path (BFS)</button>
      <button class="btn sm" id="gArea">Explore area (DFS)</button>
      <button class="btn sm" id="gReset">Reset</button>
      <span class="spacer"></span><span class="muted mono">${S.graph.nodes.length} papers  /  ${S.graph.edges.length} links  /  ${S.graph.groups} groups</span></div>
    <div class="graphwrap"><canvas id="cv"></canvas><div class="legend">Click a paper to select it. Colour = research group.</div></div>
    <div class="info" id="ginfo">Select a paper, then use a tool above.</div>`;
  const key = S.graph.nodes.join(',') + '|' + S.graph.edges.length;
  if (S.layoutKey !== key) { layout(); S.layoutKey = key; }
  drawGraph();
  const cv = $('#cv');
  cv.onclick = e => { const id = hitNode(e); if (id) graphClick(id); };
  cv.onmousemove = e => { const id = hitNode(e); cv.style.cursor = id ? 'pointer' : 'crosshair'; tip(e, id ? `<span class="pid">${pid(id)}</span> ${esc(P(id).title)}` : null); };
  cv.onmouseleave = () => tip(null, null);
}

function hitNode(e) {
  const r = $('#cv').getBoundingClientRect(), x = e.clientX - r.left, y = e.clientY - r.top;
  let best = null, bd = 16;
  for (const id in S.screen || {}) { const p = S.screen[id], d = Math.hypot(p.x - x, p.y - y); if (d < bd) { bd = d; best = +id; } }
  return best;
}

function drawGraph() {
  const cv = $('#cv');
  if (!cv) return;
  const dpr = devicePixelRatio || 1, w = cv.clientWidth, h = cv.clientHeight;
  cv.width = w * dpr; cv.height = h * dpr;
  const g = cv.getContext('2d');
  g.scale(dpr, dpr);
  const ids = S.graph.nodes;
  if (!ids.length) return;
  let minX = 1e9, maxX = -1e9, minY = 1e9, maxY = -1e9;
  ids.forEach(id => { const p = S.pos[id]; minX = Math.min(minX, p.x); maxX = Math.max(maxX, p.x); minY = Math.min(minY, p.y); maxY = Math.max(maxY, p.y); });
  const m = 46, sx = (w - 2 * m) / ((maxX - minX) || 1), sy = (h - 2 * m) / ((maxY - minY) || 1);
  S.screen = {};
  ids.forEach(id => S.screen[id] = { x: m + (S.pos[id].x - minX) * sx, y: m + (S.pos[id].y - minY) * sy });
  const grp = clusters();
  const pathSet = new Set(S.path || []);
  const active = S.hi || S.path;
  const lit = id => !active || (S.hi && S.hi[id] !== undefined) || pathSet.has(id);

  S.graph.edges.forEach(([a, b]) => {
    const pa = S.screen[a], pb = S.screen[b];
    let on = lit(a) && lit(b), strong = false;
    if (S.path) { const i = S.path.indexOf(a), j = S.path.indexOf(b); strong = i >= 0 && j >= 0 && Math.abs(i - j) === 1; on = strong; }
    g.strokeStyle = strong ? '#e8a93e' : on && active ? '#58b4c2' : '#25313e';
    g.lineWidth = strong ? 2.2 : 1;
    g.globalAlpha = active && !on ? .25 : 1;
    g.beginPath(); g.moveTo(pa.x, pa.y); g.lineTo(pb.x, pb.y); g.stroke();
  });
  ids.forEach(id => {
    const p = S.screen[id], c = PALETTE[grp[id] % PALETTE.length], sel = id === S.sel, size = sel ? 13 : 9;
    g.globalAlpha = active && !lit(id) ? .25 : 1;
    g.fillStyle = c;
    g.fillRect(p.x - size / 2, p.y - size / 2, size, size);
    if (sel) { g.strokeStyle = '#e9e4d4'; g.lineWidth = 1.5; g.strokeRect(p.x - size / 2 - 3, p.y - size / 2 - 3, size + 6, size + 6); }
    g.fillStyle = '#8c96a2'; g.font = '10px ui-monospace, Consolas, monospace'; g.textAlign = 'center';
    g.fillText(id, p.x, p.y + size / 2 + 12);
    if (S.hi && S.hi[id] > 0) { g.fillStyle = '#15110a'; g.font = '8px ui-monospace, Consolas, monospace'; g.fillText(S.hi[id], p.x, p.y + 3); }
  });
  g.globalAlpha = 1;
}

function ginfo(html) { const el = $('#ginfo'); if (el) el.innerHTML = html; }

async function graphClick(id) {
  if (S.mode === 'path' && S.sel && id !== S.sel) {
    const r = await api(`/api/path?from=${S.sel}&to=${id}`);
    S.mode = null; S.hi = null; S.path = r.path.length ? r.path : null;
    $('#gPath').classList.remove('on');
    ginfo(r.path.length ? `Shortest path: <b>${r.path.length - 1} link${r.path.length === 2 ? '' : 's'}</b>  ${r.path.map(pid).join('  ->  ')}` : `No path between ${pid(S.sel)} and ${pid(id)}. They are in different research groups.`);
    drawGraph();
    return;
  }
  S.hi = null; S.path = null;
  select(id);
  ginfo(`Selected <b>${pid(id)}</b> ${esc(P(id).title)}`);
}

/* ---------- 05 rankings ---------- */
async function vRankings(el) {
  const top = await api('/api/top?n=' + S.topN);
  const max = P(top[0]) ? P(top[0]).citations : 1;
  let recHtml = '<div class="empty" style="padding:30px 0">Select a paper in any view to see recommendations.</div>', head = '';
  if (S.sel && P(S.sel)) {
    const recs = await api('/api/recommend?id=' + S.sel);
    head = `for ${pid(S.sel)}`;
    recHtml = recs.length ? recs.map((r, i) => `<div class="rank" data-go="${r.id}"><div class="no">${String(i + 1).padStart(2, '0')}</div><div><div class="t">${esc(P(r.id).title)}</div><div class="m"><span>${r.shared} shared tag${r.shared === 1 ? '' : 's'}</span><span>${r.level} link${r.level > 1 ? 's' : ''} away</span><span>${fmt(P(r.id).citations)} cited</span></div></div></div>`).join('') : '<div class="empty" style="padding:30px 0">This paper has no connections yet.</div>';
  }
  el.innerHTML = `<div class="two">
    <div><div class="row" style="margin-bottom:10px"><span class="label" style="margin:0">Most cited</span><span class="spacer"></span>
      <select id="topN">${[5, 10, 15].map(n => `<option value="${n}" ${n === S.topN ? 'selected' : ''}>Top ${n}</option>`).join('')}</select></div>
      ${top.map((id, i) => `<div class="rank" data-go="${id}"><div class="no">${String(i + 1).padStart(2, '0')}</div><div><div class="t">${esc(P(id).title)}</div><div class="m"><i style="width:${P(id).citations / max * 160}px"></i><span>${fmt(P(id).citations)}</span><span>${pid(id)}</span></div></div></div>`).join('')}</div>
    <div><div class="label">Recommended ${head}</div>${recHtml}
      <div class="info">Score = shared tags, then closeness in the network, then citations.</div></div></div>`;
}

/* ---------- 06 inspector ---------- */
async function vInspector(el) {
  const d = await api('/api/inspect');
  const buckets = d.hash.map((ids, b) => `<div class="bucket"><span class="k">${String(b).padStart(2, '0')}</span>${ids.length ? ids.map(id => `<span class="node" data-go="${id}">${pid(id)}</span>`).join('<span class="arrow">&rarr;</span>') + '<span class="arrow">&rarr; null</span>' : '<span class="none">empty</span>'}</div>`).join('');

  const pos = [];
  let counter = 0, depthMax = 0;
  (function walk(n, depth) { if (!n) return; walk(n.left, depth + 1); n.x = counter++; n.d = depth; depthMax = Math.max(depthMax, depth); pos.push(n); walk(n.right, depth + 1); })(d.bst, 0);
  const W = Math.max(pos.length * 48 + 40, 300), H = (depthMax + 1) * 62 + 30;
  let lines = '', boxes = '';
  (function edges(n) { if (!n) return; [n.left, n.right].forEach(c => { if (c) { lines += `<line x1="${n.x * 48 + 30}" y1="${n.d * 62 + 28}" x2="${c.x * 48 + 30}" y2="${c.d * 62 + 28}" stroke="#2c3b4b"/>`; edges(c); } }); })(d.bst);
  pos.forEach(n => boxes += `<g class="tl" data-id="${n.id}" style="cursor:pointer"><rect x="${n.x * 48 + 12}" y="${n.d * 62 + 12}" width="36" height="32" fill="#151d27" stroke="#58b4c2"/><text x="${n.x * 48 + 30}" y="${n.d * 62 + 26}" font-size="10" fill="#e9e4d4" text-anchor="middle">${n.year}</text><text x="${n.x * 48 + 30}" y="${n.d * 62 + 38}" font-size="9" fill="#e8a93e" text-anchor="middle">#${n.id}</text></g>`);

  el.innerHTML = `<div class="label">Hash table: ${d.hash.length} buckets, chaining ( id mod ${d.hash.length} )</div>
    <div class="box" style="margin-bottom:28px;columns:2;column-gap:40px">${buckets}</div>
    <div class="label">Binary search tree by year (root: ${d.bst ? d.bst.year : '-'})</div>
    <div class="scroll" style="margin-bottom:28px"><svg width="${W}" height="${H}">${lines}${boxes}</svg></div>
    <div class="label">Max heap built from citations (array order)</div>
    <div class="cells">${d.heap.map((h, i) => `<div class="cell" data-go="${h.id}"><small>[${i}]</small>${pid(h.id)}<small>${fmt(h.score)}</small></div>`).join('')}</div>`;
}

/* ---------- events ---------- */
document.addEventListener('click', async e => {
  const t = e.target;
  const nav = t.closest('#nav button'); if (nav) return setView(nav.dataset.view);
  const sortTh = t.closest('th[data-sort]');
  if (sortTh) { const k = sortTh.dataset.sort; S.sort = { key: k, dir: S.sort.key === k ? -S.sort.dir : 1 }; return render(); }
  const tagBtn = t.closest('.chip[data-tag]'); if (tagBtn) { S.tag = tagBtn.dataset.tag; return setView('tags'); }
  const pick = t.closest('[data-pick]'); if (pick) { S.tag = pick.dataset.pick; return render(); }
  const go = t.closest('[data-go]'); if (go) return select(+go.dataset.go);
  const tl = t.closest('.tl'); if (tl) return select(+tl.dataset.id);
  const row = t.closest('tbody tr[data-id]'); if (row) return select(+row.dataset.id);
  if (t.closest('#closePanel')) { S.sel = null; renderPanel(); document.querySelectorAll('tbody tr.sel').forEach(r => r.classList.remove('sel')); if (S.view === 'graph') drawGraph(); return; }
  if (t.closest('#linkBtn')) {
    try { await api('/api/connect', { a: S.sel, b: $('#linkTo').value }); toast('Connection added'); await loadAll(); } catch (err) { toast(err.message, true); }
    return;
  }
  if (t.closest('#delBtn')) {
    if (!confirm('Remove ' + pid(S.sel) + '?')) return;
    try { await api('/api/remove', { id: S.sel }); S.sel = null; toast('Paper removed'); await loadAll(); } catch (err) { toast(err.message, true); }
    return;
  }
  if (t.closest('#yGo')) { S.from = +$('#yFrom').value; S.to = +$('#yTo').value; return render(); }
  if (t.closest('#yAll')) { S.from = null; return render(); }
  if (t.closest('#gReset')) { S.hi = null; S.path = null; S.mode = null; drawGraph(); return render(); }
  if (t.closest('#gNear')) {
    if (!S.sel) return ginfo('Select a paper first.');
    S.level = +$('#gLevel').value; S.path = null;
    const r = await api(`/api/nearby?id=${S.sel}&level=${S.level}`);
    S.hi = { [S.sel]: 0 }; r.forEach(x => S.hi[x.id] = x.level);
    ginfo(`<b>${r.length}</b> paper${r.length === 1 ? '' : 's'} within ${S.level} link${S.level > 1 ? 's' : ''} of ${pid(S.sel)} (BFS). Numbers show the level.`);
    return drawGraph();
  }
  if (t.closest('#gPath')) {
    if (!S.sel) return ginfo('Select a start paper first, then click Shortest path and choose the target.');
    S.mode = 'path'; S.hi = null; S.path = null; t.closest('#gPath').classList.add('on');
    return ginfo(`Start: <b>${pid(S.sel)}</b>. Now click the target paper.`);
  }
  if (t.closest('#gArea')) {
    if (!S.sel) return ginfo('Select a paper first.');
    const r = await api('/api/cluster?id=' + S.sel);
    S.path = null; S.hi = {}; r.forEach(id => S.hi[id] = 1); S.hi[S.sel] = 0;
    ginfo(`This research area has <b>${r.length}</b> paper${r.length === 1 ? '' : 's'} (DFS). The network has ${S.graph.groups} separate group${S.graph.groups === 1 ? '' : 's'}.`);
    return drawGraph();
  }
  if (t.closest('#addBtn')) { $('#addForm').reset(); $('#dlg').showModal(); return; }
  if (t.closest('#cancelAdd')) return $('#dlg').close();
});

document.addEventListener('change', e => {
  if (e.target.id === 'topN') { S.topN = +e.target.value; vRankings($('#view')); }
});

$('#addForm').addEventListener('submit', async e => {
  e.preventDefault();
  const data = Object.fromEntries(new FormData(e.target));
  try {
    await api('/api/add', data);
    $('#dlg').close();
    S.sel = +data.id;
    toast('Paper added and linked by tags');
    await loadAll();
  } catch (err) { toast(err.message, true); }
});

let qTimer;
$('#q').addEventListener('input', e => {
  clearTimeout(qTimer);
  qTimer = setTimeout(() => { S.query = e.target.value.trim(); if (S.view !== 'library') { S.view = 'library'; } render(); }, 180);
});

document.addEventListener('keydown', e => {
  if (e.key === '/' && document.activeElement.tagName !== 'INPUT') { e.preventDefault(); $('#q').focus(); }
  if (e.key === 'Escape' && document.activeElement.tagName !== 'INPUT' && !$('#dlg').open) { S.sel = null; renderPanel(); render(); }
});

addEventListener('resize', () => { if (S.view === 'graph') drawGraph(); });

buildNav();
loadAll().catch(e => $('#view').innerHTML = `<div class="empty">Could not reach the C++ server: ${esc(e.message)}</div>`);
