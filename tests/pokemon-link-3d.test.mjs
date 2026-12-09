import {test} from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const mesh=JSON.parse(readFileSync(new URL('../PokemonLink3D/mesh.json',import.meta.url),'utf8'));
const preview=readFileSync(new URL('../PokemonLink3D/preview.html',import.meta.url),'utf8');
const page=readFileSync(new URL('../public/pokemon-link-3d/index.html',import.meta.url),'utf8');
const sketch=readFileSync(new URL('../PokemonLink3D/PokemonLink3D/PokemonLink3D.ino',import.meta.url),'utf8');
test('Totodile V2.2 mesh has finite vertices, valid faces and both views',()=>{assert.equal(mesh.v.length,1349);assert.equal(mesh.f.length,2107);for(const v of mesh.v){assert.equal(v.length,5);assert.ok(v.every(Number.isFinite));}for(const f of mesh.f){assert.equal(f.length,7);assert.ok(f.slice(0,3).every(i=>Number.isInteger(i)&&i>=0&&i<mesh.v.length));assert.ok(f[6]===0||f[6]===1);}assert.ok(mesh.f.some(f=>f[6]===1));assert.ok(mesh.f.some(f=>f[6]===0));assert.ok(mesh.v.some(v=>v[3]===1));assert.ok(mesh.v.some(v=>v[4]===1));});
test('web and Arduino views share geometry and toggle body',()=>{assert.equal(page,preview);assert.deepEqual(JSON.parse(preview.match(/const mesh=(\{.*?\});const c=/s)[1]),mesh);assert.ok(preview.includes('headOnly&&body'));assert.ok(sketch.includes('headOnly&&f.body'));const js=preview.match(/<script>([\s\S]*?)<\/script>/)[1];assert.doesNotThrow(()=>new Function(js));});

test('V2.3 eyes are tessellated material and closed lid stripe',()=>{assert.ok(mesh.v.some(v=>v[4]===2));for(const f of mesh.f){assert.equal(new Set(f.slice(0,3)).size,3);assert.ok(f.slice(0,3).every(i=>mesh.v[i][4]===mesh.v[f[0]][4]));}});
