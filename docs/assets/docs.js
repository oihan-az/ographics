(() => {
'use strict';
const $=q=>document.querySelector(q), $$=q=>Array.from(document.querySelectorAll(q));
const html=document.documentElement, {root,page,group}=html.dataset, pages=window.omegaDocs;
function el(tag,text,parent){
 const item=document.createElement(tag);
 if(text)item.textContent=text;
 if(parent)parent.append(item);
 return item;
}
function link(parent,label,path){
 const a=el('a',label,parent);
 a.href=root+path;
 return a;
}
const theme=$('.theme');
function themeTitle(){
 theme.title='Switch to '+(html.dataset.theme==='dark'?'light':'dark')+' theme';
 theme.setAttribute('aria-label',theme.title);
}
themeTitle();
theme.onclick=()=>{
 html.dataset.theme=html.dataset.theme==='dark'?'light':'dark';
 themeTitle();
 try{localStorage.setItem('oa-theme',html.dataset.theme)}catch{}
};

$$('dialog').forEach(d=>d.addEventListener('click',e=>{if(e.target===d)d.close()}));

function reveal(){
 const target=document.getElementById(location.hash.slice(1));
 if(target?.matches('details.pending'))target.open=true;
}
window.addEventListener('hashchange',reveal);reveal();
const tree=$('#tree'),menu=$('.menubtn');
function showMenu(open){
 if(!tree)return;
 tree.classList.toggle('show',open);
 menu.setAttribute('aria-expanded',String(open));
}
if(tree){
 const collections=new Map(), subgroups=new Map();
 for(const p of pages){
  if(!collections.has(p.group)){
   const box=el('details','',tree);
   box.open=p.group===group||p.group==='Overview';
   el('summary',p.group,box);
   collections.set(p.group,box);
  }
  let container=collections.get(p.group);
  const trail=p.trail||[];
  let branch=p.group;
  for(const name of trail){
   branch+='/'+name;
   if(!subgroups.has(branch)){
    const nested=el('details','',container);
    nested.className='sub';
    el('summary',name,nested);
    subgroups.set(branch,nested);
   }
   container=subgroups.get(branch);
   if(p.path===page)container.open=true;
  }
  const short=p.title===p.group||p.title===trail[trail.length-1];
  const a=link(container,short?'Overview':p.title,p.path);
  if(p.path===page)a.setAttribute('aria-current','page');
 }
 menu.onclick=()=>showMenu(!tree.classList.contains('show'));
 document.addEventListener('click',e=>{if(!tree.contains(e.target)&&!menu.contains(e.target))showMenu(false)});
 const pager=$('#pager'),i=pages.findIndex(p=>p.path===page);
 if(pager && i>=0)for(const j of [i-1,i+1]){
  const p=pages[j];if(!p)continue;
  const a=link(pager,'',p.path);
  el('small',j<i?'← Previous':'Next →',a);el('span',p.title,a);
 }
 const outline=$('#outline'),heads=$$('main h2[id]').filter(h=>h.id!=='contents');
 if(outline&&heads.length){
  el('b','On this page',outline);
  const links=heads.map(h=>{
   const a=el('a',h.textContent,outline);a.href='#'+h.id;return a;
  });
  const update=()=>{
   let pos=0;heads.forEach((h,i)=>{if(h.getBoundingClientRect().top<=120)pos=i});
   links.forEach((a,i)=>a.classList.toggle('active',i===pos));
  };
  window.addEventListener('scroll',update,{passive:true});update();
 }

}
html.classList.add('js');
const status=$('#status');
if(status){
 for(const p of pages){
  if(!p.gaps.length)continue;
  const block=el('details','',status);
  block.className='pending';
  el('summary',p.title+' · '+p.gaps.length,block);
  const list=el('ul','',block);
  for(const [id,title] of p.gaps)link(el('li','',list),title,p.path+'#'+id);
 }
 if(!status.children.length)el('p','All indexed media slots are filled.',status);
}
const finder=$('#finder'),query=finder.querySelector('input'),results=finder.querySelector('#results,#finder-results');
function search(){
 const term=query.value.trim().toLowerCase(),words=term.split(/\s+/);
 const matches=[];
 for(const p of pages){
  const t=p.title.toLowerCase(),intro=(p.group+' '+(p.trail||[]).join(' ')+' '+p.intro).toLowerCase();
  const has=s=>words.every(w=>s.includes(w));
  if(!term||has(t+' '+intro))matches.push([t===term?0:has(t)?1:3,p.title,p.group,p.path]);
  if(term)for(const [id,title] of p.sections){
   const s=title.toLowerCase();
   if(has(t+' '+s)&&!has(t))matches.push([has(s)?2:4,title,p.title,p.path+'#'+id]);
  }
 }
 results.replaceChildren();
 for(const [,title,sub,path] of matches.sort((a,b)=>a[0]-b[0])){
  const a=link(results,'',path);
  el('small',sub,a);el('span',title,a);a.onclick=()=>finder.close();
 }
 if(!matches.length)el('p','No results. Try “shadow”, “asset” or “fog”.',results);
 results.scrollTop=0;
}
function openSearch(){
 showMenu(false);finder.showModal();query.value='';search();query.focus();
}
$('.searchbtn').onclick=openSearch;
finder.querySelector('button').onclick=()=>finder.close();
query.oninput=search;
document.addEventListener('keydown',e=>{
 if(e.key==='Escape')showMenu(false);
 if(finder.open){
  if(e.target===query&&e.key==='Enter')results.querySelector('a')?.click();
  if(['ArrowDown','ArrowUp'].includes(e.key)){
   e.preventDefault();const links=Array.from(results.querySelectorAll('a')),i=links.indexOf(document.activeElement);
   (links[i+(e.key==='ArrowDown'?1:-1)]||query).focus();
  }
 }else if((e.key==='/'||(e.key==='k'&&(e.ctrlKey||e.metaKey)))&&!e.target.matches('input,textarea,select')){
  e.preventDefault();openSearch();
 }
});
for(const box of $$('.lab')){
 const key=box.dataset.lab,out=box.lastElementChild;
 function recalc(){
  const [a,b,t]=Array.from(box.querySelectorAll('input'),n=>{
   n.previousElementSibling.textContent=n.value;return Number(n.value);
  });
  let value=0;
  if(key==='ibl'){
   value=a;
   out.textContent='Selected mip level   '+(a*(b-1)).toFixed(2)+' of '+(b-1);
  }else if(key==='rough'){
   value=Math.min(1,Math.max(.04,Math.sqrt(a*a+b)));
   out.textContent='Filtered roughness   '+value.toFixed(3);
  }else if(key==='exposure'){
   const target=Math.max(.03,Math.min(12,.18/2**a));
   const next=target+(b-target)*Math.exp(-(target > b ? .5 : 1.5)*t);
   value=next/12;
   out.textContent='Target   '+target.toFixed(3)+'    ·    Adapted exposure   '+next.toFixed(3);
  }else if(key==='dither'){
   value=Math.min(1,Math.max(0,a+(b-.5)/255));
   out.textContent='Without dither   '+Math.round(a*255)+'   ·   With dither   '+Math.round(value*255)+'   /   255';
  }
  box.querySelector('.meter div').style.width=(value*100)+'%';
 }
 box.addEventListener('input',recalc);recalc();
}
})();


