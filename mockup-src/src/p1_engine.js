'use strict';
/* ===== basics ===== */
const FS=44100;
const dB2l=d=>Math.pow(10,d/20), l2dB=x=>20*Math.log10(Math.max(Math.abs(x),1e-9)), clamp=(v,a,b)=>v<a?a:(v>b?b:v);
function mk(t,c,h){const e=document.createElement(t);if(c)e.className=c;if(h!=null)e.innerHTML=h;return e;}
const OSN=[1,2,4,8];

/* ===== looks (one token table; every colour comes from here) ===== */
const LOOKS={
 A:{name:'Neon Navy',pg:'#161638',pn:'#1c1c4a',pn2:'#2C2C62',dsp:'#05060d',ln:'#3b4180',tx:'#e8e6e1',cap:'#6CC9F5',ttl:'#E1CBF4',acc:'#FFA600',val:'#FFD100',selbg:'#3a2f10',selbd:'#FFA600',out:'#02EBBA',pre:'#6CC9F5',clip:'#FF1383',knob:'#FFA600',rem:'#FF7BB1',ptr:'#e8e6e1'},
 B:{name:'Purple Soda Pop',pg:'#0b0b0d',pn:'#15161a',pn2:'#1c1d22',dsp:'#06080a',ln:'#2b2d34',tx:'#f4f5f7',cap:'#02EBBA',ttl:'#E1CBF4',acc:'#A43DFF',val:'#FFD100',selbg:'#241238',selbd:'#CD92FE',out:'#02EBBA',pre:'#A43DFF',clip:'#FF1383',knob:'#02EBBA',rem:'#FF7BB1',ptr:'#f4f5f7'},
 C:{name:'PurrOne Charcoal',pg:'#1a1a1a',pn:'#232323',pn2:'#2d2d2d',dsp:'#0c0c0c',ln:'#3d3d3d',tx:'#f2f2f2',cap:'#BDF9EB',ttl:'#ffffff',acc:'#FFD100',val:'#FFD100',selbg:'#3a3410',selbd:'#FFD100',out:'#f4f4f4',pre:'#8d8d8d',clip:'#FF1383',knob:'#f2f2f2',rem:'#FF7BB1',ptr:'#f2f2f2'}
};
function applyLook(win,k){
 win.look=k; win.T=LOOKS[k];
 for(const n in win.T){ if(n!=='name') win.el.style.setProperty('--'+n,win.T[n]); }
}

/* ===== parameters ===== */
const fdb=v=>(v>=0?'+':'')+v.toFixed(1)+' dB';
const PD={
 inDb:{label:'In',min:0,max:24,def:6,step:0.1,fmt:fdb,tip:'Gain into the clipper. More In pushes more of the signal past the ceiling, so more peaks get cut off and the sound gets louder.'},
 outDb:{label:'Out',min:-12,max:6,def:0,step:0.1,fmt:fdb,tip:'Output trim after the clipper. Leave at 0 dB to keep the peaks exactly at the ceiling.'},
 ceil:{label:'Ceiling',min:-12,max:0,def:-2,step:0.1,fmt:v=>v.toFixed(1)+' dB',tip:'The level where cutting starts. Nothing in the wet signal goes above it. You can also drag the pink line in the displays.'},
 knee:{label:'Knee',min:0,max:100,def:15,step:1,fmt:v=>Math.round(v)+'%',tip:'0% is a hard cut. Higher values round the corner before the ceiling, which sounds softer and less harsh. Works with the Smooth shape.'},
 dry:{label:'Dry',min:0,max:100,def:0,step:1,fmt:v=>Math.round(v)+'%',tip:'Untouched input mixed back in. Dry plus Wet gives parallel clipping, which keeps punch while adding loudness.'},
 wet:{label:'Wet',min:0,max:100,def:100,step:1,fmt:v=>Math.round(v)+'%',tip:'The clipped signal. 100% with Dry at 0% is normal clipping.'}
};
const P={inDb:6,outDb:0,ceil:-2,knee:15,shape:1,os:2,dry:0,wet:100,byp:0,match:0};
const BIND={};
let dirty=true, ovDirty=true, OVV=0;
function bind(k,fn){(BIND[k]=BIND[k]||[]).push(fn);fn(P[k]);}
function setP(k,v,silentPreset){
 const d=PD[k];
 if(d){ v=clamp(+v,d.min,d.max); v=Math.round(v/d.step)*d.step; v=+v.toFixed(3); }
 else if(k==='shape') v=clamp(Math.round(v),0,2);
 else if(k==='os') v=clamp(Math.round(v),0,3);
 else v=v?1:0;
 if(P[k]===v) return;
 P[k]=v; dirty=true; ovDirty=true;
 (BIND[k]||[]).forEach(f=>f(v));
 if(!silentPreset && typeof presetChanged==='function') presetChanged();
}

