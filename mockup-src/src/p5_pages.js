/* ===== logos ===== */
let LID=0;
function logo1(sz,o){
 o=o||{}; const body=o.body||'#2C2C62', line=o.line||'#FF7BB1', eye=o.eye||'#02EBBA', pupil=o.pupil||'#05060d', wh=o.wh||'#6CC9F5';
 return `<svg width="${sz}" height="${sz}" viewBox="0 0 120 120" role="img" aria-label="Clipped ears cat logo">
 <g fill="#FF1383" fill-opacity=".38" stroke="#FF1383" stroke-width="1.4" stroke-dasharray="3 3"><path d="M24 26 L31 7 L40 26 Z"/><path d="M80 26 L89 7 L96 26 Z"/></g>
 <path d="M24 26 H40 L50 33 Q60 31 70 33 L80 26 H96 L97 40 Q106 56 100 80 Q94 106 60 106 Q26 106 20 80 Q14 56 23 40 Z" fill="${body}" stroke="${line}" stroke-width="3.2" stroke-linejoin="round"/>
 <line x1="8" y1="26" x2="112" y2="26" stroke="#FF1383" stroke-width="3.4" stroke-linecap="round"/>
 <ellipse cx="42" cy="66" rx="7.5" ry="10" fill="${eye}"/><ellipse cx="78" cy="66" rx="7.5" ry="10" fill="${eye}"/>
 <ellipse cx="42" cy="66" rx="2.2" ry="8" fill="${pupil}"/><ellipse cx="78" cy="66" rx="2.2" ry="8" fill="${pupil}"/>
 <path d="M55.5 82 L64.5 82 L60 87.5 Z" fill="${line}"/>
 <path d="M8 74 L30 79 M8 86 L30 85 M112 74 L90 79 M112 86 L90 85" stroke="${wh}" stroke-width="2.2" stroke-linecap="round"/></svg>`;
}
function logo2(sz,o){
 o=o||{}; const bg=o.bg||'#1c1c4a', ring=o.ring||'#FF7BB1', wave=o.wave||'#02EBBA', clipY=44; let d='',g='';
 for(let x=16;x<=104;x+=1.5){const y=66-34*Math.sin(2*Math.PI*(x-16)/88*1.5+0.5); d+=(d?'L':'M')+x.toFixed(1)+' '+Math.max(y,clipY).toFixed(1); g+=(g?'L':'M')+x.toFixed(1)+' '+y.toFixed(1);}
 const sl=(x,y,dx,dy,b)=>{const len=Math.hypot(dx,dy),nx=-dy/len,ny=dx/len,mx=x+dx/2,my=y+dy/2;return `<path d="M${x} ${y} Q${(mx+nx*b).toFixed(1)} ${(my+ny*b).toFixed(1)} ${x+dx} ${y+dy} Q${(mx+nx*b*0.2).toFixed(1)} ${(my+ny*b*0.2).toFixed(1)} ${x} ${y}Z" fill="#FF1383"/>`;};
 return `<svg width="${sz}" height="${sz}" viewBox="0 0 120 120" role="img" aria-label="Claw swipe logo"><circle cx="60" cy="60" r="56" fill="${bg}" stroke="${ring}" stroke-width="3.4"/>
 <path d="${g}" fill="none" stroke="#FF1383" stroke-opacity=".6" stroke-width="2" stroke-dasharray="3 3"/>
 <line x1="14" y1="${clipY}" x2="106" y2="${clipY}" stroke="#FF1383" stroke-width="1.6" stroke-dasharray="5 4"/>
 <path d="${d}" fill="none" stroke="${wave}" stroke-width="5" stroke-linecap="round" stroke-linejoin="round"/>
 ${sl(33,22,16,46,9)}${sl(51,16,16,50,9)}${sl(69,22,16,46,9)}</svg>`;
}
function logo3(sz,o){
 o=o||{}; const id='g3_'+(LID++);
 return `<svg width="${sz}" height="${sz}" viewBox="0 0 120 120" role="img" aria-label="Ceiling cat app icon"><defs><linearGradient id="${id}" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#2C2C62"/><stop offset="1" stop-color="#4F009A"/></linearGradient></defs>
 <rect x="4" y="4" width="112" height="112" rx="26" fill="url(#${id})"/>
 <path d="M33 40 H47 L55 46 Q60 45 65 46 L73 40 H87 L88 53 Q96 66 92 83 Q87 99 60 99 Q33 99 28 83 Q24 66 32 53 Z" fill="none" stroke="#FFE5EE" stroke-width="4" stroke-linejoin="round"/>
 <rect x="18" y="33" width="84" height="6.5" rx="3.2" fill="#FF1383"/>
 <g fill="#02EBBA"><rect x="38" y="64" width="4" height="12" rx="1.5"/><rect x="44" y="58" width="4" height="18" rx="1.5"/><rect x="50" y="67" width="4" height="9" rx="1.5"/><rect x="66" y="67" width="4" height="9" rx="1.5"/><rect x="72" y="58" width="4" height="18" rx="1.5"/><rect x="78" y="64" width="4" height="12" rx="1.5"/></g>
 <path d="M56 84 L64 84 L60 89 Z" fill="#FF7BB1"/>
 <path d="M12 80 L28 82 M12 90 L28 88 M108 80 L92 82 M108 90 L92 88" stroke="#6CC9F5" stroke-width="2.4" stroke-linecap="round"/></svg>`;
}
function logoCC(sz){return `<svg xmlns="http://www.w3.org/2000/svg" width="${sz}" height="${sz}" viewBox="0 0 120 120"><circle cx="60" cy="60" r="56" fill="#1c1c4a" stroke="#FF7BB1" stroke-width="3.4"/><g transform="translate(60 24) scale(.19)"><defs><linearGradient id="ch-body" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#2b3040"/><stop offset=".55" stop-color="#11131a"/><stop offset="1" stop-color="#07080b"/></linearGradient><radialGradient id="ch-g1" gradientUnits="userSpaceOnUse" cx="-190" cy="30" r="270"><stop offset="0" stop-color="#A43DFF" stop-opacity=".95"/><stop offset=".45" stop-color="#A43DFF" stop-opacity=".38"/><stop offset="1" stop-color="#A43DFF" stop-opacity="0"/></radialGradient><radialGradient id="ch-g2" gradientUnits="userSpaceOnUse" cx="195" cy="40" r="270"><stop offset="0" stop-color="#02EBBA" stop-opacity=".95"/><stop offset=".45" stop-color="#02EBBA" stop-opacity=".36"/><stop offset="1" stop-color="#02EBBA" stop-opacity="0"/></radialGradient><radialGradient id="ch-g3" gradientUnits="userSpaceOnUse" cx="20" cy="410" r="230"><stop offset="0" stop-color="#A43DFF" stop-opacity=".95"/><stop offset=".5" stop-color="#A43DFF" stop-opacity=".42"/><stop offset="1" stop-color="#A43DFF" stop-opacity="0"/></radialGradient><linearGradient id="ch-rim" gradientUnits="userSpaceOnUse" x1="-210" y1="0" x2="180" y2="395"><stop offset="0" stop-color="#ffffff"/><stop offset=".35" stop-color="#A43DFF"/><stop offset=".62" stop-color="#02EBBA"/><stop offset="1" stop-color="#A43DFF"/></linearGradient><linearGradient id="ch-shine" gradientUnits="userSpaceOnUse" x1="0" y1="20" x2="0" y2="180"><stop offset="0" stop-color="#ffffff" stop-opacity=".5"/><stop offset="1" stop-color="#ffffff" stop-opacity=".03"/></linearGradient><linearGradient id="ch-eye" gradientUnits="userSpaceOnUse" x1="0" y1="160" x2="0" y2="250"><stop offset="0" stop-color="#ffffff"/><stop offset="1" stop-color="#F4EFE6"/></linearGradient></defs><path d="M-210 0 L-81 74 Q0 40 81 74 L210 0 L208 185 C200 300 105 365 0 395 C-105 365 -200 300 -208 185 Z" fill="url(#ch-body)"/><path d="M-210 0 L-81 74 Q0 40 81 74 L210 0 L208 185 C200 300 105 365 0 395 C-105 365 -200 300 -208 185 Z" fill="url(#ch-g1)"/><path d="M-210 0 L-81 74 Q0 40 81 74 L210 0 L208 185 C200 300 105 365 0 395 C-105 365 -200 300 -208 185 Z" fill="url(#ch-g2)"/><path d="M-210 0 L-81 74 Q0 40 81 74 L210 0 L208 185 C200 300 105 365 0 395 C-105 365 -200 300 -208 185 Z" fill="url(#ch-g3)"/><path d="M-192 30 L-82 93 Q0 60 82 93 L192 30 L191 128 C120 205 -120 205 -191 128 Z" fill="url(#ch-shine)"/><path d="M-210 0 L-81 74 Q0 40 81 74 L210 0 L208 185 C200 300 105 365 0 395 C-105 365 -200 300 -208 185 Z" fill="none" stroke="url(#ch-rim)" stroke-width="13" stroke-linejoin="round"/><path d="M153 164 C105 153 50 193 33 243 C88 255 144 223 153 164 Z" fill="url(#ch-eye)"/><path d="M-153 164 C-105 153 -50 193 -33 243 C-88 255 -144 223 -153 164 Z" fill="url(#ch-eye)"/></g><line x1="8" y1="37" x2="112" y2="37" stroke="#FF1383" stroke-width="2.4" stroke-dasharray="6 4"/><g transform="translate(26 -4) scale(.8)"><path d="M33 22 Q32.5 48.0 49 68 Q39.3 45.6 33 22Z" fill="#FF1383"/><path d="M51 16 Q50.4 43.7 67 66 Q57.3 41.5 51 16Z" fill="#FF1383"/><path d="M69 22 Q68.5 48.0 85 68 Q75.3 45.6 69 22Z" fill="#FF1383"/></g></svg>`;}
const LOGOS=[
 {k:1,fn:logo1,t:'Clipped Ears',d:'A cat head whose ear tips are sliced flat by the ceiling line. The ghost tips above show what was cut. Reads as a cat and as a clipper at any size.'},
 {k:2,fn:logo2,t:'Claw Swipe (chosen)',d:'A waveform with flat-topped peaks and three claw marks across it. Your pick. Fits the name Clipper Claw and works as a round badge.'},
 {k:3,fn:logo3,t:'Ceiling Cat Icon',d:'App icon style: line-art cat under a pink ceiling bar, with level bars for eyes. Made to sit well as the installer and plugin icon.'}
];
function wordmark(svg){return `<div class="wm">${svg}<div><b class="nm">${NAME}</b><small>Studio 87</small></div></div>`;}
function buildLogos(pg){
 pg.appendChild(mk('p','cap','Three logo ideas, Claw Swipe is the chosen one and is used in the plugin. The name follows the Names tab.'));
 const g=mk('div','grid3');
 LOGOS.forEach(L=>{
  const c=mk('div','card');
  c.innerHTML=`<h3>${L.k}. ${L.t}</h3><div class="lbg dk" style="padding:16px">${L.fn(180)}</div>
  <div class="lrow"><div class="lbg nv">${L.fn(64)}${L.fn(32)}${L.fn(16)}</div><div class="lbg lt">${L.fn(64,{body:'#FFE5EE',line:'#4F009A',eye:'#009572',pupil:'#1b0264',wh:'#398BC4',bg:'#f4f1e8',ring:'#4F009A',wave:'#009572'})}${L.fn(32,{body:'#FFE5EE',line:'#4F009A',eye:'#009572',pupil:'#1b0264',wh:'#398BC4',bg:'#f4f1e8',ring:'#4F009A',wave:'#009572'})}</div></div>
  <div class="lbg dk">${wordmark(L.fn(56))}</div><p>${L.d}</p>`;
  g.appendChild(c);
 });
 pg.appendChild(g);
 const n=mk('div','card'); n.style.marginTop='12px'; n.innerHTML=`<h3>In the plugin window</h3><p>The chosen mark, Claw Swipe, sits next to the name in the plugin header. It also becomes the installer icon and the repo picture.</p><div class="lbg nv">${logo2(44)}<div class="wm"><div><b class="nm">${NAME}</b><small>Studio 87</small></div></div></div>`;
 pg.appendChild(n);
}

