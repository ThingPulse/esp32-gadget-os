import test from 'node:test';
import assert from 'node:assert/strict';
import {MediaBridge,validateMedia} from '../src/media.mjs';
const snapshot=()=>({type:'snapshot',target:'test-track',source:'spotify-desktop',title:'Song',artist:'Artist',playing:true,position:12,duration:180,actions:['play','pause','next','previous']});
test('media bounds metadata, artwork, loading state and native sources',()=>{
 const s=validateMedia({...snapshot(),title:'🎵'.repeat(100),duration:Infinity,actions:['next','shell'],artworkLoading:true});
 assert(Buffer.byteLength(s.title)<=60);assert.equal(s.duration,-1);assert.deepEqual(s.actions,['next']);assert.equal(s.artworkLoading,true);
 assert.throws(()=>validateMedia({...snapshot(),artwork:'garbage'}));assert.throws(()=>validateMedia({...snapshot(),target:'bad/target'}));assert.throws(()=>validateMedia({...snapshot(),source:'youtube'}));
 assert.equal(validateMedia({...snapshot(),artwork:Buffer.alloc(51200).toString('base64')}).artwork.length,51200);
});
test('bridge handles artwork progress, reboot, loading metadata and stale sessions',async()=>{
 let now=10000,command={boot:1},calls=[],sent=[];
 const provider={send:async c=>sent.push(c)};
 const service={state:{id:'device',token:'token',address:'local'},abort:new AbortController(),transport:{request:async(_a,path,{data})=>{calls.push({path,data});return {status:200,body:path==='/v1/media/command'?command:{}};}}};
 const bridge=new MediaBridge({service,provider,clock:()=>now});bridge.enabled=true;
 bridge.receive({...snapshot(),artworkLoading:true});await bridge.step();assert.equal(calls.at(-1).data.art_loading,1);
 bridge.receive({...snapshot(),artwork:Buffer.alloc(51200,42).toString('base64')});command={boot:1,id:1,target:'other-track',action:'next'};now+=1000;await bridge.step();assert.equal(sent.length,0);assert.equal(bridge.offset,800);assert.equal(calls.at(-1).data.art_loading,0);
 command={boot:1,id:2,target:'test-track',action:'next'};now+=1000;await bridge.step();assert.equal(sent.length,1);
 command={boot:2};now+=1000;await bridge.step();assert.equal(bridge.offset,800);
 now+=7000;await bridge.step();assert.equal(calls.at(-1).data.available,0);assert.equal(sent.length,1);
 bridge.receive({type:'clear'});assert.equal(bridge.last,null);
});
test('playback preserves fractional timing and accounts for Companion residence exactly once',async()=>{
 let now=10000,published;
 const service={state:{id:'d',token:'t',address:'local'},abort:new AbortController(),transport:{request:async(_a,path,{data})=>{if(path.endsWith('/playback'))published=data;return {status:200,body:{boot:1}};}}};
 const bridge=new MediaBridge({service,provider:{},clock:()=>now});bridge.enabled=true;
 bridge.receive({...snapshot(),position:114.8});now+=650;await bridge.step();assert.equal(published.position_ms,115450);
 bridge.receive({...snapshot(),position:114.8,playing:false});now+=650;await bridge.step();assert.equal(published.position_ms,114800);
});

test('lyrics chunks retry rejection, cycle for late app openings and reset after device reboot',async()=>{
 const {MediaExtras}=await import('../src/media-extras.mjs');
 let now=10000,boot=1,reject=true;const chunks=[];
 const extras=new MediaExtras({clock:()=>now});extras.observe=()=>{};extras.value={state:'ready',plain:Array.from({length:23},(_,i)=>`Demo line ${i}`)};
 const service={state:{id:'device',token:'token',address:'local'},abort:new AbortController(),transport:{request:async(_a,path,{data})=>{
  if(path.endsWith('/lyrics')){chunks.push(data);return {status:reject?429:200,body:{}};}
  return {status:200,body:path.endsWith('/command')?{boot}:{}};
 }}};
 const bridge=new MediaBridge({service,provider:{},extras,clock:()=>now});bridge.enabled=true;
 const step=async()=>{bridge.receive(snapshot());await bridge.step();now+=600;};
 await step();reject=false;await step();await step();await step();await step();
 assert.deepEqual(chunks.map(c=>c.offset),[0,0,10,20,0]);
 boot++;await step();assert.equal(chunks.at(-1).offset,0);
 assert(chunks.every(c=>c.target==='test-track'&&Buffer.byteLength(JSON.stringify(c))<=2048));
});
