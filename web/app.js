// Dashboard controller: SSE in, REST out, rendering. All numbers displayed come from the C engine.
const RG = { snap: null, snapAt: 0, hello: null, routeInfo: {}, djCache: null, cmp: null, view: 'command', sel: null, lastHeavy: 0 };
const $ = id => document.getElementById(id);
const TYPE_ICON = ['🚑', '🚒', '🚓', '🛟'];
const hms = m => { const s = Math.floor(m * 60); return [Math.floor(s / 3600), Math.floor(s / 60) % 60, s % 60].map(x => String(x).padStart(2, '0')).join(':'); };
RG.clock = () => { const s = RG.snap; if (!s) return 0; const run = s.state === 'running'; return Math.min(s.horizon, s.clock + (run ? (performance.now() - RG.snapAt) / 60000 * s.speed : 0)); };

// ---------- controls ----------
async function api(path, body) {
  try { const r = await fetch('/api/' + path, { method: body === undefined ? 'GET' : 'POST', headers: { 'Content-Type': 'application/json' }, body: body === undefined ? undefined : JSON.stringify(body) }); const j = await r.json(); if (!j.ok) banner(j.error); return j; }
  catch (e) { banner('Cannot reach the RescueGrid server: ' + e.message); return { ok: false }; }
}
function banner(msg) { const b = $('banner'); b.hidden = !msg; b.textContent = msg || ''; }
const seedVal = () => Math.max(0, parseInt($('seed').value || '0', 10) || 0);
async function startSim(seed) {
  if (RG.snap) { await api('reset', {}); await new Promise(r => setTimeout(r, 300)); }
  banner(''); await api('start', { seed: seed ?? seedVal(), speed: +$('speed').value, strategy: $('strategy').value });
}
$('bStart').onclick = () => startSim();
$('bPause').onclick = () => api('pause', {}); $('bResume').onclick = () => api('resume', {});
$('bReset').onclick = () => api('reset', {});
$('bSeed').onclick = () => { $('seed').value = Math.floor(Math.random() * 99999); };
$('speed').onchange = () => { if (RG.snap) api('speed', { speed: +$('speed').value }); };
$('bCompare').onclick = async () => { $('bCompare').disabled = true; const j = await api('compare', { seed: seedVal() }); $('bCompare').disabled = false; if (j.ok) { RG.cmp = j.comparison; RGCharts.compare(RG.cmp); loadResults(); show('analytics'); } };
$('bDemo').onclick = async () => { $('seed').value = 2025; $('speed').value = '30'; $('strategy').value = 'priority'; const j = await api('compare', { seed: 2025 }); if (j.ok) { RG.cmp = j.comparison; RGCharts.compare(RG.cmp); } await startSim(2025); show('command'); };
$('nav').onclick = e => { if (e.target.dataset.view) show(e.target.dataset.view); };
function show(v) { RG.view = v; document.querySelectorAll('.view').forEach(x => x.classList.toggle('on', x.id === 'view-' + v)); document.querySelectorAll('#nav button').forEach(b => b.classList.toggle('on', b.dataset.view === v));
  if (v === 'command' && RGMap.map) setTimeout(() => RGMap.map.invalidateSize(), 50); if (v === 'results') loadResults(); render(true); }
['fCat', 'fSev', 'fStat'].forEach(id => $(id).onchange = () => render(true));

