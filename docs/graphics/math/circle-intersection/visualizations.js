/* Article-specific interactive models. */
(() => {
"use strict";
const {B,G,T,P,GRAY,clamp,frac,rad,format,lin,esc,svg,line,text,circle,chart,mount,S,curve,pct}=window.OmegaPlots;
const models={};
function overlap(a,b,d){if(a<=0||b<=0||d>=a+b)return 0;if(d<=Math.abs(a-b))return Math.PI*Math.min(a,b)**2;const a2=a*a,b2=b*b,d2=d*d;return a2*Math.acos(clamp((d2+a2-b2)/(2*d*a),-1,1))+b2*Math.acos(clamp((d2+b2-a2)/(2*d*b),-1,1))-.5*Math.sqrt(Math.max(0,(-d+a+b)*(d+a-b)*(d-a+b)*(d+a+b)));}
models.circle_overlap=root=>mount(root,[S('a','First radius',1,.1,2,.05),S('b','Second radius',.75,.1,2,.05),S('d','Center separation',1,0,4,.05)],(s,v,m)=>{const W=720,H=250,k=45,ax=260-s.d*k/2,bx=260+s.d*k/2,cy=124;const a=s.a*k,b=s.b*k;let o=`<defs><clipPath id="circle-overlap-a"><circle cx="${ax}" cy="${cy}" r="${a}"/></clipPath></defs>`;o+=circle(ax,cy,a,B,.12,B)+circle(bx,cy,b,G,.12,G)+`<circle cx="${bx}" cy="${cy}" r="${b}" fill="${T}" fill-opacity=".35" clip-path="url(#circle-overlap-a)"/>`+circle(ax,cy,a,'none',1,B)+circle(bx,cy,b,'none',1,G)+line(ax,cy,bx,cy,GRAY,'4 4')+circle(ax,cy,3,B)+circle(bx,cy,3,G)+text(ax,cy-a-12,'First circle')+text(bx,cy+b+16,'Second circle')+text(600,110,'Overlap', 'middle',14,T)+text(600,132,format(overlap(s.a,s.b,s.d),4)+' square units');v.innerHTML=svg(o,W,H,'Circle intersection');m([['Intersection area',format(overlap(s.a,s.b,s.d),5)],['Fraction of first circle',pct(overlap(s.a,s.b,s.d)/(Math.PI*s.a*s.a))]]);});

for(const root of document.querySelectorAll('[data-model]')){
 try { const model=models[root.dataset.model]; if(!model) throw new Error('Unknown visualization'); model(root); }
 catch(error){root.hidden=true;const fallback=root.nextElementSibling;if(fallback?.classList.contains('static-fallback'))fallback.style.display='block';console.error(error);}
}
})();
