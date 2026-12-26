/* Article-specific interactive models. */
(() => {
"use strict";
const {B,G,T,P,GRAY,clamp,frac,rad,format,lin,esc,svg,line,text,circle,chart,mount,S,curve,pct}=window.OmegaPlots;
const models={};
models.depth_distribution=root=>mount(root,[S('b','Distribution',1,0,2,.01),S('near','Near depth',.1,.05,2,.05),S('far','Far depth',100,10,250,1),S('n','Depth slices',64,16,256,1)],(s,v,m)=>{const q=s.b*Math.log(s.far/s.near);const F=u=>q<1e-3?u:Math.expm1(q*u)/Math.expm1(q);const depth=u=>s.near+(s.far-s.near)*F(u);v.innerHTML='<div class="subplot"></div><div class="strip"></div>';chart(v.firstChild,[curve('Linear reference',i=>s.near+(s.far-s.near)*i/s.n,GRAY,true),curve('Selected distribution',i=>depth(i/s.n))],{xmin:0,xmax:s.n,ymin:s.near,ymax:s.far,xlabel:'Slice coordinate',ylabel:'Camera-space depth'});let o='';for(const [row,f] of [[0,1],[1,.1]]){const y=20+row*64,far=s.near+(s.far-s.near)*f,X=d=>42+(d-s.near)/(far-s.near)*638;o+=text(42,y-5,row?'First 10% of depth range':'Full depth range','start');o+=`<rect class="plot-bg" x="42" y="${y}" width="638" height="24"/>`;for(let i=0;i<s.n;i++){const lo=depth(i/s.n),hi=depth((i+1)/s.n);if(lo>=far)break;const l=X(lo),r=X(Math.min(far,hi));o+=`<rect x="${l}" y="${y}" width="${Math.max(0,r-l)}" height="24" fill="${B}" opacity="${i%2?.28:.12}"/>`+line(l,y,l,y+24,B);}o+=text(42,y+39,format(s.near),'start')+text(680,y+39,format(far),'end');}v.lastChild.innerHTML=svg(o,720,139,'Depth slice strips');const nearHalf=q<1e-3?.5:Math.log1p(.5*Math.expm1(q))/q;m([['First slice',format(depth(1/s.n)-s.near,5)+' units'],['Last slice',format(s.far-depth(1-1/s.n),5)+' units'],['Slices in near half',pct(nearHalf)]]);});

for(const root of document.querySelectorAll('[data-model]')){
 try { const model=models[root.dataset.model]; if(!model) throw new Error('Unknown visualization'); model(root); }
 catch(error){root.hidden=true;const fallback=root.nextElementSibling;if(fallback?.classList.contains('static-fallback'))fallback.style.display='block';console.error(error);}
}
})();
