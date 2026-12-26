/* Article-specific interactive models. */
(() => {
"use strict";
const {B,G,T,P,GRAY,clamp,frac,rad,format,lin,esc,svg,line,text,circle,chart,mount,S,curve,pct}=window.OmegaPlots;
const models={};
const practical=(n,f,t,l)=>(1-l)*(n+(f-n)*t)+l*n*(f/n)**t;
const rect=(x,y,w,h,fill='none',stroke=GRAY,extra='')=>`<rect x="${x}" y="${y}" width="${w}" height="${h}" fill="${fill}" stroke="${stroke}" ${extra}/>`;
models.cascade_splits=root=>mount(root,[S('near','Near depth',.1,.05,5,.05),S('far','Shadow distance',200,10,500,5),S('n','Cascades',4,1,8,1),S('lambda','Practical split λ',.5,0,1,.01),S('blend','Overlap fraction',.1,0,1,.01),{...S('base','Base resolution',11,7,12,1),display:x=>2**x+' px'},S('scale','Resolution scale',.5,.1,1,.05)],(s,v,m)=>{
 const ds=Array.from({length:s.n+1},(_,i)=>practical(s.near,s.far,i/s.n,s.lambda));
 v.innerHTML='<div></div><div></div>';chart(v.firstChild,[curve('Linear',t=>practical(s.near,s.far,t,0),GRAY,true),curve('Logarithmic',t=>practical(s.near,s.far,t,1),P,true),curve('Practical',t=>practical(s.near,s.far,t,s.lambda),B)],{xmin:0,xmax:1,ymin:s.near,ymax:s.far,xlabel:'Normalized cascade index',ylabel:'Camera depth',markers:ds.slice(1,-1).map((_,i)=>({x:(i+1)/s.n,color:G}))});
 const X=d=>75+550*(d-s.near)/(s.far-s.near);let o=text(75,15,'Logical intervals and extended coverage','start');let area=0;
 for(let i=0;i<s.n;i++){const y=35+33*i,a=ds[i],b=ds[i+1],e=i+1<s.n?b+s.blend*(ds[i+2]-b):b,r=Math.max(1,Math.round(2**s.base*s.scale**i));area+=r*r;o+=text(64,y+17,'C'+i,'end')+rect(X(a),y,Math.max(0,X(b)-X(a)),24,B,B,'fill-opacity=".22"')+rect(X(b),y,Math.max(0,X(e)-X(b)),24,G,G,'fill-opacity=".35"')+text(636,y+17,String(r),'start',11);}
 o+=text(75,49+33*s.n,format(s.near),'start')+text(625,49+33*s.n,format(s.far),'end')+text(350,49+33*s.n,'Camera depth')+text(650,15,'Requested px');v.lastChild.innerHTML=svg(o,720,70+33*s.n,'Cascade intervals and overlap')+`<div class="legend"><span><i style="background:${B}"></i>Logical interval</span><span><i style="background:${G}"></i>Extended overlap</span></div>`;
 m([['Split depths',ds.map(x=>format(x,2)).join(' / ')],['Requested texels (before atlas normalization)',format(area/1e6,3)+' M']]);});
models.cascade_snap=root=>mount(root,[S('radius','Bounding sphere radius',20,1,50,1),{...S('bits','Resolution',10,3,12,1),display:x=>2**x+' px'},S('x','Center movement (texels)',1.3,-4,4,.05)],(s,v,m)=>{const r=2**s.bits,E=s.radius*r/(r-1),t=2*E/r;chart(v,[curve('Unsnapped center',x=>x,GRAY,true),{name:'Snapped center',color:B,points:Array.from({length:9},(_,i)=>i-4).flatMap(k=>[[Math.max(-4,k-.5),k],[Math.min(4,k+.5),k]])}],{xmin:-4,xmax:4,ymin:-4,ymax:4,xlabel:'Center movement (texels)',ylabel:'Projection center (texels)',markers:[{x:s.x,color:G}]});m([['Projection half-extent',format(E,5)+' units'],['World units / texel',format(t,5)],['Snapped displacement',format(Math.sign(s.x)*Math.round(Math.abs(s.x))*t,5)+' units'],['Max axis snap error',format(t/2,5)+' units']]);});

for(const root of document.querySelectorAll('[data-model]')){
 try { const model=models[root.dataset.model]; if(!model) throw new Error('Unknown visualization'); model(root); }
 catch(error){root.hidden=true;const fallback=root.nextElementSibling;if(fallback?.classList.contains('static-fallback'))fallback.style.display='block';console.error(error);}
}
})();
