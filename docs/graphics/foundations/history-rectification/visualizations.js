/* Article-specific interactive models. */
(() => {
"use strict";
const {B,G,T,P,GRAY,clamp,frac,rad,format,lin,esc,svg,line,text,circle,chart,mount,S,curve,pct}=window.OmegaPlots;
const models={};
models.variance_clipping=root=>mount(root,[S('mu','Neighborhood mean',.2,0,1,.005),S('sd','Measured deviation',.03,0,.4,.005),S('g','Clipping tolerance',1.5,0,5,.05),S('a','Current-sample blend',.1,0,1,.01),{...S('abs','Absolute floor',.00001,0,.05,.00001),decimals:6},S('rel','Relative floor',.05,0,.5,.005),S('h','Original history',.9,0,2,.01),S('c','Current sample',.2,0,2,.01)],(s,v,m)=>{
 const u=Math.max(s.sd,s.abs+s.rel*Math.abs(s.mu)),lo=Math.max(0,s.mu-s.g*u),hi=s.mu+s.g*u,clip=x=>clamp(x,lo,hi),end=Math.max(2,hi*1.1),after=(1-s.a)*clip(s.h)+s.a*s.c;
 chart(v,[curve('Uncorrected history',x=>x,GRAY,true),curve('Rectified history',clip,B),curve('Final accumulation',x=>(1-s.a)*clip(x)+s.a*s.c,T)],{xmin:0,xmax:end,ymax:Math.max(end,s.c),xlabel:'Original history (scattering units)',ylabel:'Scattering units',markers:[{x:lo,color:B},{x:hi,color:B},{x:s.h,color:G}]});
 m([['Effective deviation',format(u,6)],['Accepted interval',format(lo,5)+' – '+format(hi,5)],['Clipped history',format(clip(s.h),5)],['Without clipping',format((1-s.a)*s.h+s.a*s.c,5)],['With clipping',format(after,5)]]);
});
models.variance_response=root=>mount(root,[S('a','Current-sample blend',.1,.01,1,.01),S('g','Clipping tolerance',1.5,0,5,.05),S('mu','New illumination',.02,0,1,.01),S('sd','Measured deviation',.01,0,.3,.005),{...S('abs','Absolute floor',.00001,0,.02,.00001),decimals:6},S('rel','Relative floor',.05,0,.5,.005)],(s,v,m)=>{
 const u=Math.max(s.sd,s.abs+s.rel*s.mu),lo=Math.max(0,s.mu-s.g*u),hi=s.mu+s.g*u;let h=1;const rows=[[0,h]];for(let i=1;i<=60;i++){h=(1-s.a)*clamp(h,lo,hi)+s.a*s.mu;rows.push([i,h]);}const base=n=>s.mu+(1-s.mu)*(1-s.a)**n;
 chart(v,[curve('Fixed accumulation',base,GRAY,true),{name:'With variance clipping',color:T,points:rows}],{xmin:0,xmax:60,ymax:1,xlabel:'Frames after lighting change',ylabel:'Scattering intensity',markers:[{y:s.mu,color:G}]});m([['After one update, without clipping',format(base(1),5)],['After one update, with clipping',format(rows[1][1],5)],['New steady illumination',format(s.mu,5)]]);
});
models.variance_uncertainty=root=>mount(root,[S('sd','Measured deviation',.02,0,.2,.005),{...S('abs','Absolute floor',.00001,0,.1,.00001),decimals:6},S('rel','Relative floor',.05,0,.5,.005)],(s,v,m)=>{const f=x=>s.abs+s.rel*x;chart(v,[curve('Measured deviation',x=>s.sd,GRAY,true),curve('Uncertainty floor',f,G,true),curve('Effective deviation',x=>Math.max(s.sd,f(x)),T)],{xmin:0,xmax:1,ymax:Math.max(.05,s.sd,s.abs+s.rel)*1.1,xlabel:'Absolute neighborhood mean',ylabel:'Standard deviation'});m([['Floor at mean 1',format(f(1),6)],['Effective at mean 0',format(Math.max(s.sd,s.abs),6)]]);});

for(const root of document.querySelectorAll('[data-model]')){
 try { const model=models[root.dataset.model]; if(!model) throw new Error('Unknown visualization'); model(root); }
 catch(error){root.hidden=true;const fallback=root.nextElementSibling;if(fallback?.classList.contains('static-fallback'))fallback.style.display='block';console.error(error);}
}
})();
