const C=document.getElementById('c'),W=1600,H=940;let g=C.getContext('2d');
let seed=11;const R=()=>{seed=(seed*1664525+1013904223)>>>0;return seed/4294967296},rr=(a,b)=>a+(b-a)*R();
let L=[214,232,226];const lit=(a=1)=>`rgba(${L[0]},${L[1]},${L[2]},${a})`;
const INK='#c9cbc8',DIM='#8b8f8c';let boxes=[];
const reg=(t,n,x,y,w,h)=>boxes.push({t,n,x,y,w,h});
function T(s,x,y,o={}){const z=o.s||14;g.font=`${o.w||600} ${z}px B`;g.letterSpacing=(o.ls??.6)+'px';g.textAlign='left';g.textBaseline='alphabetic';
 let w=g.measureText(s).width-(o.ls??.6),a=o.a||'c',X=a=='c'?x-w/2:a=='r'?x-w:x;if(o.glow){g.save();g.shadowColor=lit(.75);g.shadowBlur=o.glow;g.fillStyle=o.c||lit();g.fillText(s,X,y+z*.36);g.restore()}
 g.fillStyle=o.c||INK;g.fillText(s,X,y+z*.36);if(o.max&&w>o.max)console.log('ZU BREIT',s,w,o.max);if(!o.nr)reg('text',s,X,y-z*.38,w,z*.76)}
const rrect=(x,y,w,h,r)=>{g.beginPath();g.roundRect(x,y,w,h,r)};
function lin(x0,y0,x1,y1,...s){const q=g.createLinearGradient(x0,y0,x1,y1);s.forEach((c,i)=>q.addColorStop(i/(s.length-1),c));return q}
function rad(x,y,r,...s){const q=g.createRadialGradient(x,y,0,x,y,r);s.forEach(([p,c])=>q.addColorStop(p,c));return q}
function metal(){ // Pulverlack, von einer Lampe links beleuchtet
 const im=g.createImageData(W,H),d=im.data;const hf=new Float32Array((W+2)*(H+2));for(let i=0;i<hf.length;i++)hf[i]=R();
 for(let k=0;k<2;k++)for(let i=W+3;i<hf.length-W-3;i++)hf[i]=(hf[i]*2+hf[i-1]+hf[i+1]+hf[i-W-2]+hf[i+W+2])/6;
 for(let y=0;y<H;y++)for(let x=0;x<W;x++){const i=y*(W+2)+x+W+3,n=(hf[i]-hf[i+1])+(hf[i]-hf[i+W+2]);
  const dx=(x-330)/760,dy=(y-150)/520,l=Math.exp(-(dx*dx+dy*dy)*.9);const v=25+l*17+n*(20+l*36);const j=(y*W+x)*4;d[j]=v*.985;d[j+1]=v;d[j+2]=v*1.01;d[j+3]=255}
 g.putImageData(im,0,0);
 for(let i=0;i<26;i++){const x=rr(0,W),y=rr(0,H),a=rr(-.5,.5)+(R()<.5?0:1.4),l=rr(12,70);g.strokeStyle=`rgba(190,195,190,${rr(.02,.07)})`;g.lineWidth=rr(.4,.8);g.beginPath();g.moveTo(x,y);g.quadraticCurveTo(x+Math.cos(a)*l*.5+rr(-2,2),y+Math.sin(a)*l*.5,x+Math.cos(a)*l,y+Math.sin(a)*l);g.stroke()}
 for(let i=0;i<230;i++){g.fillStyle=`rgba(205,205,198,${rr(.05,.24)})`;g.beginPath();g.arc(rr(0,W),rr(0,H),rr(.3,.85),0,7);g.fill()}
 for(let i=0;i<9;i++){const x=rr(0,W),y=rr(0,H);g.strokeStyle='rgba(200,200,195,.13)';g.lineWidth=.6;g.beginPath();g.moveTo(x,y);g.bezierCurveTo(x+rr(-9,9),y+rr(-9,9),x+rr(-12,12),y+rr(-12,12),x+rr(-14,14),y+rr(-14,14));g.stroke()}
 g.strokeStyle='rgba(255,255,255,.10)';g.strokeRect(.5,.5,W-1,H-1)}
