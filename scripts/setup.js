const fs=require('fs'),path=require('path'),{spawnSync}=require('child_process');process.chdir(path.resolve(__dirname,'..'));
const win=process.platform==='win32', py=win?'python':'python3', vpy=path.resolve('.venv',win?'Scripts/python.exe':'bin/python');
function run(c,a){const r=spawnSync(c,a,{stdio:'inherit'});if(r.error){console.error(r.error.message);process.exit(1)}if(r.status!==0)process.exit(r.status||1);}
if(!process.argv.includes('--data-only')){run(process.env.CC||'gcc',['--version']);run(process.execPath,['scripts/build.js']);}
if(!fs.existsSync(vpy))run(py,['-m','venv','.venv']);
run(vpy,['-m','pip','install','osmnx>=2,<3']);
if(process.argv.includes('--refresh')||!['nodes.csv','edges.csv'].every(f=>fs.existsSync('data/'+f)&&fs.statSync('data/'+f).size>0))run(vpy,['scripts/roads.py']);
if(!process.argv.includes('--data-only')){run(process.execPath,['scripts/build.js','--test']);console.log('Setup complete. Run npm start.');}
