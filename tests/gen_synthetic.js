// SYNTHETIC 25x25 grid (+3-node island) for engine/server tests ONLY - never used by the app.
const fs = require('fs'); const R = 25, C = 25; let n = 'node_id,lat,lon\n', e = 'source,destination,distance_m,travel_time_s\n';
for (let r = 0; r < R; r++) for (let c = 0; c < C; c++) n += `${r * C + c},${(12.95 + r * 0.002).toFixed(6)},${(77.6 + c * 0.002).toFixed(6)}\n`;
for (let i = 0; i < 3; i++) n += `${9000 + i},13.5,78.0\n`;
for (let r = 0; r < R; r++) for (let c = 0; c < C; c++) { const u = r * C + c, d = () => 150 + ((u * 37) % 200);
  if (c + 1 < C) { const x = d(); e += `${u},${u + 1},${x},${(x / 8).toFixed(1)}\n`; }
  if (r + 1 < R) { const x = d() + 10; e += `${u},${u + C},${x},${(x / 8).toFixed(1)}\n`; } }
e += '9000,9001,100,10\n9001,9002,100,10\n';
fs.mkdirSync('build', {recursive:true}); fs.writeFileSync('build/syn_nodes.csv', n); fs.writeFileSync('build/syn_edges.csv', e);