function plate(x,y,w,h){g.save();rrect(x,y,w,h,7);g.fillStyle='rgba(0,0,0,.30)';g.fill();g.strokeStyle='rgba(0,0,0,.75)';g.lineWidth=1.6;g.stroke();rrect(x+1.3,y+1.3,w-2.6,h-2.6,6);g.strokeStyle='rgba(255,255,255,.055)';g.lineWidth=1;g.stroke();g.restore()}
function screw(x,y){g.fillStyle='rgba(0,0,0,.6)';g.beginPath();g.arc(x+.8,y+1.4,7.6,0,7);g.fill();g.fillStyle=lin(x-6,y-6,x+6,y+6,'#6d706d','#2b2d2c','#161717');g.beginPath();g.arc(x,y,6.8,0,7);g.fill();const a=rr(0,3);g.fillStyle='#0a0a0a';g.beginPath();for(let i=0;i<6;i++)g.lineTo(x+Math.cos(a+i*1.047)*3.1,y+Math.sin(a+i*1.047)*3.1);g.fill()}
function arc(x,y,r,v,bi){const a0=2.356,a1=a0+4.712*v,z=bi?a0+2.356:a0;g.lineCap='round';g.lineWidth=2.6;g.strokeStyle='rgba(0,0,0,.65)';g.beginPath();g.arc(x,y,r,a0,a0+4.712);g.stroke();
 if(Math.abs(a1-z)>.03){g.save();g.strokeStyle=lit(.85);g.shadowColor=lit(.8);g.shadowBlur=7;g.beginPath();g.arc(x,y,r,Math.min(z,a1),Math.max(z,a1));g.stroke();g.restore()}}
function knob(x,y,r,v,name,o={}){const jit=rr(-.02,.02);
 g.save();g.filter=`blur(${r*.22}px)`;g.fillStyle='rgba(0,0,0,.75)';g.beginPath();g.arc(x+r*.16,y+r*.28,r*1.0,0,7);g.fill();g.restore();
 arc(x,y,r+6.5,v,o.bi);
 g.fillStyle=lin(x-r,y-r,x+r,y+r,'#3c3e3d','#1b1c1c','#0b0b0b');g.beginPath();g.arc(x,y,r,0,7);g.fill();
 const n=Math.round(r*1.5),rot=rr(0,1);for(let i=0;i<n;i++){const a=rot+i/n*6.283,f=Math.max(0,Math.cos(a+2.5));g.strokeStyle=`rgba(${R()<.12?'165,160,150':'150,154,150'},${.05+.28*f*rr(.6,1.2)})`;g.lineWidth=.9;g.beginPath();g.moveTo(x+Math.cos(a)*r*.80,y+Math.sin(a)*r*.80);g.lineTo(x+Math.cos(a)*r*.975,y+Math.sin(a)*r*.975);g.stroke()}
 const q=r*.76;g.fillStyle=lin(x-q*.7,y-q,x+q*.6,y+q,'#373938','#242525','#151616');g.beginPath();g.arc(x,y,q,0,7);g.fill();
 g.strokeStyle=lin(x-q,y-q,x+q,y+q,'rgba(255,255,255,.34)','rgba(255,255,255,.03)','rgba(0,0,0,.6)');g.lineWidth=1.1;g.stroke();
 g.save();g.beginPath();g.arc(x,y,q-1,0,7);g.clip();const wx=x+rr(-.4,.2)*q,wy=y+rr(-.5,.1)*q;g.fillStyle=rad(wx,wy,q*rr(.6,.95),[0,`rgba(255,255,255,${rr(.05,.11)})`],[1,'rgba(255,255,255,0)']);g.fillRect(x-q,y-q,2*q,2*q);
 for(let i=0;i<3;i++){const a=rr(0,6.3),d=rr(0,q*.7);g.strokeStyle=`rgba(255,255,255,${rr(.03,.09)})`;g.lineWidth=.6;g.beginPath();g.arc(x+rr(-3,3),y+rr(-3,3),d,a,a+rr(.2,.7));g.stroke()}g.restore();
 const a=2.356+4.712*v+jit;g.save();g.lineCap='round';g.strokeStyle='#e4e6e1';g.lineWidth=Math.max(2,r*.085);g.beginPath();g.moveTo(x+Math.cos(a)*r*.36,y+Math.sin(a)*r*.36);g.lineTo(x+Math.cos(a)*r*.70,y+Math.sin(a)*r*.70);g.stroke();g.restore();
 reg('knob',name,x-r-8,y-r-8,2*r+16,2*r+14);if(name)T(name,x,y+r+(o.gap||21),{s:o.fs||14,max:o.max});if(o.val)T(o.val,x,y+r+(o.gap||21)+17,{s:13,w:500,c:DIM})}
