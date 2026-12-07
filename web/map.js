// Leaflet map: markers, routes, vehicle animation. Positions are interpolated along the road polyline the C engine sent.
const SEV_COLOR = { Critical: '#ef4444', High: '#f97316', Medium: '#eab308', Low: '#22c55e' };
const RGMap = {
  map: null, incM: {}, teamM: {}, routeL: {}, fitted: false,
  init() {
    const msg = document.getElementById('mapmsg');
    if (typeof L === 'undefined') { msg.hidden = false; msg.textContent = 'Map library could not load (no internet?). Everything else still works.'; return; }
    this.map = L.map('map').setView([12.975, 77.624], 14);
    const tiles = L.tileLayer('https://tile.openstreetmap.org/{z}/{x}/{y}.png', { maxZoom: 19, attribution: '&copy; <a href="https://www.openstreetmap.org/copyright">OpenStreetMap</a> contributors' }).addTo(this.map);
    let errs = 0; tiles.on('tileerror', () => { if (++errs === 5) { msg.hidden = false; msg.style.cssText += ';inset:auto 10px 10px auto;padding:8px 12px;border-radius:8px;border:1px solid #49533a;width:auto;height:auto'; msg.textContent = 'Some map tiles failed to load - routes and markers still work.'; } });
    const lg = L.control({ position: 'bottomright' });
    lg.onAdd = () => { const d = L.DomUtil.create('div', 'legend'); d.innerHTML = Object.entries(SEV_COLOR).map(([k, c]) => `<div><i style="background:${c}"></i>${k}</div>`).join('') + '<div><span class="tm tm-A" style="padding:1px 5px">A</span> Ambulance</div><div><span class="tm tm-F" style="padding:1px 5px">F</span> Fire</div><div><span class="tm tm-P" style="padding:1px 5px">P</span> Police</div><div><span class="tm tm-D" style="padding:1px 5px">D</span> Disaster</div>'; return d; };
    lg.addTo(this.map);
  },
  fit(b) { if (this.map && b && !this.fitted) { this.map.fitBounds(b); this.fitted = true; } },
  reset() { if (!this.map) return; for (const g of [this.incM, this.teamM, this.routeL]) { for (const k in g) this.map.removeLayer(g[k]); } this.incM = {}; this.teamM = {}; this.routeL = {}; },
  // position along a route after `clock` virtual minutes
  along(r, clock) {
    const total = r.seg_m.reduce((a, b) => a + b, 0), f = Math.min(1, Math.max(0, (clock - r.start) / (r.time_min || 1e-9)));
    if (total <= 0 || r.coords.length < 2) return r.coords[r.coords.length - 1];
    let d = f * total;
    for (let i = 0; i < r.seg_m.length; i++) {
      if (d <= r.seg_m[i] || i === r.seg_m.length - 1) { const t = r.seg_m[i] ? Math.min(1, d / r.seg_m[i]) : 1, a = r.coords[i], b = r.coords[i + 1]; return [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t]; }
      d -= r.seg_m[i];
    }
    return r.coords[r.coords.length - 1];
  },
  update(s) {
    if (!this.map) return;
    const seenI = new Set(), seenT = new Set(), seenR = new Set();
    for (const i of s.incidents) {
      seenI.add(i.id);
      let m = this.incM[i.id];
      if (!m) { m = this.incM[i.id] = L.circleMarker([i.lat, i.lon], { radius: 9, weight: 2 }).addTo(this.map); m.on('click', () => RG.showIncidentPopup(m, i.id)); }
      const done = i.status === 4;
      m.setStyle({ color: done ? '#777e68' : '#fff', fillColor: done ? '#777e68' : SEV_COLOR[i.sev_name], fillOpacity: done ? .35 : .9, radius: done ? 5 : i.status === 1 ? 10 : 8 });
    }
    for (const r of s.routes) {
      seenR.add(r.incident_id);
      if (!this.routeL[r.incident_id]) { const inc = s.incidents.find(x => x.id === r.incident_id); this.routeL[r.incident_id] = L.polyline(r.coords, { color: SEV_COLOR[inc ? inc.sev_name : 'Low'], weight: 4, opacity: .85, dashArray: '2 8' }).addTo(this.map); }
    }
    for (const t of s.teams) {
      seenT.add(t.id);
      let m = this.teamM[t.id];
      if (!m) { m = this.teamM[t.id] = L.marker([t.lat, t.lon], { zIndexOffset: 1000, icon: L.divIcon({ className: '', html: `<div class="tm tm-${['A','F','P','D'][t.type]}">${t.label}</div>`, iconSize: [30, 22], iconAnchor: [15, 11] }) }).addTo(this.map); m.on('click', () => RG.showTeamPopup(m, t.id)); }
      const el = m.getElement(); if (el) el.firstChild.className = `tm tm-${['A','F','P','D'][t.type]}` + (t.status === 2 ? ' way' : t.status === 3 ? ' busy' : t.status === 4 ? ' off-duty' : '');
      m.__team = t;
    }
    for (const k in this.routeL) if (!seenR.has(+k)) { this.map.removeLayer(this.routeL[k]); delete this.routeL[k]; }   // arrived: route disappears
    this.routes = Object.fromEntries(s.routes.map(r => [r.team_id, r]));
  },
  tick(clock) {                                              // called every animation frame
    if (!this.map) return;
    for (const id in this.teamM) {
      const m = this.teamM[id], t = m.__team; if (!t) continue;
      const r = this.routes && this.routes[id];
      m.setLatLng(t.status === 2 && r ? this.along(r, clock) : t.status === 3 ? this.lastPos(id, t) : [t.lat, t.lon]);
    }
  },
  lastPos(id, t) { const inc = RG.snap.incidents.find(i => i.id === t.incident_id); return inc ? [inc.lat, inc.lon] : [t.lat, t.lon]; }
};
