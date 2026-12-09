// Load data only: never execute scripts from the selected local HTML.
function readV28Assets(text){
 if(typeof text!=='string'||text.length>2000000)throw Error('Archivo demasiado grande o inválido');
 const m=text.match(/const fullMesh=(\{[\s\S]*?\});\s*const headMesh=(\{[\s\S]*?\});\s*let mesh=fullMesh;/);
 const a=text.match(/const voiceDemo='(data:audio\/wav;base64,[A-Za-z0-9+/=]+)';/);
 if(!m||!a)throw Error('Selecciona Totodile_V2_8_interactivo.html del paquete V2.8');
 return validateV28Assets({fullMesh:JSON.parse(m[1]),headMesh:JSON.parse(m[2]),voiceDemo:a[1]});
}
function validateV28Assets(assets){
 if(!assets||typeof assets.voiceDemo!=='string'||assets.voiceDemo.length>1800000||!/^data:audio\/wav;base64,UklGR[A-Za-z0-9+/=]+$/.test(assets.voiceDemo))throw Error('Audio WAV inválido');
 function valid(d,n,t,format){
  const arr=(x,l,test)=>Array.isArray(x)&&x.length===l&&x.every(test);
  const num=x=>typeof x==='number'&&Number.isFinite(x);
  const coord=x=>num(x)&&Math.abs(x)<=10;
  const byte=x=>Number.isInteger(x)&&x>=0&&x<=255;
  if(!d||d.format!==format||d.species!==158||!arr(d.vertices,n,v=>arr(v,3,coord))||!arr(d.triangles,t,f=>arr(f,3,i=>Number.isInteger(i)&&i>=0&&i<n)&&new Set(f).size===3)||!arr(d.faceMaterial,t,x=>Number.isInteger(x)&&x>=0&&x<10))throw Error('Geometría no compatible');
  for(const k of ['normal','shiny','referencia'])if(!arr(d.palettes?.[k],10,c=>arr(c,3,byte)))throw Error('Paleta inválida');
  const a=d.animation;if(!a||!arr(a.jaw?.pivot,3,coord)||!arr(a.head?.pivot,3,coord)||!arr(a.jaw?.vertexWeights,n,byte)||!arr(a.head?.vertexWeights,n,byte)||!arr(a.body?.weights,n,w=>arr(w,4,byte))||!arr(a.touch?.weights,n,byte)||!num(a.touch?.radius)||a.touch.radius<=0||a.touch.radius>2||!num(a.touch?.maxDisplacement)||a.touch.maxDisplacement<0||a.touch.maxDisplacement>1||!Array.isArray(a.clip?.keys)||a.clip.keys.length<2||a.clip.keys.length>100||!a.clip.keys.every(k=>arr(k,2,num)&&k[0]>=0&&k[0]<=10&&k[1]>=0&&k[1]<=33))throw Error('Rig inválido');
  return d;
 }
 return {fullMesh:valid(assets.fullMesh,1143,2282,'PokemonLink3D-material-mesh-rig-v4'),headMesh:valid(assets.headMesh,608,1212,'PokemonLink3D-head-rig-v1'),voiceDemo:assets.voiceDemo};
}

// V2.11: crease-aware Gouraud lighting. Geometry and rig are unchanged.
// Build corner groups once, recompute area-weighted normals on animated geometry.
function buildSmoothGroups(mesh){
 const groups=Array.from({length:mesh.vertices.length},()=>[]);
 const corners=new Uint16Array(mesh.triangles.length*3);
 let count=0;
 const family=m=>m===0||m===2||m>=6?0:m;
 const limit=Math.cos(55*Math.PI/180);
 for(let f=0;f<mesh.triangles.length;f++){
  const ids=mesh.triangles[f],a=mesh.vertices[ids[0]],b=mesh.vertices[ids[1]],c=mesh.vertices[ids[2]];
  const ux=b[0]-a[0],uy=b[1]-a[1],uz=b[2]-a[2],vx=c[0]-a[0],vy=c[1]-a[1],vz=c[2]-a[2];
  const nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx,len=Math.hypot(nx,ny,nz);
  const x=len>1e-9?nx/len:0,y=len>1e-9?ny/len:0,z=len>1e-9?nz/len:1,material=family(mesh.faceMaterial[f]);
  for(let k=0;k<3;k++){
   const list=groups[ids[k]];
   let g=list.find(g=>g.material===material&&g.x*x+g.y*y+g.z*z>=limit);
   if(!g){g={material,x,y,z,id:count++};list.push(g);}
   corners[f*3+k]=g.id;
  }
 }
 return {corners,count,normals:new Float32Array(count*3),intensity:new Float32Array(count),faces:new Float32Array(mesh.triangles.length*3)};
}
function smoothLight(nx,ny,nz){
 const len=Math.hypot(nx,ny,nz);if(len<1e-9)return .62;
 nx/=len;ny/=len;nz/=len;
 // Ambient, normalized key, soft fill and restrained rim. Diffuse only.
 const key=Math.max(0,-.251*nx+.552*ny+.795*nz);
 const fill=Math.max(0,.871*nx+.218*ny+.438*nz);
 const rim=Math.max(0,.225*ny-.974*nz);
 return Math.min(1.12,.43+.52*key+.15*fill+.09*rim);
}
function updateSmoothLights(mesh,pts,cache){
 const n=cache.normals,f=cache.faces,c=cache.corners;n.fill(0);
 for(let i=0;i<mesh.triangles.length;i++){
  const ids=mesh.triangles[i],a=ids[0]*5,b=ids[1]*5,d=ids[2]*5;
  const ux=pts[b]-pts[a],uy=pts[b+1]-pts[a+1],uz=pts[b+2]-pts[a+2],vx=pts[d]-pts[a],vy=pts[d+1]-pts[a+1],vz=pts[d+2]-pts[a+2];
  const x=uy*vz-uz*vy,y=uz*vx-ux*vz,z=ux*vy-uy*vx;
  const j=i*3;f[j]=x;f[j+1]=y;f[j+2]=z;
  for(let k=0;k<3;k++){const p=c[j+k]*3;n[p]+=x;n[p+1]+=y;n[p+2]+=z;}
 }
 for(let i=0;i<cache.count;i++){const k=i*3;cache.intensity[i]=smoothLight(n[k],n[k+1],n[k+2]);}
 return cache;
}