/* ===== names ===== */
const NAMES=[
 {n:'Clipper Claw',why:'Your pick. Nail clipper pun, and it starts with Clipper so it is easy to find. Sits next to ClawShaper and Clawpressor.',chk:'No exact match found in a web search. Not a trademark check.'},
 {n:'Snipcat',why:'One quick snip off the top. Short, easy to say and spell.',chk:'No exact match. Near: Snip (an old synth by Novaflash) and SnapClip (NovoNotes clipper).'},
 {n:'Peak Paw',why:'A paw that pats the peaks down. Says what it does.',chk:'No exact match. Near: Peak Tamer and PeakEater, which are other peak tools.'},
 {n:'Whisker Trim',why:'Trimming whiskers is trimming the tips. Calm, friendly.',chk:'No exact match found.'},
 {n:'Furcut',why:'A little off the top, like a haircut for your peaks.',chk:'No exact match found.'},
 {n:'Purrclip',why:'Purr plus clip. Matches Purrrverb and PurrOne.',chk:'No exact match found.'}
];
function buildNames(pg){
 pg.appendChild(mk('p','cap','Six name ideas. Pick one and it replaces the name in all three mockups and on the logos. The checks are web searches for the exact name, not trademark searches.'));
 const g=mk('div','grid3'); const btns=[];
 NAMES.forEach(x=>{
  const c=mk('div','card'); c.innerHTML=`<div class="nrow"><h3>${x.n}</h3></div><p>${x.why}</p><p class="small">${x.chk}</p>`;
  const b=mk('button','nmbtn'+(x.n===NAME?' on':''),'Use this name'); b.type='button'; b.onclick=()=>{setName(x.n);btns.forEach(y=>y.classList.toggle('on',y===b));}; btns.push(b); c.appendChild(b); g.appendChild(c);
 });
 pg.appendChild(g);
 const r=mk('div','card'); r.style.marginTop='12px';
 r.innerHTML=`<h3>Clippers to beat</h3><table class="cmp"><tr><th>Plugin</th><th>What it is</th></tr>
 <tr><td>SnapClip (NovoNotes)</td><td>Visual clipper with graph-based curve control, Windows and macOS, released May 2026, US 19 dollars regular price.</td></tr>
 <tr><td>PeakEater</td><td>Free open source clipper with visualization of the clipping, VST3, AU, LV2 and CLAP, macOS, Windows and Linux.</td></tr>
 <tr><td>Kilohearts Clipper</td><td>Free, sample-accurate peak trimming, from March 2025.</td></tr>
 <tr><td>OCELOT Clipper (Fuse Audio Labs)</td><td>True peak clipper with oversampling up to 32x or ADAA.</td></tr>
 <tr><td>Clipper (Softube)</td><td>Two clip stages, RMS and peak, at 79 dollars.</td></tr></table>
 <p class="small">Our edge to build: see the cut live in time and by frequency, one-click loudness goals, level-matched A/B, oversampling, free, open source, no data collected, made for Linux first.</p>`;
 pg.appendChild(r);
}

