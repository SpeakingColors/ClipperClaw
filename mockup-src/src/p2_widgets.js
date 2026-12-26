/* ===== settings and name ===== */
const S={tips:true,power:false};
let NAME='Clipper Claw';
function setName(n){NAME=n;document.querySelectorAll('.nm').forEach(e=>e.textContent=n);document.querySelectorAll('.nmU').forEach(e=>e.textContent=n.toUpperCase());}

/* ===== cat head logo (header mark) ===== */
function catHead(sz){
 return `<svg width="${sz}" height="${sz}" viewBox="0 0 40 40" aria-hidden="true"><path d="M7 9 L15 15 Q20 14 25 15 L33 9 L34 22 Q35 33 20 35 Q5 33 6 22 Z" fill="#FF7BB1" stroke="#FF1383" stroke-width="1.6" stroke-linejoin="round"/><ellipse cx="14" cy="23" rx="2.4" ry="3.2" fill="#161638"/><ellipse cx="26" cy="23" rx="2.4" ry="3.2" fill="#161638"/><path d="M18.5 28 L21.5 28 L20 30 Z" fill="#161638"/></svg>`;
}

/* ===== tooltips (hover about 1 s) ===== */
function setupTips(win){
 const tip=mk('div','tip'); tip.style.display='none'; win.el.appendChild(tip);
 let tm=null, cur=null;
 const hide=()=>{clearTimeout(tm);tip.style.display='none';cur=null;};
 win.el.addEventListener('pointerover',e=>{
  const t=e.target.closest&&e.target.closest('[data-tip]'); if(t===cur) return;
  hide(); if(!t||!S.tips) return; cur=t;
  tm=setTimeout(()=>{
   tip.textContent=t.getAttribute('data-tip'); tip.style.display='block';
   const wr=win.el.getBoundingClientRect(), r=t.getBoundingClientRect(), sc=win.s||1;
   let x=(r.left-wr.left)/sc, y=(r.bottom-wr.top)/sc+4;
   tip.style.left='0px';tip.style.top='0px'; const tw=tip.offsetWidth, th=tip.offsetHeight;
   x=clamp(x,30,980-30-tw); if(y+th>596) y=(r.top-wr.top)/sc-th-4;
   tip.style.left=x+'px'; tip.style.top=Math.max(44,y)+'px';
  },1000);
 });
 win.el.addEventListener('pointerout',e=>{ if(!e.relatedTarget||!(e.relatedTarget.closest&&e.relatedTarget.closest('[data-tip]'))) hide(); });
 win.el.addEventListener('pointerdown',hide);
 win.hideTip=hide;
}

/* ===== dialogs (in the window; no alert, confirm or prompt) ===== */
function openDlg(win,html,buttons,onOpen){
 closeDlg(win);
 const o=mk('div','dlg'), b=mk('div','dbox'); b.innerHTML=html; o.appendChild(b);
 const row=mk('div','dbtn'); (buttons||[{t:'Close'}]).forEach(x=>{const bt=mk('button','b'+(x.on?' on':''),x.t); bt.type='button'; bt.onclick=()=>{ if(!x.fn||x.fn(b)!==false) closeDlg(win); }; row.appendChild(bt);});
 b.appendChild(row); win.el.appendChild(o); win.dlg=o; o.addEventListener('pointerdown',e=>{if(e.target===o)closeDlg(win);});
 if(onOpen) onOpen(b);
 const i=b.querySelector('input[type=text],textarea'); if(i) i.focus();
}
function closeDlg(win){ if(win.dlg){win.dlg.remove();win.dlg=null;} }

