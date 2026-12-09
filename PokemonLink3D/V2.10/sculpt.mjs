// Deterministic, offline vertex-only sculpt. No topology or rig changes.
export const key=v=>v.map(x=>x.toFixed(5)).join(',');
const clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
const s=x=>{x=clamp(x,0,1);return x*x*(3-2*x)};
const band=(x,a,b,c,d)=>s((x-a)/(b-a))*s((d-x)/(d-c));
const sub=(a,b)=>a.map((x,i)=>x-b[i]);
const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
const dot=(a,b)=>a.reduce((t,x,i)=>t+x*b[i],0);
const norm=a=>Math.hypot(...a);
const normal=(v,f)=>cross(sub(v[f[1]],v[f[0]]),sub(v[f[2]],v[f[0]]));
export function protectedVertices(m){
 const safe=new Uint8Array(m.vertices.length);safe.fill(1);
 m.triangles.forEach((f,i)=>{if(m.faceMaterial[i]!==0&&m.faceMaterial[i]!==2)for(const j of f)safe[j]=0;});
 return safe;
}
export function regions([x,y,z]){
 // Rounded upper snout, outer cheeks, soft front/lateral belly.
 return [band(y,.84,.99,1.26,1.46)*s((z-.88)/.36),
 band(y,.42,.63,1.02,1.23)*band(z,-.30,.02,.60,.98)*s((Math.abs(x)-.27)/.17),
 band(y,-1.30,-.96,-.38,-.10)*s((z-.16)/.36)*(1-s((Math.abs(x)-.67)/.24))];
}
export function pose(m,verts,opening=23){
 const a=(23-opening)*Math.PI/180,c=Math.cos(a),s=Math.sin(a),p=m.animation.jaw.pivot;
 return verts.map(([x,y,z],i)=>{const w=m.animation.jaw.vertexWeights[i]/255,dy=y-p[1],dz=z-p[2];return [x,y+w*(dy*c+dz*s-dy),z+w*(-dy*s+dz*c-dz)]});
}
export function quality(m,verts){
 let minDot=1,minRatio=Infinity,flips=0,checked=0;
 for(const a of [0,10,23,33]){
  const before=pose(m,m.vertices,a),after=pose(m,verts,a);
  for(const f of m.triangles){
   const n=normal(before,f),q=normal(after,f),l=norm(n),r=norm(q);
   if(l<1e-10)continue;
   const cos=r>1e-12?dot(n,q)/(l*r):-1;
   minDot=Math.min(minDot,cos);minRatio=Math.min(minRatio,r/l);if(cos<=0||r/l<.15)flips++;checked++;
  }
 }
 return {minDot,minRatio,flips,checked};
}
function sculptFull(m){
 const v=m.vertices,adj=v.map(()=>new Set()),safe=protectedVertices(m);
 for(const f of m.triangles)for(let k=0;k<3;k++){adj[f[k]].add(f[(k+1)%3]);adj[f[k]].add(f[(k+2)%3]);}
 return v.map((p,i)=>{
  if(!safe[i])return p.slice();
  const [x,y,z]=p,[nose,cheek,belly]=regions(p);
  if(Math.max(nose,cheek,belly)<1e-5)return p.slice();
  const neighbors=[...adj[i]];if(!neighbors.length)return p.slice();
  const mean=[0,0,0];for(const j of neighbors)for(let k=0;k<3;k++)mean[k]+=v[j][k]/neighbors.length;
  // Mild local relaxation combined with convex volume adjustment. Preserve jaw hinge area.
  const w=Math.max(nose,cheek,belly),jaw=m.animation.jaw.vertexWeights[i]/255;
  const relax=.32*w*(1-.72*jaw),dx=(mean[0]-x)*relax,dy=(mean[1]-y)*relax,dz=(mean[2]-z)*relax;
  const roundedTop=.055*nose*(1-clamp(Math.abs(x)/.45,0,1)**2);
  const roundedSide=.043*cheek*Math.sign(x),roundedBelly=.075*belly*(1-.60*clamp(Math.abs(x)/.9,0,1)**2);
  const d=[dx+roundedSide+.022*belly*x,dy+roundedTop,dz+roundedBelly-.022*nose*s((Math.abs(x)-.20)/.2)];
  // Bound each vertex motion relative to its shortest edge: protects small detail triangles.
  const shortest=Math.min(...neighbors.map(j=>norm(sub(p,v[j]))).filter(x=>x>1e-8));
  const max=Math.min(.09,shortest*.42),len=norm(d),scale=len>max?max/len:1;
  return p.map((x,k)=>x+d[k]*scale);
 });
}
export function generate(source){
 const out=JSON.parse(JSON.stringify(source)),m=source.fullMesh,h=source.headMesh;
 const target=sculptFull(m),headProtected=protectedVertices(h);
 const map=new Map(m.vertices.map((v,i)=>[key(v),i]));
 // The head is cut from the full model. Use identical displacements on shared vertices;
 // keep its generated neck cap and independently protected boundaries unchanged.
 const forbidden=new Set(h.vertices.flatMap((v,i)=>!headProtected[i]&&map.has(key(v))?[map.get(key(v))]:[]));
 for(const i of forbidden)target[i]=m.vertices[i].slice();
 // Attenuate only vertices incident to problematic faces, not the whole model.
 const factors=new Float64Array(m.vertices.length);factors.fill(1);
 const headMap=h.vertices.map(v=>map.get(key(v)));
 function risky(mesh,verts){
  const bad=new Set();
  for(const opening of [0,10,23,33]){
   const a=pose(mesh,mesh.vertices,opening),b=pose(mesh,verts,opening);
   for(const f of mesh.triangles){const n=normal(a,f),q=normal(b,f),l=norm(n),r=norm(q);if(l<1e-10)continue;
    if(r/l<=.40||r<1e-12||dot(n,q)/(l*r)<=.35)for(const i of f)bad.add(i);
   }
  }return bad;
 }
 let full,head,qf,qh,passes=0;
 for(;passes<40;passes++){
  full=m.vertices.map((v,i)=>v.map((x,k)=>Number((x+(target[i][k]-x)*factors[i]).toFixed(8))));
  head=h.vertices.map((v,i)=>{const j=headMap[i];return j!==undefined&&headProtected[i]?v.map((x,k)=>Number((x+full[j][k]-m.vertices[j][k]).toFixed(8))):v.slice();});
  const bad=risky(m,full);for(const i of risky(h,head)){const j=headMap[i];if(j!==undefined)bad.add(j);}
  if(!bad.size)break;
  for(const i of bad)factors[i]*=.55;
 }
 qf=quality(m,full);qh=quality(h,head);
 if(qf.flips||qh.flips||qf.minDot<=.20||qh.minDot<=.20||qf.minRatio<=.30||qh.minRatio<=.30)throw Error('Sculpt failed quality gate');
 const strength=factors.reduce((a,b)=>a+b,0)/factors.length;
 out.fullMesh.vertices=full;out.headMesh.vertices=head;
 const summarize=(m,v)=>{let changed=0,max=0,regionCounts=[0,0,0];for(let i=0;i<v.length;i++){const d=norm(sub(v[i],m.vertices[i]));if(d>1e-6){changed++;max=Math.max(max,d);regions(m.vertices[i]).forEach((w,k)=>{if(w>.05)regionCounts[k]++});}}return {changed,max,regionCounts};};
 const metrics={meanLocalFactor:strength,attenuationPasses:passes,full:{...summarize(m,full),...qf},head:{...summarize(h,head),...qh}};
 out.fullMesh.sculpt={version:'2.10',method:'localized convex sculpt / vertex relaxation',...metrics.full};
 out.headMesh.sculpt={version:'2.10',method:'shared full-mesh displacement',...metrics.head};
 return {assets:out,metrics};
}
