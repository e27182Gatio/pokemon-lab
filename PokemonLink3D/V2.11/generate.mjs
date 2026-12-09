import {readFile,writeFile} from 'node:fs/promises';
import {generateEyes} from './sculpt-eyes.mjs';
const source=new URL('../../public/pokemon-link-3d/v2-10/totodile-default.json',import.meta.url),target=new URL('../../public/pokemon-link-3d/v2-11/totodile-default.json',import.meta.url);
const {assets,metrics}=generateEyes(JSON.parse(await readFile(source,'utf8')));
await writeFile(target,JSON.stringify(assets));console.log(metrics);
