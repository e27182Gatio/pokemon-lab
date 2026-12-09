// Procedural original low-poly model. Run: node generate-mesh.mjs > mesh.json
function buildTotodile(){
  const v=[],f=[]; const C={blue:[28,177,215],red:[236,64,71],dark:[29,20,44],mouth:[91,24,43],tongue:[219,70,99],white:[249,248,237],iris:[215,35,48],black:[16,19,29],yellow:[236,213,99]};
  const add=(p,j=0,b=0)=>{v.push([...p.map(x=>+x.toFixed(4)),j,b]);return v.length-1};
  const sub=(a,b)=>a.map((x,i)=>x-b[i]),dot=(a,b)=>a.reduce((s,x,i)=>s+x*b[i],0),cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]];
  function tri(a,b,c,col,body=0,normal=null){const n=cross(sub(v[b].slice(0,3),v[a].slice(0,3)),sub(v[c].slice(0,3),v[a].slice(0,3)));if(dot(n,n)<1e-10)return;if(normal&&dot(n,normal)<0)[b,c]=[c,b];f.push([a,b,c,...col,body]);}
  function solid(points,faces,col,body=0,j=0,b=0){const ids=points.map(p=>add(p,j,b)),center=[0,1,2].map(k=>points.reduce((s,p)=>s+p[k],0)/points.length);for(const face of faces){const a=points[face[0]],d=points[face[1]],e=points[face[2]],n=[0,1,2].map(k=>(a[k]+d[k]+e[k])/3-center[k]);tri(...face.map(i=>ids[i]),col,body,n)}}
  // Horizontal polygonal cross sections along the z axis. Flat faceted crown and muzzle.
  function loft(sections,col,body=0,j=0,inside=null,N=10){
    const rings=sections.map(([z,y,rx,ry])=>Array.from({length:N},(_,i)=>{const a=2*Math.PI*i/N;return add([Math.sin(a)*rx,y+Math.cos(a)*ry,z],j)}));
    for(let k=0;k<rings.length-1;k++)for(let i=0;i<N;i++){let ni=(i+1)%N,ang=2*Math.PI*(i+.5)/N,n=[Math.sin(ang),Math.cos(ang),0],color=inside&&inside(Math.cos(ang))?C.mouth:col;const a=rings[k][i],b=rings[k][ni],c=rings[k+1][ni],d=rings[k+1][i];tri(a,b,c,color,body,n);tri(a,c,d,color,body,n);}
    for(const [k,sign] of [[0,-1],[rings.length-1,1]]){const [z,y]=sections[k],p=add([0,y,z],j);for(let i=0;i<N;i++)tri(p,rings[k][i],rings[k][(i+1)%N],col,body,[0,0,sign]);}
  }
  // Faceted ellipsoid in a custom orthogonal coordinate frame.
  function ell(center,radii,col,body=0,j=0,b=0,N=8,M=4,axes=[[1,0,0],[0,1,0],[0,0,1]]){
    const point=(u)=>center.map((x,k)=>x+u.reduce((s,t,i)=>s+t*radii[i]*axes[i][k],0));
    const top=add(point([0,1,0]),j,b),bot=add(point([0,-1,0]),j,b),rings=[];
    for(let m=1;m<M;m++){const phi=Math.PI*m/M;rings.push(Array.from({length:N},(_,i)=>{const a=2*Math.PI*i/N;return add(point([Math.sin(phi)*Math.cos(a),Math.cos(phi),Math.sin(phi)*Math.sin(a)]),j,b)}))}
    const out=(a,b,c)=>{const n=[0,1,2].map(k=>(v[a][k]+v[b][k]+v[c][k])/3-center[k]);tri(a,b,c,col,body,n)};
    for(let i=0;i<N;i++){const ni=(i+1)%N;out(top,rings[0][i],rings[0][ni]);out(bot,rings.at(-1)[ni],rings.at(-1)[i]);for(let m=0;m<rings.length-1;m++){out(rings[m][i],rings[m+1][i],rings[m+1][ni]);out(rings[m][i],rings[m+1][ni],rings[m][ni])}}
  }
  const tetra=(points,col,body=0,j=0)=>solid(points,[[0,1,2],[0,3,1],[0,2,3],[1,3,2]],col,body,j);
  // Head silhouette: angular forehead, wide squared snout, no keychain loop.
  loft([[-.84,.98,.29,.38],[-.58,1.04,.64,.57],[-.13,1.07,.73,.68],[.22,1.05,.70,.65],[.60,.99,.59,.39],[.98,.93,.54,.26],[1.34,.92,.53,.23],[1.48,.92,.38,.16]],C.blue,0,0,c=>c<-.65,10);
  // Lower jaw and separate mouth cavity. All jaw vertices share a hinge animation.
  loft([[-.43,.49,.43,.17],[-.02,.41,.57,.21],[.43,.34,.58,.16],[.96,.31,.53,.13],[1.32,.36,.43,.12],[1.39,.39,.30,.08]],C.blue,0,1,c=>c>.58,10);
  ell([0,.45,.75],[.34,.073,.46],C.tongue,0,1,0,8,3);
  ell([0,.65,-.32],[.41,.25,.24],C.mouth,0,0,0,8,3);
  // Eyes: angular dark sockets, off-white sclera, red irises and highlights.
  for(const side of [-1,1]){
    const n=[side*.8,0,.6],h=[-side*.6,0,.8],axes=[h,[0,1,0],n];
    const p=[side*.575,1.34,.30];
    const offset=(d,u=0,y=0)=>[p[0]+n[0]*d+h[0]*u,p[1]+y,p[2]+n[2]*d+h[2]*u];
    ell(offset(.035),[.325,.365,.11],C.black,0,0,1,8,4,axes);
    ell(offset(.112),[.274,.316,.095],C.white,0,0,1,8,4,axes);
    ell(offset(.19,.045,-.018),[.133,.259,.064],C.iris,0,0,1,8,3,axes);
    ell(offset(.245,.052,-.012),[.067,.192,.034],C.black,0,0,1,8,3,axes);
    ell(offset(.274,.014,.092),[.042,.060,.016],C.white,0,0,1,6,3,axes);
    // Raised eyelid ridge and polygonal nostrils.
    ell([side*.43,1.61,.20],[.28,.13,.34],C.blue,0,0,0,7,3);
    const a=[side*.26,1.025,1.445];
    ell(a,[.056,.071,.036],C.dark,0,0,0,6,3);
    // Large tapered upper and lower fangs, smaller side teeth.
    for(const [z,y,sz] of [[1.13,.735,.13],[.63,.72,.095]]){
      const x=side*(z>1?.35:.43);
      tetra([[x-sz*.6,y,z-sz*.5],[x+sz*.6,y,z-sz*.5],[x,y,z+sz*.65],[x,y-sz*1.6,z+.015]],C.white);
    }
    for(const [z,y,sz] of [[1.11,.445,.12],[.61,.475,.10]]){
      const x=side*(z>1?.31:.42);
      tetra([[x-sz*.65,y,z-sz*.55],[x+sz*.65,y,z-sz*.55],[x,y,z+sz*.65],[x,y+sz*1.6,z-.02]],C.white,0,1);
    }
  }
  // Red dorsal crests are angular pyramids, not a ring.
  function crest(y,z,h,w,body=0){solid([[-w,y+h*.45,z],[w,y+h*.45,z],[-w,y-h*.45,z],[w,y-h*.45,z],[0,y+h*.2,z-h]],[[0,1,4],[1,3,4],[3,2,4],[2,0,4],[0,2,1],[1,2,3]],C.red,body)}
  crest(1.19,-.63,.38,.16);crest(.75,-.73,.43,.17);
  // Compact pear-shaped body, broad hips, short forelimbs, and flat feet.
  ell([0,-.50,-.09],[.69,.94,.59],C.blue,1,0,0,10,6);
  ell([0,.11,-.05],[.49,.48,.47],C.blue,1,0,0,8,4);
  crest(.25,-.58,.47,.18,1);crest(-.30,-.61,.43,.18,1);
  // Tail with flattened tapered end; rear spikes.
  loft([[-1.60,-1.05,.08,.09],[-1.38,-1.04,.23,.19],[-.91,-.91,.35,.26],[-.42,-.70,.43,.35]],C.blue,1,0,null,8);
  tetra([[-.13,-.86,-1.42],[.13,-.86,-1.42],[0,-.77,-1.12],[0,-.37,-1.40]],C.red,1);
  tetra([[-.17,-.64,-1.05],[.17,-.64,-1.05],[0,-.61,-.77],[0,-.19,-1.01]],C.red,1);
  // Chest V-shaped red patch, slightly above the blue curved surface.
  const chest=[[-.42,.04,.395],[-.37,-.24,.484],[0,-.56,.515],[.37,-.24,.484],[.42,.04,.395],[0,-.10,.568],[0,.08,.495]];
  const cp=chest.map(p=>add(p));for(const t of [[0,1,5],[1,2,5],[2,3,5],[3,4,5],[4,6,5],[6,0,5]])tri(...t.map(i=>cp[i]),C.red,1,[0,0,1]);
  for(const s of [-1,1]){
    const axis=[s*.54,-.84,0],perp=[.84,s*.54,0];
    ell([s*.56,-.23,.13],[.205,.43,.22],C.blue,1,0,0,8,4,[perp,axis,[0,0,1]]);
    ell([s*.72,-.51,.28],[.21,.19,.20],C.blue,1,0,0,7,3);
    for(let i=-1;i<=1;i++)ell([s*.72+i*.103,-.54,.425],[.059,.077,.073],C.blue,1,0,0,6,3);
    ell([s*.40,-1.03,-.04],[.36,.48,.38],C.blue,1,0,0,8,4);
    // Feet with flat soles and squared toe tips.
    const x=s*.43;solid([[x-.27,-1.50,-.19],[x+.27,-1.50,-.19],[x+.29,-1.50,.52],[x-.29,-1.50,.52],[x-.22,-1.25,-.13],[x+.22,-1.25,-.13],[x+.26,-1.34,.48],[x-.26,-1.34,.48]],[[0,1,2],[0,2,3],[4,6,5],[4,7,6],[0,4,5],[0,5,1],[1,5,6],[1,6,2],[2,6,7],[2,7,3],[3,7,4],[3,4,0]],C.blue,1);
  }
  return {v,f};
}
console.log(JSON.stringify(buildTotodile()));
