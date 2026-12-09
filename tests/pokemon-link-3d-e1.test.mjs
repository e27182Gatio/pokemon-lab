import {test} from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync,mkdtempSync,rmSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {fileURLToPath} from 'node:url';
import {spawnSync} from 'node:child_process';
import {encode,header} from '../PokemonLink3D/V2.12-E1/generate.mjs';
const base=new URL('../PokemonLink3D/V2.12-E1/',import.meta.url),source=new URL('../public/pokemon-link-3d/v2-12/totodile-default.json',import.meta.url);
test('E1 exact V2.12 mesh topology, quantization, reproducible standalone sketch',()=>{
 const m=JSON.parse(readFileSync(source,'utf8')).fullMesh,d=encode(m);
 assert.equal(d.v.length,1143);assert.equal(d.triangles.length,2282);assert.ok(d.maxError<=.5/16384+1e-12);
 assert.deepEqual(d.triangles.map(t=>t.slice(0,3)),m.triangles);assert.deepEqual(d.triangles.map(t=>t[3]),m.faceMaterial);
 assert.deepEqual(d.palettes,[m.palettes.normal,m.palettes.shiny]);
 const pre='// Pokemon Link 3D V2.12-E1 | single-file Arduino/Wokwi sketch.\n#include <stdint.h>\n#include <stddef.h>\n#include <math.h>\n#include <string.h>\n';
 assert.equal(readFileSync(new URL('sketch/sketch.ino',base),'utf8'),pre+header(d)+'\n'+readFileSync(new URL('renderer.inc',base),'utf8')+'\n'+readFileSync(new URL('firmware.inc',base),'utf8'));
});
test('E1 compile actual C++ sketch on host and execute renderer',()=>{
 const temp=mkdtempSync(join(tmpdir(),'pl3d-e1-'));try{
  const exe=join(temp,'render-test'),src=fileURLToPath(new URL('sketch/sketch.ino',base));
  const compile=spawnSync('g++',['-std=c++17','-O2','-Wall','-Wextra','-DPL3D_HOST_TEST','-x','c++',src,'-o',exe],{encoding:'utf8',timeout:120000});
  assert.equal(compile.status,0,compile.stderr||String(compile.error));
  const run=spawnSync(exe,[],{encoding:'utf8',timeout:120000});assert.equal(run.status,0,run.stderr||String(run.error));assert.match(run.stdout,/PASS: 60 complete frames/);console.log(run.stdout);
 }finally{rmSync(temp,{recursive:true,force:true});}
});