function btn(x,y,w,h,s,on,o={}){const jx=rr(-.4,.4),jy=rr(-.4,.4);x+=jx;y+=jy;reg('btn',s,x,y,w,h);
 g.save();g.shadowColor='rgba(0,0,0,.8)';g.shadowBlur=6;g.shadowOffsetY=3;rrect(x,y,w,h,5);g.fillStyle='#111';g.fill();g.restore();
 if(on){g.save();g.shadowColor=lit(.42);g.shadowBlur=17;g.fillStyle=lit(.5);rrect(x+1,y+1,w-2,h-2,5);g.fill();g.restore()}
 rrect(x,y,w,h,5);g.fillStyle=on?'#4c5350':lin(x,y,x,y+h,'#2e302f','#1d1e1e');g.fill();
 if(on){g.save();rrect(x,y,w,h,5);g.clip();g.translate(x+w/2,y+h/2);g.scale(w/h,1);const A=on===true?1:on;g.fillStyle=rad(0,0,h*.72,[0,lit(.98*A)],[.45,lit(.72*A)],[1,lit(.22*A)]);g.fillRect(-h,-h,2*h,2*h);g.restore()}
 g.save();rrect(x,y,w,h,5);g.clip();for(let i=0;i<4;i++){g.fillStyle=`rgba(${on?'0,0,0':'255,255,255'},${rr(.03,.09)})`;g.fillRect(x+rr(0,w),y+rr(h*.7,h),rr(.6,2),rr(.5,1.3))}g.restore();
 rrect(x+.6,y+.6,w-1.2,h-1.2,4.6);g.strokeStyle=lin(x,y,x,y+h,'rgba(255,255,255,.24)','rgba(255,255,255,.02)','rgba(0,0,0,.5)');g.lineWidth=1;g.stroke();
 if(s)T(s,x+w/2,y+h/2,{s:o.fs||14,w:700,c:on?'#0c0e0d':INK,nr:1,max:w-6})}
function glass(x,y,w,h,fn){g.save();rrect(x-3,y-3,w+6,h+6,8);g.fillStyle='#070707';g.fill();g.strokeStyle='rgba(255,255,255,.08)';g.stroke();rrect(x,y,w,h,5);g.clip();g.fillStyle='#070a09';g.fillRect(x,y,w,h);g.fillStyle=rad(x+w/2,y+h/2,w*.6,[0,lit(.05)],[1,lit(0)]);g.fillRect(x,y,w,h);fn();
 const q=g.createLinearGradient(x,y,x+w*.5,y+h);q.addColorStop(0,'rgba(255,255,255,.055)');q.addColorStop(.35,'rgba(255,255,255,.018)');q.addColorStop(1,'rgba(255,255,255,0)');g.fillStyle=q;g.fillRect(x,y,w,h);g.fillStyle=lin(x,y,x,y+14,'rgba(0,0,0,.6)','rgba(0,0,0,0)');g.fillRect(x,y,w,14);g.restore()}
