import {test} from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync,mkdtempSync,rmSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {fileURLToPath} from 'node:url';
import {spawnSync} from 'node:child_process';
const base=new URL('../PokemonLink3D/V2.12-E1-Turbo/',import.meta.url),old=new URL('../PokemonLink3D/V2.12-E1/',import.meta.url);
test('Turbo shares original model bytes and standalone sketch is reproducible',()=>{
 const ref=readFileSync(new URL('sketch/sketch.ino',old),'utf8');
 const prefix=ref.slice(0,ref.indexOf('// Portable RGB565 rasterizer')).replace('V2.12-E1 |','V2.12-E1 Turbo |');
 assert.equal(readFileSync(new URL('sketch/sketch.ino',base),'utf8'),prefix+readFileSync(new URL('turbo.inc',base),'utf8')+'\n'+readFileSync(new URL('firmware.inc',base),'utf8'));
});
test('Turbo actual C++ reference/partial comparison and benchmark',()=>{
 const temp=mkdtempSync(join(tmpdir(),'pl3d-turbo-'));try{
 const exe=join(temp,'compare'),src=fileURLToPath(new URL('compare.cpp',base));
 const compile=spawnSync('g++',['-std=c++17','-O2','-Wall','-Wextra','-fsanitize=undefined','-fno-sanitize-recover=undefined','-I',fileURLToPath(new URL('sketch/',base)),'-I',fileURLToPath(old),src,'-o',exe],{encoding:'utf8',timeout:120000});
 assert.equal(compile.status,0,compile.stderr||String(compile.error));
 const run=spawnSync(exe,[],{encoding:'utf8',timeout:120000});assert.equal(run.status,0,run.stdout+'\n'+run.stderr||String(run.error));assert.match(run.stdout,/TURBO PASS: 96 reference comparisons, 480 turbo frames/);console.log(run.stdout);
 }finally{rmSync(temp,{recursive:true,force:true});}
});
