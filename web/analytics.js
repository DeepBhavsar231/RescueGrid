// Charts from real engine numbers. null (no observations) is shown as a gap / "n/a", never as 0.
const RGCharts = {
  ch: {}, ok: typeof Chart !== 'undefined',
  make(id, title, cfg) {
    const el = document.createElement('div'); el.className = 'panel'; el.innerHTML = `<h3>${title}</h3><canvas id="ch-${id}"></canvas>`; document.getElementById('charts').appendChild(el);
    this.ch[id] = new Chart(el.querySelector('canvas'), Object.assign({ options: { animation: false, maintainAspectRatio: false, plugins: { legend: { labels: { color: '#b5bea2' } } }, scales: { x: { ticks: { color: '#b5bea2' }, grid: { color: '#3b452e' } }, y: { ticks: { color: '#b5bea2' }, grid: { color: '#3b452e' }, beginAtZero: true } } } }, cfg));
  },
  init() {
    if (!this.ok) { document.getElementById('chartsMsg').textContent = 'Chart.js could not load (no internet?). Tables and the A/B comparison below still work.'; return; }
    const bar = (labels, color, label) => ({ type: 'bar', data: { labels, datasets: [{ label, data: [], backgroundColor: color, spanGaps: false }] } });
    this.make('flow', 'Arrivals, completions & pending queue over time (min)', { type: 'line', data: { datasets: [
      { label: 'arrived (cumulative)', data: [], borderColor: '#a9be6d', pointRadius: 0, stepped: true }, { label: 'completed (cumulative)', data: [], borderColor: '#22c55e', pointRadius: 0, stepped: true },
      { label: 'pending queue size', data: [], borderColor: '#f97316', pointRadius: 0, stepped: true }] }, options: { animation: false, maintainAspectRatio: false, parsing: false, scales: { x: { type: 'linear', ticks: { color: '#b5bea2' }, grid: { color: '#3b452e' } }, y: { beginAtZero: true, ticks: { color: '#b5bea2' }, grid: { color: '#3b452e' } } }, plugins: { legend: { labels: { color: '#b5bea2' } } } } });
    this.make('cat', 'Avg response time by category (min)', bar(['Medical', 'Accident', 'Fire', 'Police', 'Disaster'], '#a9be6d', 'minutes'));
    this.make('sev', 'Avg response time by severity (min)', bar(['Low', 'Medium', 'High', 'Critical'], ['#22c55e', '#eab308', '#f97316', '#ef4444'], 'minutes'));
    this.make('wait', 'Waiting-time distribution (incidents)', bar(['<5', '5–10', '10–20', '20–40', '40–80', '80+'], '#a78bfa', 'incidents'));
    this.make('util', 'Team utilisation (%)', bar([], '#2dd4bf', '% of time busy'));
    this.make('dist', 'Travel distance by team (km)', bar([], '#fb7185', 'km'));
    this.make('cmpResp', 'FCFS vs Priority · avg response / waiting (min)', { type: 'bar', data: { labels: ['Avg response', 'Avg waiting', 'Critical response'], datasets: [{ label: 'FCFS', data: [], backgroundColor: '#b5bea2' }, { label: 'Priority', data: [], backgroundColor: '#a9be6d' }] } });
    this.make('cmpRate', 'FCFS vs Priority · completion rate (%)', { type: 'bar', data: { labels: ['Completion rate'], datasets: [{ label: 'FCFS', data: [], backgroundColor: '#b5bea2' }, { label: 'Priority', data: [], backgroundColor: '#a9be6d' }] } });
  },
  set(id, labels, sets) { const c = this.ch[id]; if (!c) return; if (labels) c.data.labels = labels; sets.forEach((d, i) => c.data.datasets[i].data = d); c.update(); },
  update(s) {
    if (!this.ok || !s.metrics) return; const m = s.metrics;
    this.set('flow', null, [s.series.map(p => ({ x: p[0], y: p[1] })), s.series.map(p => ({ x: p[0], y: p[2] })), s.series.map(p => ({ x: p[0], y: p[3] }))]);
    this.set('cat', null, [m.resp_by_category]); this.set('sev', null, [m.resp_by_severity]); this.set('wait', null, [m.wait_hist]);
    this.set('util', s.teams.map(t => t.label), [m.team_util.map(v => v === null ? null : v * 100)]); this.set('dist', s.teams.map(t => t.label), [m.team_dist_m.map(v => v / 1000)]);
  },
  compare(c) {
    const f = c.fcfs, p = c.priority;
    this.set('cmpResp', null, [[f.avg_response, f.avg_wait, f.avg_critical_response], [p.avg_response, p.avg_wait, p.avg_critical_response]]);
    this.set('cmpRate', null, [[f.completion_rate === null ? null : f.completion_rate * 100], [p.completion_rate === null ? null : p.completion_rate * 100]]);
    const rows = [['Avg waiting time (assigned)', 'avg_wait', 1, ' min'], ['Avg waiting incl. still pending', 'avg_wait_incl_pending', 1, ' min'], ['Avg response time', 'avg_response', 1, ' min'], ['Avg CRITICAL response', 'avg_critical_response', 1, ' min'],
      ['Total travel distance', 'total_dist_m', 1, ' km', 1e-3], ['Completed', 'completed', 0, ''], ['Pending at end', 'pending', 1, '', 1, 0], ['Active at end', 'active', 1, '', 1, 0], ['Completion rate', 'completion_rate', 0, '%', 100], ['Team utilisation (not ranked)', 'utilization', null, '%', 100]];
    const cell = (v, k, u) => v === null || v === undefined ? 'n/a' : (v * k).toFixed(u === '' ? 0 : u === '%' ? 1 : 2) + (u || '');
    document.getElementById('cmpInfo').textContent = `seed ${c.seed} · ${c.incidents} incidents · ${c.teams} teams · identical scenario for both`;
    document.getElementById('cmpTable').innerHTML = '<table class="ab"><tr><th>Metric</th><th>FCFS</th><th>Priority</th></tr>' + rows.map(([n, key, lowerBetter, u, k = 1]) => {
      const a = f[key], b = p[key]; let ca = '', cb = '';
      if (lowerBetter !== null && a !== null && b !== null && a !== b) { const aw = lowerBetter ? a < b : a > b; ca = aw ? 'best' : ''; cb = aw ? '' : 'best'; }
      return `<tr><td>${n}</td><td class="${ca}">${cell(a, k, u === '%' ? '%' : u)}</td><td class="${cb}">${cell(b, k, u === '%' ? '%' : u)}</td></tr>`; }).join('') + '</table><p class="muted">Green = better value. Reported as measured - priority is not guaranteed to win. Averages count only incidents that reached that stage; "incl. still pending" counts everyone.</p>';
  }
};
