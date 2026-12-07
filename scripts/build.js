const fs=require('fs'),path=require('path'),{spawnSync}=require('child_process');
process.chdir(path.resolve(__dirname,'..')); fs.mkdirSync('build',{recursive:true});
const cc=process.env.CC||'gcc', ext=process.platform==='win32'?'.exe':'';
const sources=fs.readdirSync('engine/src').filter(f=>f.endsWith('.c')).map(f=>'engine/src/'+f);
function run(cmd,args){const r=spawnSync(cmd,args,{stdio:'inherit'});if(r.error){console.error(r.error.message);process.exit(1)}if(r.status!==0)process.exit(r.status||1);}
const flags=['-std=c11','-Wall','-Wextra','-Wpedantic','-Iengine/include','-O2'];
if(process.platform==='win32') flags.push('-D__USE_MINGW_ANSI_STDIO=1');
if(process.argv.includes('--test')){for(const f of fs.readdirSync('tests').filter(f=>/^test_.*\.c$/.test(f))){const out=path.resolve('build',f.slice(0,-2)+ext);run(cc,[...flags,...sources.filter(x=>!x.endsWith('/main.c')),'tests/'+f,'-o',out,'-lm']);run(out,[]);}}else run(cc,[...flags,...sources,'-o','build/rescuegrid'+ext,'-lm']);
