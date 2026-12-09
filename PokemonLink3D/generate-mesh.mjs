// Original procedural mesh. node generate-mesh.mjs > mesh.json
function buildTotodile(){
 const v=[],f=[],C={blue:[28,177,215],red:[236,64,71],dark:[29,20,44],mouth:[91,24,43],tongue:[219,70,99],white:[249,248,237],iris:[215,35,48],black:[16,19,29]};
 const add=(p,j=0,b=0)=>{v.push([...p.map(x=>+x.toFixed(5)),j,b]);return v.length-1};
 const sub=(a,b)=>a.map((x,i)=>x-b[i]),dot=(a,b)=>a.reduce((s,x,i)=>s+x*b[i],0),cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
 const normal=(a,b,c)=>cross(sub(b,a),sub(c,a));
 function emit(p,col,body=0,j=0,b=0,n=null){
  if(p.length<3)return;for(let i=1;i<p.length-1;i++){let a=p[0],d=p[i],e=p[i+1],q=normal(a,d,e);if(dot(q,q)<1e-10)continue;if(n&&dot(n,q)<0)[d,e]=[e,d];f.push([add(a,j,b),add(d,j,b),add(e,j,b),...col,body]);}
 }
 // Split a 3D polygon by a 2D convex mask; interpolate on the original surface.
 function split(poly,mask,project){
  const area=mask.reduce((s,p,i)=>{const q=mask[(i+1)%mask.length];return s+p[0]*q[1]-q[0]*p[1]},0);
  const sign=area>=0?1:-1;let inside=poly;const outside=[];
  for(let i=0;i<mask.length&&inside.length>=3;i++){
   const a=mask[i],b=mask[(i+1)%mask.length],score=p=>{const q=project(p);return sign*((b[0]-a[0])*(q[1]-a[1])-(b[1]-a[1])*(q[0]-a[0]))};
   const pos=[],neg=[];for(let k=0;k<inside.length;k++){const p=inside[k],q=inside[(k+1)%inside.length],sp=score(p),sq=score(q);if(sp>=-1e-8)pos.push(p);if(sp<=1e-8)neg.push(p);if((sp>1e-8&&sq< -1e-8)||(sp< -1e-8&&sq>1e-8)){const t=sp/(sp-sq),r=p.map((x,j)=>x+(q[j]-x)*t);pos.push(r);neg.push(r);}}
   if(neg.length>=3)outside.push(neg);inside=pos;
  }return {inside,outside};
 }
 function paint(tri,base,body,j,n,project,layers){
  let regions=[{p:tri,c:base,b:0}];for(const layer of layers){const next=[];for(const r of regions){if(layer.onlyEye&&!r.b){next.push(r);continue}const s=split(r.p,layer.mask,project);for(const p of s.outside)next.push({...r,p});if(s.inside.length>=3)next.push({p:s.inside,c:layer.c??r.c,b:layer.b??r.b});}regions=next;}
  for(const r of regions)emit(r.p,r.c,body,j,r.b,n);
 }
 const eyeLayers=[
  {mask:[[-.47,1.38],[-.20,1.69],[.14,1.65],[.52,1.20],[.30,1.08],[-.29,1.12]],c:C.black,b:1},
  {mask:[[-.33,1.38],[-.15,1.60],[.09,1.57],[.39,1.22],[.23,1.15],[-.22,1.18]],c:C.white,b:1},
  {mask:[[.01,1.53],[.16,1.51],[.36,1.24],[.22,1.17],[.03,1.19],[-.05,1.34]],c:C.iris,b:1},
  {mask:[[.085,1.49],[.16,1.45],[.21,1.30],[.17,1.23],[.11,1.26],[.065,1.39]],c:C.black,b:1},
  {mask:[[.03,1.48],[.115,1.49],[.16,1.40],[.08,1.36],[.015,1.40]],c:C.white,b:1},
  {mask:[[-.42,1.355],[.39,1.28],[.43,1.245],[-.43,1.31]],b:2,onlyEye:true}
 ];
 const chestLayers=[{mask:[[-.46,.36],[.46,.36],[.47,-.03],[.33,-.30],[0,-.55],[-.33,-.30],[-.47,-.03]],c:C.red}];
 function surf(a,b,c,col,body=0,j=0,n=null,kind=""){
  let q=normal(a,b,c);if(n&&dot(n,q)<0){[b,c]=[c,b];q=q.map(x=>-x)}if(dot(q,q)<1e-10)return;
  if(kind==="head"&&Math.abs(q[0])>Math.abs(q[1])*.24&&Math.abs(q[0])>1e-7&&[a,b,c].some(p=>p[1]>1.02&&p[2]>-.65&&p[2]<.72))paint([a,b,c],col,body,j,q,p=>[p[2],p[1]],eyeLayers);
  else if(kind==="torso"&&q[2]>1e-7&&[a,b,c].some(p=>p[1]>-.65&&p[1]<.55))paint([a,b,c],col,body,j,q,p=>[p[0],p[1]],chestLayers);
  else emit([a,b,c],col,body,j,0,q);
 }
 function solid(points,faces,col,body=0,j=0){const center=[0,1,2].map(k=>points.reduce((s,p)=>s+p[k],0)/points.length);for(const [i,k,l] of faces){const a=points[i],b=points[k],c=points[l];surf(a,b,c,col,body,j,[0,1,2].map(t=>(a[t]+b[t]+c[t])/3-center[t]));}}
 const tetra=(p,col,body=0,j=0)=>solid(p,[[0,1,2],[0,3,1],[0,2,3],[1,3,2]],col,body,j);
 // Cross sections shaped like a carved angular crocodile, with flat jaw edges.
 const profile=[[0,1],[.58,.96],[.91,.57],[1,.05],[.88,-.73],[.53,-1],[0,-1],[-.53,-1],[-.88,-.73],[-1,.05],[-.91,.57],[-.58,.96]];
 function loft(sections,col,body=0,j=0,kind="",inside=null){
  const rings=sections.map(([z,y,rx,up,dn])=>profile.map(([x,h])=>[x*rx,y+h*(h>=0?up:dn),z]));
  for(let k=0;k<rings.length-1;k++)for(let i=0;i<profile.length;i++){const ni=(i+1)%profile.length,[x1,y1]=profile[i],[x2,y2]=profile[ni],n=[x1+x2,y1+y2,0],c=inside&&inside((y1+y2)/2)?C.mouth:col;
   const a=rings[k][i],b=rings[k][ni],d=rings[k+1][i],e=rings[k+1][ni];surf(a,b,e,c,body,j,n,kind);surf(a,e,d,c,body,j,n,kind);}
  for(const [k,sign] of [[0,-1],[rings.length-1,1]]){const [z,y]=sections[k],p=[0,y,z];for(let i=0;i<profile.length;i++)surf(p,rings[k][i],rings[k][(i+1)%profile.length],col,body,j,[0,0,sign]);}
 }
 loft([[-.87,.99,.27,.35,.41],[-.68,1.04,.57,.57,.48],[-.29,1.06,.72,.75,.38],[.12,1.04,.69,.69,.29],[.49,1.00,.62,.43,.23],[.91,.96,.58,.20,.22],[1.36,.96,.56,.19,.20],[1.48,.95,.44,.14,.15]],C.blue,0,0,"head",h=>h<-.75);
 // Jaw tapers to a broad, flat chin, with open mouth and tooth sockets.
 loft([[-.58,.49,.40,.18,.16],[-.24,.48,.58,.20,.20],[.21,.38,.61,.13,.17],[.77,.29,.57,.12,.13],[1.24,.31,.46,.11,.12],[1.40,.36,.34,.07,.08]],C.blue,0,1,"",h=>h>.65);
 // Back-of-mouth bridge; short tapered neck joins the jaw hinge.
 loft([[-.65,.63,.38,.20,.23],[-.37,.62,.46,.23,.24],[-.14,.56,.42,.19,.16]],C.mouth);
 // Flexible dark inner cheeks close the rear oral cavity; the front stays open.
 for(const s of [-1,1]){
  const a=add([s*.42,.79,-.30]),b=add([s*.48,.73,.39]),c=add([s*.47,.43,.48],1),d=add([s*.39,.53,-.30],1);
  for(const [i,j,k] of [[a,b,c],[a,c,d],[a,c,b],[a,d,c]])f.push([i,j,k,...C.mouth,0]);
 }
 function ell(center,radii,col,body=0,j=0,N=8,M=4,axes=[[1,0,0],[0,1,0],[0,0,1]]){
  const point=u=>center.map((x,k)=>x+u.reduce((s,t,i)=>s+t*radii[i]*axes[i][k],0));
  const top=point([0,1,0]),bot=point([0,-1,0]),rings=[];
  for(let m=1;m<M;m++){const p=Math.PI*m/M;rings.push(Array.from({length:N},(_,i)=>{const a=2*Math.PI*i/N;return point([Math.sin(p)*Math.cos(a),Math.cos(p),Math.sin(p)*Math.sin(a)])}));}
  const out=(a,b,c)=>surf(a,b,c,col,body,j,[0,1,2].map(k=>(a[k]+b[k]+c[k])/3-center[k]));
  for(let i=0;i<N;i++){const ni=(i+1)%N;out(top,rings[0][i],rings[0][ni]);out(bot,rings.at(-1)[ni],rings.at(-1)[i]);for(let m=0;m<rings.length-1;m++){out(rings[m][i],rings[m+1][i],rings[m+1][ni]);out(rings[m][i],rings[m+1][ni],rings[m][ni]);}}
 }
 ell([0,.43,.80],[.36,.09,.42],C.tongue,0,1,10,3);
 for(const s of [-1,1]){
  // Two nostrils sit flush on the front bevel.
  const x=s*.25;emit([[x-.042,.99,1.4805],[x+.042,.99,1.4805],[x+.033,.875,1.4805],[x-.027,.89,1.4805]],C.dark,0,0,0,[0,0,1]);
  for(const [z,y,k] of [[1.21,.78,.135],[.75,.74,.105]]){const x=s*(z>1?.35:.45);tetra([[x-k*.58,y,z-k*.65],[x+k*.58,y,z-k*.65],[x,y,z+k*.68],[x,y-k*1.75,z+.02]],C.white)}
  for(const [z,y,k] of [[1.17,.405,.13],[.64,.40,.105]]){const x=s*(z>1?.31:.43);tetra([[x-k*.6,y,z-k*.6],[x+k*.6,y,z-k*.6],[x,y,z+k*.6],[x,y+k*1.6,z-.01]],C.white,0,1)}
 }
 // Large triangular dorsal plates sweep backward, as in the reference.
 function crest(y,z,h,w,body=0){solid([[-w,y+h*.40,z],[w,y+h*.40,z],[-w,y-h*.5,z+.04],[w,y-h*.5,z+.04],[0,y+h*.12,z-h*.94]],[[0,1,4],[1,3,4],[3,2,4],[2,0,4],[0,2,1],[1,2,3]],C.red,body)}
 crest(1.34,-.72,.55,.19);crest(.80,-.78,.61,.20);crest(.19,-.78,.56,.21,1);
 // One continuous pear-shaped torso with broader belly and narrow neck.
 const levels=[[-1.32,.44,.42,-.06],[-1.12,.81,.61,-.05],[-.73,.88,.72,-.07],[-.32,.73,.65,-.10],[.08,.57,.50,-.12],[.46,.42,.40,-.15],[.72,.34,.30,-.17]],N=12;
 const rings=levels.map(([y,rx,rz,zc])=>Array.from({length:N},(_,i)=>{const a=i*2*Math.PI/N;return [Math.sin(a)*rx,y,zc+Math.cos(a)*rz]}));
 for(let k=0;k<rings.length-1;k++)for(let i=0;i<N;i++){const j=(i+1)%N,a=(i+.5)*2*Math.PI/N,n=[Math.sin(a),0,Math.cos(a)];surf(rings[k][i],rings[k][j],rings[k+1][j],C.blue,1,0,n,"torso");surf(rings[k][i],rings[k+1][j],rings[k+1][i],C.blue,1,0,n,"torso");}
 for(const [k,sign] of [[0,-1],[rings.length-1,1]]){const p=[0,levels[k][0],levels[k][3]];for(let i=0;i<N;i++)surf(p,rings[k][i],rings[k][(i+1)%N],C.blue,1,0,[0,sign,0]);}
 loft([[-1.84,-1.08,.11,.10,.10],[-1.62,-1.08,.25,.17,.13],[-1.12,-.99,.40,.26,.21],[-.52,-.78,.46,.41,.34]],C.blue,1);
 crest(-.77,-1.40,.60,.19,1);
 for(const s of [-1,1]){
  // Blocky bent forearms and small fingers, positioned close to the trunk.
  ell([s*.52,-.16,.06],[.235,.43,.24],C.blue,1,0,8,3,[[.83,s*.55,0],[s*.55,-.83,0],[0,0,1]]);
  ell([s*.69,-.43,.24],[.215,.24,.25],C.blue,1,0,8,3);
  for(let i=-1;i<=1;i++)ell([s*.69+i*.11,-.54,.41],[.064,.085,.08],C.blue,1,0,5,2);
  ell([s*.47,-1.04,-.03],[.40,.43,.40],C.blue,1,0,8,3);
  const x=s*.48;solid([[x-.28,-1.50,-.20],[x+.28,-1.50,-.20],[x+.29,-1.50,.53],[x-.29,-1.50,.53],[x-.23,-1.25,-.13],[x+.23,-1.25,-.13],[x+.26,-1.34,.48],[x-.26,-1.34,.48]],[[0,1,2],[0,2,3],[4,6,5],[4,7,6],[0,4,5],[0,5,1],[1,5,6],[1,6,2],[2,6,7],[2,7,3],[3,7,4],[3,4,0]],C.blue,1);
 }
 // Weld repeated positions with identical animation attributes. Keeps firmware arrays compact.
 const map=new Map(),out=[],remap=v.map(p=>{const key=p.join(",");if(!map.has(key)){map.set(key,out.length);out.push(p)}return map.get(key)});
 return {v:out,f:f.map(([a,b,c,...rest])=>[remap[a],remap[b],remap[c],...rest])};
}
console.log(JSON.stringify(buildTotodile()));
