/* ===== per frame values ===== */
const FR={pos:0,dt:0.016,inDb:-90,outDb:-90,gr:0};
function frameValues(pos,dt){
 FR.pos=pos; FR.dt=dt; const N=SRC.length; let mi=0,mo=0,mg=0;
 const bypass=P.byp, mgain=P.match&&ST?dB2l(ST.rmsOut-ST.rmsIn):1;
 for(let k=0;k<1024;k++){
  const i=(((Math.floor(pos)-k)%N)+N)%N; const a=Math.abs(SRC[i]); if(a>mi)mi=a;
  const o=bypass?a*mgain:Math.abs(OUT[i]); if(o>mo)mo=o;
  const p=Math.abs(PRE[i]), s=Math.abs(SHP[i]); if(p>D.c&&s>1e-5){const r=p/s; if(r>mg)mg=r;}
 }
 FR.inDb=l2dB(mi); FR.outDb=l2dB(mo); FR.gr=mg>1?l2dB(mg):0;
}
function fit(cv){
 const r=cv.getBoundingClientRect(); if(r.width<2||r.height<2||!cv.clientWidth) return null;
 const dpr=window.devicePixelRatio||1, w=Math.round(r.width*dpr), h=Math.round(r.height*dpr);
 if(cv.width!==w||cv.height!==h){cv.width=w;cv.height=h;}
 const g=cv.getContext('2d'); const s=w/cv.clientWidth; g.setTransform(s,0,0,s,0,0); return g;
}
function cvw(){const w=mk('div','cvw'); const c=mk('canvas'); w.appendChild(c); return [w,c];}
const MONO="10px 'JetBrains Mono',monospace";