const TR=['KICK','RUMBLE','DRONE','HAT','METAL','PERC','STAB','NOISE'];
function logo(x,y){ // Aufkleber
 g.save();g.translate(x,y);g.rotate(-.012);g.shadowColor='rgba(0,0,0,.8)';g.shadowBlur=7;g.shadowOffsetY=3;g.fillStyle='#c6c6be';rrect(0,0,214,70,3);g.fill();g.shadowColor='transparent';g.fillStyle=lin(0,0,214,70,'rgba(255,255,255,.20)','rgba(0,0,0,.10)','rgba(0,0,0,.28)');rrect(0,0,214,70,3);g.fill();
 g.font='900 74px B';g.letterSpacing='-3px';g.textBaseline='alphabetic';g.textAlign='left';g.fillStyle='#101110';const w=g.measureText('DICHT').width-3;g.save();g.translate(107,61);g.scale(198/w,.98);g.fillText('DICHT',-w/2,0);g.restore();
 for(let i=0;i<170;i++){g.fillStyle=`rgba(198,198,190,${rr(.3,.95)})`;const Y=R()<.6?rr(46,66):rr(4,66);g.fillRect(rr(4,210),Y,rr(.5,2.6),rr(.4,1.5))}
 for(let i=0;i<60;i++){g.fillStyle=`rgba(40,40,36,${rr(.05,.3)})`;g.beginPath();g.arc(R()<.5?rr(0,8):rr(0,214),R()<.5?rr(62,70):rr(0,70),rr(.3,1.1),0,7);g.fill()}
 for(let i=0;i<5;i++){g.strokeStyle=`rgba(198,198,190,${rr(.4,.8)})`;g.lineWidth=.7;const a=rr(5,190),b=rr(8,60);g.beginPath();g.moveTo(a,b);g.lineTo(a+rr(10,40),b+rr(-9,9));g.stroke()}
 g.fillStyle='rgba(0,0,0,.55)';g.beginPath();g.moveTo(214,56);g.lineTo(214,70);g.lineTo(198,70);g.fill();g.fillStyle=lin(198,56,212,70,'#e9e9e2','#94948c');g.beginPath();g.moveTo(213,55);g.lineTo(197,69);g.lineTo(203,60);g.closePath();g.fill();
 g.strokeStyle='rgba(255,255,255,.4)';g.lineWidth=.8;g.beginPath();g.moveTo(2,.5);g.lineTo(212,.5);g.stroke();g.restore();reg('btn','LOGO',x,y-2,214,72)}
function head(v,sub){logo(44,26);
 btn(286,36,62,52,'',true);g.fillStyle='#0c0e0d';g.beginPath();g.moveTo(308,50);g.lineTo(330,62);g.lineTo(308,74);g.fill();btn(358,36,62,52,'');g.fillStyle='#8b3a34';g.beginPath();g.arc(389,62,8,0,7);g.fill();
 glass(446,34,330,56,()=>{T('127.0',462,62,{s:34,w:700,a:'l',c:lit(),glow:9,ls:0});T('BPM',544,69,{s:13,a:'l',c:lit(.6)});T(sub[0],760,51,{s:17,w:700,a:'r',c:lit(),glow:6});T(sub[1],760,74,{s:14,w:500,a:'r',c:lit(.65)})});reg('btn','DISP',443,31,336,62);
 ['SEQ','SOUND','MIX'].forEach((s,i)=>btn(810+i*116,40,106,44,s,s==v,{fs:18}));
 knob(1240,54,28,.62,'PUMP',{fs:15,gap:20});knob(1366,54,28,.55,'MASS',{fs:15,gap:20});
 btn(1444,40,44,44,'?',false,{fs:19});btn(1500,40,56,44,'',false);g.strokeStyle='#d8dad6';g.lineWidth=2.2;g.lineJoin='round';rrect(1515,53,19,17,[2,2,6,6]);g.stroke();g.beginPath();g.arc(1535,60,4.6,-1.4,1.5);g.stroke();g.fillStyle=lit(.9);g.beginPath();g.arc(1522.4,59.5,2.5,0,7);g.arc(1526.8,59.5,2.5,0,7);g.fill();g.beginPath();g.moveTo(1520,60.6);g.lineTo(1529.2,60.6);g.lineTo(1524.6,66);g.fill()}
