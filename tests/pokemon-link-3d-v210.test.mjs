import {test} from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {generate,protectedVertices,quality,key} from '../PokemonLink3D/V2.10/sculpt.mjs';
const old=new URL('../public/pokemon-link-3d/v2-9/',import.meta.url),p=new URL('../public/pokemon-link-3d/v2-10/',import.meta.url);
const src=JSON.parse(readFileSync(new URL('totodile-default.json',old),'utf8')),assets=JSON.parse(readFileSync(new URL('totodile-default.json',p),'utf8')),js=readFileSync(new URL('engine.js',p),'utf8');
function harness(source,assets){
 const nodes=new Map(),queue=[];let pixels=null,clock=0;
 const defaults={palette:'normal',renderMode:'smooth',jaw:'23'};
 function node(id){if(!nodes.has(id))nodes.set(id,{id,value:defaults[id]??'0',files:[],hidden:false,paused:true,currentTime:0,duration:0,addEventListener(){},setAttribute(){},pause(){this.paused=true},load(){},removeAttribute(){},getContext(){return {createImageData:(w,h)=>({data:new Uint8ClampedArray(w*h*4)}),putImageData(im){pixels=im.data.slice()},fillText(){}}}});return nodes.get(id);}
 const src=source.split("const status=document.getElementById('loadStatus')")[0];
 const run=new Function('document','window','performance','requestAnimationFrame',src+';return {startEngine,buildSmoothGroups,updateSmoothLights,smoothLight,validateV28Assets};');
 const win={},api=run({getElementById:node},win,{now:()=>clock},fn=>queue.push(fn));
 const replace=api.startEngine(api.validateV28Assets(assets));
 function frame(t){clock=t;const fn=queue.shift();if(!fn)throw Error('Missing frame');fn(t);return pixels;}
 return {node,frame,api,win,replace,queue};
}

test('V2.10 deterministic sculpt, unchanged topology, materials, weights, pivot and voice',()=>{
 const result=generate(src);assert.deepEqual(result.assets,assets);assert.ok(result.metrics.full.changed>=40);assert.ok(result.metrics.head.changed>=15);assert.ok(result.metrics.full.regionCounts.every(n=>n>=5));
 for(const k of ['fullMesh','headMesh']){
  const a=src[k],b=assets[k];for(const f of ['triangles','faceMaterial','palettes','animation'])assert.deepEqual(a[f],b[f]);
  assert.equal(a.vertices.length,b.vertices.length);const safe=protectedVertices(a);
  safe.forEach((s,i)=>{if(!s)assert.deepEqual(a.vertices[i],b.vertices[i]);});
  const q=quality(a,b.vertices);assert.equal(q.flips,0);assert.ok(q.minDot>.2&&q.minRatio>.3);
 }
 assert.equal(assets.voiceDemo,src.voiceDemo);
 const map=new Map(src.fullMesh.vertices.map((v,i)=>[key(v),i]));
 src.headMesh.vertices.forEach((v,i)=>{const j=map.get(key(v));if(j!==undefined){for(let k=0;k<3;k++)assert.ok(Math.abs((assets.headMesh.vertices[i][k]-v[k])-(assets.fullMesh.vertices[j][k]-src.fullMesh.vertices[j][k]))<1e-7);}});
});
test('V2.10 rasterizer: both views, both lighting modes and full jaw range',()=>{
 const h=harness(js,assets);h.node('resetFace').onclick();h.node('bodyReset').onclick();let n=0;
 for(const view of ['fullView','headView']){h.node(view).onclick();for(const mode of ['flat','smooth']){h.node('renderMode').value=mode;h.node('renderMode').onchange();for(const a of [0,23,33]){h.node('jaw').value=String(a);h.node('jaw').oninput();assert.ok(h.frame(100+n++*20));assert.ok(h.win.rigDiagnostics.points().every(Number.isFinite));}}}
 assert.equal(h.queue.length,1);h.node('palette').value='shiny';h.frame(400);h.replace(src);h.frame(420);assert.equal(h.win.rigDiagnostics.render().triangles,1212);
});
