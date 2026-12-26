/* Article-specific interactive models. */
(() => {
"use strict";
const {B,G,T,P,GRAY,clamp,frac,rad,format,lin,esc,svg,line,text,circle,chart,mount,S,curve,pct}=window.OmegaPlots;
const models={};
const GL={1:[[0],[2]],2:[[-.5773502691896257,.5773502691896257],[1,1]],3:[[-.7745966692414834,0,.7745966692414834],[5/9,8/9,5/9]],4:[[-.8611363115940526,-.3399810435848563,.3399810435848563,.8611363115940526],[.3478548451374538,.6521451548625461,.6521451548625461,.3478548451374538]],5:[[-.906179845938664,-.5384693101056831,0,.5384693101056831,.906179845938664],[.2369268850561891,.4786286704993665,.5688888888888889,.4786286704993665,.2369268850561891]]};
models.gauss_legendre=root=>mount(root,[S('n','Quadrature order',3,1,5,1),S('k','Exponential rate',2,0,5,.1)],(s,v,m)=>{const [xs,ws]=GL[s.n];const f=x=>Math.exp(s.k*x);const exact=s.k===0?2:2*Math.sinh(s.k)/s.k;const approx=xs.reduce((a,x,i)=>a+ws[i]*f(x),0);chart(v,[curve('Integrand',f)],{xmin:-1,xmax:1,ymax:Math.max(1,f(1)),xlabel:'Quadrature domain',ylabel:'Integrand',markers:xs.map(x=>({x,color:G}))});m([['Integral estimate',format(approx,6)],['Exact integral',format(exact,6)],['Relative error',pct(Math.abs(approx-exact)/exact)],['Exact polynomial degree',String(2*s.n-1)]]);});

for(const root of document.querySelectorAll('[data-model]')){
 try { const model=models[root.dataset.model]; if(!model) throw new Error('Unknown visualization'); model(root); }
 catch(error){root.hidden=true;const fallback=root.nextElementSibling;if(fallback?.classList.contains('static-fallback'))fallback.style.display='block';console.error(error);}
}
})();
