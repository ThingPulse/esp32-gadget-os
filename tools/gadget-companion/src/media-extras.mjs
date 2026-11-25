import {createHash} from 'node:crypto';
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
// Preserve verse boundaries. Split unusually long lines only to fit device rows.
export function lyricRows(text){
 return String(text||'').replace(/[\x00-\x08\x0b-\x1f\x7f]/g,'').split(/\r?\n/).flatMap(line=>{
  const rows=[];let row='';
  for(const word of line.trim().split(/\s+/).filter(Boolean)){
   for(const char of (row?' ':'')+word){if(Buffer.byteLength(row+char)>56){rows.push(row.trim());row='';}row+=char;}
  }
  if(row.trim())rows.push(row.trim());return rows;
 }).slice(0,256);
}
export function lyricDocument(value){
 const timed=value.lines?.length>0;
 const rows=timed?value.lines.flatMap(line=>{
  const parts=lyricRows(line.text);return (parts.length?parts:['']).map(text=>({text,at:line.at}));
 }):(value.plain||[]).flatMap(line=>lyricRows(line).map(text=>({text,at:-1})));
 const truncated=rows.length>256,limited=rows.slice(0,256);
 return {rows:limited,truncated,kind:timed?'synced':'plain',id:createHash('sha256').update(JSON.stringify([timed,limited])).digest('hex').slice(0,16)};
}
function currentRow(document,track,now){
 if(document.kind!=='synced'||!Number.isFinite(track.position)||track.position<0)return -1;
 const position=track.position+(track.playing?Math.max(0,now-(track.received??now))/1000:0);
 let index=-1;for(let i=0;i<document.rows.length;i++){if(document.rows[i].at<=position)index=i;else break;}
 while(index>0&&document.rows[index-1].at===document.rows[index].at)index--;
 return index;
}
export function matchingLyrics(item,track){return item&&norm(item.trackName)===norm(track.title)&&norm(item.artistName)===norm(track.artist)&&Number.isFinite(item.duration)&&Math.abs(item.duration-track.duration)<=2;}
export function splitText(text){
 const chunks=[];let current='';
 for(const word of String(text||'').split(/\s+/)){
  if(Buffer.byteLength(current+' '+word)>145&&current){chunks.push(current);current='';}
  current+=(current?' ':'')+bounded(word,140);
 }if(current)chunks.push(current);return chunks;
}
// Keep the precision supplied by Wikidata; never turn a year into January 1.
export function publicationDate(entity){
 const dates=[];
 for(const claim of entity?.claims?.P577||[]){
  const snak=claim.mainsnak,v=snak?.datavalue?.value;
  if(claim.rank==='deprecated'||snak?.snaktype!=='value'||!v||v.before||v.after||!v.calendarmodel?.endsWith('/Q1985727'))continue;
  const m=/^\+(\d{4})-(\d{2})-(\d{2})T/.exec(v.time||'');if(!m||Number(m[1])<1800)continue;
  const year=m[1],month=Number(m[2]),day=Number(m[3]);
  if(v.precision===9)dates.push(year);
  else if(v.precision===10&&month>=1&&month<=12)dates.push(year+'-'+m[2]);
  else if(v.precision===11&&month>=1&&month<=12&&day>=1&&day<=new Date(Date.UTC(Number(year),month,0)).getUTCDate())dates.push(year+'-'+m[2]+'-'+m[3]);
 }
 return dates.sort()[0]||'';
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
   let candidates=[],exactMatch=null;
   if(track.album){
    const exact=new URLSearchParams({...Object.fromEntries(params),album_name:track.album,duration:String(track.duration)});
    const result=await this.json('https://lrclib.net/api/get?'+exact,signal);
    if(matchingLyrics(result,track)){exactMatch=result;candidates=[result];}
   }
   if(!exactMatch||!parseLyrics(exactMatch.syncedLyrics).length){
    try{const found=await this.json('https://lrclib.net/api/search?'+params,signal);if(Array.isArray(found))candidates.push(...found);}catch{failed=true;}
   }
   const matches=Array.isArray(candidates)?candidates.filter(item=>matchingLyrics(item,track)):[];
   const timed=matches.filter(item=>parseLyrics(item.syncedLyrics).length);
   lyric=timed.find(item=>norm(item.albumName)===norm(track.album))||timed[0]||exactMatch||matches[0]||null;
  }catch{failed=true;}
  if(signal.aborted)throw Error('Cancelled');
  const lines=parseLyrics(lyric?.syncedLyrics),plain=String(lyric?.plainLyrics||'').split(/\r?\n/).map(line=>line.trim()).filter(Boolean);
  const value={state:lyric?'ready':failed?'error':'unavailable',lines,plain,instrumental:lyric?.instrumental===true,about:[],url:'',aboutKind:''};
  // For unidentified browser media require a strict song match before looking
  // for background information: a YouTube channel is not necessarily an artist.
  if(!lyric&&['macos','windows'].includes(track.source))return value;
  try{
   const q=new URLSearchParams({q:track.title+' '+track.artist,limit:'3'});
   const search=await this.json('https://en.wikipedia.org/w/rest.php/v1/search/page?'+q,signal);
   const page=search?.pages?.find(p=>norm(p.title.split(' (')[0])===norm(track.title));
   if(page){const summary=await this.json('https://en.wikipedia.org/api/rest_v1/page/summary/'+encodeURIComponent(page.title),signal);
    if(summary?.type!=='disambiguation'&&norm(summary?.extract).includes(norm(track.artist))){value.about=splitText(summary.extract).slice(0,3);value.url='https://en.wikipedia.org/?curid='+Number(summary.pageid);value.aboutKind='About this song';
     const id=summary.wikibase_item;
     if(/^Q[1-9][0-9]*$/.test(id||'')){
      try{const data=await this.json('https://www.wikidata.org/wiki/Special:EntityData/'+id+'.json',signal);value.releaseDate=publicationDate(data?.entities?.[id]);}catch{/* Date is optional; keep the article and lyrics. */}
     }
    }}
   if(!value.about.length){
    const summary=await this.json('https://en.wikipedia.org/api/rest_v1/page/summary/'+encodeURIComponent(track.artist),signal);
    if(summary?.type!=='disambiguation'&&norm(summary?.title)===norm(track.artist)&&summary?.extract){value.about=splitText(summary.extract).slice(0,3);value.url='https://en.wikipedia.org/?curid='+Number(summary.pageid);value.aboutKind='About the artist';}
   }
  }catch{value.aboutError=true;}
  return value;
 }
 document(){if(this.documentValue!==this.value){this.documentValue=this.value;this.documentCache=lyricDocument(this.value);}return this.documentCache;}
 lyricsChunk(track,offset,now=this.clock()){
  if(!track)return null;
  const doc=this.document();if(!doc.rows.length)return null;
  const current=currentRow(doc,track,now);
  const start=Number.isInteger(offset)?offset%doc.rows.length:Math.max(0,Math.floor(current/10)*10);
  const result={target:track.target,id:doc.id,total:doc.rows.length,offset:start,count:Math.min(10,doc.rows.length-start)};
  for(let i=0;i<result.count;i++){result['text'+i]=doc.rows[start+i].text;result['at'+i]=doc.rows[start+i].at<0?-1:Math.round(doc.rows[start+i].at*1000);}
  return result;
 }
 snapshot(track,now=this.clock()){
  const result={target:track?.target||'',state:this.value.state,lyric0:'',lyric1:'',lyric2:'',kind:'',about0:'',about1:'',about2:'',url:'',about_kind:'',release_date:''};
  if(!track)return result;
  const value=this.value,document=this.document();
  result.lyrics_id=document.id;result.lyrics_total=document.rows.length;result.lyrics_current=currentRow(document,track,now);result.lyrics_truncated=document.truncated?1:0;
  if(value.lines?.length){const position=track.position+(track.playing?(now-track.received)/1000:0);let index=-1;
   for(let i=0;i<value.lines.length;i++){if(value.lines[i].at<=position)index=i;else break;}
   result.kind='synced';result.lyric0=value.lines[index-1]?.text||'';result.lyric1=value.lines[index]?.text||'';result.lyric2=value.lines[index+1]?.text||'';
  }else if(value.plain?.length){result.kind='plain';for(let i=0;i<3;i++)result['lyric'+i]=bounded(value.plain[i]||'',140);}
  else if(value.instrumental)result.kind='instrumental';
  for(let i=0;i<3;i++)result['about'+i]=value.about?.[i]||'';
  result.release_date=value.releaseDate||'';
  result.url=value.url||'';result.about_kind=value.aboutKind||'';
  return result;
 }
}