/* ===== scope: what gets clipped ===== */
function scopeDisplay(win,opts){
 const [w,cv]=cvw(); const st={ms:opts.ms||3200,ym:null,sync:false,beats:8};
 const draw=()=>{
  const g=fit(cv); if(!g) return; const W=cv.clientWidth,H=cv.clientHeight,T=win.T,N=SRC.length;
  g.fillStyle=T.dsp; g.fillRect(0,0,W,H);
  const pl=32,pr=W-6,cw=pr-pl,span=st.sync?Math.round(st.beats*60/BPM*FS):Math.round(st.ms/1000*FS), s0=Math.floor(FR.pos-span*0.3);
  const pM=new Float32Array(cw),pm=new Float32Array(cw),sM=new Float32Array(cw),sm=new Float32Array(cw); let pk=0;
  for(let i=0;i<cw;i++){
   const a=s0+Math.floor(i*span/cw), b=Math.max(a+1,s0+Math.floor((i+1)*span/cw));
   let p1=-9,p0=9,s1=-9,s0v=9;
   for(let j=a;j<b;j++){const idx=((j%N)+N)%N,pv=PRE[idx],sv=SHP[idx]; if(pv>p1)p1=pv; if(pv<p0)p0=pv; if(sv>s1)s1=sv; if(sv<s0v)s0v=sv;}
   pM[i]=p1;pm[i]=p0;sM[i]=s1;sm[i]=s0v; const m=Math.max(p1,-p0); if(m>pk)pk=m;
  }
  {const tg=Math.max(1.05,pk*1.07); st.ym=st.ym==null?tg:st.ym+(tg-st.ym)*0.06;} const ym=st.ym, hh=H/2-6, Y=v=>H/2-v/ym*hh;
  g.font=MONO; g.textBaseline='middle';
  let lastLy=-99;
  for(const db of [12,6,3,0,-3,-6,-12,-18]){
   const a=dB2l(db); if(a>ym*0.98) continue; const showLbl=Math.abs(Y(a)-lastLy)>=18; if(showLbl) lastLy=Y(a);
   g.strokeStyle=db===0?'#ffffff55':'#ffffff18'; g.lineWidth=1; g.beginPath(); g.moveTo(pl,Y(a)+.5);g.lineTo(pr,Y(a)+.5);g.moveTo(pl,Y(-a)+.5);g.lineTo(pr,Y(-a)+.5);g.stroke();
   g.fillStyle=T.cap; g.textAlign='right'; g.fillText((db>0?'+':'')+db,pl-4,Y(a));
  }
  g.strokeStyle='#ffffff33'; g.beginPath(); g.moveTo(pl,H/2+.5); g.lineTo(pr,H/2+.5); g.stroke();
  // pre outline
  g.strokeStyle=T.pre; g.lineWidth=1.2; g.globalAlpha=.85; g.beginPath(); for(let i=0;i<cw;i++){const y=Y(pM[i]); i?g.lineTo(pl+i,y):g.moveTo(pl,y);} g.stroke(); g.beginPath(); for(let i=0;i<cw;i++){const y=Y(pm[i]); i?g.lineTo(pl+i,y):g.moveTo(pl,y);} g.stroke(); g.globalAlpha=1;
  // clipped parts
  g.fillStyle=T.clip; g.shadowColor=T.clip; g.shadowBlur=6;
  for(let i=0;i<cw;i++){
   if(pM[i]>sM[i]+1e-4) g.fillRect(pl+i,Y(pM[i]),1.2,Y(sM[i])-Y(pM[i]));
   if(pm[i]<sm[i]-1e-4) g.fillRect(pl+i,Y(sm[i]),1.2,Y(pm[i])-Y(sm[i]));
  }
  g.shadowBlur=0;
  // output
  g.fillStyle=T.out; g.globalAlpha=.9; for(let i=0;i<cw;i++){ const a=Y(sM[i]),b=Y(sm[i]); g.fillRect(pl+i,a,1,Math.max(1,b-a)); } g.globalAlpha=1;
  // ceiling
  const c=D.c; g.setLineDash([5,4]); g.strokeStyle=T.clip; g.lineWidth=1.4; g.beginPath(); g.moveTo(pl,Y(c));g.lineTo(pr,Y(c));g.moveTo(pl,Y(-c));g.lineTo(pr,Y(-c));g.stroke(); g.setLineDash([]);
  {const tx='Ceiling '+P.ceil.toFixed(1)+' dB', tw=g.measureText(tx).width+8, ty=Math.max(10,Y(c)-8); g.fillStyle=T.dsp; g.globalAlpha=.85; g.fillRect(pr-tw-2,ty-7,tw,14); g.globalAlpha=1; g.fillStyle=T.clip; g.textAlign='right'; g.fillText(tx,pr-6,ty);}
  // now
  const nx=pl+cw*0.3; g.strokeStyle=T.acc; g.lineWidth=1.2; g.beginPath(); g.moveTo(nx,0);g.lineTo(nx,H);g.stroke(); g.fillStyle=T.acc; g.textAlign='left'; g.fillText('now',nx+3,H-8);
  if(st.sync){
   const bs=60/BPM*FS; let b=Math.ceil(s0/bs); g.textAlign='left';
   for(;b*bs<s0+span;b++){const x=pl+(b*bs-s0)/span*cw, bar=((b%4)+4)%4===0; g.strokeStyle=bar?'#ffffff55':'#ffffff22'; g.lineWidth=1; g.beginPath(); g.moveTo(x+.5,0);g.lineTo(x+.5,H-14);g.stroke(); if(bar&&cw/(st.beats/4)>60&&Math.abs(x-(pl+cw*0.3))>44){g.fillStyle=T.cap;g.fillText('bar '+((Math.floor(b/4)%2+2)%2+1),x+3,H-8);}}
  } else {
   g.fillStyle=T.cap; g.textAlign='center'; for(const f of [0.1,0.5,0.7,0.9]){ const tm=(f-0.3)*st.ms; g.fillText((Math.abs(tm)>=1000?(tm/1000).toFixed(1)+' s':tm.toFixed(0)+' ms'),pl+cw*f,H-8); }
  }
  st.hit={pl,pr,Y,ym};
 };
 // drag the ceiling line
 let drag=false;
 const ceilFromEvent=e=>{ if(!st.hit)return; const r=cv.getBoundingClientRect(), y=(e.clientY-r.top)*(cv.clientHeight/r.height), H=cv.clientHeight; const v=Math.abs((H/2-y)/(H/2-6)*st.hit.ym); setP('ceil',l2dB(Math.max(v,1e-4))); };
 cv.addEventListener('pointerdown',e=>{drag=true;cv.setPointerCapture(e.pointerId);ceilFromEvent(e);});
 cv.addEventListener('pointermove',e=>{if(drag)ceilFromEvent(e);});
 cv.addEventListener('pointerup',()=>drag=false); cv.style.cursor='ns-resize';
 w.setAttribute('data-tip','Drag up or down to move the ceiling. Pink is the part the clipper cuts off. The outline is the signal before clipping.');
 const zs=mk('div','zs'); const SL=[32,16,8,4,1], SLN={32:'8 bars',16:'4 bars',8:'2 bars',4:'1 bar',1:'1 beat'};
 const sb=mk('button','b','Sync'); sb.type='button'; sb.setAttribute('data-tip','Sync ties the window length to the host tempo (beats and bars) and draws the beat grid. Off shows a window in time.'); zs.appendChild(sb);
 if(!opts.narrow) zs.appendChild(mk('span','kl zl','Slow'));
 const sl=document.createElement('input'); sl.type='range'; sl.className='zsl'; sl.min=0; sl.max=100; sl.step=1; sl.setAttribute('aria-label','Scope speed, slow to fast'); sl.setAttribute('data-tip','Scope speed. Left is slow (a long window), right is fast (a short window).'); zs.appendChild(sl);
 if(!opts.narrow) zs.appendChild(mk('span','kl zl','Fast'));
 const rd=mk('span','zv'); zs.appendChild(rd);
 const MS0=12800, MS1=200, msOf=v=>MS0*Math.pow(MS1/MS0,v/100), vOf=ms=>100*Math.log(ms/MS0)/Math.log(MS1/MS0);
 const fmt=ms=>ms>=1000?(ms/1000).toFixed(ms>=10000?0:1).replace(/\.0$/,'')+' s':Math.round(ms)+' ms';
 const refresh=()=>{ if(st.sync){sl.max=SL.length-1; sl.value=SL.indexOf(st.beats); rd.textContent=SLN[st.beats];} else {sl.max=100; sl.value=Math.round(vOf(st.ms)); rd.textContent=fmt(st.ms);} sb.classList.toggle('on',st.sync); };
 sl.oninput=()=>{ if(st.sync) st.beats=SL[+sl.value]; else { let m=msOf(+sl.value); m=m>3000?Math.round(m/100)*100:Math.round(m/10)*10; st.ms=m; } refresh(); };
 sb.onclick=()=>{ st.sync=!st.sync; if(st.sync&&SL.indexOf(st.beats)<0) st.beats=8; refresh(); }; refresh();
 return {el:w,zs,draw};
}

