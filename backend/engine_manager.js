// Starts and talks to the C engine. NO simulation logic here: it only passes text lines through.
const { spawn } = require('child_process'), fs = require('fs'), path = require('path'), readline = require('readline');
const EventEmitter = require('events');

class EngineManager extends EventEmitter {
  constructor(root) {
    super();
    this.root = root; this.bin = path.join(root, 'build', process.platform === 'win32' ? 'rescuegrid.exe' : 'rescuegrid');
    const data = process.env.RG_DATA_DIR || path.join(root, 'data');   // override is for tests
    this.nodes = path.join(data, 'nodes.csv'); this.edges = path.join(data, 'edges.csv');
    this.results = path.join(data, 'results.csv');
    this.proc = null; this.hello = null; this.last = null; this.error = null; this.bad = 0;
  }
  get alive() { return !!this.proc; }
  start() {
    if (this.proc) return true;                                   // never run two engines
    this.error = null; this.hello = null; this.last = null;
    for (const [f, hint] of [[this.bin, 'run: npm run build'],
                             [this.nodes, 'run: npm run setup to download the Bengaluru road data'],
                             [this.edges, 'run: npm run setup to download the Bengaluru road data']])
      if (!fs.existsSync(f)) { this.error = `Missing ${path.relative(this.root, f)} - ${hint}`; return false; }
    const p = spawn(this.bin, ['serve', '--nodes', this.nodes, '--edges', this.edges, '--results', this.results], { stdio: ['pipe', 'pipe', 'pipe'] });
    this.proc = p;
    readline.createInterface({ input: p.stdout }).on('line', line => {
      let m; try { m = JSON.parse(line); } catch (e) { this.bad++; console.error('[engine] malformed JSON line ignored'); return; }
      if (m.type === 'hello') this.hello = m;
      if (m.type === 'ack' && m.cmd === 'reset') this.last = null;      // forget the old run
      if (m.type === 'snapshot') this.last = m;
      if (m.type === 'fatal') this.error = m.message;
      this.emit('message', m);
    });
    p.stderr.on('data', d => process.stderr.write('[engine] ' + d));
    p.stdin.on('error', () => {});                                // engine died: ignore EPIPE, 'exit' handles it
    p.on('error', e => { this.error = 'Could not start engine: ' + e.message; this.proc = null; this.emit('exit', -1); });
    p.on('exit', code => { if (this.proc === p) { this.proc = null; if (code) this.error = this.error || `Engine exited with code ${code}`; this.emit('exit', code); } });
    return true;
  }
  send(cmd) { if (!this.proc) throw new Error(this.error || 'engine is not running'); this.proc.stdin.write(cmd + '\n'); }
  waitFor(type, test, ms = 30000) {
    return new Promise((resolve, reject) => {
      const t = setTimeout(() => { this.off('message', h); reject(new Error('engine timeout')); }, ms);
      const h = m => { if (m.type === type && (!test || test(m))) { clearTimeout(t); this.off('message', h); resolve(m); } };
      this.on('message', h);
    });
  }
  stop() {
    const p = this.proc; if (!p) return;
    try { p.stdin.end(); } catch (e) {}                           // engine releases state and exits on EOF
    setTimeout(() => { try { p.kill('SIGTERM'); } catch (e) {} }, 1500).unref();
  }
}
module.exports = EngineManager;
