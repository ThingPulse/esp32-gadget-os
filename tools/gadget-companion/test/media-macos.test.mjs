import test from 'node:test';
import {join} from 'node:path';
import assert from 'node:assert/strict';
import {MacMedia, sessionKey} from '../src/media-macos.mjs';
const state = {bundleIdentifier: 'com.google.Chrome', title: 'Track', artist: 'Artist', playing: true, contentItemIdentifier: 'track-1'};
test('native commands use the system Perl and an argument array; artwork is retained', async () => {
  const calls = [];
  const api = new MacMedia({directory: '/tmp/helper with spaces', run: async (...args) => {
    calls.push(args);
    return {stdout: args[1][2] === 'get' ? JSON.stringify({...state, artworkData: 'aGVsbG8='}) : ''};
  }});
  assert.equal((await api.get()).artworkData, 'aGVsbG8=');
  await api.send('previous', sessionKey(state));
  assert.equal(calls[2][0], '/usr/bin/perl');
  assert.deepEqual(calls[2][1], [join('/tmp/helper with spaces','source/bin/mediaremote-adapter.pl'), join('/tmp/helper with spaces','build/MediaRemoteAdapter.framework'), 'send', '5']);
  assert.equal(calls[2][2].timeout, 8000);
});
test('native commands reject stale tracks, missing sessions, and unsupported actions', async () => {
  let current = {...state, title: 'Another track'};
  const calls = [];
  const api = new MacMedia({run: async (_bin, args) => {calls.push(args); return {stdout: JSON.stringify(current)};}});
  await assert.rejects(api.send('pause', sessionKey(state)), /changed/);
  current = null;
  await assert.rejects(api.send('pause'), /No active/);
  await assert.rejects(api.send('constructor'), /Unsupported/);
  assert.equal(calls.length, 2);
  assert.ok(calls.every(args => args[2] === 'get'));
});
test('Chrome content identifiers may change when pausing without changing the track', () => {
  assert.equal(sessionKey(state), sessionKey({...state, contentItemIdentifier: 'new-session-id', playing: false}));
  assert.notEqual(sessionKey(state), sessionKey({...state, bundleIdentifier: 'com.spotify.client'}));
});
test('Spotify duration precision changes do not invalidate the current track', () => {
  assert.equal(sessionKey({...state, duration: 165}), sessionKey({...state, duration: 165.047}));
});
test('native reader distinguishes idle from invalid data and propagates helper failures', async () => {
  const read = value => new MacMedia({run: async () => ({stdout: value})});
  assert.equal(await read('null').get(), null);
  await assert.rejects(read('{}').get(), /Invalid/);
  await assert.rejects(read('bad json').get(), SyntaxError);
  await assert.rejects(new MacMedia({run: async () => {throw Error('helper timeout');}}).get(), /timeout/);
});
test('native timing requests microseconds and converts without truncation',async()=>{
 let args;const api=new MacMedia({run:async(_bin,a)=>{args=a;return {stdout:JSON.stringify({...state,elapsedTimeNowMicros:114876543,durationMicros:217123456})};}});
 const value=await api.get();assert(args.includes('--micros'));assert.equal(value.elapsedTimeNow,114.876543);assert.equal(value.duration,217.123456);
});
