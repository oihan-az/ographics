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
  const section=p.path.includes('/foundations/')?'Foundations':p.path.includes('/math/')?'Mathematics':
   p.group==='Rendering Modules'&&p.path!=='rendering/modules.html'?'Omega PBR':'';
  if(section){
   if(!subgroups.has(section)){
    const nested=el('details','',container);
    nested.className='sub';
    nested.open=section==='Omega PBR'?group===p.group:page.split('/')[1]===p.path.split('/')[1];
    el('summary',section,nested);
    subgroups.set(section,nested);
   }
   container=subgroups.get(section);
  }
  const a=link(container,p.title===p.group||p.title===section?'Overview':p.title,p.path);
  if(p.path===page)a.setAttribute('aria-current','page');
 }
 menu.onclick=()=>showMenu(!tree.classList.contains('show'));
 document.addEventListener('click',e=>{if(!tree.contains(e.target)&&!menu.contains(e.target))showMenu(false)});
 const pager=$('#pager'),i=pages.findIndex(p=>p.path===page);
 for(const j of [i-1,i+1]){
  const p=pages[j];if(!p)continue;
  const a=link(pager,'',p.path);
  el('small',j<i?'← Previous':'Next →',a);el('span',p.title,a);
 }
 const outline=$('#outline'),heads=$$('main h2[id]').filter(h=>h.id!=='contents');
 if(heads.length){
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
const finder=$('#finder'),query=finder.querySelector('input'),results=$('#results');
function search(){
 const term=query.value.trim().toLowerCase(),words=term.split(/\s+/);
 const matches=[];
 for(const p of pages){
  const t=p.title.toLowerCase(),intro=(p.group+' '+p.intro).toLowerCase();
  const has=s=>words.every(w=>s.includes(w));
  if(!term||has(t+' '+intro))matches.push([t===term?0:has(t)?1:3,p.title,p.group,p.path]);
  if(term)for(const [id,title] of [...p.sections,...p.gaps]){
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
   e.preventDefault();const links=$$('#results a'),i=links.indexOf(document.activeElement);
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
