import test from 'node:test';
import assert from 'node:assert/strict';
import {EventEmitter} from 'node:events';
import {PassThrough} from 'node:stream';
import {WindowsNative} from '../src/native-windows.mjs';
import {MacMediaSource} from '../src/media-macos-source.mjs';
import {SystemCollector} from '../src/system.mjs';
import {validateMedia} from '../src/media.mjs';
function helper(){const p=new EventEmitter();p.stdin=new PassThrough();p.stdout=new PassThrough();p.stderr=new PassThrough();p.kill=()=>{p.killed=true;};return p;}
test('Windows bridge handles split UTF-8, requests out of order and helper failure/restart',async()=>{
  const children=[];const api=new WindowsNative({spawnProcess:()=>{const p=helper();children.push(p);return p;}});
  try{
    const a=api.get(),b=api.request('system');const p=children[0];
    p.stdout.write('{"id":2,"result":{"cores":4}}\n');assert.deepEqual(await b,{cores:4});
    const reply=Buffer.from('{"id":1,"result":{"title":"Björk"}}\n');const split=reply.indexOf(Buffer.from('ö'))+1;
    p.stdout.write(reply.subarray(0,split));p.stdout.write(reply.subarray(split));assert.equal((await a).title,'Björk');
    const failed=api.get();p.emit('exit',1);await assert.rejects(failed,/exited/);assert(p.killed);
    const restarted=api.get();children[1].stdout.write('{"id":4,"result":null}\n');assert.equal(await restarted,null);
  }finally{api.close();}
});
test('Windows bridge times out all requests and can be closed during a request',async()=>{
  const api=new WindowsNative({spawnProcess:helper,timeout:10});
  await assert.rejects(api.get(),/timed out/);
  const pending=api.get();api.close();await assert.rejects(pending,/stopped/);
});
test('Windows media preserves advertised controls and stale-target protection',async()=>{
  let sent;const api={get:async()=>({source:'windows',bundleIdentifier:'Chrome',processIdentifier:0,title:'Track',artist:'Artist',album:'Album',playing:true,elapsedTimeNow:1.25,duration:90,actions:['pause','previous']}),send:async(...args)=>{sent=args;},close:()=>{}};
  const source=new MacMediaSource({api});let snapshot;
  try{await source.start(value=>{snapshot=value;});assert.equal(validateMedia(snapshot).source,'windows');assert.deepEqual(snapshot.actions,['pause','previous']);
    await source.send({target:snapshot.target,action:'previous'});assert.equal(sent[0],'previous');assert.equal(JSON.parse(sent[1])[0],'Chrome');
    await assert.rejects(source.send({target:'old',action:'next'}),/changed/);
  }finally{await source.stop();}
});
test('Windows metrics use native counters and preserve unavailable first-interval CPU',async()=>{
  let now=0;
  const system={platform:()=> 'win32',cpus:()=>[{times:{user:now/2,idle:now/2,nice:0,sys:0,irq:0}}],totalmem:()=>8*1048576,freemem:()=>2*1048576,hostname:()=> 'Windows',uptime:()=>42};
  const native={request:async()=>({rows:[{pid:42,seconds:now/2000,rss:1048576,name:'Spotify'}],traffic:{iface:'ethernet',rx:now*10,tx:now},battery:-1,power:3,disk_total_mib:64000,disk_free_mib:32000,volume:'C:'})};
  const collector=new SystemCollector({system,native,clock:()=>now});
  assert.equal((await collector.sample()).cpu,-1);now=2000;const next=await collector.sample();
  assert.equal(next.cpu,50);assert.equal(next.ram,75);assert.equal(next.down_bps,10000);assert.equal(next.ct0_value,500);assert.equal(next.mt0_name,'Spotify');
});
