import test from 'node:test';
import assert from 'node:assert/strict';
import {MacMediaSource,bitmapToRgb565} from '../src/media-macos-source.mjs';
import {MediaBridge} from '../src/media.mjs';
const track={bundleIdentifier:'com.spotify.client',title:'Track',artist:'Artist',playing:true,elapsedTimeNow:7,duration:100};
test('native source converts once, follows sources, clears idle, rejects stale commands',async()=>{
 const updates=[],sent=[];let conversions=0;
 const source=new MacMediaSource({api:{get:async()=>track,send:async(...args)=>sent.push(args)},artwork:()=>{conversions++;return Buffer.alloc(51200).toString('base64');}});
 await source.start(v=>updates.push(v));
 try{
  const original=updates.at(-1);assert.equal(original.source,'spotify-desktop');
  source.publish({...track,artworkData:'aA=='});source.publish({...track,artworkData:'aA=='});assert.equal(conversions,1);
  await source.send({target:original.target,action:'pause'});assert.equal(sent.length,1);
  source.publish({...track,bundleIdentifier:'com.google.Chrome'});assert.equal(updates.at(-1).source,'macos');
  await assert.rejects(source.send({target:original.target,action:'next'}),/changed/);
  source.publish(null);assert.equal(updates.at(-1).type,'clear');
  await assert.rejects(source.send({target:original.target,action:'play'}),/changed/);
 }finally{await source.stop();}
});
test('artwork converts BGRA to little-endian RGB565',()=>{
 const bitmap=Buffer.alloc(160*160*4);bitmap.set([0,0,255,255,0,255,0,255,255,0,0,255]);
 const result=Buffer.from(bitmapToRgb565(bitmap),'base64');
 assert.equal(result.length,51200);assert.deepEqual([...result.subarray(0,6)],[0,248,224,7,31,0]);
 assert.throws(()=>bitmapToRgb565(Buffer.alloc(1)));
});
test('native bridge delivers commands and artwork through paired transport, then expires',async()=>{
 let now=10000,command={},sent=[],writes=[];
 const source=new MacMediaSource({api:{get:async()=>track,send:async(action)=>sent.push(action)}});
 const service={state:{id:'gadget',token:'secret',address:'local'},abort:new AbortController(),transport:{request:async(_a,path,{data})=>{writes.push({path,data});return {status:200,body:path==='/v1/media/command'?command:{}};}}};
 const bridge=new MediaBridge({service,provider:source,clock:()=>now});
 // Drive each step deterministically rather than start background timers.
 bridge.enabled=true;source.receive=v=>bridge.receive(v);source.publish(track);
 command={boot:1,id:1,target:bridge.last.target,action:'next'};
 await bridge.step();assert.deepEqual(sent,['next']);assert.equal(writes.at(-1).data.source,'spotify-desktop');
 command={boot:1,id:2,target:'stale',action:'previous'};await bridge.step();assert.equal(sent.length,1);
 now+=7000;await bridge.step();assert.equal(writes.at(-1).data.available,0);
 await bridge.stop();
});
test('stopping native provider discards a pending read',async()=>{
 let resolve;const updates=[];
 const source=new MacMediaSource({api:{get:()=>new Promise(r=>resolve=r)}});
 const starting=source.start(v=>updates.push(v));await source.stop();resolve(track);await starting;
 assert.equal(updates.length,0);assert.equal(source.timer,undefined);
});

test('missing artwork shows a bounded wait and late artwork clears it',async()=>{
 let now=0;const updates=[];
 const source=new MacMediaSource({clock:()=>now,api:{get:async()=>track},artwork:()=>Buffer.alloc(51200).toString('base64')});
 await source.start(v=>updates.push(v));
 try{
  assert.equal(updates.at(-1).artworkLoading,true);
  now=5001;source.publish(track);assert.equal(updates.at(-1).artworkLoading,false);
  source.publish({...track,title:'Next'});assert.equal(updates.at(-1).artworkLoading,true);
  source.publish({...track,title:'Next',artworkData:'aA=='});assert.equal(updates.at(-1).artworkLoading,false);assert(updates.at(-1).artwork);
 }finally{await source.stop();}
});