// V2.11: analytical iris and eyelids evaluated only on eye triangles.
const eyeSmooth=x=>{x=Math.max(0,Math.min(1,x));return x*x*(3-2*x)};
function naturalBlink(t){
 if(t<0||t>=.30)return 0;
 if(t<.09)return eyeSmooth(t/.09);
 if(t<.125)return 1;
 return 1-eyeSmooth((t-.125)/.175);
}
function autoBlink(t){
 const cycle=t%14.6;
 return Math.max(naturalBlink(cycle-3.1),naturalBlink(cycle-7.35),naturalBlink(cycle-11.8),naturalBlink(cycle-12.15));
}
function gazeApproach(current,target,dt,tau=.085){
 return current+(target-current)*(1-Math.exp(-Math.max(0,dt)/tau));
}
function eyeMaterialV211(mat,y,z,blink,gx,gy){
 if(mat<6)return mat;
 const u=(z-.55)/.39,v=(y-1.18)/.255,uu=u*u;
 const mid=-.06-.13*uu,top=(.99-.22*uu)*(1-blink)+mid*blink,bottom=(-.91+.14*uu)*(1-blink)+mid*blink;
 if(blink>.985)return Math.abs(v-mid)<.055?8:0;
 if(v>top||v<bottom)return 0;
 if((blink>.04&&v>top-.038)||(blink>.18&&v<bottom+.026))return 8;
 if(mat===8&&(uu+v*v>1.00))return 8;
 const x=(z-(.55+.105*gx))/.112,yy=(y-(1.18+.052*gy))/.159,r=x*x+yy*yy;
 if(r>1)return 6;
 if((x+.28)*(x+.28)+(yy-.48)*(yy-.48)<.095)return 9;
 if((x/.53)**2+(yy/.83)**2<1)return 8;
 return 7;
}