/* ===== presets ===== */
const FACT=[
 {n:'Init',p:{inDb:0,outDb:0,ceil:0,knee:15,shape:1,os:2,dry:0,wet:100}},
 {n:'Kick Tamer',p:{inDb:6,outDb:0,ceil:-2,knee:15,shape:1,os:2,dry:0,wet:100}},
 {n:'Clean Peaks',p:{inDb:3,outDb:0,ceil:-1,knee:30,shape:1,os:2,dry:0,wet:100}},
 {n:'Gentle Glue',p:{inDb:2,outDb:0,ceil:-0.5,knee:70,shape:1,os:2,dry:0,wet:100}},
 {n:'Hardstyle Loud',p:{inDb:9,outDb:0,ceil:-0.3,knee:25,shape:1,os:2,dry:0,wet:100}},
 {n:'Warm Push',p:{inDb:5,outDb:0,ceil:-1.5,knee:50,shape:2,os:2,dry:0,wet:100}},
 {n:'Parallel Crunch',p:{inDb:12,outDb:0,ceil:-3,knee:0,shape:0,os:2,dry:50,wet:50}},
 {n:'Drum Bus Snap',p:{inDb:5,outDb:0,ceil:-1,knee:10,shape:1,os:2,dry:0,wet:100}},
 {n:'Snare Flat Top',p:{inDb:8,outDb:0,ceil:-3,knee:0,shape:0,os:2,dry:0,wet:100}},
 {n:'Lead Stab Tamer',p:{inDb:4,outDb:0,ceil:-2.5,knee:45,shape:1,os:2,dry:0,wet:100}},
 {n:'Trance Master, light',p:{inDb:2,outDb:0,ceil:-0.3,knee:40,shape:1,os:2,dry:0,wet:100}},
 {n:'Hardcore Master, hot',p:{inDb:7,outDb:0,ceil:-0.2,knee:20,shape:1,os:2,dry:0,wet:100}},
 {n:'Bass Warmth',p:{inDb:6,outDb:0,ceil:-3,knee:50,shape:2,os:2,dry:30,wet:70}},
 {n:'Rave Brick',p:{inDb:14,outDb:0,ceil:-0.3,knee:5,shape:0,os:2,dry:0,wet:100}}
];
const PS={list:FACT.map(f=>({n:f.n,p:Object.assign({},f.p),user:false})),idx:0};
const PKEYS=['inDb','outDb','ceil','knee','shape','os','dry','wet'];
const presetUI=[];
function snapshot(){const o={};PKEYS.forEach(k=>o[k]=P[k]);return o;}
function loadPreset(i){
 i=(i+PS.list.length)%PS.list.length; PS.idx=i; const p=PS.list[i].p;
 PKEYS.forEach(k=>setP(k,p[k],true)); presetChanged();
}
function isModified(){const p=PS.list[PS.idx].p;return PKEYS.some(k=>Math.abs(p[k]-P[k])>1e-6);}
function presetChanged(){presetUI.forEach(f=>f());}
function cleanImport(o){
 const r={}; if(!o||typeof o!=='object') return null;
 for(const k of PKEYS){ if(typeof o[k]==='number'&&isFinite(o[k])){ const d=PD[k]; r[k]=d?clamp(o[k],d.min,d.max):(k==='shape'?clamp(Math.round(o[k]),0,2):clamp(Math.round(o[k]),0,3)); } }
 return Object.keys(r).length?Object.assign(snapshot(),r):null;
}
function savePresetDlg(win){
 const cur=PS.list[PS.idx];
 openDlg(win,`<h3>Save preset</h3><p>Name for your own preset${cur.user?'':' (factory presets stay as they are; this makes your own copy)'}.</p><input type="text" id="svn" maxlength="28" value="${cur.user?cur.n:cur.n+' copy'}">`,
  [{t:'Cancel'},{t:'Save',on:1,fn:b=>{
   const n=b.querySelector('#svn').value.trim().slice(0,28)||'Untitled'; const ex=PS.list.findIndex(x=>x.user&&x.n===n);
   if(ex>=0){ setTimeout(()=>openDlg(win,`<h3>Overwrite?</h3><p>You already have a preset called <span class="hl">${n.replace(/</g,'&lt;')}</span>.</p>`,
     [{t:'Cancel'},{t:'Save as new',fn:()=>{PS.list.push({n:n+' 2',p:snapshot(),user:true});PS.idx=PS.list.length-1;presetChanged();}},{t:'Overwrite',on:1,fn:()=>{PS.list[ex].p=snapshot();PS.idx=ex;presetChanged();}}]),0); }
   else{PS.list.push({n,p:snapshot(),user:true});PS.idx=PS.list.length-1;presetChanged();}
  }}]);
}
function renameDlg(win){
 const cur=PS.list[PS.idx];
 openDlg(win,`<h3>Rename preset</h3>${cur.user?'':'<p>Factory presets cannot be renamed; this saves your own copy with the new name.</p>'}<input type="text" id="rnn" maxlength="28" value="${cur.n.replace(/"/g,'')}">`,
  [{t:'Cancel'},{t:'Rename',on:1,fn:b=>{const n=b.querySelector('#rnn').value.trim().slice(0,28); if(!n) return false;
   if(cur.user){cur.n=n;}else{PS.list.push({n,p:snapshot(),user:true});PS.idx=PS.list.length-1;} presetChanged();}}]);
}
function deletePreset(win){
 const cur=PS.list[PS.idx];
 if(!cur.user){openDlg(win,`<h3>Delete preset</h3><p>Factory presets cannot be deleted. Only your own presets can.</p>`);return;}
 openDlg(win,`<h3>Delete preset</h3><p>Delete <span class="hl">${cur.n.replace(/</g,'&lt;')}</span>?</p>`,[{t:'Cancel'},{t:'Delete',on:1,fn:()=>{PS.list.splice(PS.idx,1);PS.idx=0;loadPreset(0);}}]);
}
function exportDlg(win){
 const txt=JSON.stringify({studio87:'preset',product:NAME,name:PS.list[PS.idx].n,params:snapshot()});
 openDlg(win,`<h3>Export preset</h3><p>Copy this text and keep it anywhere. Import it later to load the preset.</p><textarea readonly id="ext">${txt.replace(/</g,'&lt;')}</textarea>`,
  [{t:'Copy',fn:b=>{try{navigator.clipboard.writeText(txt);}catch(e){} const t=b.querySelector('#ext'); t.select(); return false;}},{t:'Close',on:1}]);
}
function importDlg(win){
 openDlg(win,`<h3>Import preset</h3><p>Paste exported preset text. Unknown fields are ignored and values are checked.</p><textarea id="imt"></textarea><p id="imm" class="hl"></p>`,
  [{t:'Cancel'},{t:'Import',on:1,fn:b=>{
   try{ const o=JSON.parse(b.querySelector('#imt').value); const q=cleanImport(o.params); if(!q) throw 0;
    PS.list.push({n:String(o.name||'Imported').slice(0,28),p:q,user:true}); loadPreset(PS.list.length-1);
   }catch(e){ b.querySelector('#imm').textContent='That text is not a valid preset.'; return false; }
  }}]);
}