/* ===== page, rig and loop ===== */
const PAGES={main:{t:'Plugin',cap:'Clipper Claw. Open Settings (top right) to switch the view (Scope, Curve, Loop) and the colour scheme. All views control the same plugin.'},
 logos:{t:'Logos'},names:{t:'Names'}};
let ACTIVE='main';
function show(id){
 ACTIVE=id; document.querySelectorAll('.pg').forEach(p=>p.classList.toggle('on',p.id==='pg-'+id));
 document.querySelectorAll('.tabbtn').forEach(b=>b.classList.toggle('on',b.dataset.id===id));
 document.getElementById('rig').style.display=(id!=='main')?'none':'flex';
 WINS.forEach(w=>w.hideTip&&w.hideTip());
}
function initRig(){
 const play=document.getElementById('play'), src=document.getElementById('src'), note=document.getElementById('rnote'), fi=document.getElementById('fi');
 Object.keys(SRCS).forEach(k=>src.appendChild(new Option(SRCS[k],k)));
 const fo=new Option('Your file','file'); fo.disabled=true; src.appendChild(fo);
 play.onclick=()=>{
  if(eng.playing){eng.stop();play.textContent='Play';play.classList.remove('on');return;}
  if(!eng.play()){note.textContent='Audio is not available in this viewer. The displays still run.';return;}
  eng.setTarget(); play.textContent='Stop'; play.classList.add('on'); note.textContent='Playing. Turn knobs while it plays.';
 };
 src.onchange=()=>{ if(src.value==='file') return; SRC=makeSource(src.value); srcName=SRCS[src.value]; allocBuffers(); eng.pos=0; clock.base=0; dirty=true; };
 document.getElementById('load').onclick=()=>fi.click();
 fi.onchange=()=>{
  const f=fi.files[0]; if(!f) return; note.textContent='Reading file...';
  f.arrayBuffer().then(b=>new OfflineAudioContext(1,1,FS).decodeAudioData(b)).then(ab=>{
   const n=Math.min(ab.length,FS*30), L=new Float32Array(n), ch=ab.numberOfChannels; let pk=0;
   for(let c=0;c<ch;c++){const d=ab.getChannelData(c);for(let i=0;i<n;i++)L[i]+=d[i]/ch;}
   for(let i=0;i<n;i++){const a=Math.abs(L[i]);if(a>pk)pk=a;} const k=pk>0?0.9/pk:1; for(let i=0;i<n;i++)L[i]*=k;
   SRC=L; allocBuffers(); eng.pos=0; clock.base=0; dirty=true; fo.disabled=false; src.value='file'; srcName=f.name.slice(0,30);
   note.textContent='Loaded '+srcName+' ('+(n/FS).toFixed(1)+' s, level set to a 0.9 peak for the demo). It stays on this page and is not uploaded.';
  }).catch(()=>{note.textContent='That file could not be read. Try a WAV or MP3.';});
 };
 const vol=document.getElementById('vol'); vol.oninput=()=>{eng.vol=vol.value/100*vol.value/100; if(eng.gain)eng.gain.gain.value=eng.vol;};
}
let lastT=0;
function frame(t){
 requestAnimationFrame(frame);
 if(document.hidden) return;
 if(S.power&&t-lastT<62) return;
 const dt=Math.min(0.1,Math.max(0.001,(t-lastT)/1000)); lastT=t;
 if(dirty) recompute();
 const win=WINS.find(w=>w.id===ACTIVE); if(!win) return;
 const pos=nowPos(); frameValues(pos,dt); updateSpectra(pos,dt); win.draws.forEach(f=>f());
}
function init(){
 DEF_SCALE=Math.min(1,(Math.min(window.innerWidth,1060)-32)/980);
 recompute();
 const root=document.getElementById('pgs');
 const mkPage=id=>{const p=mk('section','pg');p.id='pg-'+id;root.appendChild(p);return p;};
 {const p=mkPage('main'); p.appendChild(mk('p','cap',PAGES.main.cap)); const w=buildWindow('main','B',buildViews); p.appendChild(w.wrap);}
 if(FULL){buildLogos(mkPage('logos')); buildNames(mkPage('names'));}
 const nav=document.getElementById('nav'); if(!FULL){nav.style.display='none'; document.getElementById('ttl').style.display='none'; const cp=document.querySelector('#pg-main .cap'); if(cp) cp.style.display='none';} (FULL?Object.keys(PAGES):[]).forEach(id=>{const b=mk('button','tabbtn',PAGES[id].t);b.type='button';b.dataset.id=id;b.onclick=()=>show(id);nav.appendChild(b);});
 setName(NAME); loadPreset(1); statsChanged(); initRig(); show('main'); try{const l=document.createElement('link');l.rel='icon';l.href='data:image/svg+xml,'+encodeURIComponent(logoCC(64).replace('<svg ','<svg xmlns="http://www.w3.org/2000/svg" '));document.head.appendChild(l);}catch(e){} requestAnimationFrame(frame);
}
init();
