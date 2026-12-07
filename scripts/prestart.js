const fs = require('fs'), path = require('path'), {spawnSync} = require('child_process');
const root = path.resolve(__dirname, '..');
const bin = path.join(root, 'build', process.platform === 'win32' ? 'rescuegrid.exe' : 'rescuegrid');
if (!fs.existsSync(bin)) {
  console.log('C engine missing; compiling before startup...');
  const r = spawnSync(process.execPath, [path.join(__dirname, 'build.js')], {cwd:root, stdio:'inherit'});
  if (r.error || r.status !== 0 || !fs.existsSync(bin)) {
    console.error('C engine build failed. Install native GCC (MinGW-w64 on Windows), add its bin directory to PATH, and run npm run build. See the compiler output above.');
    process.exit(1);
  }
}
for (const f of ['nodes.csv','edges.csv']) {
  if (!fs.existsSync(path.join(root,'data',f))) {
    console.error('Road data missing. Run npm run data before npm start.');
    process.exit(1);
  }
}
