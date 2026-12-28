// Node test with browser stubs. Exercises the real script embedded in Panel.h.
const fs=require('node:fs'), assert=require('node:assert/strict');
const source=fs.readFileSync(require('node:path').join(__dirname,'../firmware/ChristmasWhackAMole/Panel.h'),'utf8');
const script=source.split('<script>')[1].split('</script>')[0];
const model={}, events={}, calls=[];
class Element{
 constructor(){this.children=[];this.dataset={};this.classList={toggle:(name,x)=>this[name]=x}}
 setAttribute(k,v){this[k]=String(v)}
 toggleAttribute(k,v){this[k]=v}
 append(e){this.children.push(e)}
 add(e){this.append(e)}
 click(){if(!this.disabled)return this.onclick()}
 set innerHTML(v){
  this.lastChild=new Element();
  this.children=Array.from(v.matchAll(/class="chord"/g)).map(()=>new Element());
 }
}
for(const [_,id] of source.matchAll(/ id="(\w+)"/g))model[id]=new Element();
for(let i=0;i<4;i++){model.pads.append(new Element());model.steps.append(new Element());model.steps.children[i].dataset.move=['-10','-5','5','10'][i]}
const Option=class{constructor(text,value){this.value=value}};
const document={createElement:()=>new Element(),addEventListener:(event,f)=>events[event]=f,querySelectorAll:()=>model.steps.children,getElementById:id=>{if(!model[id])throw Error('missing '+id);return model[id]}};
let timerFn;
const setTimeout=(fn,t)=>{if(t===500)timerFn=fn},clearTimeout=()=>{},sleep=()=>new Promise(r=>setImmediate(r));
let s={phase:'locked',ready:false,armed:false,level:0,score:0,hits:0,turn:0,life:3,best:0,target:9,keys:0,muted:false,pulse:0,stops:Array(10).fill(0),speed:160,settle:80,token:'mytoken',rev:12};
let fail=false,bad=false;
async function fetch(url,opt){
 if(fail)throw Error('disconnected');
 const result=(body,ok=true)=>({text:async()=>body,ok});
 if(url==='/state')return result(JSON.stringify(s));
 assert(['/cmd','/network'].includes(url));assert.equal(opt.method,'POST');
 const form=Object.fromEntries(opt.body);
 assert.equal(form.token,s.token);assert.equal(+form.rev,s.rev);
 if(url==='/network'){
  assert.equal(s.phase,'locked');
  if(form.cmd==='save'){
   assert.equal(form.key,'A-ABCDEFGHIJKLMNOPQRSTUVWXYZ');assert.equal(form.password,'a+b &c/d');
   assert.equal(form.ssid,'House 2.4');s.home=s.remote=true;s.identity='A'
  }else{assert.equal(form.cmd,'local');assert.equal(form.password,undefined);s.remote=false}
  s.rev++;return result('ok')
 }
 const cmd=form.cmd,v=+form.v;calls.push([cmd,v]);
 if(bad)return result('Test denied',false);
 if(cmd==='begin')s.phase='confirm';
 if(cmd==='step')s.pulse+=v;
 if(cmd==='mark')s.stops[v]=s.pulse;
 if(cmd==='speed')s.speed=v;
 if(cmd==='settle')s.settle=v;
 if(cmd==='level')s.level=v;
 if(cmd==='start')s.phase='home';
 if(cmd==='stop')s.phase='menu';
 if(cmd==='mute')s.muted=!!v;
 if(cmd==='cancel'||cmd==='off'||cmd==='save'){
 if(cmd==='save')s.ready=true;
 s.phase='locked';s.armed=false;s.pulse=0
 }
 s.rev++;
 return result('ok')
}
eval(script);
(async()=>{
const m=model;
const tap=async e=>{assert(!e.hidden&&!e.disabled,'Control unavailable '+e.textContent);await e.click();await sleep()};
await sleep();assert.equal(m.link.textContent,'Connected');
await tap(m.action);assert(m.play.hidden&&!m.setup.hidden);
assert(m.network.hidden, 'A public build should hide internet setup');
s.relayAvailable=true;await timerFn();
assert(!m.network.hidden&&m.local.hidden&&m.identityPanel.open);
m.code.value='a-abcdefghijklmnopqrstuvwxyz';m.ssid.value='House 2.4';m.password.value='a+b &c/d';
await tap(m.internet);assert(!m.code.value&&!m.password.value&&!m.ssid.value);
assert(m.mode.textContent.includes('Box A')&&!m.local.hidden);await tap(m.local);
assert(m.mode.textContent.includes('Nearby')&&m.local.hidden);
await tap(m.clear);assert(!calls.length);assert(m.clear.textContent.includes('again'));await tap(m.clear);assert.equal(calls[0][0],'clear');
await tap(m.begin);assert.equal(s.phase,'confirm');assert(m.tabPlay.disabled&&m.steps.hidden&&m.network.hidden);
s.phase='calibration';s.pulse=1500;await timerFn();
for(let i=0;i<4;i++)m.steps.children[3].click();
await sleep();assert.equal(s.pulse,1510);await tap(m.mark);assert.equal(s.stops[8],1510);
await tap(m.stops.children[2]);assert.equal(s.stops[2],0);
m.speed.value='165';await m.speed.onchange();assert.equal(s.speed,165);
s.stops=[1760,1940,2120,1030,1330,1630,880,1180,1480,1850];await timerFn();
await tap(m.save);assert.equal(s.ready,true);assert(m.setup.hidden&&!m.play.hidden);
s.practice=true;await timerFn();assert.equal(m.title.textContent,'Ready to practise');assert(m.hint.textContent.includes('6'));
s.practice=false;s.armed=true;s.phase='live';s.target=8;await timerFn();
assert.equal(m.result.textContent,'caught out of 4');assert(!m.pads.hidden&&m.pads.children[3].on);
assert.equal(m.title.textContent,'Bottom right');s.level=1;s.target=4;await timerFn();
assert(m.pads.children.every(p=>p.on));assert.equal(m.result.textContent,'caught out of 9');
s.level=2;await timerFn();assert.equal(m.result.textContent,'caught out of 9');assert(m.pads.hidden);
s.level=0;s.phase='menu';s.target=6;await timerFn();
assert(m.pads.children[2].on);assert(m.map.children[6].active);assert.equal(m.title.textContent,'Bottom left');
s.target=4;await timerFn();
assert(m.pads.children.every(p=>p.on)&&m.map.children[4].active);
assert.equal(m.title.textContent,"Centre");assert(m.hint.hidden);
assert(m.action.textContent.includes('Corners'));await tap(m.levels.children[4]);assert(m.levels.children[8].hidden);await tap(m.action);s.phase='live';await timerFn();
assert(m.map.hidden&&!m.scorecard.hidden);assert.equal(m.title.textContent,'Eyes on the box');
assert(m.levels.hidden);assert.equal(s.level,4);await tap(m.action);await tap(m.mute);await tap(m.off);
s.phase='locked';await timerFn();await tap(m.pair);assert.equal(calls.at(-1)[0],'pair');
s.phase='pairing';await timerFn();assert(m.pair.disabled&&!m.partner.hidden);
Object.assign(s,{phase:'menu',armed:true,paired:true,near:true,level:0});await timerFn();assert(!m.levels.children[8].hidden);
await tap(m.levels.children[8]);assert.equal(s.level,8);
s.phase='ready';await timerFn();assert(m.levels.hidden);assert.equal(m.action.textContent,'Stop waiting');await tap(m.action);assert.equal(calls.at(-1)[0],'stop');
Object.assign(s,{phase:'sync',life:2,hits:7});await timerFn();assert.equal(m.count.textContent,'♥♥♡');
Object.assign(s,{phase:'end',won:true,theirHits:5});await timerFn();assert.equal(m.round.textContent,'You win!');
Object.assign(s,{phase:'locked',armed:false,pulse:0});
fail=true;await timerFn();assert(m.action.disabled&&m.link.textContent==='Offline');fail=false;await timerFn();await tap(m.action);await tap(m.begin);
s.phase='calibration';s.pulse=2250;await timerFn();assert(m.steps.children[2].disabled&&m.steps.children[3].disabled);bad=true;await tap(m.steps.children[0]);assert.equal(m.note.textContent,'Test denied');bad=false;await tap(m.cancel);
console.log('Panel state tests passed',calls)
})().catch(e=>{console.error(e);process.exitCode=1});
