// Thin Express server: serves the web page, starts the C engine, forwards its JSON to the browser (SSE),
// and turns REST calls into engine commands. It calculates nothing.
const express = require('express'), path = require('path'), fs = require('fs');
const EngineManager = require('./engine_manager');

const ROOT = path.join(__dirname, '..'), PORT = process.env.PORT || 3000;
const engine = new EngineManager(ROOT);
const app = express(); app.use(express.json());
app.use(express.static(path.join(ROOT, 'web')));

// ---- Server-Sent Events: every engine line is forwarded as it arrives ----
const clients = new Set();
const sse = (res, m) => res.write(`data: ${JSON.stringify(m)}\n\n`);
app.get('/events', (req, res) => {
  res.writeHead(200, { 'Content-Type': 'text/event-stream', 'Cache-Control': 'no-cache', Connection: 'keep-alive' });
  clients.add(res);
  sse(res, { type: 'status', engine_alive: engine.alive, error: engine.error });
  if (engine.hello) sse(res, engine.hello);
  if (engine.last) sse(res, engine.last);
  req.on('close', () => clients.delete(res));
});
engine.on('message', m => { for (const c of clients) sse(c, m); });
engine.on('exit', () => { for (const c of clients) sse(c, { type: 'status', engine_alive: false, error: engine.error }); });
setInterval(() => { for (const c of clients) c.write(': keep-alive\n\n'); }, 15000).unref();

// ---- REST ----
const fail = (res, code, msg) => res.status(code).json({ ok: false, error: msg });
const needEngine = (req, res, next) => (engine.alive || engine.start()) ? next() : fail(res, 503, engine.error);
const intIn = (v, lo, hi, d) => { const n = v === undefined || v === '' ? d : Number(v); return Number.isInteger(n) && n >= lo && n <= hi ? n : null; };

app.get('/api/status', (req, res) => res.json({ ok: true, engine_alive: engine.alive, error: engine.error, malformed_lines: engine.bad, hello: engine.hello }));
app.post('/api/start', needEngine, (req, res) => {
  const seed = intIn(req.body.seed, 0, 2 ** 31, Math.floor(Math.random() * 100000)), speed = intIn(req.body.speed, 1, 120, 20);
  const strategy = req.body.strategy === undefined ? 'priority' : String(req.body.strategy).toLowerCase();
  if (seed === null) return fail(res, 400, 'seed must be an integer between 0 and 2147483648');
  if (speed === null) return fail(res, 400, 'speed must be an integer between 1 and 120');
  if (!['fcfs', 'priority'].includes(strategy)) return fail(res, 400, 'strategy must be fcfs or priority');
  engine.send(`start ${seed} ${speed} ${strategy}`); res.json({ ok: true, seed, speed, strategy });
});
for (const cmd of ['pause', 'resume', 'reset']) app.post('/api/' + cmd, needEngine, (req, res) => { engine.send(cmd); res.json({ ok: true }); });
app.post('/api/speed', needEngine, (req, res) => {
  const speed = intIn(req.body.speed, 1, 120, null); if (speed === null) return fail(res, 400, 'speed must be an integer between 1 and 120');
  engine.send(`speed ${speed}`); res.json({ ok: true, speed });
});
let fleetBusy = false;
app.post('/api/team', needEngine, async (req, res) => {
  const id = intIn(req.body.id, 0, 32, null), type = intIn(req.body.type, 0, 3, null), node = intIn(req.body.node, 0, (engine.hello?.graph.nodes_kept || 0)-1, null), available = intIn(req.body.available, 0, 1, null);
  if ([id,type,node,available].some(v => v === null)) return fail(res, 400, 'Invalid team details or road node');
  if (fleetBusy) return fail(res, 409, 'Another fleet update is in progress');
  fleetBusy = true;
  try { const p = engine.waitFor('team_result', null, 5000); engine.send(`team ${id} ${type} ${node} ${available}`); const m = await p; if (!m.ok) return fail(res, 409, m.error); res.json({ok:true,id:m.id}); }
  catch(e) { fail(res, 504, e.message); } finally { fleetBusy = false; }
});
app.post('/api/compare' , needEngine, async (req, res) => {
  const seed = intIn(req.body.seed, 0, 2 ** 31, 42); if (seed === null) return fail(res, 400, 'seed must be an integer between 0 and 2147483648');
  try { const p = engine.waitFor('comparison', m => m.seed === seed); engine.send(`compare ${seed}`); res.json({ ok: true, comparison: await p }); }
  catch (e) { fail(res, 504, e.message); }
});
app.get('/api/results', (req, res) => {
  if (!fs.existsSync(engine.results)) return res.json({ ok: true, header: [], rows: [] });
  const lines = fs.readFileSync(engine.results, 'utf8').trim().split('\n').filter(Boolean);
  res.json({ ok: true, header: (lines[0] || '').split(','), rows: lines.slice(1).map(l => l.split(',')) });
});
app.get('/api/results.csv', (req, res) => {
  if (!fs.existsSync(engine.results)) return fail(res, 404, 'No results yet - run a comparison or finish a simulation first');
  res.setHeader('Content-Type', 'text/csv'); res.setHeader('Content-Disposition', 'attachment; filename="results.csv"');
  res.end(fs.readFileSync(engine.results));
});

// ---- lifecycle ----
if (!engine.start()) console.error('\n[RescueGrid] ' + engine.error + '\n(the page still opens and will show this message)\n');
const server = app.listen(PORT, '127.0.0.1', () => console.log(`RescueGrid running at http://127.0.0.1:${PORT}`));
const bye = () => { engine.stop(); server.close(); setTimeout(() => process.exit(0), 300).unref(); };
process.on('SIGINT', bye); process.on('SIGTERM', bye); process.on('exit', () => engine.stop());
