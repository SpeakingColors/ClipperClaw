/* ===== window frame ===== */
const WINS=[]; let DEF_SCALE=1;
function panel(title,right){const p=mk('div','pnl');const t=mk('div','pt');t.appendChild(mk('span','',title));if(right)t.appendChild(right);p.appendChild(t);return p;}
function buildWindow(id,look,fill){
 const wrap=mk('div','wwrap'), el=mk('div','win'); const win={id,wrap,el,look,draws:[],s:1,def:1};
 applyLook(win,look); wrap.appendChild(el);
 const wl=mk('div','wood cheek l'), wr=mk('div','wood cheek r'); wl.setAttribute('data-tip','Double click the wood to reset the window to 100%.'); wr.setAttribute('data-tip','Double click the wood to reset the window to 100%.');
 el.appendChild(wl); el.appendChild(wr); el.appendChild(buildHeader(win));
 const bd=mk('div','bd'); el.appendChild(bd); el.appendChild(buildFooter(win));
 setupTips(win); fill(win,bd);
 win.setScale=s=>{win.s=clamp(s,0.4,1.6);el.style.transform='scale('+win.s+')';wrap.style.width=(980*win.s)+'px';wrap.style.height=(600*win.s)+'px';win.zoomBtn.textContent=Math.round(win.s/win.def*100)+'%';win.sizeRO.textContent=Math.round(980*win.s)+' x '+Math.round(600*win.s);};
 win.reset=()=>win.setScale(win.def);
 wl.ondblclick=win.reset; wr.ondblclick=win.reset;
 win.zoomBtn.onclick=()=>{const c=win.s/win.def, steps=[0.75,1,1.25,1.5], n=steps.find(x=>x>c+0.02)||0.75; win.setScale(win.def*n);};
 ['n','s','e','w','ne','nw','se','sw'].forEach(d=>{
  const h=mk('div','rh '+d); wrap.appendChild(h); let st=null;
  h.addEventListener('pointerdown',e=>{st={x:e.clientX,y:e.clientY,s:win.s};h.setPointerCapture(e.pointerId);e.preventDefault();});
  h.addEventListener('pointermove',e=>{
   if(!st)return; const dx=e.clientX-st.x, dy=e.clientY-st.y; let c=[];
   if(d.includes('e')) c.push((980*st.s+2*dx)/980); if(d.includes('w')) c.push((980*st.s-2*dx)/980);
   if(d.includes('s')) c.push((600*st.s+dy)/600); if(d.includes('n')) c.push((600*st.s-dy)/600);
   win.setScale(d.length===2?Math.max(...c):c[0]);
  });
  h.addEventListener('pointerup',()=>st=null); h.addEventListener('pointercancel',()=>st=null);
 });
 win.def=DEF_SCALE; win.setScale(DEF_SCALE); WINS.push(win); return win;
}

/* ===== shared pieces ===== */
function metersPanel(win){
 const p=panel('Levels'); p.style.width='234px'; p.style.flex='none';
 const m=metersDisplay(win); p.appendChild(m.el); win.draws.push(m.draw);
 const ch=chips(); ch.style.marginTop='5px'; p.appendChild(ch);
 const auto=mk('div',''); auto.style.cssText='display:flex;align-items:center;gap:3px;margin-top:6px'; auto.style.flexWrap='nowrap'; auto.appendChild(mk('span','kl','Auto'));
 [['Gentle',1.5],['Medium',3],['Loud',5]].forEach(([t,g])=>{const b=mk('button','b',t);b.type='button';b.style.cssText='padding:2px 5px;font-size:12px;min-width:0';b.setAttribute('data-tip','Finds the In level that gives about +'+g+' dB RMS at your current ceiling, knee and shape.');b.onclick=()=>autoDrive(g);auto.appendChild(b);});
 p.appendChild(auto);
 const tg=mk('div',''); tg.style.cssText='display:flex;gap:4px;margin-top:5px';
 tg.appendChild(toggle('byp','Bypass','Switches the clipper off so you can hear the original.'));
 tg.appendChild(toggle('match','Match','When on, the bypassed sound is level matched to the clipped sound, so you judge tone and not volume.'));
 p.appendChild(tg); return p;
}
const grp=(...els)=>{const g=mk('div','grp');els.forEach(e=>g.appendChild(e));return g;};
const stack=(...els)=>{const g=mk('div','segw');g.style.gap='6px';els.forEach(e=>g.appendChild(e));return g;};

/* ===== Mockup 1: Scope (Look A) ===== */
function build1(win,bd){
 const L=mk('div','col'); L.style.flex='1';
 const sc=scopeDisplay(win,{ms:3200}); const p1=panel('What gets clipped',sc.zs); p1.style.flex='1 1 0'; p1.appendChild(sc.el); win.draws.push(sc.draw);
 const c=mk('div','pnl'); c.style.flex='none'; const ctl=mk('div','ctl'); ctl.style.justifyContent='space-between';
 ctl.appendChild(grp(knob('inDb'),knob('outDb'))); ctl.appendChild(grp(knob('ceil'),knob('knee'))); ctl.appendChild(grp(knob('dry'),knob('wet'))); ctl.appendChild(grp(stack(shapeSeg(),osSeg()))); c.appendChild(ctl);
 const sp=spectrumDisplay(win); const p3=panel('What was cut, by frequency'); p3.style.height='104px'; p3.style.flex='none'; p3.appendChild(sp.el); win.draws.push(sp.draw);
 L.appendChild(p1); L.appendChild(c); L.appendChild(p3); bd.appendChild(L); bd.appendChild(metersPanel(win));
}