function foot(){const t=document.getElementById('tag');g.globalAlpha=.6;g.drawImage(t,1400,911,150,150*107/900);g.globalAlpha=1;reg('btn','TAG',1400,911,150,18);[[18,18],[1582,18],[18,922],[1582,922]].forEach(p=>screw(...p))}
const P={KICK:'x...x...x...x...',RUMBLE:'..xX..xX..xX..xX',DRONE:'X..............x',HAT:'..X...X...X...Xx',METAL:'...x......x..x..',PERC:'......x..x......',STAB:'......X.........',NOISE:'............x...'};
function seq(){head('SEQ',['A3  BUNKER','BAR 41 / 128']);
 T('PATTERN',44,143,{a:'l',s:15,w:700});for(let i=0;i<8;i++)btn(126+i*50,126,42,34,'A'+(i+1),i==2,{fs:15});
 btn(560,126,92,34,'VAR A',false);btn(662,126,92,34,'FILL',false);btn(764,126,92,34,'MUTATE',false);
 T('PAGE',1002,143,{a:'r',s:15,w:700});for(let i=0;i<4;i++)btn(1016+i*50,126,42,34,''+(i+1),i==0,{fs:15});
 T('SWING',1290,143,{a:'r',s:15,w:700});btn(1302,126,72,34,'54 %');T('LENGTH',1462,143,{a:'r',s:15,w:700});btn(1474,126,82,34,'64');
 const y0=176,h=53;plate(30,y0,1540,h*8+12);
 TR.forEach((t,r)=>{const y=y0+6+r*h;if(r==2){g.fillStyle=lit(.055);g.fillRect(33,y,1534,h)}if(r){g.fillStyle='rgba(0,0,0,.4)';g.fillRect(36,y-.5,1528,1);g.fillStyle='rgba(255,255,255,.03)';g.fillRect(36,y+.5,1528,1)}
  T(t,50,y+h/2,{a:'l',s:19,w:700,c:r==2?lit():INK,glow:r==2?6:0});btn(156,y+11,30,31,'M',r==7,{fs:14});btn(192,y+11,30,31,'S',false,{fs:14});
  const m=[.92,.55,.48,.2,.32,.28,.4,0][r];g.fillStyle='#070707';rrect(236,y+9,8,35,2);g.fill();g.save();g.shadowColor=lit(.7);g.shadowBlur=6;g.fillStyle=lit(.85);if(m)g.fillRect(238,y+42-31*m,4,31*m);g.restore();
  for(let s=0;s<16;s++){const x=264+s*78+Math.floor(s/4)*16,c=P[t][s],on=c!='.',v=c=='X'?1:.62;btn(x,y+7,68,39,'',on?(r==7?.25:v):false);
   if(on&&r==4&&s==10)T('50 %',x+34,y+26,{s:13,w:700,c:'#0c0e0d',nr:1});if(on&&r==5&&s==9)T('1:2',x+34,y+26,{s:13,w:700,c:'#0c0e0d',nr:1});
   if(s==4){g.save();g.strokeStyle=lit(.75);g.lineWidth=1.5;rrect(x-3.5,y+3.5,75,46,7);g.stroke();g.restore()}}});
 const Y=626;plate(30,Y,1540,92);T('DRONE',50,Y+25,{a:'l',s:17,w:700,c:lit(),glow:5});btn(50,Y+44,172,32,'CUTOFF',false,{fs:15});
 for(let s=0;s<16;s++){const x=264+s*78+Math.floor(s/4)*16,v=.18+.7*Math.pow(s/15,1.6);g.fillStyle='#090a0a';rrect(x,Y+10,68,72,4);g.fill();g.save();rrect(x,Y+10,68,72,4);g.clip();g.fillStyle=lin(x,Y+82-72*v,x,Y+82,lit(.75),lit(.14));g.fillRect(x,Y+82-72*v,68,72*v);g.fillStyle=lit();g.fillRect(x,Y+82-72*v,68,2);g.restore()}
 const S=734;plate(30,S,1540,168);T('SONG',50,S+25,{a:'l',s:17,w:700});btn(50,S+46,172,32,'SONG MODE',true,{fs:15});btn(50,S+86,81,32,'+ PART');btn(141,S+86,81,32,'COPY');T('4:02 min',50,S+142,{a:'l',s:15,w:500,c:DIM});
 const Q=[['INTRO',16,'A1',[1,0,1,0,0,0,0,1]],['TIEFER',16,'A2',[1,1,1,0,0,0,0,0]],['DRUCK',32,'A3',[1,1,1,1,1,1,0,0]],['LOCH',16,'B1',[0,0,1,0,1,0,1,1]],['ABRISS',32,'A4',[1,1,1,1,1,1,1,1]],['ENDE',16,'A1',[1,1,0,1,0,0,0,1]]];
 let x=264;const U=(1554-264)/128;Q.forEach((q,i)=>{const w=q[1]*U-6,cur=i==2;g.save();if(cur){g.shadowColor=lit(.4);g.shadowBlur=12}rrect(x,S+14,w,140,5);g.fillStyle=cur?'#1f2322':'#131414';g.fill();g.restore();rrect(x+.5,S+14.5,w-1,139,5);g.strokeStyle=cur?lit(.8):'rgba(255,255,255,.09)';g.lineWidth=cur?1.5:1;g.stroke();
  T(q[0],x+12,S+31,{a:'l',s:16,w:700,c:cur?lit():INK});T(q[2],x+w-12,S+31,{a:'r',s:14,w:500,c:DIM});q[3].forEach((o,k)=>{for(let b=0;b<q[1]/4;b++){const bw=(w-24)/(q[1]/4);g.fillStyle=o?lit(cur?.72:.36):'rgba(255,255,255,.035)';g.fillRect(x+12+b*bw,S+48+k*9,bw-2.5,5.5)}});T(q[1]+' BARS',x+12,S+137,{a:'l',s:13,w:500,c:DIM});x+=w+6});
 const px=264+40.4*U;g.save();g.shadowColor=lit(.9);g.shadowBlur=8;g.fillStyle=lit();g.fillRect(px,S+44,1.6,78);g.restore()}
