// Read-only live verification: run with Electron, optionally passing a bundled
// native-media directory. Start playback first. Uses a fake Gadget transport.
import {app} from 'electron';
import assert from 'node:assert/strict';
import {MacMedia} from '../src/media-macos.mjs';
import {MacMediaSource} from '../src/media-macos-source.mjs';
import {MediaBridge} from '../src/media.mjs';
import {nativeArtwork} from './media-artwork.mjs';
app.whenReady().then(async()=>{
let source;
try {
 const api=new MacMedia(process.argv[2]?{directory:process.argv[2]}:{});
 const value=await api.get();assert(value,'Start playback before the live check');
 let now=10000,bytes=0,published;
 source=new MacMediaSource({api,artwork:nativeArtwork});
 const service={state:{id:'fixture',token:'fixture',address:'fixture'},abort:new AbortController(),transport:{request:async(_a,path,{data})=>{
  if(path==='/v1/media/artwork'){assert.equal(data.offset,bytes);bytes+=Buffer.from(data.hex,'hex').length;}
  if(path==='/v1/apps/media-remote/playback')published=data;
  return {status:200,body:{boot:1}};
 }}};
 const bridge=new MediaBridge({service,provider:source,clock:()=>now});
 bridge.enabled=true;source.receive=v=>bridge.receive(v);source.publish(value);
 assert(bridge.last,'Native source did not produce a valid snapshot');
 for(let i=0;i<64;i++){await bridge.step();now+=30;}
 assert.equal(published.title,bridge.last.title);assert.equal(published.available,1);
 if(value.artworkData)assert.equal(bytes,51200,'Full native artwork should reach the Gadget transport');
 console.log(JSON.stringify({source:value.bundleIdentifier,title:published.title,artworkBytes:bytes,transport:'verified with simulated Gadget; no playback commands sent'}));
 app.exit(0);
} catch(error){console.error(error);app.exit(1);}

});
