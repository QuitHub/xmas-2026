// The two-chest simulator must share its numbers with Game.h and end properly.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const read=f=>fs.readFileSync(path.join(__dirname,f),'utf8');
const src=read('../simulator/duel.html').split('<script>')[1].split('// End of the rules.')[0];
const {Match,budget,travel,windows}=new Function(src+'return {Match,budget,travel,windows}')();
assert.equal(travel(2,6),435);
assert.deepEqual([0,43,44,86,500].map(budget),[1800,510,510,300,300]);
for(let n=1;n<500;n++)assert(budget(n)<=budget(n-1));
assert(read('../firmware/ChristmasWhackAMole/Game.h').includes('window[] = {'+windows.join(',')+'}'));
const masks=[1,3,2,5,15,10,4,12,8];
function play(miss,loop){
 const events=[],m=new Match(Math.random,(i,w)=>events.push([i,w]));m.start(0);
 for(let t=0;!m.over&&t<9e5;t++){
  m.tick(t);
  m.side.forEach((s,i)=>{if(s.stage==='live'&&t-s.cue===150&&!miss[i].includes(m.turn))for(const b of [1,2,4,8])if(masks[m.target]&b)m.press(i,b,t)});
 }
 assert(m.over);return {m,events}
}
let r=play([[4],[2,5,9]]);
assert.equal(r.m.winner,0);assert.equal(r.m.turn,10);assert.deepEqual(r.m.side.map(s=>s.life),[2,0]);assert.equal(r.m.side[0].at,9);
r=play([[1,3,6,8],[0,2,6]]);
assert.equal(r.m.winner,1);assert.equal(r.events.filter(e=>e[1]==='sudden').length,1);
console.log('Two-chest simulator tests passed');
