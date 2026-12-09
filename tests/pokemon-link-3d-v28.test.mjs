import {test} from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const p=new URL('../public/pokemon-link-3d/v2-8/',import.meta.url);
const js=readFileSync(new URL('engine.js',p),'utf8');
const html=readFileSync(new URL('index.html',p),'utf8');
test('V2.8 local loader publishes no third-party mesh or audio',()=>{assert.doesNotThrow(()=>new Function(js));assert.ok(!js.includes('"vertices":[['));assert.ok(!js.includes('data:audio/wav;base64,Ukl'));assert.ok(html.includes('id="localFile"'));assert.ok(html.includes('engine.js'));const parse=new Function(js.split('function startEngine')[0]+'return readV28Assets;')();assert.throws(()=>parse('<script>alert(1)</script>'));assert.throws(()=>parse("const fullMesh={};const headMesh={};let mesh=fullMesh;const voiceDemo='data:audio/wav;base64,AAAA';"));});
