// Generate compact data and a self-contained Arduino sketch from the exact V2.12 asset.
import {readFile,writeFile} from 'node:fs/promises';
export function encode(mesh){
 const scale=16384,q=x=>Math.round(x*scale),v=mesh.vertices.map(p=>p.map(q));
 if(v.some(p=>p.some(x=>x<-32768||x>32767)))throw Error('Position overflow');
 const n=mesh.vertices.length,faces=mesh.triangles;
 const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
 const sub=(a,b)=>a.map((x,k)=>x-b[k]),norm=a=>Math.hypot(...a);
 const unit=a=>{const l=norm(a);return l>0?a.map(x=>x/l):[0,0,1]};
 const dot=(a,b)=>a.reduce((s,x,k)=>s+x*b[k],0);
 const groupByVertex=Array.from({length:n},()=>[]),groups=[],corner=[],faceNormals=[];
 const family=k=>k===0||k===2||k>=6?0:k,limit=Math.cos(55*Math.PI/180);
 for(let i=0;i<faces.length;i++){
  const ids=faces[i];if(ids.some(j=>!Number.isInteger(j)||j<0||j>=n))throw Error('Index invalid');
  const raw=cross(sub(v[ids[1]],v[ids[0]]),sub(v[ids[2]],v[ids[0]])),normal=unit(raw),material=family(mesh.faceMaterial[i]);
  if(norm(raw)===0)throw Error('Quantization collapsed face '+i);
  faceNormals.push(normal);
  corner.push(ids.map(j=>{
   const list=groupByVertex[j];let g=list.find(g=>g.material===material&&dot(g.ref,normal)>=limit);
   if(!g){g={id:groups.length,material,ref:normal,sum:[0,0,0]};groups.push(g);list.push(g);}
   raw.forEach((x,k)=>g.sum[k]+=x);return g.id;
  }));
 }
 const nq=p=>p.map(x=>Math.round(x*32767));
 const triangles=faces.map((ids,i)=>[...ids,mesh.faceMaterial[i]]);
 const maxError=Math.max(...v.flatMap((p,i)=>p.map((x,k)=>Math.abs(x/scale-mesh.vertices[i][k]))));
 return {v,triangles,corner,faceNormals:faceNormals.map(nq),normals:groups.map(g=>nq(unit(g.sum))),palettes:[mesh.palettes.normal,mesh.palettes.shiny],maxError};
}
export function header(d){
 const arr=(type,name,rows)=>'static const '+type+' '+name+'[] = {\n'+rows.map(r=>' {'+r.join(',')+'}').join(',\n')+'\n};\n';
 return '// Generated from authorized V2.12 Totodile. Do not edit by hand.\n'+
 'struct Vec16 { int16_t x,y,z; };\nstruct Tri { uint16_t a,b,c; uint8_t material; };\nstruct Corner { uint16_t a,b,c; };\n'+
 arr('Vec16','VERTICES',d.v)+arr('Tri','TRIANGLES',d.triangles)+arr('Corner','CORNERS',d.corner)+arr('Vec16','FACE_NORMALS',d.faceNormals)+arr('Vec16','NORMALS',d.normals)+
 'static const uint8_t PALETTES[2][10][3] = {'+d.palettes.map(p=>'{'+p.map(c=>'{'+c.join(',')+'}').join(',')+'}').join(',')+'};\n'+
 'static constexpr int NV='+d.v.length+', NF='+d.triangles.length+', NG='+d.normals.length+';\n';
}
export async function build(){
 const base=new URL('./',import.meta.url),source=new URL('../../public/pokemon-link-3d/v2-12/totodile-default.json',base);
 const mesh=JSON.parse(await readFile(source,'utf8')).fullMesh,d=encode(mesh);
 const pre='// Pokemon Link 3D V2.12-E1 | single-file Arduino/Wokwi sketch.\n#include <stdint.h>\n#include <stddef.h>\n#include <math.h>\n#include <string.h>\n';
 const out=pre+header(d)+'\n'+await readFile(new URL('renderer.inc',base),'utf8')+'\n'+await readFile(new URL('firmware.inc',base),'utf8');
 await writeFile(new URL('sketch/sketch.ino',base),out);
 console.log(JSON.stringify({vertices:d.v.length,triangles:d.triangles.length,normalGroups:d.normals.length,maxError:d.maxError}));
}
if(process.argv[1]&&import.meta.url===new URL('file://'+process.argv[1]).href)await build();
