import test from 'node:test';
import assert from 'node:assert/strict';
import {MediaExtras,parseLyrics,matchingLyrics,bounded} from '../src/media-extras.mjs';
const track={title:'Demo',artist:'Example',duration:120,source:'macos',target:'track',position:10,received:1000,playing:true};
test('lyrics require title, artist and duration agreement',()=>{
 const item={trackName:'Demo',artistName:'Example',duration:121};assert(matchingLyrics(item,track));
 for(const update of [{trackName:'Demo remix'},{artistName:'Channel'},{duration:125}])assert(!matchingLyrics({...item,...update},track));
});
test('LRC parsing and paused versus advancing line selection',()=>{
 const lines=parseLyrics('[00:09.00]First\n[00:11.50][00:20.00]Second');assert.equal(lines.length,3);
 const extras=new MediaExtras();extras.value={state:'ready',lines};
 assert.equal(extras.snapshot(track,2600).lyric1,'Second');
 assert.equal(extras.snapshot({...track,playing:false},2600).lyric1,'First');
 assert.equal(extras.snapshot({...track,position:0},1000).lyric1,'');
 assert(Buffer.byteLength(bounded('🎵'.repeat(100)))<=150);
});
test('lookups stay off by default; unidentified browser video does not fetch Wikipedia',async()=>{
 let calls=[];const extras=new MediaExtras({fetcher:async url=>{calls.push(url);return new Response('[]');}});
 extras.observe(track);assert.equal(extras.value.state,'off');assert.equal(calls.length,0);
 const value=await extras.lookup(track,new AbortController().signal);assert.equal(value.state,'unavailable');assert.equal(calls.length,1);assert(calls[0].startsWith('https://lrclib.net/'));
});
test('429 honors Retry-After without retrying the provider',async()=>{
 let calls=0;const extras=new MediaExtras({clock:()=>1000,fetcher:async()=>{calls++;return new Response('',{status:429,headers:{'Retry-After':'120'}});}});
 const signal=new AbortController().signal;
 await assert.rejects(extras.json('https://lrclib.net/api/search',signal));await assert.rejects(extras.json('https://lrclib.net/api/search',signal));assert.equal(calls,1);
});
test('background lookup rejects unrelated song articles and falls back to matching artist',async()=>{
 const responses=[[{trackName:'Demo',artistName:'Example',duration:120,syncedLyrics:'[00:01]Sample'}],{pages:[{title:'Demo'}]},{title:'Demo',extract:'A song by Someone Else',pageid:10},{title:'Example',extract:'Example is a fictional artist.',pageid:20}];
 const extras=new MediaExtras({fetcher:async()=>new Response(JSON.stringify(responses.shift()))});
 const value=await extras.lookup(track,new AbortController().signal);assert.equal(value.aboutKind,'About the artist');assert.equal(value.url,'https://en.wikipedia.org/?curid=20');
});
test('details remain within firmware payload size for maximal text',()=>{
 const extras=new MediaExtras();extras.value={state:'ready',plain:Array(3).fill('"'.repeat(145)),about:Array(3).fill('"'.repeat(145))};
 assert(Buffer.byteLength(JSON.stringify(extras.snapshot(track,1000)))<2048);
});

