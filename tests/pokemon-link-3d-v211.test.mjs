import {test} from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {generateEyes,eyeWeights} from '../PokemonLink3D/V2.11/sculpt-eyes.mjs';
const old=new URL('../public/pokemon-link-3d/v2-10/',import.meta.url),p=new URL('../public/pokemon-link-3d/v2-11/',import.meta.url);
const src=JSON.parse(readFileSync(new URL('totodile-default.json',old),'utf8')),assets=JSON.parse(readFileSync(new URL('totodile-default.json',p),'utf8')),js=readFileSync(new URL('engine.js',p),'utf8');
function harness(source,assets){
 const nodes=new Map(),queue=[];let pixels=null,clock=0;
 const defaults={palette:'normal',renderMode:'smooth',jaw:'23'};
 function node(id){if(!nodes.has(id))nodes.set(id,{id,value:defaults[id]??'0',files:[],hidden:false,paused:true,currentTime:0,duration:0,addEventListener(){},setAttribute(){},pause(){this.paused=true},load(){},removeAttribute(){},getContext(){return {createImageData:(w,h)=>({data:new Uint8ClampedArray(w*h*4)}),putImageData(im){pixels=im.data.slice()},fillText(){}}}});return nodes.get(id);}
 const src=source.split("const status=document.getElementById('loadStatus')")[0];
 const run=new Function('document','window','performance','requestAnimationFrame',src+';return {startEngine,buildSmoothGroups,updateSmoothLights,smoothLight,validateV28Assets,eyeMaterialV211,naturalBlink,autoBlink,gazeApproach};');
 const win={},api=run({getElementById:node},win,{now:()=>clock},fn=>queue.push(fn));
 const replace=api.startEngine(api.validateV28Assets(assets));
 function frame(t){clock=t;const fn=queue.shift();if(!fn)throw Error('Missing frame');fn(t);return pixels;}
 return {node,frame,api,win,replace,queue};
}

test('V2.11 sculpt is reproducible and preserves topology, rig and audio',()=>{
 const r=generateEyes(src);assert.deepEqual(r.assets,assets);assert.ok(r.metrics.full.changed>=6&&r.metrics.head.changed>=6);assert.equal(r.metrics.full.flips+r.metrics.head.flips,0);
 for(const k of ['fullMesh','headMesh']){for(const f of ['triangles','faceMaterial','animation','palettes'])assert.deepEqual(src[k][f],assets[k][f]);const w=eyeWeights(src[k]);w.forEach((v,i)=>{if(!v)assert.deepEqual(src[k].vertices[i],assets[k].vertices[i]);});}
 assert.equal(src.voiceDemo,assets.voiceDemo);
});
test('V2.11 eyes: continuous blink, neutral iris, gaze, closed lid, real rasterizer',()=>{
 const h=harness(js,assets),a=h.api;
 assert.equal(a.naturalBlink(.1),1);assert.equal(a.naturalBlink(.3),0);assert.ok(a.naturalBlink(.04)>0&&a.naturalBlink(.22)<1);
 assert.equal(a.eyeMaterialV211(6,1.18,.55,0,0,0),8);assert.notEqual(a.eyeMaterialV211(6,1.18,.55,0,1,0),8);assert.equal(a.eyeMaterialV211(6,1.34,.55,1,0,0),0);
 h.node('resetFace').onclick();let t=100;
 for(const view of ['headView','fullView']){h.node(view).onclick();for(const mode of ['smooth','flat']){h.node('renderMode').value=mode;h.node('renderMode').onchange();for(const b of [0,50,100]){h.node('blink').value=String(b);h.node('blink').oninput();h.node('gaze').value=String(b*2-100);h.node('gaze').oninput();for(let k=0;k<4;k++){t+=33;assert.ok(h.frame(t));assert.ok(h.win.rigDiagnostics.points().every(Number.isFinite));}}}}
 assert.ok(h.win.rigDiagnostics.eyes().lid>.9&&h.win.rigDiagnostics.eyes().gazeX>.5);
 h.replace(src);h.frame(t+33);assert.equal(h.queue.length,1);
});