// ---------- server-sent events ----------
function connect() {
  const es = new EventSource('/events');
  es.onmessage = ev => {
    let m; try { m = JSON.parse(ev.data); } catch (e) { return; }
    if (m.type === 'hello') { RG.hello = m; RGMap.fit(m.graph.bounds); }
    else if (m.type === 'status') banner(m.error || (m.engine_alive ? '' : 'The C engine is not running.'));
    else if (m.type === 'fatal' || m.type === 'error') banner(m.message);
    else if (m.type === 'comparison') { RG.cmp = m; RGCharts.compare(m); }
    else if (m.type === 'ack' && m.cmd === 'reset') { RG.snap = null; RG.routeInfo = {}; RG.djCache = null; RG.sel = null; RGMap.reset(); render(true); }
    else if (m.type === 'snapshot') { if (RG.snap && m.clock < RG.snap.clock - 1e-6 && m.counts.generated < RG.snap.counts.generated) { RGMap.reset(); RG.routeInfo = {}; RG.djCache = null; } RG.snap = m; RG.snapAt = performance.now(); const dj = m.dsa.dijkstra; if (dj && dj.visited_nodes) RG.djCache = { seq: dj.seq, nodes: dj.visited_nodes };   // sent once per search, so cache it whatever tab is open
      for (const r of m.routes) RG.routeInfo[r.incident_id] = r; onSnapshot(); }
  };
  es.onerror = () => banner('Lost connection to the server - retrying…');
  es.onopen = () => { if (!$('banner').textContent.includes('engine')) banner(''); };
}

