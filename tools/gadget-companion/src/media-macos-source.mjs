import {createHash} from 'node:crypto';
import {MacMedia, sessionKey} from './media-macos.mjs';

export function bitmapToRgb565(bitmap) {
  if (bitmap.length !== 160 * 160 * 4) throw Error('Invalid artwork bitmap size');
  const result = Buffer.alloc(160 * 160 * 2);
  for (let i = 0; i < 160 * 160; ++i) {
    const b = bitmap[i*4], g = bitmap[i*4+1], r = bitmap[i*4+2];
    result.writeUInt16LE(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3), i*2);
  }
  return result.toString('base64');
}
export class MacMediaSource {
  constructor({api = new MacMedia(), artwork = () => null, onStatus = () => {}, clock = Date.now} = {}) {
    Object.assign(this, {api, artwork, onStatus, clock}); this.generation = 0;
  }
  async start(receive) {
    this.receive = receive;
    const generation = ++this.generation;
    // Fail early if the bundled helper is missing or cannot be launched.
    const initial = await this.api.get();
    if (generation !== this.generation) return;
    this.publish(initial);
    this.schedule(generation);
  }
  publish(value) {
    if (!value) {this.key = ''; this.target = ''; this.receive({type:'clear'}); this.onStatus('Start playback in a browser or music app.'); return;}
    const key = sessionKey(value);
    if (key !== this.key) this.artworkWaitUntil = this.clock() + 5000;
    this.key = key;
    this.target = createHash('sha256').update(key).digest('hex').slice(0, 40);
    const artKey = value.artworkData ? createHash('sha256').update(value.artworkData).digest('hex') : '';
    if (artKey !== this.artKey) {
      this.artKey = artKey; this.converted = null;
      if (value.artworkData && value.artworkData.length <= 6*1024*1024) {
        try {this.converted = this.artwork(Buffer.from(value.artworkData, 'base64'));} catch {}
      }
    }
    const source = value.bundleIdentifier === 'com.spotify.client' ? 'spotify-desktop' : value.bundleIdentifier === 'com.apple.Music' ? 'apple-music' : value.source === 'windows' ? 'windows' : 'macos';
    this.receive({type:'snapshot', target:this.target, source, title:value.title, artist:value.artist, album:value.album,
      playing:value.playing, position:value.elapsedTimeNow ?? value.elapsedTime, duration:value.duration,
      actions:value.actions ?? (value.prohibitsSkip ? ['play','pause'] : ['play','pause','next','previous']), artwork:this.converted || null, artworkLoading:!this.converted && this.clock() < this.artworkWaitUntil});
  }
  schedule(generation) {
    this.timer = setTimeout(async () => {
      try {const value = await this.api.get(); if (generation === this.generation) this.publish(value);}
      catch {if (generation === this.generation) {this.key = ''; this.target = ''; this.receive({type:'clear'}); this.onStatus('System media unavailable. Retrying…');}}
      if (generation === this.generation) this.schedule(generation);
    }, 500);
  }
  async send(command) {
    if (!this.target || command.target !== this.target) throw Error('The current player changed. Try again.');
    await this.api.send(command.action, this.key);
  }
  async stop() {++this.generation; clearTimeout(this.timer); this.api.close?.(); this.key = ''; this.target = '';}
}