test('structured release dates preserve precision and reject invalid or deprecated claims',async()=>{
 const {publicationDate}=await import('../src/media-extras.mjs');
 const claim=(time,precision,extra={})=>({rank:'normal',mainsnak:{snaktype:'value',datavalue:{value:{time,precision,calendarmodel:'http://www.wikidata.org/entity/Q1985727',...extra}}}});
 const date=(...claims)=>publicationDate({claims:{P577:claims}});
 assert.equal(date(claim('+1988-00-00T00:00:00Z',9)),'1988');
 assert.equal(date(claim('+1988-07-00T00:00:00Z',10)),'1988-07');
 assert.equal(date(claim('+2001-01-01T00:00:00Z',11),claim('+1988-07-18T00:00:00Z',11)),'1988-07-18');
 assert.equal(date(claim('+1988-02-30T00:00:00Z',11)), '');
 assert.equal(date({...claim('+1988-07-18T00:00:00Z',11),rank:'deprecated'}),'');
 assert.equal(date(claim('+1988-07-18T00:00:00Z',11,{before:1})),'');
});
test('song article fetches its linked structured date; date failures retain the article',async()=>{
 for(const failed of [false,true]){
 const responses=[[{trackName:'Demo',artistName:'Example',duration:120}],{pages:[{title:'Demo'}]},{title:'Demo',extract:'Demo is a song by Example.',pageid:10,wikibase_item:'Q123'}, {entities:{Q123:{claims:{P577:[{rank:'normal',mainsnak:{snaktype:'value',datavalue:{value:{time:'+1988-00-00T00:00:00Z',precision:9,calendarmodel:'http://www.wikidata.org/entity/Q1985727'}}}}]}}}}];
 let calls=0;const extras=new MediaExtras({fetcher:async url=>{calls++;if(calls===4){assert.equal(url,'https://www.wikidata.org/wiki/Special:EntityData/Q123.json');if(failed)throw Error('offline');}return new Response(JSON.stringify(responses.shift()));}});
 extras.value=await extras.lookup(track,new AbortController().signal);assert.equal(extras.value.aboutKind,'About this song');assert.equal(extras.snapshot(track).release_date,failed?'':'1988');
 }
});

test('untimed lyrics preserve line breaks and stream beyond the former three blocks',()=>{
 const extras=new MediaExtras();extras.value={state:'ready',plain:Array.from({length:80},(_,i)=>`Demo lyric line ${i}`)};
 const details=extras.snapshot(track,1000);assert.equal(details.kind,'plain');assert.equal(details.lyrics_current,-1);assert.equal(details.lyrics_total,80);
 const chunk=extras.lyricsChunk(track,70,1000);assert.equal(chunk.text9,'Demo lyric line 79');assert.equal(chunk.at9,-1);assert.equal(chunk.id,details.lyrics_id);
});
test('scrolling highlight follows time, pauses, seeks backwards, and handles the intro',()=>{
 const extras=new MediaExtras();extras.value={state:'ready',lines:[{at:5,text:'First demo line'},{at:10,text:'Second demo line'},{at:15,text:'Third demo line'}]};
 assert.equal(extras.snapshot({...track,position:0},1000).lyrics_current,-1);
 assert.equal(extras.snapshot(track,6000).lyrics_current,2);
 assert.equal(extras.snapshot({...track,playing:false},6000).lyrics_current,1);
 assert.equal(extras.snapshot({...track,position:6},1000).lyrics_current,0);
 assert.equal(extras.snapshot({...track,position:-1},6000).lyrics_current,-1);
});
test('timed strict matches are preferred over an exact album containing only plain lyrics',async()=>{
 const plain={trackName:'Demo',artistName:'Example',albumName:'Compilation',duration:120,plainLyrics:'One\nTwo'};
 const synced={...plain,albumName:'Original',syncedLyrics:'[00:01]One\n[00:02]Two'};
 const replies=[plain,[{...synced,artistName:'Wrong'},synced],{pages:[]},null];let calls=[];
 const extras=new MediaExtras({fetcher:async url=>{calls.push(url);return new Response(JSON.stringify(replies.shift()));}});
 const result=await extras.lookup({...track,album:'Compilation'},new AbortController().signal);
 assert.equal(result.lines.length,2);assert(calls[1].includes('/api/search?'));assert.deepEqual(result.plain,['One','Two']);
});
test('failed timed search preserves exact plain lyrics and chunk payloads stay bounded',async()=>{
 const plain={trackName:'Demo',artistName:'Example',albumName:'Compilation',duration:120,plainLyrics:'First line\nSecond line'};
 let calls=0;const extras=new MediaExtras({fetcher:async()=>{if(++calls===2)throw Error('offline');return new Response(JSON.stringify(calls===1?plain:null));}});
 extras.value=await extras.lookup({...track,album:'Compilation'},new AbortController().signal);assert.equal(extras.snapshot(track).kind,'plain');assert.equal(extras.lyricsChunk(track,0).text1,'Second line');
 extras.value={state:'ready',plain:Array(300).fill('"'.repeat(140))};const details=extras.snapshot(track);assert.equal(details.lyrics_total,256);assert.equal(details.lyrics_truncated,1);
 for(let i=0;i<256;i+=10)assert(Buffer.byteLength(JSON.stringify(extras.lyricsChunk(track,i)))<=2048);
});
