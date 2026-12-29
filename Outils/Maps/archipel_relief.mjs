// Relief de la map proposée. Mètres ; x = est, y = nord. Mer à 0. Map de 10 km de côté.
export const SIZE=10000;
const fr=v=>v-Math.floor(v), hash=(i,j)=>fr(Math.sin(i*127.1+j*311.7)*43758.5453);
export function noise(x,y){const i=Math.floor(x),j=Math.floor(y);let u=x-i,v=y-j;u=u*u*(3-2*u);v=v*v*(3-2*v);
 const a=hash(i,j),b=hash(i+1,j),c=hash(i,j+1),d=hash(i+1,j+1);return (a+(b-a)*u+(c-a)*v+(a-b-c+d)*u*v)*2-1}
export function fbm(x,y,o=4){let s=0,a=.5;for(let k=0;k<o;k++){s+=a*noise(x+k*17.3,y-k*9.1);x*=2.03;y*=2.03;a*=.5}return s}
const ridge=(x,y,o=4)=>{let s=0,a=.5;for(let k=0;k<o;k++){s+=a*(1-Math.abs(noise(x+k*7.7,y+k*3.1))*1.6);x*=2.05;y*=2.05;a*=.5}return Math.max(0,s)};
export const ss=(a,b,v)=>{v=Math.min(1,Math.max(0,(v-a)/(b-a)));return v*v*(3-2*v)};
export const VOLCAN={x:900,y:3050,r:1350,h:1150};
// petites îles : x,y,rayon,hauteur,falaise
const isles=[[-900,350,420,70],[-250,-500,330,55],[250,650,380,90],[-650,-1100,260,45],[900,-150,300,60],[-1400,1500,360,120],[700,-1050,240,40],
 [3700,-3700,620,230],[3000,-4250,260,60],[4350,-3000,240,70],[-300,1350,220,50],[1500,900,240,60]];
export function canyonAxis(x){return 350+420*Math.sin((x-2200)/620)}
export function height(x,y){
 const wx=x+420*fbm(x/1500,y/1500,4), wy=y+420*fbm(x/1500+9,y/1500-5,4);
 let h=-60;const up=v=>{if(v>h)h=v};
 // Continent à l'ouest : plage, plaine, puis montagnes au bord
 {const m=(-2650-wx+500*Math.sin(wy/1500))/2400; // 0 à la côte, 1 au bord
  if(m>-.2){const plain=m<0?m*300:Math.min(24,m*260)+ss(.08,.4,m)*(30+45*fbm(x/600,y/600));
   const mt=ss(.42,1,m)*(760*ridge(x/1500,y/1500)+120)*(1-.75*Math.exp(-(((y+200)/900)**2)));up(plain+mt)}}
 // Volcan
 {const r=Math.hypot(wx-VOLCAN.x,wy-VOLCAN.y)*.6+.4*Math.hypot(x-VOLCAN.x,y-VOLCAN.y),q=r/VOLCAN.r;
  if(q<1.25){let c=q>1?-(q-1)*260:VOLCAN.h*Math.pow(1-q,1.45)*1.5+18*Math.min(1,(1-q)*8);
   const a=Math.atan2(y-VOLCAN.y,x-VOLCAN.x);c*=1+.10*Math.sin(a*9+2*fbm(x/400,y/400))*ss(.15,.5,q)*(1-ss(.8,1,q));
   const rim=VOLCAN.h*.86;if(q<.36){const cr=ss(.13,.31,q);c=Math.min(c,300+(rim-300)*cr+40*fbm(x/150,y/150))}
   // brèche au sud-ouest pour entrer en volant
   const da=Math.atan2(Math.sin(a+2.0),Math.cos(a+2.0));if(q<.62)c=Math.min(c,300+3200*Math.max(0,Math.abs(da)*q-.055));
   up(c)}}
 // Grande île à l'est : plateau à falaises, coupé par un canyon inondé
 {const wb=520*fbm(x/900+3,y/900+8,4),dx=(wx+wb-3250)/1450,dy=(wy+wb*.8-450)/1750,m=1-Math.hypot(dx,dy)+.10*fbm(x/500+6,y/500,3);
  if(m>-.25){let c=m<0?m*260:Math.min(1,m*14)*26;
   c+=ss(.10,.17,m)*(150+60*fbm(x/500,y/500))+ss(.30,.36,m)*(170+70*fbm(x/420+4,y/420))+ss(.5,.56,m)*150*ss(-.1,.2,fbm(x/700+2,y/700));
   const dc=Math.abs(y-canyonAxis(x)-60*fbm(x/250,x/310));if(c>-18)c=-18+(c+18)*ss(75,185,dc);up(c)}}
 // Petites îles
 for(const [ix,iy,ir,ih] of isles){const d=Math.hypot(x-ix,y-iy);if(d>ir*2)continue;const m=1-(d+ir*.55*fbm(x/260,y/260+ix,3))/ir;
  up(m<0?m*70:Math.min(10,m*70)+ss(.25,.75,m)*ih*(1+.9*fbm(x/170,y/170)))}
 return h+(h>12?6*fbm(x/90,y/90,3):0)}

export const canyonY=x=>canyonAxis(x)+60*fbm(x/250,x/310);
