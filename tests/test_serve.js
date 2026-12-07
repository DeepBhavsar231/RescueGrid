// End-to-end test of `rescuegrid serve` exactly as the Node backend will use it.
// Node only spawns the process and parses JSON lines here - no simulation logic.
const { spawn } = require('child_process');
const fs = require('fs'), assert = require('assert');
const NODES = process.argv[2], EDGES = process.argv[3], RES = 'build/rg_serve_results.csv', BIN = require('path').resolve('build', process.platform === 'win32' ? 'rescuegrid.exe' : 'rescuegrid');
try { fs.unlinkSync(RES); } catch (e) {}

function engine() {
  const p = spawn(BIN, ['serve', '--nodes', NODES, '--edges', EDGES, '--results', RES]);
  const msgs = []; let buf = '', stderr = '';
  p.stdout.on('data', d => { buf += d; let i; while ((i = buf.indexOf('\n')) >= 0) { const line = buf.slice(0, i); buf = buf.slice(i + 1); msgs.push(JSON.parse(line)); } });
  p.stderr.on('data', d => stderr += d);
  const exited = new Promise(r => p.on('exit', (code, sig) => r({ code, sig })));
  return { p, msgs, exited, send: c => p.stdin.write(c + '\n'), stderr: () => stderr };
}
const until = async (f, ms = 20000) => { const t = Date.now(); while (!f()) { if (Date.now() - t > ms) throw new Error('timeout'); await new Promise(r => setTimeout(r, 20)); } };
const last = (e, type) => [...e.msgs].reverse().find(m => m.type === type);

