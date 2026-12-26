/* Article-specific interactive models. */
(() => {
"use strict";
const {B,G,T,P,GRAY,clamp,frac,rad,format,lin,esc,svg,line,text,circle,chart,mount,S,curve,pct}=window.OmegaPlots;
const models={};
models.height_density=root=>mount(root,[S('k','Height falloff',.1,0,.4,.005),S('base','Base height',0,-20,20,.5)],(s,v,m)=>{chart(v,[curve('Relative density',y=>Math.exp(-s.k*Math.max(y-s.base,0)))],{xmin:-25,xmax:60,xlabel:'World height',ylabel:'Relative density',markers:[{x:s.base,color:G}]});m([['Half-density height above base',s.k?format(Math.log(2)/s.k)+' units':'∞'],['Density at height 0',pct(Math.exp(-s.k*Math.max(-s.base,0)))]]);});
models.transmittance=root=>mount(root,[S('e','Extinction',.02,0,.15,.001),S('d','Reference distance',100,10,250,1)],(s,v,m)=>{chart(v,[curve('Transmittance',d=>Math.exp(-s.e*d))],{xmin:0,xmax:s.d,xlabel:'World-space distance',ylabel:'Transmittance',percent:true,markers:[{y:.5}]});m([['Mean free path',s.e?format(1/s.e,2)+' units':'∞'],['Half-transmittance distance',s.e?format(Math.log(2)/s.e,2)+' units':'∞'],['Transmittance at limit',pct(Math.exp(-s.e*s.d))]]);});
const hg=(mu,g)=>(1-g*g)/(4*Math.PI*Math.pow(Math.max(1+g*g-2*g*mu,1e-6),1.5));
models.phase_function=root=>mount(root,[S('g','Anisotropy',.6,-.99,.99,.01)],(s,v,m)=>{const cx=360,cy=150,r=120,peak=Math.max(hg(1,s.g),hg(-1,s.g));let o='';for(let i=1;i<=4;i++)o+=`<circle class="gridline" cx="${cx}" cy="${cy}" r="${r*i/4}" fill="none"/>`;o+=line(cx-r,cy,cx+r,cy)+line(cx,cy-r,cx,cy+r)+text(cx+r+10,cy-7,'0° forward','start')+text(cx-r-10,cy-7,'180° backward','end');let d=lin(0,2*Math.PI,360).map((a,i)=>{const k=r*hg(Math.cos(a),s.g)/peak;return `${i?'L':'M'}${cx+Math.cos(a)*k} ${cy-Math.sin(a)*k}`;}).join(' ');o+=`<path d="${d}Z" fill="${B}" fill-opacity=".12" stroke="${B}" stroke-width="2.5"/>`+circle(cx,cy,3,G)+text(cx,292,'Normalized to current peak · not absolute intensity');v.innerHTML=svg(o,720,310,'Normalized phase function polar plot');m([['Forward',format(hg(1,s.g),5)+' sr⁻¹'],['Perpendicular',format(hg(0,s.g),5)+' sr⁻¹'],['Backward',format(hg(-1,s.g),5)+' sr⁻¹']]);});

for(const root of document.querySelectorAll('[data-model]')){
 try { const model=models[root.dataset.model]; if(!model) throw new Error('Unknown visualization'); model(root); }
 catch(error){root.hidden=true;const fallback=root.nextElementSibling;if(fallback?.classList.contains('static-fallback'))fallback.style.display='block';console.error(error);}
}
})();
