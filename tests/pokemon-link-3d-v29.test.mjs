import {test} from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const p=new URL('../public/pokemon-link-3d/v2-9/',import.meta.url);
const js=readFileSync(new URL('engine.js',p),'utf8'),assets=JSON.parse(readFileSync(new URL('totodile-default.json',p),'utf8'));
// Lightweight DOM/canvas fixture; exercises the actual renderer without a browser.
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

test('V2.9 real rasterizer: smooth and flat change shading, not silhouette or geometry',()=>{
 assert.doesNotThrow(()=>new Function(js));
 const h=harness(js,assets);
 h.node('resetFace').onclick();h.node('bodyReset').onclick();h.node('fullView').onclick();
 const smooth=h.frame(100),d=h.win.rigDiagnostics;const geometry=d.points();
 h.node('renderMode').value='flat';h.node('renderMode').onchange();
 const flat=h.frame(100);
 assert.deepEqual(d.points(),geometry);
 let different=0;for(let i=0;i<flat.length;i+=4)if(flat[i]!==smooth[i]||flat[i+1]!==smooth[i+1]||flat[i+2]!==smooth[i+2])different++;
 assert.ok(different>1000);assert.equal(d.render().triangles,2282);assert.equal(h.queue.length,1);
 h.node('headView').onclick();h.node('renderMode').value='smooth';h.node('renderMode').onchange();h.frame(120);
 assert.equal(d.render().triangles,1212);
 h.node('palette').value='shiny';h.frame(140);h.replace(assets);h.frame(160);
 assert.equal(d.render().triangles,1212);assert.equal(h.queue.length,1);assert.equal(h.node('palette').value,'normal');
});
test('Normal groups preserve sharp creases and material seams; finite on both meshes',()=>{
 const h=harness(js,assets),{buildSmoothGroups,updateSmoothLights}=h.api;
 const m={vertices:[[0,0,0],[1,0,0],[0,1,0],[0,0,1]],triangles:[[0,1,2],[0,3,1]],faceMaterial:[0,0]};
 const c=buildSmoothGroups(m);assert.notEqual(c.corners[0],c.corners[3]);
 m.triangles[1]=[0,1,2];assert.equal(buildSmoothGroups(m).corners[0],buildSmoothGroups(m).corners[3]);
 m.faceMaterial[1]=1;assert.notEqual(buildSmoothGroups(m).corners[0],buildSmoothGroups(m).corners[3]);
 for(const mesh of [assets.fullMesh,assets.headMesh]){
  const cache=buildSmoothGroups(mesh),pts=new Float32Array(mesh.vertices.length*5);
  mesh.vertices.forEach((v,i)=>pts.set(v,i*5));updateSmoothLights(mesh,pts,cache);
  assert.ok(cache.intensity.every(v=>Number.isFinite(v)&&v>=.42&&v<=1.13));
  assert.ok(cache.corners.every(i=>i<cache.count));
 }
});