/* ===== spectrum of what was cut ===== */
function specVal(arr,f0,f1){
 const df=FS/FN, b0=f0/df, b1=f1/df;
 if(b1-b0<1){const c=(b0+b1)/2,i=Math.floor(c),fr=c-i,a=arr[Math.min(i,FH)],b=arr[Math.min(i+1,FH)];return a+(b-a)*fr;}
 let s=0,n=0; for(let i=Math.floor(b0);i<=Math.min(FH,Math.ceil(b1));i++){s+=Math.pow(10,arr[i]/10);n++;} return 10*Math.log10(s/Math.max(1,n)+1e-12);
}
function spectrumDisplay(win){
 const [w,cv]=cvw();
 w.setAttribute('data-tip','Pink shows which frequencies the clipper cut off. The outline is the output. A big pink area in the lows means a kick is being flattened.');
 const draw=()=>{
  const g=fit(cv); if(!g) return; const W=cv.clientWidth,H=cv.clientHeight,T=win.T;
  g.fillStyle=T.dsp; g.fillRect(0,0,W,H);
  const pl=30,pr=W-6,pt=6,pb=H-16,cw=pr-pl, lo=-96, hi=0, Y=d=>pb-(clamp(d,lo,hi)-lo)/(hi-lo)*(pb-pt), fx=f=>pl+Math.log(f/20)/Math.log(1000)*cw;
  g.font=MONO; g.textBaseline='middle';
  for(const d of [0,-24,-48,-72,-96]){g.strokeStyle='#ffffff18';g.beginPath();g.moveTo(pl,Y(d)+.5);g.lineTo(pr,Y(d)+.5);g.stroke();g.fillStyle=T.cap;g.textAlign='right';g.fillText(d,pl-4,Y(d));}
  g.textAlign='center'; for(const f of [50,100,200,500,1000,2000,5000,10000,20000]){const x=fx(f);g.strokeStyle='#ffffff18';g.beginPath();g.moveTo(x+.5,pt);g.lineTo(x+.5,pb);g.stroke();g.fillStyle=T.cap;g.fillText(f>=1000?(f/1000)+'k':f,x,H-7);}
  const path=(arr,col,fa)=>{
   g.beginPath(); for(let i=0;i<=cw;i++){const f0=20*Math.pow(1000,i/cw), f1=20*Math.pow(1000,(i+1)/cw); const y=Y(specVal(arr,f0,Math.max(f1,f0*1.001))); i?g.lineTo(pl+i,y):g.moveTo(pl,y);}
   g.strokeStyle=col;g.lineWidth=1.4;g.stroke(); g.lineTo(pr,pb);g.lineTo(pl,pb);g.closePath();g.globalAlpha=fa;g.fillStyle=col;g.fill();g.globalAlpha=1;
  };
  path(SPECO,T.out,.18); path(SPECR,T.rem,.42);
  g.textAlign='left'; g.fillStyle=T.out; g.fillText('Output',pl+6,pt+7); g.fillStyle=T.rem; g.fillText('Cut off',pl+60,pt+7);
 };
 return {el:w,draw};
}