/* ===== Mockup 2: Curve (Look B) ===== */
function build2(win,bd){
 const A=mk('div','col'); A.style.width='320px'; A.style.flex='none';
 const cu=curveDisplay(win); const p1=panel('Transfer curve'); p1.style.flex='1 1 0'; p1.appendChild(cu.el); win.draws.push(cu.draw);
 const c=mk('div','pnl'); c.style.flex='none'; c.classList.add('tight');
 const r1=mk('div','ctl'),r2=mk('div','ctl'),r3=mk('div','ctl'); r3.style.justifyContent='space-between';
 r1.style.justifyContent=r2.style.justifyContent='space-between';
 r1.appendChild(knob('inDb'));r1.appendChild(knob('outDb'));r1.appendChild(knob('ceil'));
 r2.appendChild(knob('knee'));r2.appendChild(knob('dry'));r2.appendChild(knob('wet'));
 const s1=shapeSeg(),s2=osSeg(); [s1,s2].forEach(s=>s.querySelectorAll('.b').forEach(b=>b.style.minWidth='34px')); r3.style.marginTop='10px';r3.appendChild(s1);r3.appendChild(s2);
 c.appendChild(r1);c.appendChild(r2);c.appendChild(r3);
 A.appendChild(p1);A.appendChild(c);
 const B=mk('div','col'); B.style.cssText='width:346px;flex:none';
 const sc=scopeDisplay(win,{ms:3200,narrow:true}); const p2=panel('Scope',sc.zs); p2.style.flex='1.15 1 0'; p2.appendChild(sc.el); win.draws.push(sc.draw);
 const sp=spectrumDisplay(win); const p3=panel('What was cut, by frequency'); p3.style.flex='1 1 0'; p3.appendChild(sp.el); win.draws.push(sp.draw);
 const p4=panel('Result'); p4.style.height='126px'; p4.style.flex='none'; const rr=mk('div','row'); rr.style.cssText='flex:1;align-items:center'; const bg=bigGain(); bg.style.flex='none'; bg.style.width='130px'; rr.appendChild(bg); const ch=chips(); ch.style.flex='1'; rr.appendChild(ch); p4.appendChild(rr);
 B.appendChild(p2);B.appendChild(p3);B.appendChild(p4);
 bd.appendChild(A);bd.appendChild(B);bd.appendChild(metersPanel(win));
}

/* ===== Mockup 3: History (Look C) ===== */
function build3(win,bd){
 const L=mk('div','col'); L.style.flex='1';
 const ov=overviewDisplay(win); const p1=panel('The whole loop, what gets clipped'); p1.style.flex='1 1 0'; p1.appendChild(ov.el); win.draws.push(ov.draw);
 const c=mk('div','pnl'); c.style.flex='none'; const g=mk('div',''); g.style.cssText='display:grid;grid-template-columns:1fr 1fr auto;column-gap:16px;align-items:center';
 ['inDb','outDb','ceil','knee','dry','wet'].forEach(k=>g.appendChild(fader(k)));
 const sg=stack(shapeSeg(),osSeg()); sg.style.gridColumn='3';sg.style.gridRow='1 / span 3'; g.appendChild(sg);
 // keep In and Out, Ceiling and Knee, Dry and Wet side by side: place faders in rows
 c.appendChild(g);
 const row=mk('div','row'); row.style.cssText='height:150px;flex:none';
 const pn=panel('Loudness'); pn.style.width='190px'; pn.style.flex='none'; const bgn=bigGain(); pn.appendChild(bgn);
 const sp=spectrumDisplay(win); const ps=panel('What was cut, by frequency'); ps.style.flex='1'; ps.appendChild(sp.el); win.draws.push(sp.draw);
 row.appendChild(pn);row.appendChild(ps);
 L.appendChild(p1);L.appendChild(c);L.appendChild(row); bd.appendChild(L); bd.appendChild(metersPanel(win));
}

/* ===== one window, three views (chosen in Settings) ===== */
function buildViews(win,bd){
 win.views={};
 [['scope',build1],['curve',build2],['loop',build3]].forEach(([k,fn])=>{
  const c=mk('div',''); c.style.cssText='flex:1;display:flex;gap:8px;min-width:0;min-height:0'; bd.appendChild(c);
  win.draws=[]; fn(win,c); win.views[k]={el:c,draws:win.draws};
 });
 win.setView=k=>{win.view=k; for(const x in win.views) win.views[x].el.style.display=x===k?'flex':'none'; win.draws=win.views[k].draws; win.hideTip&&win.hideTip();};
 win.setView('scope');
}
