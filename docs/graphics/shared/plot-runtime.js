/* Omega documentation: shared plotting and control primitives. */
window.OmegaPlots = (() => {
"use strict";
const B='var(--plot-blue)',G='var(--plot-gold)',T='var(--plot-teal)',P='var(--plot-purple)',GRAY='var(--plot-gray)';
const clamp=(x,a=0,b=1)=>Math.max(a,Math.min(b,x)), frac=x=>x-Math.floor(x), rad=x=>x*Math.PI/180;
const format=(x,n=3)=>Number.isFinite(x)?Number(x.toFixed(n)).toString():'∞';
const lin=(a,b,n=160)=>Array.from({length:n+1},(_,i)=>a+(b-a)*i/n);
const esc=x=>String(x).replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;');
function svg(content,w=720,h=300,label='Plot'){return `<svg viewBox="0 0 ${w} ${h}" role="img" aria-label="${esc(label)}" xmlns="http://www.w3.org/2000/svg">${content}</svg>`;}
const line=(x,y,x2,y2,c=GRAY,dash='')=>`<line x1="${x}" y1="${y}" x2="${x2}" y2="${y2}" stroke="${c}" stroke-width="1.2" ${dash?'stroke-dasharray="'+dash+'"':''}/>`;
const text=(x,y,s,anchor='middle',size=12,c='currentColor')=>`<text x="${x}" y="${y}" text-anchor="${anchor}" font-size="${size}" fill="${c}">${esc(s)}</text>`;
const circle=(x,y,r,c,opacity=1,stroke='none')=>`<circle cx="${x}" cy="${y}" r="${r}" fill="${c}" opacity="${opacity}" stroke="${stroke}"/>`;
function chart(el, series, opts={}) {
 const {xmin=0,xmax=1,ymin=0,ymax=1,xlabel='',ylabel='',percent=false,xticks=5,yticks=4,markers=[],formatX=x=>format(x,3),formatY=y=>percent?format(y*100,1)+'%':format(y,3)}=opts;
 const W=720,H=288,L=71,R=18,U=20,D=53,w=W-L-R,h=H-U-D;
 const X=x=>L+(x-xmin)/(xmax-xmin)*w,Y=y=>U+h-(y-ymin)/(ymax-ymin)*h;
 let content=`<rect class="plot-bg" x="${L}" y="${U}" width="${w}" height="${h}" rx="4"/>`;
 for(let i=0;i<=xticks;i++){const v=xmin+(xmax-xmin)*i/xticks,x=X(v);content+=`<path class="gridline" d="M${x} ${U}V${U+h}"/>`+text(x,H-D+19,formatX(v));}
 for(let i=0;i<=yticks;i++){const v=ymin+(ymax-ymin)*i/yticks,y=Y(v);content+=`<path class="gridline" d="M${L} ${y}H${W-R}"/>`+text(L-9,y+4,formatY(v),'end');}
 content+=`<path class="axisline" d="M${L} ${U}V${U+h}H${W-R}"/>`+text((L+W-R)/2,H-7,xlabel)+`<text transform="translate(15 ${(U+U+h)/2}) rotate(-90)" text-anchor="middle" font-size="12" fill="currentColor">${esc(ylabel)}</text>`;
 markers.forEach(m=>{if(m.x!==undefined&&m.x>=xmin&&m.x<=xmax)content+=line(X(m.x),U,X(m.x),U+h,m.color||GRAY,'5 4');if(m.y!==undefined&&m.y>=ymin&&m.y<=ymax)content+=line(L,Y(m.y),W-R,Y(m.y),m.color||GRAY,'5 4');});
 for(const s of series){const pts=s.points||lin(xmin,xmax).map(x=>[x,s.f(x)]);const d=pts.map(([x,y],i)=>`${i?'L':'M'}${X(x).toFixed(2)} ${Y(clamp(y,ymin,ymax)).toFixed(2)}`).join(' ');content+=`<path d="${d}" stroke="${s.color||B}" stroke-width="${s.width||2.5}" fill="none" ${s.dash?'stroke-dasharray="5 4"':''} stroke-linejoin="round"/>`;}
 content+=`<g class="cursor" visibility="hidden"><line x1="0" x2="0" y1="${U}" y2="${U+h}" stroke="${GRAY}" stroke-dasharray="3 4"/></g><rect class="plot-hit" x="${L}" y="${U}" width="${w}" height="${h}" fill="transparent"/>`;
 el.innerHTML=svg(content,W,H,`${ylabel} versus ${xlabel}`)+`<div class="legend">${series.map(s=>`<span><i style="background:${s.color||B}"></i>${esc(s.name||'')}</span>`).join('')}</div><output class="hover-readout" aria-live="off">Move the pointer over the plot to inspect values.</output>`;
 const image=el.querySelector('svg'), cursor=el.querySelector('.cursor'),out=el.querySelector('output');
 image.querySelector('.plot-hit').addEventListener('pointermove',ev=>{const p=image.createSVGPoint();p.x=ev.clientX;p.y=ev.clientY;const px=p.matrixTransform(image.getScreenCTM().inverse()).x;const x=xmin+clamp((px-L)/w)*(xmax-xmin);cursor.setAttribute('visibility','visible');cursor.setAttribute('transform',`translate(${X(x)} 0)`);out.textContent=`${xlabel}: ${formatX(x)}  ·  `+series.map(s=>`${s.name||ylabel}: ${formatY(s.f?s.f(x):s.points.reduce((a,b)=>Math.abs(a[0]-x)<Math.abs(b[0]-x)?a:b)[1])}`).join('  ·  ');});
 image.querySelector('.plot-hit').addEventListener('pointerleave',()=>cursor.setAttribute('visibility','hidden'));
}
function mount(root, specs, draw){
 const state=Object.fromEntries(specs.map(s=>[s.key,s.value]));
 root.innerHTML='<div class="interactive-label">Interactive visualization</div><div class="controls"></div><div class="visual"></div><div class="metrics" aria-live="polite"></div>';
 const controls=root.querySelector('.controls'),visual=root.querySelector('.visual'),metrics=root.querySelector('.metrics');
 let items={};
 for(const s of specs){const label=document.createElement('label');label.className='control';const name=document.createElement('span');name.textContent=s.label;const value=document.createElement('output');const input=document.createElement('input');input.type='range';input.min=s.min;input.max=s.max;input.step=s.step||.01;input.value=s.value;input.setAttribute('aria-label',s.label);label.append(name,value,input);controls.append(label);items[s.key]={s,input,value};input.addEventListener('input',()=>{state[s.key]=+input.value;refresh(s.key);});}
 const reset=document.createElement('button');reset.type='button';reset.textContent='Reset';controls.append(reset);reset.addEventListener('click',()=>{for(const s of specs)state[s.key]=s.value;refresh('reset');});
 const setMetrics=arr=>{metrics.innerHTML=arr.map(([k,v])=>`<div><span>${esc(k)}</span><strong>${esc(v)}</strong></div>`).join('');};
 function refresh(changed){draw(state,visual,setMetrics,changed);for(const {s,input,value} of Object.values(items)){input.value=state[s.key];value.textContent=s.display?s.display(state[s.key]):format(state[s.key],s.decimals??3)+(s.unit||'');}}
 refresh();return {state,controls,refresh,items};
}
const S=(key,label,value,min,max,step=.01,unit='')=>({key,label,value,min,max,step,unit});
const curve=(name,f,color=B,dash=false)=>({name,f,color,dash});
const pct=x=>format(100*x,2)+'%';
return {B,G,T,P,GRAY,clamp,frac,rad,format,lin,esc,svg,line,text,circle,chart,mount,S,curve,pct};
})();
