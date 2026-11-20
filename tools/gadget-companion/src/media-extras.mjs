const UA='ThingPulse-Gadget-Companion/0.8 (https://github.com/ThingPulse/esp32-gadget-os)';
export const norm=s=>String(s||'').normalize('NFKD').replace(/\p{M}/gu,'').toLowerCase().replace(/[^\p{L}\p{N}]/gu,'');
export function bounded(s,bytes=150){let out='';for(const c of String(s||'').replace(/[\x00-\x08\x0b-\x1f\x7f]/g,'')){if(Buffer.byteLength(out+c)>bytes)break;out+=c;}return out;}
export function parseLyrics(text){
 const lines=[];
 for(const line of String(text||'').split('\n')){
  const words=line.replace(/\[\d+:\d+(?:\.\d+)?\]/g,'').trim();
  for(const m of line.matchAll(/\[(\d+):(\d+(?:\.\d+)?)\]/g)){
   const at=Number(m[1])*60+Number(m[2]);if(at<=604800)lines.push({at,text:bounded(words,140)});
  }
 }
 return lines.sort((a,b)=>a.at-b.at).slice(0,2000);
}
export function matchingLyrics(item,track){return item&&norm(item.trackName)===norm(track.title)&&norm(item.artistName)===norm(track.artist)&&Number.isFinite(item.duration)&&Math.abs(item.duration-track.duration)<=2;}
export function splitText(text){
 const chunks=[];let current='';
 for(const word of String(text||'').split(/\s+/)){
  if(Buffer.byteLength(current+' '+word)>145&&current){chunks.push(current);current='';}
  current+=(current?' ':'')+bounded(word,140);
 }if(current)chunks.push(current);return chunks;
}
export class MediaExtras{
 constructor({fetcher=fetch,clock=Date.now}={}){Object.assign(this,{fetcher,clock});this.enabled=false;this.cache=new Map();this.blocked=new Map();this.serial=0;this.value={state:'off'};}
 configure(enabled){this.enabled=enabled;const track=this.track;this.observe(null);if(track)this.observe(track);}
 observe(track){
  const key=track?JSON.stringify([track.title,track.artist,track.album,Math.round(track.duration)]):'';
  if(key===this.key&&this.enabled===this.wasEnabled){this.track=track;return;}
  this.key=key;this.track=track;this.wasEnabled=this.enabled;clearTimeout(this.timer);this.abort?.abort();const serial=++this.serial;
  this.value={state:this.enabled?'unavailable':'off'};
  if(!this.enabled||!track||!track.title||!track.artist||track.duration<20||track.duration>1800)return;
  const cached=this.cache.get(key);if(cached&&this.clock()-cached.time<86400000){this.value=cached.value;return;}
  this.value={state:'loading'};
  this.timer=setTimeout(()=>{this.abort=new AbortController();void this.lookup(track,this.abort.signal).then(value=>{
   if(serial!==this.serial)return;this.value=value;this.cache.set(key,{time:this.clock(),value});if(this.cache.size>32)this.cache.delete(this.cache.keys().next().value);
  }).catch(()=>{if(serial===this.serial)this.value={state:'error'};});},800);
 }
 async json(url,signal){
  const host=new URL(url).host;if(this.clock()<(this.blocked.get(host)||0))throw Error('Rate limited');
  const response=await this.fetcher(url,{headers:{'User-Agent':UA,Accept:'application/json'},redirect:'error',signal:AbortSignal.any([signal,AbortSignal.timeout(8000)])});
  if(response.status===429){const raw=response.headers.get('retry-after');const seconds=Number(raw);const until=Number.isFinite(seconds)&&raw!==null?this.clock()+seconds*1000:Date.parse(raw);this.blocked.set(host,Math.max(this.clock()+60000,Number.isFinite(until)?until:0));throw Error('Rate limited');}
  if(response.status===404)return null;if(!response.ok)throw Error('Lookup failed');
  const reader=response.body.getReader();let size=0,parts=[];
  try{while(true){const {done,value}=await reader.read();if(done)break;size+=value.length;if(size>2*1024*1024)throw Error('Response too large');parts.push(Buffer.from(value));}}finally{await reader.cancel();}
  return JSON.parse(Buffer.concat(parts).toString('utf8'));
 }
 async lookup(track,signal){
  let lyric=null,failed=false;
  try{
   const params=new URLSearchParams({track_name:track.title,artist_name:track.artist});
   let candidates;
   if(track.album){
    const exact=new URLSearchParams({...Object.fromEntries(params),album_name:track.album,duration:String(track.duration)});
    const result=await this.json('https://lrclib.net/api/get?'+exact,signal);
    if(matchingLyrics(result,track))candidates=[result];
   }
   if(!candidates)candidates=await this.json('https://lrclib.net/api/search?'+params,signal);
   const matches=Array.isArray(candidates)?candidates.filter(item=>matchingLyrics(item,track)):[];
   lyric=matches.find(item=>norm(item.albumName)===norm(track.album))||matches[0]||null;
  }catch{failed=true;}
  if(signal.aborted)throw Error('Cancelled');
  const lines=parseLyrics(lyric?.syncedLyrics),plain=splitText(lyric?.plainLyrics);
  const value={state:lyric?'ready':failed?'error':'unavailable',lines,plain,instrumental:lyric?.instrumental===true,about:[],url:'',aboutKind:''};
  // For unidentified browser media require a strict song match before looking
  // for background information: a YouTube channel is not necessarily an artist.
  if(!lyric&&['macos','windows'].includes(track.source))return value;
  try{
   const q=new URLSearchParams({q:track.title+' '+track.artist,limit:'3'});
   const search=await this.json('https://en.wikipedia.org/w/rest.php/v1/search/page?'+q,signal);
   const page=search?.pages?.find(p=>norm(p.title.split(' (')[0])===norm(track.title));
   if(page){const summary=await this.json('https://en.wikipedia.org/api/rest_v1/page/summary/'+encodeURIComponent(page.title),signal);
    if(summary?.type!=='disambiguation'&&norm(summary?.extract).includes(norm(track.artist))){value.about=splitText(summary.extract).slice(0,3);value.url='https://en.wikipedia.org/?curid='+Number(summary.pageid);value.aboutKind='About this song';}}
   if(!value.about.length){
    const summary=await this.json('https://en.wikipedia.org/api/rest_v1/page/summary/'+encodeURIComponent(track.artist),signal);
    if(summary?.type!=='disambiguation'&&norm(summary?.title)===norm(track.artist)&&summary?.extract){value.about=splitText(summary.extract).slice(0,3);value.url='https://en.wikipedia.org/?curid='+Number(summary.pageid);value.aboutKind='About the artist';}
   }
  }catch{value.aboutError=true;}
  return value;
 }
 snapshot(track,now=this.clock()){
  const result={target:track?.target||'',state:this.value.state,lyric0:'',lyric1:'',lyric2:'',kind:'',about0:'',about1:'',about2:'',url:'',about_kind:''};
  if(!track)return result;
  const value=this.value;
  if(value.lines?.length){const position=track.position+(track.playing?(now-track.received)/1000:0);let index=-1;
   for(let i=0;i<value.lines.length;i++){if(value.lines[i].at<=position)index=i;else break;}
   result.kind='synced';result.lyric0=value.lines[index-1]?.text||'';result.lyric1=value.lines[index]?.text||'';result.lyric2=value.lines[index+1]?.text||'';
  }else if(value.plain?.length){result.kind='excerpt';for(let i=0;i<3;i++)result['lyric'+i]=value.plain[i]||'';}
  else if(value.instrumental)result.kind='instrumental';
  for(let i=0;i<3;i++)result['about'+i]=value.about?.[i]||'';
  result.url=value.url||'';result.about_kind=value.aboutKind||'';
  return result;
 }
}
