import {createHash} from 'node:crypto';
const clean=(v,n)=>{let out='';if(typeof v!=='string')return out;for(const c of v.replace(/[\x00-\x1f\x7f]/g,' ')){if(Buffer.byteLength(out+c)>n)break;out+=c;}return out;};
const id=v=>typeof v==='string'&&/^[A-Za-z0-9-]{1,48}$/.test(v);
export function validateMedia(v){
 if(!v||v.type!=='snapshot'||!id(v.target)||!['spotify-desktop','apple-music','macos','windows'].includes(v.source)||typeof v.playing!=='boolean')throw Error('Invalid media snapshot');
 const number=x=>Number.isFinite(x)&&x>=0&&x<=604800?x:-1;
 const actions=Array.isArray(v.actions)?v.actions.filter(x=>['play','pause','next','previous'].includes(x)):[];
 let artwork=null;
 if(v.artwork!==undefined&&v.artwork!==null){if(typeof v.artwork!=='string'||v.artwork.length!==68268||!/^[A-Za-z0-9+/]+={0,2}$/.test(v.artwork))throw Error('Invalid artwork');artwork=Buffer.from(v.artwork,'base64');if(artwork.length!==51200)throw Error('Invalid artwork size');}
 return {target:v.target,source:v.source,title:clean(v.title,60),artist:clean(v.artist,50),album:clean(v.album,100),playing:v.playing,position:number(v.position),duration:number(v.duration),actions,artwork,artworkLoading:v.artworkLoading===true};
}
// Native system media forwarded through the existing paired Gadget transport.
export class MediaBridge {
 constructor({service,provider,extras=null,clock=Date.now,onStatus=()=>{}}){Object.assign(this,{service,provider,extras,clock,onStatus});this.last=null;this.enabled=false;this.generation=0;this.artId='';this.offset=0;this.sentDevice='';this.lastPublish=0;}
 async start(){if(this.enabled)return;this.enabled=true;const generation=++this.generation;
  try{await this.provider.start(v=>{if(this.enabled&&generation===this.generation)this.receive(v);});}catch(e){this.enabled=false;++this.generation;await this.provider.stop();throw e;}
  void this.loop(generation);
 }
 receive(v){
  if(v?.type==='clear'){this.last=null;this.extras?.observe(null);return;}
  try{const next=validateMedia(v);if(!this.last||next.target!==this.last.target){this.error='';}this.last={...next,received:this.clock()};this.extras?.observe(next);const artId=next.artwork?createHash('sha256').update(next.artwork).digest('hex'):'';if(artId!==this.artId){this.artId=artId;this.offset=0;}this.onStatus(`${({'spotify-desktop':'Spotify','apple-music':'Music','macos':'macOS','windows':'Windows'})[next.source]} · ${next.title||'Media'}`);}catch{this.onStatus('Rejected invalid media data.');}
 }
 async step(){
  const state=this.service.state;if(!state||!this.enabled)return;
  const generation=this.generation,token=state.token,signal=this.service.abort.signal;
  const request=(path,data)=>this.service.transport.request(state.address,path,{token,data,signal});
  const check=await request('/v1/media/command');if(generation!==this.generation||state!==this.service.state)return;
  if(check.status===404){this.onStatus('Update Gadget OS firmware for Media Remote.');return;}
  if(check.status!==200)throw Error('Media connection unavailable');
  const now=this.clock();let live=this.last&&now-this.last.received<6000;
  if(this.boot!==check.body.boot){this.boot=check.body.boot;this.offset=0;this.lyricsOffset=undefined;}
  const command=check.body;
  if(command.id&&live&&command.target===this.last.target&&this.provider){try{await this.provider.send(command);this.error='';}catch(e){this.error=clean(e.message,70);}if(generation!==this.generation)return;}
  live=this.last&&this.clock()-this.last.received<6000;
  // One bounded chunk per poll keeps the firmware server responsive to commands.
  const deviceKey=state.id+token;
  if(deviceKey!==this.sentDevice){this.sentDevice=deviceKey;this.offset=0;this.lastPublish=0;this.lyricsOffset=undefined;}
  if(live&&this.last.artwork&&this.offset<this.last.artwork.length){const artwork=this.last.artwork,artId=this.artId,offset=this.offset;const r=await request('/v1/media/artwork',{id:artId,offset,hex:artwork.subarray(offset,offset+800).toString('hex')});if(generation!==this.generation)return;if(artId===this.artId){if(r.status===200)this.offset+=800;else this.offset=0;}}
  if(this.clock()-this.lastPublish>=500){
   const stamp=this.clock(),s=this.last&&stamp-this.last.received<6000?this.last:null;
   const data=s?{schema:1,available:1,age:Math.floor((stamp-s.received)/1000),target:s.target,source:s.source,title:s.title,artist:s.artist,playing:s.playing?1:0,position:Math.floor(s.position),position_ms:s.position<0?-1:Math.round((s.position+(s.playing?(stamp-s.received)/1000:0))*1000),duration:Math.floor(s.duration),play:s.actions.includes('play')?1:0,pause:s.actions.includes('pause')?1:0,next:s.actions.includes('next')?1:0,previous:s.actions.includes('previous')?1:0,art:this.artId,art_loading:s.artworkLoading?1:0,error:this.error||''}:{schema:1,available:0,error:'Start playback on your computer.'};
   const r=await request('/v1/apps/media-remote/playback',data);if(generation!==this.generation)return;if(r.status!==200&&r.status!==429)throw Error('Media update rejected');this.lastPublish=stamp;
   if(this.extras){
    const details=this.extras.snapshot(s,stamp);await request('/v1/apps/media-remote/details',details);if(generation!==this.generation)return;
    if(this.lyricsKey!==s?.target+details.lyrics_id){this.lyricsKey=s?.target+details.lyrics_id;this.lyricsOffset=undefined;}
    const chunk=this.extras.lyricsChunk?.(s,this.lyricsOffset,stamp);
    if(chunk){const response=await request('/v1/apps/media-remote/lyrics',chunk);if(response.status===200)this.lyricsOffset=(chunk.offset+chunk.count)%chunk.total;}
   }
  }
 }
 async loop(generation){while(this.enabled&&generation===this.generation){try{await this.step();}catch{this.offset=0;this.onStatus('Waiting for the paired Gadget.');}if(!this.enabled||generation!==this.generation)break;await new Promise(r=>{this.timer=setTimeout(r,this.last?.artwork&&this.offset<this.last.artwork.length?30:200);this.wake=r;});}}
 async stop(){this.enabled=false;++this.generation;clearTimeout(this.timer);this.wake?.();await this.provider?.stop();this.extras?.observe(null);this.last=null;this.onStatus('Media Remote is off.');}
}