/* ===== clip maths ===== */
function derive(p){
 const c=dB2l(p.ceil), k=p.knee/100;
 return {g:dB2l(p.inDb),c,T:c*(1-k),w:c*k,sh:p.shape,os:OSN[p.os],dry:p.dry/100,wet:p.wet/100,trim:dB2l(p.outDb)};
}
function clipSample(x,c,T,w,sh){
 if(sh===0 || (sh===1 && w<1e-6)) return x>c?c:(x<-c?-c:x);
 if(sh===1){const a=x<0?-x:x; if(a<=T) return x; const y=T+w*Math.tanh((a-T)/w); return x<0?-y:y;}
 return c*Math.tanh(x/c);
}
function renderClip(inp,D,pre,shp,out){
 const n=inp.length, os=D.os; let prev=inp[n-1]*D.g;
 for(let i=0;i<n;i++){
  const x=inp[i]*D.g; pre[i]=x;
  let acc=0; for(let j=1;j<=os;j++) acc+=clipSample(prev+(x-prev)*j/os,D.c,D.T,D.w,D.sh);
  const s=acc/os; shp[i]=s; out[i]=(inp[i]*D.dry+s*D.wet)*D.trim; prev=x;
 }
}
function calcStats(inp,pre,shp,out,D){
 const n=inp.length; let si=0,so=0,cn=0,pi=0,po=0,pp=0,ps=0;
 for(let i=0;i<n;i++){
  const a=inp[i],o=out[i]; si+=a*a; so+=o*o;
  const q=Math.abs(pre[i]); if(q>D.c) cn++; if(q>pp)pp=q; const s=Math.abs(shp[i]); if(s>ps)ps=s;
  const aa=Math.abs(a); if(aa>pi)pi=aa; const oo=Math.abs(o); if(oo>po)po=oo;
 }
 const rmsIn=10*Math.log10(si/n+1e-12), rmsOut=10*Math.log10(so/n+1e-12);
 return {rmsIn,rmsOut,gain:rmsOut-rmsIn,clipPct:100*cn/n,peakIn:l2dB(pi),peakOut:l2dB(po),cut:Math.max(0,l2dB(pp)-l2dB(ps)),crestIn:l2dB(pi)-rmsIn,crestOut:l2dB(po)-rmsOut};
}

/* ===== demo sources ===== */
function makeSource(kind){
 const N=Math.round(3.2*FS), L=new Float32Array(N), beat=0.4; let seed=987654321;
 const rnd=()=>{seed=(seed*1664525+1013904223)>>>0;return seed/4294967296*2-1;};
 const add=(t0,len,fn)=>{const s0=Math.round(t0*FS), n=Math.round(len*FS); for(let i=0;i<n;i++) L[(s0+i)%N]+=fn(i/FS);};
 const useKick=kind!=='lead', useLead=kind!=='kick';
 const kickFn=t=>{const ph=2*Math.PI*(46*t+(170/30)*(1-Math.exp(-30*t))); return 0.9*(Math.tanh(1.5*Math.sin(ph))*Math.exp(-t*6.5)+0.55*Math.sin(2*Math.PI*2200*t)*Math.exp(-t*700));};
 if(useKick){
  for(let b=0;b<8;b++) add(b*beat,0.36,kickFn);
  for(let b=0;b<8;b++){ let lp=0; add(b*beat+0.2,0.19,t=>{const s=2*((55*t)%1)-1; lp+=(s-lp)*0.09; return lp*0.62*Math.min(1,t*90)*Math.exp(-t*4);}); }
 }
 if(useLead){
  const chords=[[220,261.63,329.63],[174.61,220,261.63]], hits=[0.5,1.5,2.5,3.25,4.5,5.5,6.5,7.25];
  hits.forEach(h=>{ const ch=chords[h<4?0:1]; add(h*beat,0.3,t=>{let s=0; for(const f of ch) for(const d of [-0.012,0,0.012]) s+=2*(((f*(1+d))*t)%1)-1; return s/9*0.9*Math.min(1,t*500)*Math.exp(-t*9);}); });
  for(let b=0;b<8;b++){ let ph=0; add(b*beat+beat/2,0.09,t=>{const h=rnd(); const y=h-ph; ph=h; return y*0.32*Math.exp(-t*55);}); }
 }
 let pk=0; for(let i=0;i<N;i++){const a=Math.abs(L[i]); if(a>pk)pk=a;}
 const tgt=kind==='lead'?0.85:0.92, k=tgt/pk; for(let i=0;i<N;i++) L[i]*=k;
 return L;
}
const SRCS={full:'Full loop',kick:'Kick and bass',lead:'Lead stabs and hats'};
let SRC=makeSource('full'), PRE,SHP,OUT, D=null, ST=null, srcName='Full loop';
function allocBuffers(){const n=SRC.length; PRE=new Float32Array(n);SHP=new Float32Array(n);OUT=new Float32Array(n);}
allocBuffers();

