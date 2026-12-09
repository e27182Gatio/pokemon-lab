import {test} from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync,writeFileSync,mkdtempSync,rmSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {fileURLToPath} from 'node:url';
import {spawnSync} from 'node:child_process';
const base=new URL('../PokemonLink3D/V2.12-E1-Turbo-Local-V2/',import.meta.url),old=new URL('../PokemonLink3D/V2.12-E1-Turbo-Local/',import.meta.url);
test('V2 preserves compact model, hardware configuration and build scripts',()=>{
 for(const p of ['include/totodile_model.h','platformio.ini','partitions.csv','merge_firmware.py','diagram.json','profiles/diagram.fast.json','profiles/diagram.real.json']){
 assert.equal(readFileSync(new URL(p,base),'utf8'),readFileSync(new URL(p,old),'utf8'),p);
 }
});
test('V2 same RGB565 with mono, parallel strips and optional PSRAM index',()=>{
 const temp=mkdtempSync(join(tmpdir(),'pl3d-local-v2-'));
 try{
 const ref=readFileSync(new URL('include/renderer.h',old),'utf8');
 writeFileSync(join(temp,'baseline.inc'),ref.slice(ref.indexOf('// E1 Turbo:')));
 const exe=join(temp,'test'),src=fileURLToPath(new URL('compare.cpp',base));
 const build=spawnSync('g++',['-std=c++17','-O2','-Wall','-Wextra','-pthread','-fsanitize=undefined','-fno-sanitize-recover=undefined','-I',temp,'-I',fileURLToPath(new URL('include/',base)),src,'-o',exe],{encoding:'utf8',timeout:120000});
 assert.equal(build.status,0,build.stderr||String(build.error));const run=spawnSync(exe,[],{encoding:'utf8',timeout:120000});
 assert.equal(run.status,0,run.stdout+'\n'+run.stderr||String(run.error));assert.match(run.stdout,/V2 PASS: 96 reference poses; 1152 full-frame variants; 108 partial frames/);console.log(run.stdout);
 }finally{rmSync(temp,{recursive:true,force:true});}
});