// ---------- rendering ----------
function onSnapshot() { const now = performance.now(); if (now - RG.lastHeavy > 180) { RG.lastHeavy = now; render(false); } }
function render(force) {
  const s = RG.snap; const st = s ? s.state : 'idle';
  if (RG.view === 'manage' && window.RGFleet) RGFleet.render(s);
  $('state').textContent = st; $('state').className = 'pill ' + st;
  $('bStart').disabled = false; $('bPause').disabled = st !== 'running'; $('bResume').disabled = st !== 'paused'; $('bReset').disabled = !s;
  if (!s) { $('clock').textContent = '00:00:00'; ['cActive', 'cPending', 'cDone', 'cGen'].forEach(i => $(i).textContent = '0'); $('cFree').textContent = '–'; ['queue', 'log', 'strip', 'miniMetrics'].forEach(i => $(i).innerHTML = ''); $('incTable').innerHTML = ''; $('fleetTable').innerHTML = ''; $('lab').innerHTML = ''; return; }
  const c = s.counts; $('cActive').textContent = c.active; $('cPending').textContent = c.pending; $('cDone').textContent = c.completed; $('cFree').textContent = `${c.teams_free} of ${c.teams_total}`; $('cGen').textContent = `${c.generated} / ${s.total_incidents}`;
  RGMap.update(s);
  const inc = s.incidents.slice().sort((a, b) => b.priority - a.priority);
  $('queue').innerHTML = inc.filter(i => i.status !== 4).slice(0, 25).map(i => `<div class="row" data-id="${i.id}"><span>${catIcon(i.cat)}</span><span class="badge s-${i.sev_name}">${i.sev_name}</span><div><div class="bar"><i style="width:${i.priority}%"></i></div><small class="muted">${i.people} people · ${i.status_name}</small></div><b>${i.priority.toFixed(0)}</b></div>`).join('') || '<p class="muted">no open incidents</p>';
  $('queue').querySelectorAll('.row').forEach(r => r.onclick = () => { RG.sel = +r.dataset.id; show('incidents'); });
  $('log').innerHTML = s.dsa.log.recent.slice().reverse().map(e => `<div><time>${hms(e.t)}</time>${esc(e.msg)}</div>`).join('');
  $('strip').innerHTML = s.teams.map(t => `<div class="chip st-${t.status}"><span>${TYPE_ICON[t.type]}</span><div><b>${t.label}</b><br><small>${t.status_name}${t.incident_id ? ' · #' + t.incident_id : ''}</small></div></div>`).join('');
  const m = s.metrics; if (m) $('miniMetrics').innerHTML = [['Avg waiting', fmt(m.avg_wait, 1, ' min')], ['Avg response', fmt(m.avg_response, 1, ' min')], ['Critical response', fmt(m.avg_critical_response, 1, ' min')], ['Completion rate', m.completion_rate === null ? 'n/a' : (m.completion_rate * 100).toFixed(0) + '%'], ['Total distance', fmt(m.total_dist_m / 1000, 1, ' km')], ['Utilisation', m.utilization === null ? 'n/a' : (m.utilization * 100).toFixed(0) + '%'], ['Strategy', s.strategy], ['Seed', s.seed]].map(([k, v]) => `<div><small>${k}</small><b>${v}</b></div>`).join('');
  if (RG.view === 'incidents') renderIncidents(s);
  if (RG.view === 'fleet') renderFleet(s);
  if (RG.view === 'lab') RGViz.render(s, RG.hello);
  if (RG.view === 'analytics') RGCharts.update(s);
}
const catIcon = c => ['⚕', '⚠', '🔥', '🛡', '🌊'][c];
function renderIncidents(s) {
  const f = { c: $('fCat').value, v: $('fSev').value, t: $('fStat').value };
  const rows = s.incidents.filter(i => (!f.c || i.cat_name === f.c) && (!f.v || i.sev_name === f.v) && (!f.t || i.status_name === f.t)).sort((a, b) => b.priority - a.priority);
  $('incTable').innerHTML = '<tr><th>ID</th><th>Category</th><th>Severity</th><th>Priority</th><th>People</th><th>Status</th><th>Team</th><th>Waiting</th><th>Response</th></tr>' + rows.map(i => {
    const wait = i.assigned !== null ? i.assigned - i.created : s.clock - i.created, resp = i.arrived !== null ? i.arrived - i.created : null;
    return `<tr class="click" data-id="${i.id}"><td>#${i.id}</td><td>${i.cat_name}</td><td><span class="badge s-${i.sev_name}">${i.sev_name}</span></td><td>${i.priority.toFixed(1)}</td><td>${i.people}</td><td>${i.status_name}</td><td>${i.team || '–'}</td><td>${fmt(wait, 1, ' min')}${i.assigned === null ? ' …' : ''}</td><td>${fmt(resp, 1, ' min')}</td></tr>`; }).join('');
  $('incTable').querySelectorAll('tr.click').forEach(r => r.onclick = () => { RG.sel = +r.dataset.id; renderIncidents(s); });
  const i = s.incidents.find(x => x.id === RG.sel); if (i) $('incDetail').innerHTML = '<h3>Incident detail</h3>' + incidentDetail(i);
}
function incidentDetail(i) {
  const r = RG.routeInfo[i.id];
  return `<b>#${i.id} · ${i.cat_name}</b> <span class="badge s-${i.sev_name}">${i.sev_name}</span><div class="muted">node ${i.node} · ${i.lat.toFixed(5)}, ${i.lon.toFixed(5)} · ${i.status_name}</div>
  <div class="calc">P = 0.5·S + 0.3·A + 0.2·T<br>S = ${i.S} (${i.sev_name})<br>A = ${i.people} people → ${i.A.toFixed(0)} (capped at 50)<br>T = ${i.T.toFixed(0)} (time sensitivity)<br>P = ${(0.5 * i.S).toFixed(1)} + ${(0.3 * i.A).toFixed(1)} + ${(0.2 * i.T).toFixed(1)} = <b>${i.priority.toFixed(1)}</b></div>
  <div>${whyTeam(i, r)}</div><div class="muted" style="margin-top:6px">created ${hms(i.created)} · assigned ${i.assigned === null ? '–' : hms(i.assigned)} · arrived ${i.arrived === null ? '–' : hms(i.arrived)} · completed ${i.completed === null ? '–' : hms(i.completed)}</div>`;
}
const whyTeam = (i, r) => i.team_id ? `Assigned to <b>${i.team}</b>` + (r ? ` - why: nearest of <b>${r.candidates}</b> free compatible team${r.candidates > 1 ? 's' : ''} by road travel time (${fmt(r.time_min, 1)} min, ${fmt(r.dist_m / 1000, 2)} km). Dijkstra finalised ${r.visited} nodes and stopped at the first eligible team.` : '') : 'Waiting: no free compatible team yet. It stays in the max-heap and is retried whenever a team is released.';
function renderFleet(s) {
  const clock = RG.clock(), mu = s.metrics ? s.metrics.team_util : [], jobs = s.metrics ? s.metrics.team_jobs : [];
  $('fleetTable').innerHTML = '<tr><th>Team</th><th>Type</th><th>Status</th><th>Emergency</th><th>ETA</th><th>Route</th><th>Position</th><th>Utilisation</th><th>Completed</th></tr>' + s.teams.map((t, k) => {
    const r = s.routes.find(x => x.team_id === t.id), eta = r ? Math.max(0, r.start + r.time_min - clock) : null, i = t.incident_id ? s.incidents.find(x => x.id === t.incident_id) : null;
    const pos = r && t.status === 2 ? RGMap.along(r, clock) : i && t.status === 3 ? [i.lat, i.lon] : [t.lat, t.lon];
    return `<tr><td><b>${t.label}</b></td><td>${TYPE_ICON[t.type]} ${t.type_name}</td><td>${t.status_name}</td><td>${t.incident_id ? '#' + t.incident_id : '–'}</td><td>${eta === null ? '–' : fmt(eta, 1, ' min')}</td><td>${r ? fmt(r.dist_m / 1000, 2, ' km') : '–'}</td><td>${pos[0].toFixed(5)}, ${pos[1].toFixed(5)}</td><td>${mu[k] === null || mu[k] === undefined ? 'n/a' : (mu[k] * 100).toFixed(0) + '%'}</td><td>${t.jobs}</td></tr>`; }).join('');
}
RG.showIncidentPopup = (m, id) => { const i = RG.snap.incidents.find(x => x.id === id); if (i) m.bindPopup(`<div style="color:#111;min-width:240px"><b>#${i.id} ${i.cat_name}</b> (${i.sev_name}, P=${i.priority.toFixed(1)})<br>${i.people} people · ${i.status_name}<br>${whyTeam(i, RG.routeInfo[id])}</div>`).openPopup(); };
RG.showTeamPopup = (m, id) => { const t = RG.snap.teams.find(x => x.id === id), i = t.incident_id ? RG.snap.incidents.find(x => x.id === t.incident_id) : null; m.bindPopup(`<div style="color:#111;min-width:230px"><b>${t.label}</b> · ${t.type_name}<br>${t.status_name}${i ? ` · incident #${i.id} (${i.cat_name}, ${i.sev_name})<br>${whyTeam(i, RG.routeInfo[i.id])}` : ' · standing by'}</div>`).openPopup(); };

async function loadResults() {
  const j = await api('results'); if (!j.ok) return;
  $('resTable').innerHTML = j.rows.length ? '<table><tr>' + j.header.map(h => `<th>${h}</th>`).join('') + '</tr>' + j.rows.map(r => '<tr>' + r.map(v => `<td>${v}</td>`).join('') + '</tr>').join('') + '</table>' : '<p class="muted">No results yet. Run "FCFS vs Priority" or let a live simulation finish.</p>';
  const st = await api('status'); const g = st.hello && st.hello.graph;
  $('cfg').innerHTML = `Default scenario: ~40 incidents over 120 virtual minutes · 10 teams (4 ambulance, 3 fire, 2 police, 1 disaster rescue) · service time 5–20 min · priority P = 0.5S + 0.3A + 0.2T.<br>` + (g ? `Road graph: ${g.nodes_kept} nodes kept of ${g.nodes_loaded} loaded (${g.directed_edges} directed edges, ${g.components} components).` : '');
}
(function loop() { if (RG.snap) { const c = RG.clock(); $('clock').textContent = hms(c); RGMap.tick(c); } requestAnimationFrame(loop); })();
RGMap.init(); RGCharts.init(); connect(); loadResults(); render(true);