function sound(){head('SOUND',['KICK','B  GIANT']);
 plate(30,120,196,782);TR.forEach((t,i)=>btn(46,136+i*94,164,80,t,i==0,{fs:21}));
 plate(242,120,1328,350);glass(262,140,1288,310,()=>{const X=262,Y=140,w=1288,h=310,m=Y+h/2+6;g.strokeStyle=lit(.07);g.lineWidth=1;for(let t=0;t<=450;t+=50){const x=X+24+t/KICK.ms*(w-48);g.beginPath();g.moveTo(x,Y+20);g.lineTo(x,Y+h-28);g.stroke();if(t&&t<450)T(t+' ms',x,Y+h-14,{s:13,w:500,c:lit(.5)})}
  const n=KICK.hi.length,A=118;const px=i=>X+24+i/n*(w-48);g.beginPath();for(let i=0;i<n;i++)g.lineTo(px(i),m-KICK.hi[i]*A);for(let i=n-1;i>=0;i--)g.lineTo(px(i),m-KICK.lo[i]*A);g.closePath();g.save();g.shadowColor=lit(.55);g.shadowBlur=14;g.fillStyle=lin(0,m-A,0,m+A,lit(.85),lit(.42),lit(.85));g.fill();g.strokeStyle=lit(.95);g.lineWidth=1.6;g.stroke();g.restore();
  T('GIANT KICK',X+w-24,Y+30,{s:22,w:700,a:'r',c:lit(),glow:8});T('33 Hz   C1',X+w-24,Y+56,{s:16,w:500,a:'r',c:lit(.7)})});
 // GIANT
 plate(242,486,300,416);T('GIANT',392,512,{s:24,w:900,ls:2});knob(392,672,98,.66,'',{});T('DRY',302,794,{s:15});T('A',304,576,{s:15,c:DIM});T('B',480,576,{s:15,w:700,c:lit(),glow:6});T('C',482,794,{s:15});T('one knob from punch to earthquake',392,858,{s:14,w:500,c:DIM});
 const G=[['BODY',['TUNE','33 Hz',.3],['FALL','200 Hz',.55],['SPEED','40 ms',.5],['LENGTH','150 ms',.6]],['ATTACK',['IMPACT','45 %',.45],['KNOCK','30 %',.3],['CLICK','16 %',.16]],['DIRT',['DRIVE','5.5',.62],['WARM','10 %',.2],['EDGE','30 %',.3]],['SPACE',['ROOM','28 %',.28],['SIZE','130 ms',.4],['SUB','40 %',.4],['HOLD','160 ms',.45]]];
 const B=[[558,486,570],[1144,486,426],[558,700,426],[1000,700,570]];
 G.forEach((q,i)=>{const [x,y,w]=B[i],k=q.slice(1);plate(x,y,w,202);T(q[0],x+w/2,y+22,{s:16,w:700,ls:1.5});k.forEach((p,j)=>knob(x+w*(j+.5)/k.length,y+98,38,p[2],p[0],{val:p[1],fs:15,gap:24}))})}