function startEngine({fullMesh,headMesh,voiceDemo}){
let mesh=fullMesh;
const $=x=>document.getElementById(x),cv=$('screen'),ctx=cv.getContext('2d'),W=320,H=240,im=ctx.createImageData(W,H),dep=new Float32Array(W*H),hit=new Int32Array(W*H),hitU=new Float32Array(W*H),hitV=new Float32Array(W*H);let pts=new Float32Array(mesh.vertices.length*5),rig=mesh.animation.jaw;let yaw=.76,pitch=.08,opening=23,mode='',start=0,auto=false,drag=false,lastX=0,lastY=0;let expression="idle",exprStart=performance.now(),blinkStart=-1e6;let head=mesh.animation.head;const rad=Math.PI/180;let body=mesh.animation.body;let bodyMode='idle',bodyStart=performance.now();
let gazeX=0,gazeY=0,lid=0,lastEyeTarget=[0,0,0];let smoothCache=null,renderMode='smooth',fps=0,renderMs=0,lastReport=0,frameCount=0,frameTotal=0,frameCost=0;
const bg=new Uint8ClampedArray(W*H*4);
for(let y=0;y<H;y++)for(let x=0;x<W;x++){const p=(y*W+x)*4,k=Math.max(0,1-Math.hypot((x-160)/175,(y-105)/140));bg[p]=22+12*k;bg[p+1]=18+12*k;bg[p+2]=41+22*k;bg[p+3]=255;}
$('renderMode').onchange=()=>{renderMode=$('renderMode').value==='flat'?'flat':'smooth';frameCount=frameTotal=frameCost=0;lastReport=0;};
function bodyPreset(s){bodyMode=s;bodyStart=performance.now();for(const [id,key] of [['bodyIdle','idle'],['celebrate','celebrate'],['wave','wave'],['bodyReset','neutral']])$(id).setAttribute('aria-pressed',s===key);if(s==='neutral')for(const id of ['armL','armR','tail','breath'])$(id).value=0;}
$('bodyIdle').onclick=()=>bodyPreset('idle');$('celebrate').onclick=()=>{setExpression('happy');bodyPreset('celebrate')};$('wave').onclick=()=>{setExpression('curious');bodyPreset('wave')};$('bodyReset').onclick=()=>{setMode('');bodyPreset('neutral')};for(const id of ['armL','armR','tail','breath'])$(id).oninput=()=>{setMode('');bodyPreset('manual')};
function smoothstep(x){x=Math.max(0,Math.min(1,x));return x*x*(3-2*x)}
function bodyAt(ms){let t=Math.max(0,(ms-bodyStart)/1000),l=+$('armL').value,r=+$('armR').value,tail=+$('tail').value,b=+$('breath').value/100,bob=0;if(bodyMode==='idle'){l=-24+3*Math.sin(t*1.6);r=-24+3*Math.sin(t*1.6+.7);tail=7*Math.sin(t*2.2);b=.5+.5*Math.sin(t*2.6)}if(bodyMode==='celebrate'){let p=(.5+.5*Math.sin(t*4.4));l=19+25*p;r=19+25*p;tail=15*Math.sin(t*5.4);b=.55+.35*Math.sin(t*4);bob=.065*Math.pow(Math.max(0,Math.sin(t*4.4)),2)}if(bodyMode==='wave'){l=-25;r=25+17*Math.sin(t*5);tail=9*Math.sin(t*3);b=.5+.5*Math.sin(t*2.6)}if(expression==='sleep'&&bodyMode==='idle'){l=r=-32;tail=0;b=.5+.5*Math.sin(t*1.7)}if(mode==='clip'){let c=Math.max(0,(ms-start)/1000)%5.08;let rise=smoothstep((c-3.08)/.42);let settle=smoothstep((c-4.7)/.38);l=r=-27+65*rise*(1-settle);tail=12*rise*Math.sin(c*7);b=.5+.4*Math.sin(c*3);bob=.035*rise*(1-settle)}return [l,r,tail,b,bob];}
function bodyVertex(i,x,y,z,p){let [lw,rw,tw,bw]=body.weights[i],side=lw?-1:1,w=(lw||rw)/255;const [l,r,t,b,bob]=p;if(w){const a=side*(side<0?l:r)*rad,c=Math.cos(a),s=Math.sin(a),px=side*.57,dx=x-px,dy=y-.03;x+=w*(dx*c-dy*s-dx);y+=w*(dx*s+dy*c-dy)}if(tw){let a=t*rad,c=Math.cos(a),s=Math.sin(a),dz=z+.53,dx=x,w=tw/255;x+=w*(dx*c+dz*s-dx);z+=w*(-dx*s+dz*c-dz)}let breath=b*bw/255;x*=1+.025*breath;z+=(z+.10)*.038*breath;return [x,y+bob,z]}

function setMode(m){if(m!=='voice'&&mode==='voice')stopVoice(false);mode=m;start=performance.now();$('clip').setAttribute('aria-pressed',m==='clip');$('talk').setAttribute('aria-pressed',m==='talk')}
function setOpen(a){opening=a;$('jaw').value=a;$('angle').textContent=a.toFixed(1)+'°'}
for(const [id,a] of [['rest',0],['base',23],['joy',33]])$(id).onclick=()=>{setMode('');setOpen(a)};
$('jaw').oninput=()=>{setMode('');setOpen(+$('jaw').value)};$('clip').onclick=()=>setMode(mode==='clip'?'':'clip');$('talk').onclick=()=>setMode(mode==='talk'?'':'talk');$('auto').onclick=()=>{auto=!auto;$('auto').setAttribute('aria-pressed',auto)};for(const [id,a] of [['front',0],['side',Math.PI/2],['three',.76]])$(id).onclick=()=>{auto=false;$('auto').setAttribute('aria-pressed',false);yaw=a;pitch=.08};let headOnly=false,tool='rotate',follow=true,pointer=null,activeId=null,pull=null,delta=[0,0,0],lastFrame=0,draggingSkin=false,pickStart=null;
const clamp=(x,l,h)=>Math.max(l,Math.min(h,x));
function clearTouch(){pull=null;delta=[0,0,0];drag=false;draggingSkin=false;pointer=null;activeId=null;pickStart=null;}
function setView(h){clearTouch();headOnly=h;mesh=h?headMesh:fullMesh;rig=mesh.animation.jaw;head=mesh.animation.head;body=mesh.animation.body;pts=new Float32Array(mesh.vertices.length*5);smoothCache=buildSmoothGroups(mesh);hit.fill(-1);$('headView').setAttribute('aria-pressed',h);$('fullView').setAttribute('aria-pressed',!h);$('touchStatus').textContent=h?'Cabeza flotante · toca el rostro':'Cuerpo completo · toca el rostro';}
$('headView').onclick=()=>setView(true);$('fullView').onclick=()=>setView(false);function setTool(t){clearTouch();tool=t;$('rotateTool').setAttribute('aria-pressed',t==='rotate');$('stretchTool').setAttribute('aria-pressed',t==='stretch');$('touchStatus').textContent=t==='stretch'?'Arrastra una zona azul/verde del rostro y suelta.':'Arrastra para girar.';} $('rotateTool').onclick=()=>setTool('rotate');$('stretchTool').onclick=()=>setTool('stretch');$('follow').onclick=()=>{follow=!follow;pointer=null;$('follow').setAttribute('aria-pressed',follow)};$('resetTouch').onclick=()=>clearTouch();
function local(e){const r=cv.getBoundingClientRect();return [clamp((e.clientX-r.left)*W/r.width,0,W-1),clamp((e.clientY-r.top)*H/r.height,0,H-1)]}
function pick(x,y){const p=Math.floor(y)*W+Math.floor(x),fi=hit[p];if(fi<0||mesh.faceMaterial[fi]!==0)return null;let ids=mesh.triangles[fi],u=hitU[p],v=hitV[p],w=1-u-v,center=[0,1,2].map(k=>mesh.vertices[ids[0]][k]*u+mesh.vertices[ids[1]][k]*v+mesh.vertices[ids[2]][k]*w);if(center[1]<.45||center[2]<-.35)return null;return center;}
function skinWeight(i,center){const p=mesh.vertices[i],d=Math.hypot(p[0]-center[0],p[1]-center[1],p[2]-center[2])/.48;return mesh.animation.touch.weights[i]/255*(1-smoothstep(d));}
function touchVertex(i,x,y,z){if(!pull)return [x,y,z];let w=skinWeight(i,pull);return [x+w*delta[0],y+w*delta[1],z+w*delta[2]];}
cv.onpointerdown=e=>{if(activeId!==null)return;activeId=e.pointerId;pointer=local(e);drag=true;auto=false;$('auto').setAttribute('aria-pressed',false);lastX=e.clientX;lastY=e.clientY;cv.setPointerCapture(e.pointerId);if(tool==='stretch'){pull=pick(...pointer);delta=[0,0,0];pickStart=pointer.slice();draggingSkin=!!pull;$('touchStatus').textContent=pull?'Estirando el rostro…':'Toca la piel del hocico o mejilla.';}};
cv.onpointermove=e=>{if(activeId!==null&&e.pointerId!==activeId)return;pointer=local(e);if(!drag)return;if(tool==='rotate'){yaw+=(e.clientX-lastX)*.012;pitch=clamp(pitch+(e.clientY-lastY)*.009,-.5,.5);lastX=e.clientX;lastY=e.clientY;}else if(draggingSkin){let dx=(pointer[0]-pickStart[0])/(headOnly?83:55),dy=-(pointer[1]-pickStart[1])/(headOnly?83:55),Y=dy*Math.cos(pitch),Z=-dy*Math.sin(pitch),X=dx;delta=[X*Math.cos(yaw)-Z*Math.sin(yaw),Y,X*Math.sin(yaw)+Z*Math.cos(yaw)];let len=Math.hypot(...delta);if(len>.20)delta=delta.map(a=>a*.20/len);}};
function release(e){if(activeId!==e.pointerId)return;drag=false;draggingSkin=false;activeId=null;pickStart=null;if(e.pointerType!=='mouse'||e.type==='pointercancel')pointer=null;$('touchStatus').textContent=tool==='stretch'?'Rostro elástico · vuelve suavemente a su forma.':'Modo giro.';}
cv.onpointerup=cv.onpointercancel=cv.onlostpointercapture=release;cv.onpointerleave=()=>{if(!drag)pointer=null};

function clipAt(t){const k=mesh.animation.clip.keys;t%=5.08;for(let i=1;i<k.length;i++)if(t<=k[i][0]){let p=(t-k[i-1][0])/(k[i][0]-k[i-1][0]);p=p*p*(3-2*p);return k[i-1][1]+p*(k[i][1]-k[i-1][1])}return 33}

function setExpression(s){expression=s;exprStart=performance.now();if(s==='happy'){setMode('');setOpen(30)}if(s==='sleep'){setMode('');setOpen(0)}if(s==='curious'||s==='idle'){setMode('');setOpen(3)}if(s==='neutral'){setMode('');bodyPreset('neutral');setOpen(23);for(const id of ['blink','gaze','gazeY','headPitch','headYaw','headRoll'])$(id).value=0;}for(const [id,key] of [['idle','idle'],['happy','happy'],['curious','curious'],['sleep','sleep'],['resetFace','neutral']])$(id).setAttribute('aria-pressed',key===s)}
for(const [id,key] of [['idle','idle'],['happy','happy'],['curious','curious'],['sleep','sleep'],['resetFace','neutral']])$(id).onclick=()=>setExpression(key);
$('blinkNow').onclick=()=>blinkStart=performance.now();for(const id of ['blink','gaze','gazeY','headPitch','headYaw','headRoll'])$(id).oninput=()=>{expression='manual';for(const b of ['idle','happy','curious','sleep','resetFace'])$(b).setAttribute('aria-pressed',false)};
function expressionAt(ms,dt){let t=(ms-exprStart)/1000,b=+$('blink').value/100,gx=+$('gaze').value/100,gy=+$('gazeY').value/100,hp=+$('headPitch').value,hy=+$('headYaw').value,hr=+$('headRoll').value;const pulse=autoBlink(t);if(expression==='idle'){b=pulse;gx=.5*Math.sin(t*.9);gy=.13*Math.sin(t*.6);hp=3*Math.sin(t*1.2);hy=5*Math.sin(t*.7);hr=3*Math.sin(t*.8)}if(expression==='happy'){b=Math.max(pulse,.18);gx=.25*Math.sin(t*2);gy=.25;hp=-5+4*Math.sin(t*2);hy=4*Math.sin(t*2);hr=7*Math.sin(t*2)}if(expression==='curious'){b=pulse;gx=.75;gy=.24;hp=3;hy=12;hr=10+1.5*Math.sin(t)}if(expression==='sleep'){b=1;gx=gy=0;hp=9+2*Math.sin(t);hy=0;hr=8}if(mode==='clip'){let c=((ms-start)/1000)%5.08;hp=-5*Math.sin(c*1.8);hy=7*Math.sin(c*1.6);hr=8*Math.sin(c*2);b=pulse}let blinkAge=(ms-blinkStart)/1000;if(blinkAge>=0&&blinkAge<.30)b=Math.max(b,naturalBlink(blinkAge));if(follow&&pointer){gx=clamp((pointer[0]-160)/90,-1,1);gy=clamp((106-pointer[1])/75,-1,1);if(expression==='sleep'){gx=gy=0}}lastEyeTarget=[gx,gy,b];gazeX=gazeApproach(gazeX,gx,dt);gazeY=gazeApproach(gazeY,gy,dt);lid=gazeApproach(lid,b,dt,b>lid?.025:.045);$('blinkValue').textContent=Math.round(lid*100)+'%';return [lid,gazeX,gazeY,hp*rad,hy*rad,hr*rad]}

function frame(ms){const began=performance.now(),interval=lastFrame?ms-lastFrame:0;const dt=lastFrame?Math.min(.1,Math.max(0,(ms-lastFrame)/1000)):0;lastFrame=ms;if(pull&&!draggingSkin){const decay=Math.pow(.5,dt/.085);delta=delta.map(x=>x*decay);if(Math.hypot(...delta)<.0001){pull=null;delta=[0,0,0]}}if(mode==='clip')setOpen(clipAt(Math.max(0,(ms-start)/1000)));if(mode==='talk'){let t=(ms-start)/1000;setOpen(3+21*Math.pow(Math.max(0,Math.sin(t*17)*.7+.3*Math.sin(t*8)),.85))}if(mode==='voice')setOpen(voiceOpening());if(auto)yaw+=dt*.96;let bp=bodyAt(ms);let [blink,gx,gy,hp,hy,hr]=expressionAt(ms,dt),hc=Math.cos(hp),hs=Math.sin(hp),yc=Math.cos(hy),ys=Math.sin(hy),rc=Math.cos(hr),rs=Math.sin(hr);let ca=Math.cos(yaw),sa=Math.sin(yaw),cp=Math.cos(pitch),sp=Math.sin(pitch),a=(23-opening)*Math.PI/180,c=Math.cos(a),s=Math.sin(a),pal=mesh.palettes[$('palette').value];for(let i=0;i<mesh.vertices.length;i++){let [x,y,z]=mesh.vertices[i],w=rig.vertexWeights[i]/255,dy=y-rig.pivot[1],dz=z-rig.pivot[2];y+=w*(dy*c+dz*s-dy);z+=w*(-dy*s+dz*c-dz);[x,y,z]=touchVertex(i,x,y,z);let hw=head.vertexWeights[i]/255,tx=x,ty=y-head.pivot[1],tz=z-head.pivot[2],ry=ty*hc-tz*hs,rz=ty*hs+tz*hc,rx=tx*yc+rz*ys;rz=-tx*ys+rz*yc;let xx=rx*rc-ry*rs,yy=rx*rs+ry*rc;x+=hw*(xx-x);y+=hw*(yy+head.pivot[1]-y);z+=hw*(rz+head.pivot[2]-z);if(!headOnly){[x,y,z]=bodyVertex(i,x,y,z,bp)}else{y-=.86;y+=.035*Math.sin(ms*.002)}let X=x*ca+z*sa,Z=-x*sa+z*ca,Y=y*cp-Z*sp;Z=y*sp+Z*cp;let d=1/(1-Z*.09),p=i*5;pts[p]=X;pts[p+1]=Y;pts[p+2]=Z;pts[p+3]=160+X*(headOnly?83:55)*d;pts[p+4]=(headOnly?119:122)-Y*(headOnly?83:55)*d;}
let data=im.data;dep.fill(-1e9);hit.fill(-1);data.set(bg);const smooth=renderMode==='smooth';if(smooth)updateSmoothLights(mesh,pts,smoothCache);
for(let fi=0;fi<mesh.triangles.length;fi++){let [i,j,k]=mesh.triangles[fi].map(x=>x*5),ux=pts[j]-pts[i],uy=pts[j+1]-pts[i+1],uz=pts[j+2]-pts[i+2],vx=pts[k]-pts[i],vy=pts[k+1]-pts[i+1],vz=pts[k+2]-pts[i+2],nx=uy*vz-uz*vy,ny=uz*vx-ux*vz,nz=ux*vy-uy*vx;if(nz<=0)continue;let len=Math.hypot(nx,ny,nz);if(len<1e-9)continue;let l=.58+.42*Math.max(0,(-.25*nx+.55*ny+.8*nz)/len),[r,g,b]=pal[mesh.faceMaterial[fi]],ax=pts[i+3],ay=pts[i+4],bx=pts[j+3],by=pts[j+4],cx=pts[k+3],cy=pts[k+4],den=(by-cy)*(ax-cx)+(cx-bx)*(ay-cy);if(Math.abs(den)<1e-8)continue;const c0=smooth?smoothCache.intensity[smoothCache.corners[fi*3]]:l,c1=smooth?smoothCache.intensity[smoothCache.corners[fi*3+1]]:l,c2=smooth?smoothCache.intensity[smoothCache.corners[fi*3+2]]:l;const dl1=c1-c0,dl2=c2-c0,eyeGX=gx*(Math.abs(sa)>.15?Math.sign(sa):Math.sign(mesh.vertices[i/5][0])||1);for(let yy=Math.max(0,Math.floor(Math.min(ay,by,cy)));yy<=Math.min(H-1,Math.ceil(Math.max(ay,by,cy)));yy++)for(let xx=Math.max(0,Math.floor(Math.min(ax,bx,cx)));xx<=Math.min(W-1,Math.ceil(Math.max(ax,bx,cx)));xx++){let u=((by-cy)*(xx+.5-cx)+(cx-bx)*(yy+.5-cy))/den,v=((cy-ay)*(xx+.5-cx)+(ax-cx)*(yy+.5-cy))/den,w=1-u-v;if(u<0||v<0||w<0)continue;let zz=u*pts[i+2]+v*pts[j+2]+w*pts[k+2],p=yy*W+xx;if(zz>dep[p]){dep[p]=zz;hit[p]=fi;hitU[p]=u;hitV[p]=v;let d=p*4,light=smooth?c0+v*dl1+w*dl2:l;if(mesh.faceMaterial[fi]>=6){let a0=mesh.vertices[i/5],a1=mesh.vertices[j/5],a2=mesh.vertices[k/5],ey=u*a0[1]+v*a1[1]+w*a2[1],ez=u*a0[2]+v*a1[2]+w*a2[2],ec=pal[eyeMaterialV211(mesh.faceMaterial[fi],ey,ez,blink,eyeGX,gy)];data[d]=ec[0]*light;data[d+1]=ec[1]*light;data[d+2]=ec[2]*light;}else{data[d]=r*light;data[d+1]=g*light;data[d+2]=b*light;}}}}ctx.putImageData(im,0,0);ctx.fillStyle='#e7dcff';ctx.font='9px monospace';ctx.fillText('TOTODILE / V2.11 '+(smooth?'SMOOTH':'LOW POLY'),8,12);ctx.fillText('BOCA '+opening.toFixed(1)+'° / '+(headOnly?'CABEZA':bodyMode.toUpperCase()),8,232);const cost=performance.now()-began;if(interval>0&&interval<1000){frameCount++;frameTotal+=interval;frameCost+=cost;}if(!lastReport)lastReport=ms;if(ms-lastReport>=500&&frameCount){fps=1000*frameCount/frameTotal;renderMs=frameCost/frameCount;$('perfStatus').textContent=fps.toFixed(1)+' FPS · '+renderMs.toFixed(1)+' ms render · '+mesh.triangles.length+' triángulos';lastReport=ms;frameCount=frameTotal=frameCost=0;}requestAnimationFrame(frame)}window.rigDiagnostics={eyes:()=>({gazeX,gazeY,lid,target:lastEyeTarget.slice()}),render:()=>({mode:renderMode,fps,renderMs,triangles:mesh.triangles.length,normalGroups:smoothCache.count,extraBytes:smoothCache.corners.byteLength+smoothCache.normals.byteLength+smoothCache.intensity.byteLength+smoothCache.faces.byteLength}),voice:()=>({mode,opening,currentTime:voiceAudio.currentTime,paused:voiceAudio.paused,frames:voiceCurve.length,peak:voicePeak}),get mesh(){return mesh},bodyVertex,bodyAt,pick,skinWeight,pose:()=>({mode,bodyMode,opening,headOnly,tool,follow,pull,delta:delta.slice(),gaze:follow&&pointer?[clamp((pointer[0]-160)/90,-1,1),clamp((106-pointer[1])/75,-1,1)]:null}),points:()=>Array.from(pts)};
// PCM RMS envelope, 20 ms hops; shared design with totodile_voice.h.
const voiceAudio=$('voiceAudio'); let voiceCurve=[],voicePeak=0,voiceURL=null,voiceGeneration=0,voiceContext=null;

const voiceHop=.020,voiceFloor=.012,voiceCeiling=.18;
function envelopeStep(prev,rms,dt=voiceHop){const x=Math.max(0,Math.min(1,(rms-voiceFloor)/(voiceCeiling-voiceFloor))),target=33*Math.pow(x,.65),tau=target>prev?.035:.085;return prev+(target-prev)*(1-Math.exp(-dt/tau));}
function buildEnvelope(buf){const n=Math.max(1,Math.round(buf.sampleRate*voiceHop)),channels=Array.from({length:buf.numberOfChannels},(_,i)=>buf.getChannelData(i)),curve=[];let a=0;for(let i=0;i<buf.length;i+=n){let sum=0,count=0,end=Math.min(i+n,buf.length);for(const ch of channels)for(let j=i;j<end;j++){sum+=ch[j]*ch[j];count++;}a=envelopeStep(a,Math.sqrt(sum/Math.max(1,count)),(end-i)/buf.sampleRate);curve.push(a)}return curve;}
function voiceOpening(){let a=0;if(!voiceAudio.paused&&!voiceAudio.ended&&voiceCurve.length){const x=voiceAudio.currentTime/voiceHop-.5,i=Math.floor(x),f=x-i;const at=k=>k<0||k>=voiceCurve.length?0:voiceCurve[k];a=at(i)*(1-f)+at(i+1)*f;}a=Math.max(0,Math.min(33,a));$('voiceMeter').value=a;$('voiceAngle').textContent=a.toFixed(1)+'°';return a;}
function stopVoice(reset=true){voiceGeneration++;voiceAudio.pause();if(reset&&Number.isFinite(voiceAudio.duration))voiceAudio.currentTime=0;$('voiceMeter').value=0;$('voiceAngle').textContent='0.0°';if(mode==='voice'){mode='';setOpen(0)}$('voiceStatus').textContent='Voz detenida.';}
async function loadVoice(blob,name,play){const ticket=++voiceGeneration;voiceAudio.pause();voiceCurve=[];voicePeak=0;if(mode==='voice'){mode='';setOpen(0)}$('voiceStatus').textContent='Analizando '+name+'…';try{const AC=window.AudioContext||window.webkitAudioContext;if(!AC)throw Error('AudioContext no disponible');voiceContext??=new AC();const buf=await voiceContext.decodeAudioData(await blob.arrayBuffer());if(ticket!==voiceGeneration)return;if(buf.duration>300)throw Error('El audio supera cinco minutos');if(!buf.length)throw Error('Audio vacío');voiceCurve=buildEnvelope(buf);voicePeak=voiceCurve.reduce((m,v)=>Math.max(m,v),0);if(voiceURL)URL.revokeObjectURL(voiceURL);voiceURL=URL.createObjectURL(blob);voiceAudio.src=voiceURL;$('voiceStatus').textContent=name+' · '+buf.duration.toFixed(1)+' s · listo';if(play){try{await voiceAudio.play()}catch(e){$('voiceStatus').textContent='Pulsa reproducir en el control de audio.';}}}catch(e){if(ticket===voiceGeneration){voiceCurve=[];voiceAudio.removeAttribute('src');voiceAudio.load();$('voiceStatus').textContent='No se pudo cargar: '+e.message;}}}
$('demoVoice').onclick=async()=>{try{const generation=voiceGeneration,source=voiceDemo;const blob=await(await fetch(source)).blob();if(generation!==voiceGeneration||source!==voiceDemo)return;await loadVoice(blob,'Voz demo de Totodile',true);}catch(e){$('voiceStatus').textContent=e.message;}};
$('voiceFile').onchange=()=>{const file=$('voiceFile').files[0];if(!file)return;if(file.size>25*1024*1024){$('voiceStatus').textContent='Límite de archivo: 25 MB.';return}loadVoice(file,file.name,false);};
$('stopVoice').onclick=()=>stopVoice();
voiceAudio.addEventListener('play',()=>{if(!voiceCurve.length){voiceAudio.pause();return}if(mode!=='voice'){setExpression('idle');setMode('voice');}$('voiceStatus').textContent='Hablando · audio real';});
voiceAudio.addEventListener('pause',()=>{if(mode==='voice'){setOpen(0);$('voiceMeter').value=0;$('voiceAngle').textContent='0.0°';$('voiceStatus').textContent=voiceAudio.ended?'Audio finalizado.':'Audio en pausa.';}});
voiceAudio.addEventListener('ended',()=>{if(mode==='voice'){setMode('');setOpen(0)}$('voiceStatus').textContent='Audio finalizado.';});
voiceAudio.addEventListener('error',()=>{$('voiceStatus').textContent='Error de reproducción del audio.';if(mode==='voice'){setMode('');setOpen(0)}});

setView(true);setTool("stretch");requestAnimationFrame(frame);
return function replaceModel(assets){
 stopVoice();voiceCurve=[];voicePeak=0;voiceAudio.removeAttribute('src');voiceAudio.load();
 if(voiceURL){URL.revokeObjectURL(voiceURL);voiceURL=null;}
 fullMesh=assets.fullMesh;headMesh=assets.headMesh;voiceDemo=assets.voiceDemo;
 $('voiceFile').value='';$('palette').value='normal';auto=false;$('auto').setAttribute('aria-pressed',false);
 yaw=.76;pitch=.08;blinkStart=-1e6;gazeX=gazeY=lid=0;lastEyeTarget=[0,0,0];setExpression('neutral');bodyPreset('idle');
 setView(true);setTool('stretch');setOpen(23);
 $('voiceStatus').textContent='Modelo listo. Pulsa Hablar con voz demo.';
};
}
const status=document.getElementById('loadStatus'),fileInput=document.getElementById('localFile');
const defaultButton=document.getElementById('restoreDefault');
let changeTicket=0,replaceModel=null,defaultAssets=null;
function activate(assets,label){
 if(replaceModel)replaceModel(assets);
 else {replaceModel=startEngine(assets);document.getElementById('engineUI').hidden=false;}
 status.textContent=label;
}
async function loadDefault(){
 const ticket=++changeTicket;
 status.textContent='Cargando Totodile V2.11…';
 defaultButton.disabled=true;
 try{
  if(!defaultAssets){
   const res=await fetch('./totodile-default.json');
   if(!res.ok)throw Error('HTTP '+res.status);
   defaultAssets=validateV28Assets(await res.json());
  }
  if(ticket!==changeTicket)return;
  activate(defaultAssets,'Totodile V2.11 predeterminado cargado. Puedes elegir una alternativa.');
  fileInput.value='';
 }catch(err){if(ticket===changeTicket)status.textContent='No se pudo cargar el modelo predeterminado: '+err.message+'. Puedes elegir un archivo local.';}
 finally{if(ticket===changeTicket)defaultButton.disabled=false;}
}
fileInput.addEventListener('change',async e=>{
 const file=e.target.files[0];if(!file)return;
 const ticket=++changeTicket;defaultButton.disabled=false;
 status.textContent='Validando '+file.name+'…';
 try{
  if(file.size>2000000)throw Error('Archivo supera 2 MB');
  const contents=await file.text();
  const assets=/\.json$/i.test(file.name)?validateV28Assets(JSON.parse(contents)):readV28Assets(contents);
  if(ticket!==changeTicket)return;
  activate(assets,'Alternativa local cargada: '+file.name+'. Puedes cambiarla o restaurar Totodile.');
 }catch(err){if(ticket===changeTicket)status.textContent='No se pudo abrir: '+err.message+'. Se conserva el modelo anterior.';}
 finally{if(ticket===changeTicket)fileInput.value='';}
});
defaultButton.addEventListener('click',loadDefault);
loadDefault();