/* ===== header and footer ===== */
function buildHeader(win){
 const h=mk('div','hdr');
 h.innerHTML=`<div class="brand">${logoCC(36)}<div><div class="bn nm">${NAME}</div><div class="bs">Studio 87 &nbsp; v0.1.0</div></div></div>
 <div class="pbar"><button class="b" data-pv="-1" data-tip="Previous preset" aria-label="Previous preset">&#8249;</button><div class="pname" data-tip="Click to open the preset list. Double click to rename." tabindex="0"></div><button class="b" data-pv="1" data-tip="Next preset" aria-label="Next preset">&#8250;</button>
 <button class="b" data-a="save" data-tip="Save your settings as a preset. You choose whether to overwrite or save as new.">Save</button><button class="b" data-a="more" data-tip="Rename, delete, export or import presets.">More</button></div>
 <div class="sp"></div>
 <button class="b" data-a="guide" data-tip="Shows the controls and shortcuts.">Guide</button><button class="b" data-a="set" data-tip="Info bubbles, power saving and colour scheme.">Settings</button><button class="b" data-a="about" data-tip="About Studio 87, licence and support.">About &amp; Support</button><button class="b zoomb" data-tip="Window size. Double click a wood side to reset.">100%</button>`;
 const pn=h.querySelector('.pname'); let menu=null;
 const close=()=>{if(menu){menu.remove();menu=null;}};
 const upd=()=>{const c=PS.list[PS.idx]; pn.textContent=c.n+(isModified()?' *':'')+(c.user?'  (yours)':'');};
 presetUI.push(upd); upd();
 const openList=()=>{
  if(menu){close();return;}
  menu=mk('div','menu'); const f=PS.list.filter(x=>!x.user), u=PS.list.filter(x=>x.user);
  menu.appendChild(mk('div','mh','Factory'));
  PS.list.forEach((x,i)=>{ if(x.user) return; const b=mk('button',i===PS.idx?'on':'',x.n); b.onclick=()=>{close();loadPreset(i);}; menu.appendChild(b); });
  if(u.length){ menu.appendChild(mk('div','mh','Yours')); PS.list.forEach((x,i)=>{ if(!x.user) return; const b=mk('button',i===PS.idx?'on':'',x.n); b.onclick=()=>{close();loadPreset(i);}; menu.appendChild(b); }); }
  h.querySelector('.pbar').appendChild(menu); menu.style.left='36px';
 };
 pn.onclick=openList; pn.ondblclick=()=>{close();renameDlg(win);};
 pn.onkeydown=e=>{if(e.key==='Enter')openList();};
 h.addEventListener('click',e=>{
  const b=e.target.closest('button'); if(!b) return;
  if(b.dataset.pv){close();loadPreset(PS.idx+(+b.dataset.pv));return;}
  const a=b.dataset.a; if(!a) return;
  if(a==='save'){close();savePresetDlg(win);}
  else if(a==='more'){
   if(menu){close();return;}
   menu=mk('div','menu'); [['Rename',()=>renameDlg(win)],['Delete',()=>deletePreset(win)],['Export',()=>exportDlg(win)],['Import',()=>importDlg(win)]].forEach(([t,f])=>{const x=mk('button','',t);x.onclick=()=>{close();f();};menu.appendChild(x);});
   h.querySelector('.pbar').appendChild(menu); menu.style.left='auto'; menu.style.right='0';
  }
  else if(a==='guide') guideDlg(win); else if(a==='set') settingsDlg(win); else if(a==='about') aboutDlg(win);
 });
 document.addEventListener('pointerdown',e=>{ if(menu&&!h.contains(e.target)) close(); });
 return h;
}
function guideDlg(win){
 openDlg(win,`<h3>Guide</h3><ul>
 <li><span class="hl">Pink</span> in the displays is what the clipper cuts off. The ghost outline is the signal before clipping.</li>
 <li>Drag a knob up or down. Hold Shift for fine steps. Double click to reset. Arrow keys and mouse wheel also work.</li>
 <li>Drag the pink ceiling line or the handles on the curve and the knobs follow.</li>
 <li><span class="hl">Auto</span> finds the In level for a loudness goal at your ceiling.</li>
 <li>The scope can run in time or synced to the host tempo (Sync). Pick a longer window to slow it down. Settings switches the view and the colour scheme.</li>
 <li>Clipping is clean by default. <span class="hl">Warm</span> is the optional colour.</li>
 <li><span class="hl">Bypass</span> compares with the original. <span class="hl">Match</span> levels the bypassed sound so you compare tone, not volume.</li>
 <li>Click the meters to clear the clip lights. Double click a wood side to reset the window size.</li></ul>`);
}
function settingsDlg(win){
 const VN={scope:'Scope',curve:'Curve',loop:'Loop'}; const vopts=Object.keys(VN).map(k=>`<option value="${k}"${win.view===k?' selected':''}>${VN[k]}</option>`).join('');
 const opts=Object.keys(LOOKS).map(k=>`<option value="${k}"${win.look===k?' selected':''}>${LOOKS[k].name}</option>`).join('');
 openDlg(win,`<h3>Settings</h3>
 <div class="setrow"><span>Info bubbles</span><button class="b ${S.tips?'on':''}" id="s1">${S.tips?'On':'Off'}</button></div>
 <div class="setrow"><span>Power saving (slower drawing)</span><button class="b ${S.power?'on':''}" id="s2">${S.power?'On':'Off'}</button></div>
 <div class="setrow"><span>Colour scheme</span><select id="s3" style="width:210px">${opts}</select></div>
 <div class="setrow"><span>View</span><select id="s4" style="width:210px">${vopts}</select></div>
 <p>Colour scheme and view are saved with the plugin settings, not with presets. All views control the same plugin.</p>`,[{t:'Close',on:1}],b=>{
  b.querySelector('#s1').onclick=e=>{S.tips=!S.tips;e.target.textContent=S.tips?'On':'Off';e.target.classList.toggle('on',S.tips);};
  b.querySelector('#s2').onclick=e=>{S.power=!S.power;e.target.textContent=S.power?'On':'Off';e.target.classList.toggle('on',S.power);};
  b.querySelector('#s3').onchange=e=>applyLook(win,e.target.value);
  b.querySelector('#s4').onchange=e=>win.setView(e.target.value);
 });
}
function aboutDlg(win){
 openDlg(win,`<h3>About &amp; Support</h3><div style="display:flex;justify-content:center;margin:4px 0">${logoCC(64)}</div><ul>
 <li><span class="nm hl">${NAME}</span> by Studio 87, version 0.1.0.</li>
 <li>Free and open source, licence AGPL-3.0-or-later. Collects nothing and makes no network calls.</li>
 <li>Your presets live in your user data folder under Studio 87, in a folder named after the plugin. Uninstalling keeps them unless you choose to delete them.</li>
 <li>If you like it, you can leave a tip on Ko-fi. Nothing is locked and nothing nags.</li></ul>
 <p><a href="https://ko-fi.com/studio87" target="_blank" rel="noopener">ko-fi.com/studio87</a></p>
 <p><a class="b" href="studio87://open?product=ClipperClaw" data-tip="Opens Studio 87 Gear Updater to check this plugin for updates. Nothing is sent anywhere. If it is not installed, the GitHub page opens instead." style="display:inline-block;text-decoration:none;margin-right:8px">Open Studio 87 Gear Updater</a><a class="b" href="https://github.com/SpeakingColors/ClipperClaw" target="_blank" rel="noopener" data-tip="Opens this plugin&#39;s home page on GitHub in your browser. Nothing is sent by the plugin." style="display:inline-block;text-decoration:none;margin-right:8px">Open on GitHub</a></p>`);
}
function buildFooter(win){
 const f=mk('div','ftr'); f.style.display='none';
 f.innerHTML=`<button class="b" data-tip="Cycles the window size: 75%, 100%, 125%, 150%. Drag any edge or corner to resize. Double click a wood side to reset.">100%</button>`;
 win.zoomBtn=win.el.querySelector('.zoomb'); win.sizeRO={};
 return f;
}