/* ===== audio engine (ScriptProcessor, runs the same clip maths live) ===== */
const eng={ctx:null,node:null,gain:null,playing:false,rep:null,pos:0,prev:0,rate:1,vol:0.5,
 t:{g:1,c:1,T:1,w:0,sh:1,os:1,dry:0,wet:1,trim:1,byp:0,mg:1},s:null,a:0.01,
 init(){
  if(this.ctx) return true;
  try{
   const AC=window.AudioContext||window.webkitAudioContext;
   try{this.ctx=new AC({sampleRate:FS});}catch(e){this.ctx=new AC();}
   this.rate=FS/this.ctx.sampleRate; this.a=1-Math.exp(-1/(0.01*this.ctx.sampleRate));
   this.s=Object.assign({},this.t);
   this.node=this.ctx.createScriptProcessor(2048,1,1);
   this.gain=this.ctx.createGain(); this.gain.gain.value=this.vol;
   this.node.onaudioprocess=e=>this.proc(e);
   this.node.connect(this.gain); this.gain.connect(this.ctx.destination);
   return true;
  }catch(e){ this.ctx=null; return false; }
 },
 setTarget(){
  if(!D||!ST) return; const t=this.t;
  t.g=D.g;t.c=D.c;t.T=D.T;t.w=D.w;t.sh=D.sh;t.os=D.os;t.dry=D.dry;t.wet=D.wet;t.trim=D.trim;
  t.byp=P.byp?1:0; t.mg=P.match?dB2l(ST.rmsOut-ST.rmsIn):1;
 },
 proc(e){
  const out=e.outputBuffer.getChannelData(0), n=out.length;
  if(!this.playing){out.fill(0);return;}
  const L=SRC, N=L.length, t=this.t, s=this.s, a=this.a, r=this.rate;
  this.rep={pos:this.pos,t:e.playbackTime,N};
  let pos=this.pos, prev=this.prev; if(pos>=N) pos=0;
  for(let i=0;i<n;i++){
   s.g+=(t.g-s.g)*a; s.c+=(t.c-s.c)*a; s.T+=(t.T-s.T)*a; s.w+=(t.w-s.w)*a; s.dry+=(t.dry-s.dry)*a; s.wet+=(t.wet-s.wet)*a; s.trim+=(t.trim-s.trim)*a; s.mg+=(t.mg-s.mg)*a; s.byp+=(t.byp-s.byp)*a;
   const i0=pos|0, f=pos-i0, i1=i0+1>=N?0:i0+1, xin=L[i0]*(1-f)+L[i1]*f, x=xin*s.g;
   let acc=0; const os=t.os; for(let j=1;j<=os;j++) acc+=clipSample(prev+(x-prev)*j/os,s.c,s.T,s.w,t.sh);
   const sh=acc/os, y=((xin*s.dry+sh*s.wet)*s.trim)*(1-s.byp)+xin*s.mg*s.byp;
   out[i]=y>1?1:(y<-1?-1:y); prev=x; pos+=r; if(pos>=N) pos-=N;
  }
  this.pos=pos; this.prev=prev;
 },
 play(){ if(!this.init()) return false; this.ctx.resume&&this.ctx.resume(); this.playing=true; return true; },
 stop(){ this.playing=false; }
};
const clock={base:0,t:performance.now()};
function nowPos(){
 const N=SRC.length;
 if(eng.playing&&eng.rep&&eng.ctx&&eng.rep.N===N){
  let p=eng.rep.pos+(eng.ctx.currentTime-eng.rep.t)*FS; p=((p%N)+N)%N; clock.base=p; clock.t=performance.now(); return p;
 }
 const p=(clock.base+(performance.now()-clock.t)*FS/1000)%N; return p;
}