function mix(){head('MIX',['A3  BUNKER','PEAK  -3.0 dB']);
 const N=[...TR,'HALL','DELAY'],w=122,V=[.8,.62,.55,.42,.5,.46,.52,.3,.5,.44],ME=[.93,.6,.5,.22,.34,.3,.42,0,.36,.25];const rows=[['HIGH',206],['LOW',290],['DRIVE',374]];
 N.forEach((n,i)=>{const x=30+i*(w+5)+(i>7?14:0),c=x+w/2;plate(x,120,w,782);T(n,c,144,{s:19,w:700,c:i==0?lit():INK,glow:i==0?6:0});g.fillStyle='rgba(0,0,0,.5)';g.fillRect(x+10,162,w-20,1);
  const kn=i<8?[['HIGH',.5,1],['LOW',i==0?.62:.5,1],['DRIVE',[.4,.5,.35,.1,.45,.2,.3,.1][i]],['HALL',[0,.1,.4,.1,.35,.3,.5,.6][i]],['DELAY',[0,0,.1,.05,.4,.2,.65,.2][i]],['PUMP',[0,.8,.7,.3,.4,.3,.6,.7][i]]]:i==8?[['SIZE',.6],['DARK',.75],['DECAY',.55],['PRE',.2],['WIDTH',.5],['PUMP',.8]]:[['TIME',.5],['DARK',.7],['FEED',.55],['DIRT',.35],['WIDTH',.7],['PUMP',.6]];
  kn.forEach((k,j)=>knob(x+w*(j%2?.74:.26),200+(j>>1)*85,17,k[1],k[0],{bi:k[2],fs:14,gap:22}));
  btn(x+14,436,44,32,'M',i==7,{fs:15});btn(x+w-58,436,44,32,'S',false,{fs:15});fader(x+42,492,340,V[i],ME[i],x+88);
  T(['0.0','-6.2','-8.4','-14','-9.8','-11','-9.0','-inf','-10','-13'][i],c,862,{s:15,w:700});btn(x+20,874,w-40,20,'',false);T(i<8?'OUT '+(i+1):'MIX',c,884,{s:13,w:700,nr:1})});
 const x=1328,W2=242;plate(x,120,W2,782);T('MASTER',x+W2/2,144,{s:19,w:700,c:lit(),glow:6});g.fillStyle='rgba(0,0,0,.5)';g.fillRect(x+10,162,W2-20,1);
 [['GLUE',.45],['WEIGHT',.6],['DARK',.4],['WIDTH',.5],['CEILING',.7],['LOUD',.35]].forEach((k,j)=>knob(x+W2*[.19,.5,.81][j%3],202+(j/3|0)*85,20,k[1],k[0],{fs:14}));
 btn(x+22,350,W2-44,36,'EAR SAFE',true,{fs:16});glass(x+22,408,W2-44,60,()=>{T('-10.0',x+36,438,{s:28,w:700,a:'l',c:lit(),glow:8,ls:0});T('LUFS',x+W2-36,438,{s:15,a:'r',c:lit(.65)})});
 fader(x+76,492,340,.8,.88,x+146,1);T('-3.0 dB',x+W2/2,862,{s:16,w:700});btn(x+50,874,W2-100,20,'');T('MAIN OUT',x+W2/2,884,{s:13,w:700,nr:1})}
