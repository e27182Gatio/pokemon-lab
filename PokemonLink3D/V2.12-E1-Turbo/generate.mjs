import {readFile,writeFile} from 'node:fs/promises';
const base=new URL('./',import.meta.url);
const old=await readFile(new URL('../V2.12-E1/sketch/sketch.ino',base),'utf8');
const prefix=old.slice(0,old.indexOf('// Portable RGB565 rasterizer')).replace('V2.12-E1 |','V2.12-E1 Turbo |');
await writeFile(new URL('sketch/sketch.ino',base),prefix+await readFile(new URL('turbo.inc',base),'utf8')+'\n'+await readFile(new URL('firmware.inc',base),'utf8'));