(async () => {
  // --- 1. hello with BFS summary ---
  let e = engine();
  await until(() => e.msgs.length > 0);
  const hello = e.msgs[0];
  assert.strictEqual(hello.type, 'hello');
  assert.strictEqual(hello.graph.nodes_loaded, 628); assert.strictEqual(hello.graph.nodes_kept, 625);
  assert.strictEqual(hello.graph.nodes_dropped, 3); assert.strictEqual(hello.graph.components, 2);
  console.log('  hello: BFS kept 625 of 628 nodes (2 components)');

  // --- 2. full live run at high speed ---
  e.send('start 42 20000 priority');
  await until(() => e.msgs.some(m => m.type === 'snapshot' && m.state === 'finished'));
  const snaps = e.msgs.filter(m => m.type === 'snapshot');
  assert(snaps.length >= 3, 'expected several snapshots');
  let prev = -1;
  for (const s of snaps) {
    assert(s.clock >= prev - 1e-9, 'clock must never go backwards'); prev = s.clock;
    const c = s.counts; assert.strictEqual(c.pending + c.active + c.completed, c.generated);
    assert(c.teams_free >= 0 && c.teams_free <= c.teams_total);
    for (const r of s.routes) { assert(r.coords.length >= 1 && r.seg_m.length === r.coords.length - 1 && r.time_min >= 0); }
    for (const i of s.incidents) assert(i.node >= 0 && Math.abs(i.priority - (0.5 * i.S + 0.3 * i.A + 0.2 * i.T)) < 1e-3, 'priority matches P=0.5S+0.3A+0.2T');
  }
  const fin = last(e, 'snapshot');
  assert.strictEqual(fin.counts.generated, fin.total_incidents);
  assert(fin.dsa.hashmap.count === fin.total_incidents && fin.dsa.log.total > fin.total_incidents);
  assert(fin.dsa.dijkstra && fin.dsa.dijkstra.visited > 0 && fin.dsa.dijkstra.push_order.length > 0);
  assert(snaps.some(s => s.dsa.dijkstra && s.dsa.dijkstra.visited_nodes && s.dsa.dijkstra.visited_nodes.length > 0), 'visited nodes sent at least once');
  assert(snaps.some(s => s.routes.length > 0), 'saw vehicles en route');
  assert(snaps.some(s => s.dsa.maxheap.length > 1), 'saw a non-trivial priority heap');
  assert(snaps.some(s => s.dsa.queue.max_occupancy > 0));
  assert(fin.metrics.avg_response === null || fin.metrics.avg_response >= 0);
  assert(fin.metrics.ranking.every((x, i, a) => i === 0 || a[i - 1][1] <= x[1]), 'ranking merge-sorted');
  assert(fin.series.length > 3);
  const csv = fs.readFileSync(RES, 'utf8').trim().split('\n');
  assert.strictEqual(csv.length, 2); assert(csv[1].includes('PRIORITY-live'));
  console.log(`  live run: ${snaps.length} snapshots, ${fin.counts.generated} incidents, ${fin.counts.completed} completed, all consistent; results.csv row written`);

  // --- 3. protocol rules ---
  const n0 = e.msgs.length; e.send('start 1 20 fcfs');
  await until(() => e.msgs.slice(n0).some(m => m.type === 'error'));
  e.send('reset'); await until(() => e.msgs.some(m => m.type === 'ack' && m.cmd === 'reset'));
  console.log('  start while running is refused; reset acknowledged');

  // --- 4. pause / resume / speed / reset mid-run ---
  e.send('start 7 600 fcfs'); await until(() => { const s = last(e, 'snapshot'); return s && s.clock > 1 && s.state === 'running'; });
  e.send('pause'); await until(() => last(e, 'snapshot').state === 'paused');
  const c1 = last(e, 'snapshot').clock; const m1 = e.msgs.length;
  await new Promise(r => setTimeout(r, 700));
  const frozen = e.msgs.slice(m1).filter(m => m.type === 'snapshot');
  assert(frozen.length >= 2 && frozen.every(s => Math.abs(s.clock - c1) < 1e-6 && s.state === 'paused'), 'clock frozen while paused');
  e.send('resume'); await until(() => last(e, 'snapshot').clock > c1 + 0.5);
  e.send('speed 5000'); await until(() => last(e, 'snapshot').speed === 5000);
  e.send('reset'); await until(() => e.msgs.slice(-3).some(m => m.type === 'ack' && m.cmd === 'reset'));
  console.log('  pause freezes the virtual clock, resume continues, speed change applied, reset mid-run OK');

  // --- 5. comparison mode: deterministic ---
  e.send('compare 42'); await until(() => e.msgs.some(m => m.type === 'comparison'));
  e.send('compare 42'); await until(() => e.msgs.filter(m => m.type === 'comparison').length === 2);
  const [c_a, c_b] = e.msgs.filter(m => m.type === 'comparison');
  assert.deepStrictEqual(c_a, c_b);
  assert.strictEqual(c_a.fcfs.generated, c_a.priority.generated);
  console.log(`  compare 42 twice -> identical JSON (${c_a.incidents} incidents; FCFS crit resp ${c_a.fcfs.avg_critical_response}, PRIORITY ${c_a.priority.avg_critical_response})`);

  // --- 6. shutdown: closing stdin ends the process cleanly, no orphan threads ---
  e.send('start 3 1 priority'); await until(() => last(e, 'snapshot'));
  e.p.stdin.end();
  const ex = await Promise.race([e.exited, new Promise(r => setTimeout(() => r('hang'), 5000))]);
  assert.deepStrictEqual(ex, { code: 0, sig: null });
  console.log('  stdin closed mid-run -> engine released its state and exited 0');

  // --- 7. SIGTERM mid-run ---
  if (process.platform !== 'win32') {
  e = engine(); await until(() => e.msgs.length > 0);
  e.send('start 4 1 fcfs'); await until(() => last(e, 'snapshot'));
  e.p.kill('SIGTERM');
  const ex2 = await Promise.race([e.exited, new Promise(r => setTimeout(() => r('hang'), 5000))]);
  assert.deepStrictEqual(ex2, { code: 0, sig: null });
  console.log('  SIGTERM mid-run -> clean exit 0');
  }

  // --- 8. missing road data ---
  const bad = spawn(BIN, ['serve', '--nodes', '/nope.csv', '--edges', '/nope2.csv']);
  let out = ''; bad.stdout.on('data', d => out += d);
  const bx = await new Promise(r => bad.on('exit', c => r(c)));
  const fatal = JSON.parse(out.trim().split('\n')[0]);
  assert.strictEqual(bx, 1); assert.strictEqual(fatal.type, 'fatal'); assert(fatal.message.includes('/nope.csv'));
  console.log('  missing data -> {"type":"fatal"} with a clear message, exit 1');
  console.log('test_serve OK');
})().catch(err => { console.error('FAIL:', err.message); process.exit(1); });
