/* Interactive graphics asset models. All values are illustrative; no engine connection. */
(() => {
'use strict';
const B='var(--plot-blue)',T='var(--plot-teal)',G='var(--plot-gold)',P='var(--plot-purple)',M='var(--muted)',E='var(--border)';
const fmt=(x,n=2)=>Number(x.toFixed(n)).toLocaleString('en-US',{maximumFractionDigits:n});
const mib=x=>fmt(x)+' MiB';
const esc=x=>String(x).replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;');
const text=(x,y,s,a='middle',z=13,c='currentColor')=>`<text x="${x}" y="${y}" text-anchor="${a}" font-size="${z}" fill="${c}">${esc(s)}</text>`;
const rect=(x,y,w,h,c,op=1,stroke='none')=>`<rect x="${x}" y="${y}" width="${Math.max(0,w)}" height="${h}" rx="3" fill="${c}" fill-opacity="${op}" stroke="${stroke}"/>`;
const line=(x,y,x2,y2,c=E,dash=false)=>`<line x1="${x}" y1="${y}" x2="${x2}" y2="${y2}" stroke="${c}" stroke-width="1.2" ${dash?'stroke-dasharray="4 4"':''}/>`;
const svg=(body,h,label)=>`<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 720 ${h}" role="img" aria-label="${esc(label)}">${body}</svg>`;
const S=(key,label,value,min,max,step=1,unit='')=>({key,label,value,min,max,step,unit});
const legends=arr=>`<div class="legend">${arr.map(([k,c])=>`<span><i style="background:${c}"></i>${esc(k)}</span>`).join('')}</div>`;
function mount(root,specs,draw){
 const state=Object.fromEntries(specs.map(s=>[s.key,s.value]));
 root.innerHTML='<div class="interactive-label">Interactive visualization</div><div class="controls"></div><div class="visual"></div><div class="metrics" aria-live="polite"></div>';
 const controls=root.querySelector('.controls'),v=root.querySelector('.visual'),m=root.querySelector('.metrics');
 const fields=[];
 for(const s of specs){
  const label=document.createElement('label'); label.className='control';
  const name=document.createElement('span');name.textContent=s.label;
  const output=document.createElement('output');const input=document.createElement('input');
  input.type='range';input.min=s.min;input.max=s.max;input.step=s.step;input.value=s.value;input.setAttribute('aria-label',s.label);
  label.append(name,output,input);controls.append(label);fields.push({s,input,output});
  input.addEventListener('input',()=>{state[s.key]=+input.value;refresh(s.key);});
 }
 function button(label,handler){const b=document.createElement('button');b.type='button';b.textContent=label;b.addEventListener('click',handler);controls.append(b);return b;}
 const reset=button('Reset',()=>{for(const s of specs)state[s.key]=s.value;refresh('reset');});
 const metrics=arr=>{m.innerHTML=arr.map(([k,val])=>`<div><span>${esc(k)}</span><strong>${esc(val)}</strong></div>`).join('');};
 function refresh(changed){draw(state,v,metrics,changed);for(const {s,input,output} of fields){input.value=state[s.key];output.textContent=fmt(state[s.key])+s.unit;}}
 refresh();return {state,refresh,button,fields};
}
function band(x,y,w,h,segments,total){let out=rect(x,y,w,h,E,.20,E),at=x;for(const [size,color] of segments){const width=total?size/total*w:0;if(width>0){out+=rect(at,y,width,h,color,.80);at+=width;}}return out;}
function rowLabel(y,title,value){return text(20,y,title,'start')+text(700,y,value,'end',12,M);}
// Discrete model. A read round fills up to capacity after each update; submitted bytes
// remain pending for the selected number of updates. No arbitrary throughput claim.
function simulate(s){
 let ready=0,unread=s.payload,submitted=0,completed=0;const flights=[];
 function read(){const n=Math.min(unread,s.readAhead-ready);ready+=n;unread-=n;}
 read();
 for(let k=1;k<=s.frame;k++){
  while(flights.length&&flights[0].done<=k)completed+=flights.shift().bytes;
  const n=Math.min(ready,s.upload);ready-=n;submitted+=n;if(n)flights.push({bytes:n,done:k+s.delay});read();
 }
 return {ready,unread,submitted,completed,pending:submitted-completed};
}
const models={};
models.pipeline=root=>{
 const ui=mount(root,[S('payload','Source payload',128,32,512,16,' MiB'),S('readAhead','Read-ahead capacity',32,4,128,4,' MiB'),S('upload','Upload budget / update',16,4,64,4,' MiB'),S('delay','Completion delay',2,1,6,1,' updates'),S('frame','Update',4,0,160,1)],(s,v,m)=>{
 const q=simulate(s);let out=rowLabel(22,'Source payload',mib(s.payload));
 out+=band(20,33,680,38,[[q.completed,T],[q.pending,B],[q.ready,G],[q.unread,E]],s.payload);
 out+=rowLabel(101,'CPU streaming capacity',mib(q.ready)+' / '+mib(s.readAhead));out+=band(20,112,680,24,[[q.ready,G]],s.readAhead);
 out+=rowLabel(169,'GPU destination contents',fmt(q.completed/s.payload*100,1)+'% completed');out+=band(20,180,680,30,[[q.completed,T],[q.pending,B]],s.payload);
 out+=text(20,239,q.completed===s.payload?'All transfers complete; publication may proceed.':'Representation remains unavailable until final completion.','start',12,M);
 v.innerHTML=svg(out,254,'Streaming memory and GPU transfer progress')+legends([['Completed',T],['Submitted / in flight',B],['Ready CPU chunks',G],['Unread / free',E]]);
 m([['Submitted',mib(q.submitted)],['Completed (model)',mib(q.completed)],['CPU data ready',mib(q.ready)],['Unread',mib(q.unread)]]);
 });
 ui.button('Previous update',()=>{ui.state.frame=Math.max(0,ui.state.frame-1);ui.refresh('frame');});
 ui.button('Next update',()=>{ui.state.frame=Math.min(160,ui.state.frame+1);ui.refresh('frame');});
};
models.throughput=root=>mount(root,[S('payload','Payload',128,8,512,8,' MiB'),S('budget','Upload budget / update',8,1,128,1,' MiB'),S('fps','Updates / second',120,15,240,15)],(s,v,m)=>{
 const n=Math.ceil(s.payload/s.budget),W=622,H=190,X=k=>74+k/n*W,Y=p=>25+H*(1-p);
 let out='';for(let j=0;j<=4;j++){const p=j/4,y=Y(p);out+=line(74,y,696,y)+text(64,y+4,fmt(p*100)+'%','end',11,M);}
 const xticks=[...new Set(Array.from({length:5},(_,i)=>Math.round(i*n/4)))];for(const k of xticks){out+=line(X(k),25,X(k),215,E,true)+text(X(k),234,k,'middle',11,M);}
 out+=line(74,25,74,215,M)+line(74,215,696,215,M)+text(385,257,'Asset update','middle',12,M);
 let d=`M${X(0)} ${Y(0)}`;for(let i=1;i<=n;i++)d+=` H${X(i)} V${Y(Math.min(1,i*s.budget/s.payload))}`;
 out+=`<path d="${d}" stroke="${B}" stroke-width="2.5" fill="none"/>`;
 v.innerHTML=svg(out,270,'Ideal cumulative transfer submission')+legends([['Submitted payload',B]]);
 m([['Ideal transfer updates',fmt(n,0)],['Ideal scheduling time',fmt(n/s.fps,3)+' s'],['Maximum budget rate',mib(s.budget*s.fps)+'/s']]);
});
models.texture=root=>mount(root,[S('w','Width',16,4,24,1,' px'),S('h','Height',12,4,20,1,' px'),S('bpp','Bytes / texel',4,1,16,1,' B'),S('cursor','Cursor (% of texels)',30,0,99,1,'%'),S('budget','Chunk budget',192,1,1024,1,' B')],(s,v,m)=>{
 const count=s.w*s.h,i=Math.min(count-1,Math.floor(count*s.cursor/100)),x=i%s.w,y=Math.floor(i/s.w),max=Math.floor(s.budget/s.bpp);
 const cw=x===0&&max>=s.w?s.w:Math.min(s.w-x,max),ch=x===0&&max>=s.w?Math.min(s.h-y,Math.floor(max/s.w)):1,n=cw*ch;
 const size=Math.min(25,440/s.w,260/s.h),left=(720-s.w*size)/2,top=18;let out='';
 for(let j=0;j<count;j++){let color=j<i?T:j<i+n?B:E;out+=`<rect x="${left+j%s.w*size}" y="${top+Math.floor(j/s.w)*size}" width="${size}" height="${size}" fill="${color}" fill-opacity="${j<i+n?.55:.12}" stroke="${E}" stroke-width=".6"/>`;}
 if(n)out+=`<rect x="${left+x*size}" y="${top+y*size}" width="${cw*size}" height="${ch*size}" fill="none" stroke="${B}" stroke-width="2.3"/>`;
 const bottom=top+s.h*size;out+=text(360,bottom+24,n?'Next copy: '+cw+' × '+ch+' texels':'Budget smaller than one texel; defer copy','middle',12,M);
 v.innerHTML=svg(out,bottom+38,'Contiguous texture region selected by cursor and budget')+legends([['Previously submitted',T],['Next copy',B],['Remaining',E]]);
 m([['Destination offset',`(${x}, ${y}, 0)`],['Source byte offset',fmt(i*s.bpp,0)+' B'],['Copy bytes',fmt(n*s.bpp,0)+' B'],['Copy extent',`${cw} × ${n?ch:0} × 1`]]);
});
models.memory=root=>mount(root,[S('payload','Source payload',200,16,1024,8,' MiB'),S('dest','GPU destination',256,16,1536,16,' MiB'),S('cpu','CPU residency budget',128,32,1024,32,' MiB'),S('readAhead','CPU streaming capacity',32,4,256,4,' MiB'),S('staging','Staging capacity',64,4,256,4,' MiB')],(s,v,m)=>{
 const cap=Math.min(s.readAhead,s.payload),base=s.payload+s.staging,stream=cap+s.staging,max=Math.max(base,stream,s.dest),scale=680/max;
 let out=rowLabel(20,'Complete CPU payload path',mib(base));out+=band(20,32,680,35,[[s.payload,T],[s.staging,G]],max);
 out+=rowLabel(98,'Range-streaming path',mib(stream));out+=band(20,110,680,35,[[cap,B],[s.staging,G]],max);
 out+=rowLabel(175,'GPU destination (both paths)',mib(s.dest));out+=band(20,187,680,35,[[s.dest,P]],max);
 const marker=20+s.cpu*scale;if(marker<=700){out+=line(marker,24,marker,70,M,true)+text(marker,85,'CPU limit','middle',10,M);}
 v.innerHTML=svg(out,240,'Illustrative host memory envelopes and destination size')+legends([['Complete CPU payload',T],['Temporary read-ahead',B],['Staging capacity',G],['GPU destination',P]]);
 m([['Full-payload admission',s.payload<=s.cpu?'Fits CPU budget':'Exceeds CPU budget'],['Range-streaming host envelope',mib(stream)],['Reduced modeled host envelope',mib(base-stream)],['GPU destination required',mib(s.dest)]]);
});
models.eviction=root=>mount(root,[S('budget','Residency budget',512,128,1024,32,' MiB'),S('used','Current committed',480,0,1536,16,' MiB'),S('protected','Non-evictable bytes',256,0,1024,16,' MiB'),S('request','Additional allocation',96,0,512,16,' MiB')],(s,v,m)=>{
 const protectedBytes=Math.min(s.used,s.protected),target=Math.min(s.budget*.8,Math.max(0,s.budget-s.request)),pressure=s.used>=s.budget*.9||s.used+s.request>s.budget;
 const reclaim=pressure?Math.min(s.used-protectedBytes,Math.max(0,s.used-target)):0,after=s.used-reclaim,admit=after+s.request<=s.budget,max=Math.max(s.budget,s.used,s.request+after,1);
 let out=rowLabel(20,'Before reclamation',mib(s.used));out+=band(20,33,680,38,[[protectedBytes,P],[s.used-protectedBytes,B]],max);
 for(const [x,label,c] of [[s.budget*.8,'80%',T],[s.budget*.9,'90%',G],[s.budget,'Budget',M]]){const pos=20+x/max*680;out+=line(pos,26,pos,80,c,true)+text(pos,94,label,'middle',10,c);}
 out+=rowLabel(127,'After modeled reclamation',mib(after));out+=band(20,138,680,38,[[protectedBytes,P],[after-protectedBytes,B],[s.request,admit?T:G]],max);
 const b=20+s.budget/max*680;out+=line(b,131,b,182,M,true)+text(b,196,'Budget','middle',11,M);
 v.innerHTML=svg(out,211,'Memory pressure and eviction target')+legends([['Non-evictable',P],['Eligible / retained',B],['Requested allocation',admit?T:G]]);
 m([['Pressure',pressure?'Active':'Inactive'],['Reclamation target',mib(target)],['Modeled reclaimed bytes',mib(reclaim)],['New allocation',admit?'Fits':'Deferred']]);
});
for(const root of document.querySelectorAll('[data-asset-model]')){
 try{const model=models[root.dataset.assetModel];if(!model)throw new Error('Unknown asset model');model(root);}
 catch(error){root.hidden=true;const fallback=root.nextElementSibling;if(fallback?.classList.contains('static-fallback'))fallback.style.display='block';console.error(error);}
}
})();