/* ===== transfer curve with handles ===== */
function curveDisplay(win){
 const [w,cv]=cvw(); const LO=-36,HI=6; let drag=0,box=null;
 w.setAttribute('data-tip','Input level across, output level up. The pink area is what the clipper takes away. Drag the pink handle for Ceiling and the other handle for In and Knee.');
 const geom=()=>{const W=cv.clientWidth,H=cv.clientHeight,pl=34,pr=W-12,pt=10,pb=H-22; box={pl,pr,pt,pb,W,H,X:d=>pl+(d-LO)/(HI-LO)*(pr-pl),Y:d=>pb-(d-LO)/(HI-LO)*(pb-pt)}; return box;};
 const handles=()=>{
  const b=box||geom(), c=D.c, Tn=(P.shape===1)?D.T:c, Tdb=l2dB(Tn);
  return {h1:{x:b.X(HI),y:b.Y(P.ceil)},h2:{x:b.X(Tdb-P.inDb),y:b.Y(Tdb)}};
 };
 const draw=()=>{
  const g=fit(cv); if(!g) return; const T=win.T,b=geom(),{pl,pr,pt,pb,W,H,X,Y}=b;
  g.fillStyle=T.dsp; g.fillRect(0,0,W,H); g.font=MONO; g.textBaseline='middle';
  for(let d=LO;d<=HI;d+=6){g.strokeStyle='#ffffff18';g.beginPath();g.moveTo(X(d)+.5,pt);g.lineTo(X(d)+.5,pb);g.moveTo(pl,Y(d)+.5);g.lineTo(pr,Y(d)+.5);g.stroke();
   g.fillStyle=T.cap;g.textAlign='right';g.fillText(d,pl-4,Y(d));g.textAlign='center';g.fillText(d,X(d),H-12);}
  g.fillStyle=T.cap; g.textAlign='right'; g.fillText('in dB',pr,H-3); g.save(); g.translate(8,pt+24); g.rotate(-Math.PI/2); g.textAlign='right'; g.fillText('out dB',0,0); g.restore();
  g.setLineDash([4,4]);g.strokeStyle='#ffffff55';g.beginPath();g.moveTo(X(LO),Y(LO));g.lineTo(X(HI),Y(HI));g.stroke();g.setLineDash([]);
  const pts=[]; for(let d=LO;d<=HI+.01;d+=0.25){const x=dB2l(d),y=clipSample(x*D.g,D.c,D.T,D.w,D.sh); pts.push([d,l2dB(y)]);}
  g.beginPath(); pts.forEach(([x,y],i)=>i?g.lineTo(X(x),Y(Math.max(y,LO))):g.moveTo(X(x),Y(Math.max(y,LO))));
  for(let i=pts.length-1;i>=0;i--) g.lineTo(X(pts[i][0]),Y(pts[i][0]));
  g.closePath(); g.fillStyle=T.clip; g.globalAlpha=.28; g.fill(); g.globalAlpha=1;
  g.beginPath(); pts.forEach(([x,y],i)=>i?g.lineTo(X(x),Y(Math.max(y,LO))):g.moveTo(X(x),Y(Math.max(y,LO)))); g.strokeStyle=T.out; g.lineWidth=2.6; g.stroke();
  g.setLineDash([5,4]);g.strokeStyle=T.clip;g.lineWidth=1.4;g.beginPath();g.moveTo(pl,Y(P.ceil));g.lineTo(pr,Y(P.ceil));g.stroke();g.setLineDash([]);
  // live point
  let m=0; const N=SRC.length; for(let k=0;k<1024;k++){const a=Math.abs(SRC[(((Math.floor(FR.pos)-k)%N)+N)%N]); if(a>m)m=a;}
  const lx=l2dB(m), ly=l2dB(clipSample(m*D.g,D.c,D.T,D.w,D.sh));
  if(lx>LO){g.strokeStyle=T.acc;g.lineWidth=1;g.setLineDash([2,3]);g.beginPath();g.moveTo(X(lx),pb);g.lineTo(X(lx),Y(Math.max(ly,LO)));g.lineTo(pl,Y(Math.max(ly,LO)));g.stroke();g.setLineDash([]);g.fillStyle=T.acc;g.beginPath();g.arc(X(lx),Y(Math.max(ly,LO)),5,0,7);g.fill();}
  const h=handles(); for(const k of ['h1','h2']){const q=h[k];g.fillStyle=k==='h1'?T.clip:T.val;g.strokeStyle='#000';g.lineWidth=1.5;g.beginPath();g.arc(q.x,q.y,6.5,0,7);g.fill();g.stroke();}
 };
 const pos=e=>{const r=cv.getBoundingClientRect(),k=cv.clientWidth/r.width;return [(e.clientX-r.left)*k,(e.clientY-r.top)*k];};
 const dbFrom=(x,y)=>{const b=box;return [LO+(x-b.pl)/(b.pr-b.pl)*(HI-LO), LO+(b.pb-y)/(b.pb-b.pt)*(HI-LO)];};
 cv.addEventListener('pointerdown',e=>{
  if(!box)return; const [x,y]=pos(e),h=handles(); const d1=Math.hypot(x-h.h1.x,y-h.h1.y), d2=Math.hypot(x-h.h2.x,y-h.h2.y);
  if(Math.min(d1,d2)<16){drag=d1<=d2?1:2;cv.setPointerCapture(e.pointerId);} else {drag=1;cv.setPointerCapture(e.pointerId);const [,yd]=dbFrom(x,y);setP('ceil',yd);}
 });
 cv.addEventListener('pointermove',e=>{
  if(!box)return; const [x,y]=pos(e);
  if(!drag){const h=handles();cv.style.cursor=Math.min(Math.hypot(x-h.h1.x,y-h.h1.y),Math.hypot(x-h.h2.x,y-h.h2.y))<16?'grab':'default';return;}
  const [xd,yd]=dbFrom(x,y);
  if(drag===1) setP('ceil',yd);
  else{
   if(P.shape===1){const c=dB2l(P.ceil),Tn=Math.min(c,dB2l(clamp(yd,LO,HI)));setP('knee',(1-Tn/c)*100);}
   const c=dB2l(P.ceil),Tn=P.shape===1?c*(1-P.knee/100):c; setP('inDb',l2dB(Tn)-xd);
  }
 });
 cv.addEventListener('pointerup',()=>drag=0); cv.addEventListener('pointercancel',()=>drag=0);
 return {el:w,draw};
}

