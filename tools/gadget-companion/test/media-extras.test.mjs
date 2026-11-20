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
