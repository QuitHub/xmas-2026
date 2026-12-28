const assert=require('node:assert/strict'),fs=require('fs');
const src=fs.readFileSync(require('path').join(__dirname,'../simulator/index.html'),'utf8').split('<script>')[1].split('</script>')[0].split('const $=id=>')[0]
function display(){}function recordBest(){}function motor(){}
let sound=false,audio=null;
eval(src+`
for(let i=0;i<9;i++){
 let [x,y,a]=holes[i],r=Math.floor(i/3),v=([ -44,17,32][r]+a)*Math.PI/180,R=[124,99,74][r];
 assert(Math.hypot(x-144-R*Math.sin(v),y-142+R*Math.cos(v))<.0001)
 assert.equal(decode(combos[i].reduce((z,k)=>z|1<<k,0)),i);
}
for (const m of [6,9,15]) assert.equal(decode(m),4);
for (const m of [7,11,13,14]) assert.equal(decode(m),-1);
for (level=0;level<5;level++) assert.equal(pairTail(),[100,90,85,65,55][level]);
level=0;
for(const a of [...holes.map(h=>h[2]),BLANK])for(const b of [...holes.map(h=>h[2]),BLANK]){
 const move=trajectory(a,b);
 assert.equal(move.at(0),a);assert.equal(move.at(move.ms),b);
 for(let t=0;t<move.ms;t++){
  let step=(move.at(t+1)-move.at(t))*Math.sign(b-a);assert(step>=-1e-8&&step<60/rate+1e-6)
 }
}
console.log('Full swing incl settle',trajectory(-62,62).ms+settle,'ms')
let t=100;
function tick(dt){t+=dt;advance(t)}
function waitfor(st){let n=0;while(stage!==st&&n++<1000&&mode==='game')tick(8);assert.equal(stage,st)}
function live(){waitfor('live');assert.equal(angle,holes[target][2])}
function answer(p,rt=170){
 let sequence=p.slice();
 tick(rt-(p.length-1)*25);press(sequence.shift(),t);
 for(let i of sequence){tick(25);press(i,t)}
 tick(grace()+18)
}
for(level=0;level<4;level++){
 startGame(t);
 for(let i=0;i<18;i++){
  live();
  if(i===2){pause(t);tick(30000);pause(t)}
  answer(combos[target],142.7);assert.equal(records[i].result,'hit');assert.equal(records[i].rt,143)
 }
 waitfor('idle');assert.equal(mode,'end');assert.equal(hits,18);
 for(let n of [0,9])assert.equal(new Set(records.slice(n,n+9).map(r=>r.target)).size,9)
}
level=4;startGame(t);waitfor('aim');tick(5);press(0,t);assert.equal(life,2);assert.equal(records[0].result,'early')
live();answer([0,1,2]);assert.equal(life,1);assert.equal(records[1].result,'wrong')
live();tick(570);assert.equal(life,0);assert.equal(records[2].result,'late');waitfor('idle');
for(let rt of [450,350,250,150]){
 startGame(t);let k=0;
 while(mode==='game'&&k++<80){
  while(stage!=='live'&&mode==='game')tick(10);
  if(mode==='end')break;
  answer(target===4?[2,1]:combos[target],rt)
 }
 assert.equal(life,0);assert(hits>0);console.log('Fixed latency',rt,'ms =>',hits,'caught',turn,'turns')
}
for(let n=0;n<75;n++){
 startGame(t);live();const combo=combos[target];answer(combo,limit-1);
 assert.equal(hits,1);assert.equal(records[0].rt,539)
}
console.log('All tests passed')
`)