/* ===== overview of the whole loop plus cut depth strip ===== */
function overviewDisplay(win){
 const [w,cv]=cvw(); const st={ver:-1,cache:null,key:''};
 w.setAttribute('data-tip','The whole loop at a glance. Pink marks where peaks are cut off. The strip underneath shows how deep each cut is. The yellow line is the playhead.');
 const draw=()=>{
  const g=fit(cv); if(!g) return; const W=cv.clientWidth,H=cv.clientHeight,T=win.T,N=SRC.length,dpw=cv.width,dph=cv.height;
  const key=win.look+'|'+dpw+'|'+dph+'|'+SRC.length;
  if(st.ver!==OVV||st.key!==key){
   if(!st.cache) st.cache=document.createElement('canvas'); st.cache.width=dpw; st.cache.height=dph; const c=st.cache.getContext('2d'); c.setTransform(dpw/W,0,0,dph/H,0,0);
   const sh=16, ph=H-sh-28, cw=W-8, x0=4;
   c.fillStyle=T.dsp; c.fillRect(0,0,W,H); c.font=MONO; c.textBaseline='middle';
   let pk=1.05; for(let i=0;i<N;i+=7){const a=Math.abs(PRE[i]); if(a>pk)pk=a;} pk*=1.05; const Y=v=>ph/2+4-v/pk*(ph/2-4);
   for(const db of [6,0,-6,-12]){const a=dB2l(db); if(a>pk) continue; c.strokeStyle=db===0?'#ffffff44':'#ffffff18';c.beginPath();c.moveTo(x0,Y(a)+.5);c.lineTo(x0+cw,Y(a)+.5);c.moveTo(x0,Y(-a)+.5);c.lineTo(x0+cw,Y(-a)+.5);c.stroke();}
   for(let b=0;b<=8;b++){const x=x0+b/8*cw;c.strokeStyle='#ffffff15';c.beginPath();c.moveTo(x+.5,2);c.lineTo(x+.5,ph+6);c.stroke();c.fillStyle=T.cap;c.textAlign='center';c.fillText((b*0.4).toFixed(1)+' s',Math.min(Math.max(x,16),W-16),H-6);}
   const gr=new Float32Array(cw), pM=new Float32Array(cw),pm=new Float32Array(cw),sM=new Float32Array(cw),sm=new Float32Array(cw);
   for(let i=0;i<cw;i++){const a=Math.floor(i*N/cw),b=Math.max(a+1,Math.floor((i+1)*N/cw)); let p1=-9,p0=9,s1=-9,s0=9,g1=0;
    for(let j=a;j<b;j++){const pv=PRE[j],sv=SHP[j]; if(pv>p1)p1=pv;if(pv<p0)p0=pv;if(sv>s1)s1=sv;if(sv<s0)s0=sv; const ap=Math.abs(pv),as=Math.abs(sv); if(ap>D.c&&as>1e-5){const r=ap/as; if(r>g1)g1=r;}}
    pM[i]=p1;pm[i]=p0;sM[i]=s1;sm[i]=s0;gr[i]=g1>1?l2dB(g1):0;}
   c.strokeStyle=T.pre;c.globalAlpha=.8;c.lineWidth=1;c.beginPath();for(let i=0;i<cw;i++){i?c.lineTo(x0+i,Y(pM[i])):c.moveTo(x0,Y(pM[i]));}c.stroke();c.beginPath();for(let i=0;i<cw;i++){i?c.lineTo(x0+i,Y(pm[i])):c.moveTo(x0,Y(pm[i]));}c.stroke();c.globalAlpha=1;
   c.fillStyle=T.clip;c.shadowColor=T.clip;c.shadowBlur=5;
   for(let i=0;i<cw;i++){ if(pM[i]>sM[i]+1e-4)c.fillRect(x0+i,Y(pM[i]),1.2,Y(sM[i])-Y(pM[i])); if(pm[i]<sm[i]-1e-4)c.fillRect(x0+i,Y(sm[i]),1.2,Y(pm[i])-Y(sm[i])); }
   c.shadowBlur=0; c.fillStyle=T.out;c.globalAlpha=.9;for(let i=0;i<cw;i++){const a=Y(sM[i]),b=Y(sm[i]);c.fillRect(x0+i,a,1,Math.max(1,b-a));}c.globalAlpha=1;
   c.setLineDash([5,4]);c.strokeStyle=T.clip;c.lineWidth=1.2;c.beginPath();c.moveTo(x0,Y(D.c));c.lineTo(x0+cw,Y(D.c));c.moveTo(x0,Y(-D.c));c.lineTo(x0+cw,Y(-D.c));c.stroke();c.setLineDash([]);
   // heat strip
   const sy=ph+8; c.fillStyle='#000';c.fillRect(x0,sy,cw,sh);
   for(let i=0;i<cw;i++){const t=Math.min(1,gr[i]/9); if(t>0){c.fillStyle=`rgba(255,19,131,${(0.2+0.8*t).toFixed(2)})`;c.fillRect(x0+i,sy,1,sh);}}
   c.fillStyle=T.cap;c.textAlign='left';c.fillText('cut depth, bright = up to 9 dB',x0+4,sy+sh/2);
   st.ver=OVV; st.key=key; st.W=W; st.cw=cw; st.x0=x0;
  }
  g.drawImage(st.cache,0,0,W,H);
  const x=st.x0+FR.pos/SRC.length*st.cw; g.strokeStyle=T.acc;g.lineWidth=1.6;g.beginPath();g.moveTo(x,0);g.lineTo(x,H-12);g.stroke();
 };
 return {el:w,draw};
}

