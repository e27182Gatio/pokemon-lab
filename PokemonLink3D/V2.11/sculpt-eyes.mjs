import {quality,key} from '../V2.10/sculpt.mjs';
const smooth=x=>{x=Math.max(0,Math.min(1,x));return x*x*(3-2*x)};
export function eyeWeights(m){
 const sets=m.vertices.map(()=>new Set()),adj=m.vertices.map(()=>new Set());
 m.triangles.forEach((f,i)=>{for(let k=0;k<3;k++){sets[f[k]].add(m.faceMaterial[i]);adj[f[k]].add(f[(k+1)%3]);adj[f[k]].add(f[(k+2)%3]);}});
 return m.vertices.map(([x,y,z],i)=>{
  const mats=sets[i];if(![...mats].some(v=>v>=6)||[...mats].some(v=>v<6))return 0;
  const q=((y-1.18)/.25)**2+((z-.55)/.39)**2;
  const edge=Math.min(...[...adj[i]].map(j=>Math.hypot(...m.vertices[j].map((v,k)=>v-m.vertices[i][k]))).filter(x=>x>1e-9));
  return Math.sign(x)*Math.min(.038*smooth(1-q),edge*.30);
 });
}
export function generateEyes(source){
 const out=JSON.parse(JSON.stringify(source)),m=source.fullMesh,h=source.headMesh;
 const d=eyeWeights(m),hd=eyeWeights(h),map=new Map(m.vertices.map((v,i)=>[key(v),i])),hm=h.vertices.map(v=>map.get(key(v)));
 for(let i=0;i<hm.length;i++)if(hm[i]!==undefined&&!hd[i])d[hm[i]]=0;
 let full,head,qf,qh,scale=1;
 for(let k=0;k<24;k++){
  full=m.vertices.map((v,i)=>d[i]?[Number((v[0]+d[i]*scale).toFixed(8)),v[1],v[2]]:v.slice());
  head=h.vertices.map((v,i)=>{let j=hm[i];return j!==undefined&&hd[i]?[Number((v[0]+full[j][0]-m.vertices[j][0]).toFixed(8)),v[1],v[2]]:v.slice()});
  qf=quality(m,full);qh=quality(h,head);if(qf.flips===0&&qh.flips===0&&qf.minRatio>.40&&qh.minRatio>.40&&qf.minDot>.30&&qh.minDot>.30)break;scale*=.70;
 }
 if(qf.flips||qh.flips||qf.minRatio<=.40||qh.minRatio<=.40||qf.minDot<=.30||qh.minDot<=.30)throw Error('Eye sculpt quality gate');
 const stats=(a,b,q)=>({changed:b.filter((v,i)=>Math.abs(v[0]-a.vertices[i][0])>1e-7).length,max:Math.max(...b.map((v,i)=>Math.abs(v[0]-a.vertices[i][0]))),...q});
 const metrics={scale,full:stats(m,full,qf),head:stats(h,head,qh)};
 out.fullMesh.vertices=full;out.headMesh.vertices=head;
 out.fullMesh.eyeSculpt={version:'2.11',...metrics.full};out.headMesh.eyeSculpt={version:'2.11',...metrics.head};
 return {assets:out,metrics};
}
