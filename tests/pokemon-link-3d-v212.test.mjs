import {test} from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {quality} from '../PokemonLink3D/V2.10/sculpt.mjs';
const p=new URL('../public/pokemon-link-3d/v2-12/',import.meta.url),old=new URL('../public/pokemon-link-3d/v2-11/',import.meta.url);
const assets=JSON.parse(readFileSync(new URL('totodile-default.json',p),'utf8')),js=readFileSync(new URL('engine.js',p),'utf8');
function harness(source,assets){
 const nodes=new Map(),queue=[];let pixels=null,clock=0;
 const defaults={palette:'normal',renderMode:'smooth',jaw:'23',viseme:'auto',cueText:''};
 function node(id){if(!nodes.has(id))nodes.set(id,{id,value:defaults[id]??'0',files:[],hidden:false,paused:true,currentTime:0,duration:0,addEventListener(){},setAttribute(){},pause(){this.paused=true},load(){},removeAttribute(){},getContext(){return {createImageData:(w,h)=>({data:new Uint8ClampedArray(w*h*4)}),putImageData(im){pixels=im.data.slice()},fillText(){}}}});return nodes.get(id);}
 const src=source.split("const status=document.getElementById('loadStatus')")[0];
 const run=new Function('document','window','performance','requestAnimationFrame',src+';return {startEngine,buildSmoothGroups,updateSmoothLights,smoothLight,validateV28Assets,eyeMaterialV211,naturalBlink,autoBlink,gazeApproach,VISEMES,VISEME_NAMES,buildMouthRig,mouthPoint,analyzeSpeech,sampleSpeech,parseVisemeCues,cuePose};');
 const win={},api=run({getElementById:node},win,{now:()=>clock},fn=>queue.push(fn));
 const replace=api.startEngine(api.validateV28Assets(assets));
 function frame(t){clock=t;const fn=queue.shift();if(!fn)throw Error('Missing frame');fn(t);return pixels;}
 return {node,frame,api,win,replace,queue};
}

const synth=(freq,amp,seconds=.4,rate=16000)=>{const v=Float32Array.from({length:Math.round(seconds*rate)},(_,i)=>amp*Math.sin(2*Math.PI*freq*i/rate));return {sampleRate:rate,length:v.length,numberOfChannels:1,getChannelData:()=>v};};
test('V2.12: original assets identical, mouth rig quality across seven visemes and four jaw angles',()=>{
 assert.equal(readFileSync(new URL('totodile-default.json',p),'utf8'),readFileSync(new URL('totodile-default.json',old),'utf8'));
 const {api}=harness(js,assets);
 for(const m of [assets.fullMesh,assets.headMesh]){const cache=api.buildMouthRig(m);assert.ok(cache.corners>=10&&cache.tongue>=2);
  const cases=[...api.VISEMES];for(let i=0;i<7;i++)for(let j=i+1;j<7;j++)cases.push(api.VISEMES[i].map((v,k)=>(v+api.VISEMES[j][k])*.5));
  for(const v of cases){const points=m.vertices.map((p,i)=>api.mouthPoint(i,...p,cache,v[1],v[2],v[3]));const q=quality(m,points);assert.equal(q.flips,0);assert.ok(q.minDot>.2&&q.minRatio>.3);}
 }
});
test('V2.12: acoustic proxy, two bytes per hop, precise manual cue parsing',()=>{
 const {api:a}=harness(js,assets),silent=a.analyzeSpeech(synth(150,0)),low=a.analyzeSpeech(synth(180,.17)),high=a.analyzeSpeech(synth(3400,.17));
 assert.ok(silent.packed.every(v=>v===0));assert.equal(low.packed.length,40);assert.ok(low.peak>10&&high.peak>10);assert.notEqual(low.packed.at(-1),high.packed.at(-1));assert.ok(a.sampleSpeech(low.packed,.2,low.hop).every(Number.isFinite));
 const cues=a.parseVisemeCues('0 M\n0.1 A\n0.3 L');assert.equal(a.cuePose(cues,.2,20)[4],1);assert.equal(a.cuePose(cues,.35,20)[4],6);assert.throws(()=>a.parseVisemeCues('1 A\n0 M'));assert.throws(()=>a.parseVisemeCues('0 X'));
});
test('V2.12: rasterizer in both views and modes, all seven visemes, restore',()=>{
 const h=harness(js,assets);h.node('resetFace').onclick();let time=100;
 for(const view of ['fullView','headView']){h.node(view).onclick();for(const mode of ['flat','smooth']){h.node('renderMode').value=mode;h.node('renderMode').onchange();for(const v of h.api.VISEME_NAMES){h.node('viseme').value=v;h.node('viseme').onchange();for(let n=0;n<4;n++){time+=33;assert.ok(h.frame(time));assert.ok(h.win.rigDiagnostics.points().every(Number.isFinite));}assert.equal(h.win.rigDiagnostics.mouth().viseme,v);}}}
 h.node('cueText').value='0 M\n0.1 A\n0.3 L';h.node('applyCues').onclick();assert.equal(h.win.rigDiagnostics.mouth().cues,3);h.replace(assets);h.frame(time+33);assert.equal(h.queue.length,1);assert.equal(h.win.rigDiagnostics.mouth().cues,0);
});

test('V2.12: embedded real WAV produces multiple acoustic classes',()=>{
 const {api:a}=harness(js,assets),buf=Buffer.from(assets.voiceDemo.split(',')[1],'base64');
 assert.equal(buf.readUInt16LE(22),1);assert.equal(buf.readUInt16LE(34),16);
 const rate=buf.readUInt32LE(24),samples=Float32Array.from({length:buf.readUInt32LE(40)/2},(_,i)=>buf.readInt16LE(44+i*2)/32768);
 const voice=a.analyzeSpeech({sampleRate:rate,length:samples.length,numberOfChannels:1,getChannelData:()=>samples});
 assert.ok(voice.peak>0);assert.ok(new Set(Array.from(voice.packed).filter((_,i)=>i%2===1)).size>=3);
});