/* ===== meters ===== */
const BLU='#6CC9F5',PUR='#A43DFF',PNK='#FF1383';
function metersDisplay(win){
 const [w,cv]=cvw(); const m={disp:[-90,-90,0],hold:[-90,-90,0],ht:[0,0,0],latch:[0,0]};
 w.setAttribute('data-tip','Input, output and gain reduction. Blue is safe, purple is a warning, pink is 0 dB or above. Click to clear the clip lights and peak holds.');
 cv.addEventListener('pointerdown',()=>{m.latch=[0,0];m.hold=[-90,-90,0];});
 const draw=()=>{
  const g=fit(cv); if(!g) return; const W=cv.clientWidth,H=cv.clientHeight,T=win.T;
  g.fillStyle=T.dsp; g.fillRect(0,0,W,H); g.font=MONO; g.textBaseline='middle';
  const lo=-48,hi=3,top=26,bot=H-24,Y=d=>bot-(clamp(d,lo,hi)-lo)/(hi-lo)*(bot-top),GY=d=>top+clamp(d,0,24)/24*(bot-top);
  const vals=[FR.inDb,FR.outDb,FR.gr], dt=FR.dt, now=performance.now();
  for(let i=0;i<3;i++){
   const v=vals[i]; if(i<2){ m.disp[i]=v>m.disp[i]?v:Math.max(v,m.disp[i]-34*dt); if(v>m.hold[i]||now-m.ht[i]>1500){m.hold[i]=Math.max(v,m.disp[i]-0);m.ht[i]=v>=m.hold[i]?now:m.ht[i];} if(v>=-0.05)m.latch[i]=1; }
   else{ m.disp[2]=v>m.disp[2]?v:Math.max(v,m.disp[2]-24*dt); if(v>m.hold[2]||now-m.ht[2]>1500){m.hold[2]=Math.max(v,m.disp[2]);m.ht[2]=now;} }
  }
  const bars=[[8,'IN'],[76,'OUT'],[150,'GR']], bw=26;
  bars.forEach(([x,nm],i)=>{
   g.fillStyle=T.cap;g.textAlign='center';g.font="700 12px 'Barlow Condensed',sans-serif";g.fillText(nm,x+bw/2,8); g.font=MONO;
   g.fillStyle='#ffffff10';g.fillRect(x,top,bw,bot-top);
   if(i<2){
    const zones=[[lo,-12,BLU],[-12,0,PUR],[0,hi,PNK]];
    for(const [a,b,col] of zones){ g.fillStyle=col; g.globalAlpha=.16; g.fillRect(x,Y(b),bw,Y(a)-Y(b)); g.globalAlpha=1; const top2=Math.min(b,m.disp[i]); if(top2>a){g.fillStyle=col;g.fillRect(x,Y(top2),bw,Y(a)-Y(top2));} }
    g.fillStyle=m.latch[i]?PNK:'#ffffff20'; g.fillRect(x,top-8,bw,5);
    const hv=m.hold[i]; if(hv>lo){g.fillStyle='#fff';g.fillRect(x,Y(hv)-1,bw,2);}
    g.fillStyle=m.hold[i]>=-0.05?PNK:(m.hold[i]>=-12?PUR:BLU); g.textAlign='center'; g.fillText(m.hold[i]>-80?m.hold[i].toFixed(1):'-inf',x+bw/2,bot+12);
   }else{
    g.fillStyle=PNK;g.globalAlpha=.16;g.fillRect(x,top,bw,bot-top);g.globalAlpha=1; g.fillStyle=PNK; const yy=GY(m.disp[2]); g.fillRect(x,top,bw,yy-top);
    g.fillStyle='#fff'; g.fillRect(x,GY(m.hold[2])-1,bw,2); g.fillStyle=PNK;g.textAlign='center';g.fillText(m.hold[2]>0.05?'-'+m.hold[2].toFixed(1):'0.0',x+bw/2,bot+12);
   }
  });
  g.fillStyle=T.cap; g.textAlign='center'; for(const d of [0,-3,-6,-12,-18,-24,-36,-48]){g.fillText(d,55,Y(d));g.strokeStyle='#ffffff30';g.beginPath();g.moveTo(36,Y(d)+.5);g.lineTo(42,Y(d)+.5);g.moveTo(68,Y(d)+.5);g.lineTo(74,Y(d)+.5);g.stroke();}
  g.textAlign='left'; for(const d of [0,3,6,12,18,24]){g.fillText('-'+d,182,GY(d));}
 };
 return {el:w,draw};
}

