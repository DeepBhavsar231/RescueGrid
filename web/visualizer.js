// DSA Laboratory: draws the live state sent by the C engine. No data is invented here.
const esc = s => String(s).replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
const fmt = (v, d = 1, u = '') => v === null || v === undefined ? 'n/a' : (+v).toFixed(d) + u;
const RGViz = {
  tree(items, label, color) {                       // array-stored binary heap drawn as a tree (children of i: 2i+1, 2i+2)
    const n = Math.min(items.length, 31), W = 420, lv = Math.max(1, Math.floor(Math.log2(n)) + 1), H = lv * 52 + 8;
    if (!n) return '<p class="muted">empty</p>';
    const pos = i => { const l = Math.floor(Math.log2(i + 1)), k = i + 1 - 2 ** l; return [(k + .5) / 2 ** l * W, l * 52 + 24]; };
    let s = `<svg viewBox="0 0 ${W} ${H}">`;
    for (let i = 1; i < n; i++) { const [x1, y1] = pos(i), [x2, y2] = pos((i - 1) >> 1); s += `<line x1="${x1}" y1="${y1}" x2="${x2}" y2="${y2}" stroke="#596646"/>`; }
    for (let i = 0; i < n; i++) { const [x, y] = pos(i); s += `<circle cx="${x}" cy="${y}" r="17" fill="${i === 0 ? '#526b32' : '#303725'}" stroke="${color(items[i])}" stroke-width="2"/><text x="${x}" y="${y + 4}" fill="#f1f2e6" font-size="11" text-anchor="middle">${esc(label(items[i]))}</text>`; }
    return s + '</svg>' + (items.length > n ? `<p>+${items.length - n} more nodes not drawn</p>` : '');
  },
  panel(title, body, why, cx) { return `<div class="panel"><h3>${title}</h3>${body}<p>${why}<br><b>${cx}</b></p></div>`; },
  render(s, hello) {
    const d = s.dsa, sevOf = id => (s.incidents.find(i => i.id === id) || {}).sev_name || 'Low', P = [];
    P.push(this.panel('Max-heap · pending incidents', this.tree(d.maxheap, p => '#' + p.id, p => SEV_COLOR[sevOf(p.id)]) + `<div class="muted">root = next to be dispatched${s.strategy === 'FCFS' ? ' (FCFS mode: every key is 0, so creation time decides)' : ''}</div>`,
      'Holds waiting incidents; the largest priority is always at the root. Ties: earlier creation time, then smaller ID.', 'insert / extract O(log n) · peek O(1)'));
    const dj = d.dijkstra; if (dj && dj.visited_nodes) RG.djCache = { seq: dj.seq, nodes: dj.visited_nodes };
    P.push(this.panel('Dijkstra · graph exploration', this.dijkstraSVG(s, hello) + (dj ? `<div>Incident #${dj.incident_id} → ${esc(dj.team)} · explored <b>${dj.visited}</b> nodes · chose 1 of ${dj.candidates} free teams · ${fmt(dj.time_min, 1)} min, ${fmt(dj.dist_m / 1000, 2)} km</div>` : '<p class="muted">no assignment yet</p>'),
      'Starts at the incident and expands the closest unvisited node (min-heap) until it reaches the first free, compatible team, then stops.', 'O((V+E) log V)'));
    P.push(this.panel('Route stack · parent chain reversal', dj ? `<div>Pushed (parent chain, team → incident):</div><div class="chain">${dj.push_order.map(n => `<span class="node">${n}</span>`).join('→')}</div><div style="margin-top:6px">Popped (incident → team):</div><div class="chain">${dj.pop_order.map(n => `<span class="node">${n}</span>`).join('→')}</div><div class="muted">path has ${dj.path_len} nodes (first 14 shown); the vehicle drives the pushed order</div>` : '<p class="muted">no route yet</p>',
      'Last-in-first-out reverses the parent chain so the route can be read in order.', 'push / pop O(1) · rebuild O(path)'));
    const q = d.queue;
    P.push(this.panel('Circular queue · incoming incident buffer', `<div class="slots">${q.slots.map((v, i) => `<div class="slot ${v !== null ? 'full' : ''}"><b>${v !== null ? '#' + v : '·'}</b><div class="muted">[${i}]</div><em>${i === q.front ? 'FRONT ' : ''}${i === q.rear ? 'REAR' : ''}</em></div>`).join('')}</div><div>count <b>${q.count}</b> / ${q.cap} · front ${q.front} · rear ${q.rear} · max occupancy seen ${q.max_occupancy}</div>`,
      'Fixed ring; rear = (rear+1) mod cap wraps around. A separate count tells full from empty (front == rear in both cases).', 'enqueue / dequeue O(1)'));
    const h = d.hashmap;
    P.push(this.panel('Hash table · incident ID lookup', `<div>${h.count} keys in ${h.nbuckets} buckets · <b>${h.collisions}</b> collisions</div><div class="chain">${h.buckets.slice(0, 40).map(b => `<span class="node">[${b.b}] ${b.keys.map(k => '#' + k).join(' → ')}${b.keys.length > 1 ? ' ⚠' : ''}</span>`).join('')}</div>`,
      'Key → bucket by hash; colliding keys are chained in a linked list inside the bucket.', 'average O(1) get / put'));
    P.push(this.panel('Linked list · event history', `<div class="chain">${d.log.recent.slice(-8).map(e => `<span class="node" title="${esc(e.msg)}">t=${fmt(e.t, 1)} #${e.incident}</span>`).join('→')}→<span class="muted">NULL</span></div><div>${d.log.total} records appended (tail pointer: no traversal to append)</div>`,
      'Append-only chronological log with head and tail pointers.', 'append O(1)'));
    const evn = ['done', 'arrive', 'new'];
    P.push(this.panel('Min-heap · event scheduler', this.tree(d.minheap, e => fmt(e.time, 0) + evn[e.type][0], () => '#a9be6d') + '<div class="muted">label = virtual minute + (d)one / (a)rrive / (n)ew; root fires next</div>',
      'Decides what happens next on the virtual clock. Same minute? lower event type, then lower incident ID.', 'insert / extract O(log n)'));
    const b = hello && hello.graph;
    P.push(this.panel('BFS · connected components', b ? `<div>Loaded <b>${b.nodes_loaded}</b> nodes → kept <b>${b.nodes_kept}</b> (largest component), dropped ${b.nodes_dropped}</div><div>${b.components} components · largest sizes: ${b.largest_sizes.join(', ')}</div>` : '<p class="muted">waiting for engine…</p>',
      'Every incident and team sits on a node that can reach all others. Roads are two-way here, so BFS suffices (one-way streets would need SCC).', 'O(V+E)'));
    const rk = s.metrics ? s.metrics.ranking : [], mx = Math.max(1, ...rk.map(r => r[1]));
    P.push(this.panel('Merge sort · response-time ranking', rk.length ? rk.slice(0, 12).map(r => `<div style="display:grid;grid-template-columns:40px 1fr 50px;gap:6px;align-items:center"><span>#${r[0]}</span><div class="bar"><i style="width:${r[1] / mx * 100}%"></i></div><span>${fmt(r[1], 1)}m</span></div>`).join('') + `<div class="muted">${rk.length} responded; fastest first</div>` : '<p class="muted">no responses yet</p>',
      'Stable divide-and-conquer sort ranks incidents by response time.', 'O(n log n) time · O(n) space'));
    document.getElementById('lab').innerHTML = P.join('');
  },
  dijkstraSVG(s, hello) {
    const c = RG.djCache, b = hello && hello.graph && hello.graph.bounds; if (!c || !b) return '<p class="muted">no search yet</p>';
    const W = 420, H = 280, [[la0, lo0], [la1, lo1]] = hello.graph.bounds, X = lo => 8 + (lo - lo0) / ((lo1 - lo0) || 1) * (W - 16), Y = la => H - 8 - (la - la0) / ((la1 - la0) || 1) * (H - 16);
    let o = `<svg viewBox="0 0 ${W} ${H}">` + c.nodes.map(p => `<circle cx="${X(p[1]).toFixed(1)}" cy="${Y(p[0]).toFixed(1)}" r="2.2" fill="#a9be6d" opacity=".55"/>`).join('');
    const info = RG.routeInfo[s.dsa.dijkstra && s.dsa.dijkstra.incident_id];
    if (info) { o += `<polyline fill="none" stroke="#facc15" stroke-width="2.5" points="${info.coords.map(p => X(p[1]).toFixed(1) + ',' + Y(p[0]).toFixed(1)).join(' ')}"/>`; const a = info.coords[0], z = info.coords[info.coords.length - 1]; o += `<circle cx="${X(a[1])}" cy="${Y(a[0])}" r="5" fill="#22c55e"/><circle cx="${X(z[1])}" cy="${Y(z[0])}" r="6" fill="#ef4444"/>`; }
    return o + '</svg><div class="muted">blue = nodes finalised (visited) · yellow = shortest path · green = team · red = incident</div>';
  }
};
