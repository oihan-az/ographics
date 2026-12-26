/* Article-specific interactive models. */
(() => {
"use strict";
const {B,G,T,P,GRAY,clamp,frac,rad,format,lin,esc,svg,line,text,circle,chart,mount,S,curve,pct}=window.OmegaPlots;
const models={};
models.temporal_accumulation=root=>mount(root,[S('a','Current-sample blend',.1,.01,1,.01)],(s,v,m)=>{v.innerHTML='<div class="subplots"><div></div><div></div></div>';const [a,b]=v.firstChild.children;chart(a,[curve('Absolute sample weight',k=>s.a*(1-s.a)**k)],{xmin:0,xmax:64,ymax:s.a,xlabel:'Sample age (frames)',ylabel:'Contribution',percent:true});chart(b,[curve('Step response',n=>1-(1-s.a)**n,T)],{xmin:0,xmax:60,xlabel:'Updates',ylabel:'New lighting',percent:true,markers:[{y:.9}]});m([['Current weight',pct(s.a)],['Ideal effective samples',format((2-s.a)/s.a,1)],['90% response',s.a===1?'1 frame':Math.ceil(Math.log(.1)/Math.log1p(-s.a))+' frames'],['99% response',s.a===1?'1 frame':Math.ceil(Math.log(.01)/Math.log1p(-s.a))+' frames']]);});

for(const root of document.querySelectorAll('[data-model]')){
 try { const model=models[root.dataset.model]; if(!model) throw new Error('Unknown visualization'); model(root); }
 catch(error){root.hidden=true;const fallback=root.nextElementSibling;if(fallback?.classList.contains('static-fallback'))fallback.style.display='block';console.error(error);}
}
})();
