/* Article-specific interactive models. */
(() => {
"use strict";
const {B,G,T,P,GRAY,clamp,frac,rad,format,lin,esc,svg,line,text,circle,chart,mount,S,curve,pct}=window.OmegaPlots;
const models={};
models.spatial_kernel=root=>mount(root,[S('s','Global strength',.5,0,1,.01),S('x','X scale',1,0,1,.01),S('y','Y scale',1,0,1,.01),S('z','Z scale',1,0,1,.01)],(s,v,m)=>{const axes=[s.x,s.y,s.z].map(a=>[s.s*a/4,1-s.s*a/2,s.s*a/4]),peak=axes.reduce((p,a)=>p*a[1],1);let o='';for(let z=0;z<3;z++){const x0=37+z*228;o+=text(x0+90,22,['Z − 1','Z','Z + 1'][z]);for(let y=0;y<3;y++)for(let x=0;x<3;x++){const weight=axes[0][x]*axes[1][y]*axes[2][z],intensity=Math.sqrt(weight/peak),X=x0+x*60,Y=35+y*60;o+=`<rect class="plot-bg" x="${X}" y="${Y}" width="57" height="57" rx="4" stroke="var(--border)"/><rect x="${X}" y="${Y}" width="57" height="57" rx="4" fill="${B}" opacity="${intensity}" stroke="${x===1&&y===1&&z===1?G:'none'}"><title>Offset ${x-1}, ${y-1}, ${z-1} — weight ${weight.toFixed(7)}</title></rect>`+text(X+28.5,Y+33,(weight*100).toFixed(1),'middle',14,intensity>.65?'var(--plot-contrast)':'currentColor');}}o+=text(360,237,'Normalized weights (%)');v.innerHTML=svg(o,720,250,'Three depth planes of the 3D kernel');m([['Center weight',pct(peak)],['Neighbor weight',pct(1-peak)],['Active texels',axes.reduce((p,a)=>p*(a[0]>0?3:1),1)+' / 27'],['Axis std. deviations',[s.x,s.y,s.z].map(a=>format(Math.sqrt(s.s*a/2),3)).join(' / ')+' texels']]);});

for(const root of document.querySelectorAll('[data-model]')){
 try { const model=models[root.dataset.model]; if(!model) throw new Error('Unknown visualization'); model(root); }
 catch(error){root.hidden=true;const fallback=root.nextElementSibling;if(fallback?.classList.contains('static-fallback'))fallback.style.display='block';console.error(error);}
}
})();