/* Graphics documentation. Keep all views readable when scripts are disabled. */
(()=>{
'use strict';
const all=(sel,root=document)=>Array.from(root.querySelectorAll(sel));
const resources=document.getElementById('frame-resources');
if(resources){
 const list=all('tbody tr',resources);
 const nav=document.createElement('div'),detail=document.createElement('p');
 nav.className='om-options';
 nav.setAttribute('role','group');
 nav.setAttribute('aria-label','Trace a resource through the PBR pipeline');
 detail.setAttribute('aria-live','polite');
 const choices=[
  ['All features',[], ''],
  ['Sky',['Atmosphere','Skybox'],'Follow sky radiance to the background. Skybox uses opaque depth to keep surfaces in front.'],
  ['Reflections',['Atmosphere','Env. Prefilter','BRDF LUT Gen.','PBR Opaque'],'Follow the specular environment contribution to a visible surface. The BRDF lookup also depends on the view angle.'],
  ['Shadows',['Light Data Sync','Shadow Map Gen.','Shadow Data Sync','PBR Opaque','Volumetric Fog'],'Compare the two consumers of the same visibility data. A blocked light affects both the surface and the air.'],
  ['Display',['Volumetric Fog','Auto Exposure','Tone Mapping','Dithering'],'Follow the composed HDR frame to display color. Exposure affects the tone curve input. Dither acts on the encoded result.']
 ];
 const buttons=choices.map(([label,features,description],i)=>{
  const b=document.createElement('button');
  b.type='button';b.textContent=label;b.setAttribute('aria-pressed',String(i===0));
  b.onclick=()=>{
   for(const tr of list)tr.hidden=features.length>0&&!features.includes(tr.cells[0].textContent.trim());
   buttons.forEach(item=>item.setAttribute('aria-pressed',String(item===b)));
   detail.textContent=description;
  };
  nav.appendChild(b);return b;
 });
 resources.before(nav,detail);
}
for(const box of all('.om-sequence')){
 const steps=all(':scope > .om-step',box);
 const nav=document.createElement('div');
 nav.className='om-options';
 nav.setAttribute('role','group');
 nav.setAttribute('aria-label',box.dataset.label);
 const controls=steps.map((step,i)=>{
  const b=document.createElement('button');
  b.type='button';
  b.textContent=step.dataset.option;
  b.addEventListener('click',()=>pick(i));
  nav.appendChild(b);
  return b;
 });
 function pick(index){
  steps.forEach((step,i)=>{
   step.hidden=index!==i;
   controls[i].setAttribute('aria-pressed',String(i===index));
   if(step.hidden)all('video',step).forEach(v=>v.pause());
  });
 }
 box.prepend(nav);
 box.classList.add('om-ready');
 pick(0);
 function follow(){
  const target=document.getElementById(location.hash.slice(1));
  if(!target||!box.contains(target))return;
  const n=steps.findIndex(s=>s.contains(target));
  if(n<0)return;
  pick(n);
  target.scrollIntoView({block:'start'});
 }
 window.addEventListener('hashchange',follow);follow();
}
const clamp=v=>Math.max(0,Math.min(1,v));
const rad=v=>Math.PI*v/180;
const blue='var(--plot-blue)',gold='var(--plot-gold)',teal='var(--plot-teal)',gray='var(--strong-border)';
const line=(x,y,X,Y,c=gray,w=1,dash='')=>'<line x1="'+x+'" y1="'+y+'" x2="'+X+'" y2="'+Y+'" stroke="'+c+'" stroke-width="'+w+'" stroke-dasharray="'+dash+'"/>';
const label=(x,y,s,a='middle',c='var(--muted)')=>'<text x="'+x+'" y="'+y+'" text-anchor="'+a+'" fill="'+c+'" font-size="15">'+s+'</text>';
const dot=(x,y,c)=>'<circle cx="'+x+'" cy="'+y+'" r="4.3" fill="'+c+'"/>';
function svg(body,desc){return '<svg viewBox="0 0 510 206" role="img" aria-label="'+desc+'">'+body+'</svg>'}
function plot(fn,pos,xtext,ytext,xtop,reference){
 const X=u=>49+441*u,Y=u=>158-115*u;
 let body=label(49,21,ytext,'start','currentColor');
 for(const n of [0,.5,1]){
  body+=line(49,Y(n),490,Y(n))+label(38,Y(n)+5,n,'end')+line(X(n),43,X(n),158);
  body+=label(X(n),177,+(xtop*n).toFixed(2));
 }
 const trace=(f,c,d='')=>'<polyline points="'+Array.from({length:301},(_,i)=>X(i/300)+','+Y(f(i/300))).join(' ')+'" fill="none" stroke="'+c+'" stroke-width="2.5" stroke-dasharray="'+d+'"/>';
 if(reference)body+=trace(reference,blue,'6 4');
 body+=trace(fn,teal)+line(X(pos),43,X(pos),158,gold,1.3,'4 3')+dot(X(pos),Y(fn(pos)),gold)+label(270,201,xtext);
 return svg(body,ytext+' versus '+xtext);
}
function compute(kind,a,b,c){
 let body='',answer='';
 if(kind==='alpha'){
  const product=a*b/100;
  const keep=product>=c;
  body=label(20,33,'Evaluated alpha','start')+label(490,33,'Cutoff '+c+'%','end',gold);
  body+=line(20,92,490,92,gray,32)+line(20,92,20+4.7*product,92,keep?teal:blue,32);
  body+=line(20+4.7*c,53,20+4.7*c,130,gold,3)+label(20,157,'0%','start')+label(490,157,'100%','end');
  body=svg(body,'Alpha product and cutoff');
  answer=product.toFixed(2)+'% alpha · '+(keep?'Kept':'Discarded')+' at '+c+'% cutoff';
 }else if(kind==='rough'){
  const authored=u=>u*b;
  const effective=u=>Math.max(.04,clamp(Math.sqrt(authored(u)**2+c)));
  const x=a/100,A=authored(x),F=effective(x);
  body=plot(effective,x,'Roughness factor (%)','Roughness · dashed authored / solid effective',100,authored);
  answer='Authored '+A.toFixed(3)+' · Effective '+F.toFixed(3)+' · AA delta '+Math.max(0,F-Math.max(.04,A)).toFixed(3);
 }else if(kind==='spot'){
  const ci=Math.cos(rad(a/2)),co=Math.cos(rad(b/2));
  const w=clamp((Math.cos(rad(c))-co)/Math.max(.0001,ci-co));
  const pos=(theta,r)=>[48+r*Math.cos(rad(theta)),103-r*Math.sin(rad(theta))];
  function sector(deg,color){
   const t=deg/2;
   return '<path d="M48 103 L'+pos(t,96).join(' ')+' A96 96 0 0 1 '+pos(-t,96).join(' ')+' Z" fill="'+color+'" fill-opacity=".12" stroke="'+color+'" stroke-width="1.8"/>';
  }
  body=sector(b,blue)+sector(a,teal)+line(48,103,182,103,gray,1.5,'3 4')+line(48,103,...pos(c,96),gold,2,'5 3')+dot(...pos(c,96),gold);
  body+=label(222,47,'Inner edge   '+(a/2).toFixed(2)+'°','start',teal)+label(222,76,'Outer edge   '+(b/2).toFixed(2)+'°','start',blue)+label(222,105,'Test ray   '+c+'°','start',gold);
  body+=line(222,142,478,142,gray,12)+line(222,142,222+256*w,142,gold,12)+label(222,170,'0','start')+label(478,170,'1','end');
  body=svg(body,'Spotlight cross-section and angular weight');
  answer='Angular weight '+w.toFixed(3)+' · '+(c<=a/2?'Inside the inner cone':c>=b/2?'Outside the cone':'In the transition');
 }else if(kind==='point'){
  const weight=d=>clamp(1-(d/a)**2)**2/Math.max(d*d,.0001);
  body=plot(u=>clamp(1-(30*u/a)**2)**2,b/30,'Distance (world units)','Range window before inverse-square falloff',30);
  answer='Window '+(clamp(1-(b/a)**2)**2).toFixed(4)+' · Combined weight '+weight(b).toFixed(5);
 }else if(kind==='density'){
  const f=u=>Math.exp(-20*u/b);
  body=plot(f,a/20,'Altitude (km)','Relative density',20);
  answer='Relative density '+(f(a/20)*100).toFixed(1)+'% of sea-level density';
 }else if(kind==='mip'){
  const level=a*(b-1),lo=Math.floor(level),hi=Math.min(b-1,lo+1),t=level-lo;
  for(let i=0;i<b;i++){
   const x=28+454*i/(b-1);
   const v=i===lo?1-t:i===hi?t:0;
   body+=line(x,145,x,41,gray,13)+line(x,145,x,145-104*v,i===lo?teal:gold,13)+label(x,170,i);
  }
  body=svg(label(25,21,'Blend weight by mip level','start')+body,'Mip level blend weights');
  answer='LOD '+level.toFixed(2)+' · Level '+lo+' at '+(100*(1-t)).toFixed(1)+'%'+(t>0?' · Level '+hi+' at '+(100*t).toFixed(1)+'%':'');
 }
 return [body,answer];
}
for(const box of all('.om-lab')){
 const inputs=all('input',box),outputs=all('output',box);
 function update(changed){
  if(box.dataset.calc==='spot'){
   const [i,o]=inputs;
   if(+o.value-Number(i.value)<.09999){
    if(changed===o)i.value=(+o.value-.1).toFixed(1);
    else o.value=(+i.value+.1).toFixed(1);
   }
  }
  inputs.forEach((el,k)=>{
   const txt=el.value+el.dataset.unit;
   outputs[k].textContent=txt;
   el.setAttribute('aria-valuetext',txt);
  });
  const [chart,result]=compute(box.dataset.calc,...inputs.map(el=>Number(el.value)));
  box.querySelector('.om-plot').innerHTML=chart;
  box.querySelector('.om-answer').textContent=result;
 }
 box.addEventListener('input',e=>update(e.target));
 box.querySelector('button').onclick=()=>{inputs.forEach(el=>el.value=el.defaultValue);update()};
 update();box.classList.add('om-ready');
}
for(const button of all('.om-reset-old')){
 const block=button.previousElementSibling;
 const controls=all('input,select',block);
 const initial=controls.map(el=>[el.value,el.checked]);
 button.onclick=()=>controls.forEach((el,i)=>{
  el.value=initial[i][0];if(el.type==='checkbox'||el.type==='radio')el.checked=initial[i][1];
  el.dispatchEvent(new Event('input',{bubbles:true}));el.dispatchEvent(new Event('change',{bubbles:true}));
 });
}
})();