/* ===== recompute ===== */
function recompute(){
 D=derive(P); renderClip(SRC,D,PRE,SHP,OUT); ST=calcStats(SRC,PRE,SHP,OUT,D);
 eng.setTarget(); dirty=false; ovDirty=true; OVV++; if(typeof statsChanged==='function') statsChanged();
}
function autoDrive(target){
 let lo=0,hi=24; const save=P.inDb;
 for(let i=0;i<11;i++){
  const mid=(lo+hi)/2; const d=derive(Object.assign({},P,{inDb:mid}));
  renderClip(SRC,d,PRE,SHP,OUT); const st=calcStats(SRC,PRE,SHP,OUT,d);
  if(st.gain<target) lo=mid; else hi=mid;
 }
 setP('inDb',Math.round(hi*10)/10); recompute();
}

/* ===== FFT ===== */
const FN=2048, FH=FN/2, HAN=new Float32Array(FN), BR=new Uint16Array(FN), COS=new Float32Array(FH), SIN=new Float32Array(FH);
for(let i=0;i<FN;i++){HAN[i]=0.5-0.5*Math.cos(2*Math.PI*i/FN);}
for(let i=0;i<FN;i++){let r=0,x=i;for(let b=0;b<11;b++){r=(r<<1)|(x&1);x>>=1;}BR[i]=r;}
for(let i=0;i<FH;i++){COS[i]=Math.cos(2*Math.PI*i/FN);SIN[i]=-Math.sin(2*Math.PI*i/FN);}
const fre=new Float32Array(FN), fim=new Float32Array(FN);
function fftMag(sig,start,dbOut){
 const N=sig.length;
 for(let i=0;i<FN;i++){ const idx=(((start+i)%N)+N)%N; fre[BR[i]]=sig[idx]*HAN[i]; fim[BR[i]]=0; }
 for(let size=2;size<=FN;size<<=1){
  const half=size>>1, step=FN/size;
  for(let i=0;i<FN;i+=size){
   for(let j=0,k=0;j<half;j++,k+=step){
    const tr=fre[i+j+half]*COS[k]-fim[i+j+half]*SIN[k], ti=fre[i+j+half]*SIN[k]+fim[i+j+half]*COS[k];
    fre[i+j+half]=fre[i+j]-tr; fim[i+j+half]=fim[i+j]-ti; fre[i+j]+=tr; fim[i+j]+=ti;
   }
  }
 }
 for(let i=0;i<=FH;i++){ const m=Math.sqrt(fre[i]*fre[i]+fim[i]*fim[i])*2/(FN/2); dbOut[i]=20*Math.log10(m+1e-9); }
}
const SPECR=new Float32Array(FH+1).fill(-120), SPECO=new Float32Array(FH+1).fill(-120), TMP=new Float32Array(FH+1), REM=new Float32Array(2048);
function updateSpectra(pos,dt){
 const start=Math.floor(pos)-FN, N=SRC.length;
 for(let i=0;i<FN;i++){const idx=(((start+i)%N)+N)%N; REM[i]=PRE[idx]-SHP[idx];}
 const fall=45*dt;
 fftMag(REM,0,TMP); for(let i=0;i<=FH;i++){SPECR[i]=TMP[i]>SPECR[i]?TMP[i]:Math.max(TMP[i],SPECR[i]-fall);}
 fftMag(OUT,start,TMP); for(let i=0;i<=FH;i++){SPECO[i]=TMP[i]>SPECO[i]?TMP[i]:Math.max(TMP[i],SPECO[i]-fall);}
}