/* ===== controls ===== */
function polar(cx,cy,r,deg){const a=deg*Math.PI/180;return [cx+r*Math.cos(a),cy+r*Math.sin(a)];}
function arcPath(cx,cy,r,a0,a1){const [x0,y0]=polar(cx,cy,r,a0),[x1,y1]=polar(cx,cy,r,a1);return `M${x0.toFixed(2)} ${y0.toFixed(2)} A${r} ${r} 0 ${a1-a0>180?1:0} 1 ${x1.toFixed(2)} ${y1.toFixed(2)}`;}
function knob(key){
 const d=PD[key], el=mk('div','kn'); el.tabIndex=0; el.setAttribute('data-tip',d.tip); el.setAttribute('role','slider'); el.setAttribute('aria-label',d.label);
 el.innerHTML=`<svg width="58" height="54" viewBox="0 0 58 54"><circle cx="29" cy="28" r="17" fill="var(--pn2)" stroke="var(--ln)" stroke-width="1.5"/><path d="${arcPath(29,28,23,135,405)}" fill="none" stroke="var(--ln)" stroke-width="4" stroke-linecap="round"/><path class="va" fill="none" stroke="var(--knob)" stroke-width="4" stroke-linecap="round"/><line class="pt" stroke="var(--ptr)" stroke-width="2.5" stroke-linecap="round"/></svg><div class="kv"></div><div class="kl">${d.label}</div>`;
 const va=el.querySelector('.va'), pt=el.querySelector('.pt'), kv=el.querySelector('.kv');
 bind(key,v=>{
  const t=(v-d.min)/(d.max-d.min), a=135+270*t; const [x0,y0]=polar(29,28,6,a),[x1,y1]=polar(29,28,14,a);
  va.setAttribute('d',t<=0.001?'':arcPath(29,28,23,135,Math.max(135.5,a))); pt.setAttribute('x1',x0);pt.setAttribute('y1',y0);pt.setAttribute('x2',x1);pt.setAttribute('y2',y1);
  kv.textContent=d.fmt(v); el.setAttribute('aria-valuenow',v);
 });
 let sy=0,sv=0,drag=false;
 el.addEventListener('pointerdown',e=>{drag=true;sy=e.clientY;sv=P[key];el.setPointerCapture(e.pointerId);el.focus();});
 el.addEventListener('pointermove',e=>{if(!drag)return;const sc=(e.shiftKey?700:170);setP(key,sv+(sy-e.clientY)/sc*(d.max-d.min));});
 el.addEventListener('pointerup',()=>drag=false); el.addEventListener('pointercancel',()=>drag=false);
 el.addEventListener('dblclick',()=>setP(key,d.def));
 el.addEventListener('wheel',e=>{e.preventDefault();setP(key,P[key]+(e.deltaY<0?1:-1)*(d.max-d.min)*(e.shiftKey?0.004:0.02));},{passive:false});
 el.addEventListener('keydown',e=>{const s=(d.max-d.min)*(e.shiftKey?0.005:0.02); if(e.key==='ArrowUp'||e.key==='ArrowRight'){setP(key,P[key]+s);e.preventDefault();} if(e.key==='ArrowDown'||e.key==='ArrowLeft'){setP(key,P[key]-s);e.preventDefault();}});
 return el;
}
function fader(key){
 const d=PD[key], el=mk('div','fad'); el.tabIndex=0; el.setAttribute('data-tip',d.tip); el.setAttribute('role','slider'); el.setAttribute('aria-label',d.label);
 el.innerHTML=`<div class="fl">${d.label}</div><div class="ft"><div class="ff"></div><div class="fh"></div></div><div class="fv"></div>`;
 const ff=el.querySelector('.ff'), fh=el.querySelector('.fh'), fv=el.querySelector('.fv'), ft=el.querySelector('.ft');
 bind(key,v=>{const t=(v-d.min)/(d.max-d.min);ff.style.width=(t*100)+'%';fh.style.left=(t*100)+'%';fv.textContent=d.fmt(v);});
 let drag=false; const mv=e=>{const r=ft.getBoundingClientRect();setP(key,d.min+clamp((e.clientX-r.left)/r.width,0,1)*(d.max-d.min));};
 el.addEventListener('pointerdown',e=>{drag=true;el.setPointerCapture(e.pointerId);el.focus();mv(e);});
 el.addEventListener('pointermove',e=>{if(drag)mv(e);}); el.addEventListener('pointerup',()=>drag=false); el.addEventListener('pointercancel',()=>drag=false);
 el.addEventListener('dblclick',()=>setP(key,d.def));
 el.addEventListener('keydown',e=>{const s=(d.max-d.min)*(e.shiftKey?0.005:0.02); if(e.key==='ArrowRight'||e.key==='ArrowUp'){setP(key,P[key]+s);e.preventDefault();} if(e.key==='ArrowLeft'||e.key==='ArrowDown'){setP(key,P[key]-s);e.preventDefault();}});
 return el;
}
function seg(key,labels,title,tip){
 const w=mk('div','segw'); w.innerHTML=`<div class="kl">${title}</div>`; const s=mk('div','seg'); w.appendChild(s); w.setAttribute('data-tip',tip);
 const bs=labels.map((t,i)=>{const b=mk('button','b',t);b.type='button';b.onclick=()=>setP(key,i);s.appendChild(b);return b;});
 bind(key,v=>bs.forEach((b,i)=>b.classList.toggle('on',i===v)));
 return w;
}
function toggle(key,label,tip){
 const b=mk('button','b',label); b.type='button'; b.setAttribute('data-tip',tip); b.onclick=()=>setP(key,P[key]?0:1,true); bind(key,v=>{b.classList.toggle('on',!!v);}); return b;
}
const SHAPE_TIP='Smooth (default) is clean and transparent: it rounds the corner using Knee. Hard cuts flat at the ceiling. Warm is the colour option: it bends the whole signal like soft saturation, so it changes the tone.';
const OS_TIP='Oversampling runs the clipper at a higher rate to reduce harsh digital buzz. Higher costs more CPU.';
const shapeSeg=()=>seg('shape',['Hard','Smooth','Warm'],'Shape',SHAPE_TIP);
const osSeg=()=>seg('os',['Off','2x','4x','8x'],'Oversample',OS_TIP);