/* ===== numbers ===== */
const chipUpd=[];
function statsChanged(){chipUpd.forEach(f=>f());}
function chips(){
 const c=mk('div','chips'); const mkc=(l,tip)=>{const e=mk('div','chip',`<span class="cl">${l}</span><span class="cv"></span>`);e.setAttribute('data-tip',tip);c.appendChild(e);return e.querySelector('.cv');};
 const a=mkc('Clipped','Share of the loop where the signal goes past the ceiling and gets cut.'), b=mkc('Peak cut','The biggest single reduction, in dB.'), d=mkc('RMS change','Average loudness change over the loop (RMS, not LUFS). Positive means louder.'), e=mkc('Crest','Peak minus RMS, input then output. A lower crest means more punch is traded for loudness.');
 chipUpd.push(()=>{ if(!ST)return; a.textContent=ST.clipPct.toFixed(1)+' %'; b.textContent=ST.cut.toFixed(1)+' dB'; d.textContent=(ST.gain>=0?'+':'')+ST.gain.toFixed(1)+' dB'; e.textContent=ST.crestIn.toFixed(1)+' > '+ST.crestOut.toFixed(1); });
 return c;
}
function bigGain(){
 const e=mk('div',''); e.style.cssText='display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px;flex:1;min-height:0';
 e.innerHTML=`<div class="big" style="font-size:34px;line-height:1;white-space:nowrap"></div><div class="kl" style="font-size:12px;text-align:center">RMS over the loop</div><div class="big" style="font-size:15px;line-height:1.1;white-space:nowrap"></div><div class="kl" style="font-size:12px">output peak</div>`;
 e.setAttribute('data-tip','How much louder the loop is on average after clipping, measured as RMS. The second number is the highest output peak.');
 const n=e.querySelectorAll('.big'); chipUpd.push(()=>{if(!ST)return;n[0].textContent=(ST.gain>=0?'+':'')+ST.gain.toFixed(1)+' dB';n[1].textContent=ST.peakOut.toFixed(1)+' dBFS';});
 return e;
}
