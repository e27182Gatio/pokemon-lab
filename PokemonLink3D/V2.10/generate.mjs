import {readFile,writeFile} from 'node:fs/promises';
import {generate} from './sculpt.mjs';
const source=new URL('../../public/pokemon-link-3d/v2-9/totodile-default.json',import.meta.url);
const target=new URL('../../public/pokemon-link-3d/v2-10/totodile-default.json',import.meta.url);
const {assets,metrics}=generate(JSON.parse(await readFile(source,'utf8')));
await writeFile(target,JSON.stringify(assets));console.log(JSON.stringify(metrics,null,2));