function fader(x,y,h,v,m,mx,big){const cw=big?56:44,ch=big?70:58;g.fillStyle='#050505';rrect(x-3.5,y,7,h,3);g.fill();g.strokeStyle='rgba(255,255,255,.08)';g.lineWidth=1;g.stroke();for(let i=0;i<=10;i++){g.fillStyle='rgba(200,204,200,.28)';const Y=y+ch/2+i*(h-ch)/10;g.fillRect(x-cw/2,Y,9,1);g.fillRect(x+cw/2-9,Y,9,1)}
 for(let c=0;c<(big?2:1);c++){const X=mx+c*18;g.fillStyle='#060606';rrect(X-6,y,12,h,3);g.fill();const n=42;for(let i=0;i<n;i++){const on=i/n<m-c*.02;g.save();if(on){g.shadowColor=lit(.7);g.shadowBlur=5}g.fillStyle=on?lit(.45+.5*i/n):lit(.05);g.fillRect(X-4,y+h-7-i*(h-8)/n,8,5);g.restore()}reg('btn','METER',X-6,y,12,h)}
 const Y=y+(1-v)*(h-ch),X=x-cw/2+rr(-.6,.6);reg('btn','FADER',X,Y,cw,ch);g.save();g.shadowColor='rgba(0,0,0,.9)';g.shadowBlur=11;g.shadowOffsetY=8;g.shadowOffsetX=3;rrect(X,Y,cw,ch,4);g.fillStyle='#181919';g.fill();g.restore();rrect(X,Y,cw,ch,4);g.fillStyle=lin(0,Y,0,Y+ch,'#4a4c4b','#2a2b2b','#141515','#242525','#383a39','#171818');g.fill();
 for(let i=0;i<9;i++){const q=Y+6+i*(ch-12)/8;if(i==4)continue;g.fillStyle='rgba(0,0,0,.42)';g.fillRect(X+3,q,cw-6,1.3);g.fillStyle=`rgba(255,255,255,${rr(.05,.14)})`;g.fillRect(X+3,q+1.3,cw-6,.8)}g.fillStyle='#e2e4df';g.fillRect(X+2,Y+ch/2-1.4,cw-4,2.8);g.fillStyle=rad(X+cw*rr(.3,.6),Y+ch*.7,cw*.5,[0,'rgba(255,255,255,.07)'],[1,'rgba(255,255,255,0)']);g.fillRect(X,Y,cw,ch)}
window.draw=(v,c)=>{seed=11;if(c)L=c;boxes=[];g.clearRect(0,0,W,H);metal();({SEQ:seq,SOUND:sound,MIX:mix})[v]();foot();
 const E=[];for(let i=0;i<boxes.length;i++){const a=boxes[i];if(a.x<14||a.y<12||a.x+a.w>W-14||a.y+a.h>H-8)E.push('RAND '+a.n);for(let j=i+1;j<boxes.length;j++){const b=boxes[j];if(b.t=='btn'&&b.n=='DISP'||a.n=='DISP')continue;const p=1;if(a.x+p<b.x+b.w&&b.x+p<a.x+a.w&&a.y+p<b.y+b.h&&b.y+p<a.y+a.h)E.push(`${a.t}:${a.n} x ${b.t}:${b.n}`)}}return E}
