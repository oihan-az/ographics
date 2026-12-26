/* Article-specific interactive models. */
(() => {
"use strict";
const {B,G,T,P,GRAY,clamp,frac,rad,format,lin,esc,svg,line,text,circle,chart,mount,S,curve,pct}=window.OmegaPlots;
const models={};
models.shadow_penumbra=root=>mount(root,[S('blocker','Blocker distance',5,.5,20,.5),S('radius','Emitter radius',.05,0,1,.01),S('angular','Directional angular radius',.05,0,.2,.005)],(s,v,m)=>{const f=d=>Math.max(0,d-s.blocker)*s.radius/s.blocker,dir=d=>Math.max(0,d-s.blocker)*Math.tan(s.angular),end=40;chart(v,[curve('Finite emitter (radius)',f,B),curve('Directional angular emitter',dir,T)],{xmin:0,xmax:end,ymax:Math.max(.1,f(end),dir(end)),xlabel:'Receiver distance from light (units)',ylabel:'Penumbra radius (units)',markers:[{x:s.blocker,color:G}]});m([['Finite source at receiver 40',format(f(end),3)+' units'],['Angular source at receiver 40',format(dir(end),3)+' units']]);});

for(const root of document.querySelectorAll('[data-model]')){
 try { const model=models[root.dataset.model]; if(!model) throw new Error('Unknown visualization'); model(root); }
 catch(error){root.hidden=true;const fallback=root.nextElementSibling;if(fallback?.classList.contains('static-fallback'))fallback.style.display='block';console.error(error);}
}
})();
