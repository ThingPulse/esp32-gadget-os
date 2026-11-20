// Experimental: private MediaRemote access via ungive/mediaremote-adapter.
import {execFile} from 'node:child_process';
import {promisify} from 'node:util';
import {fileURLToPath} from 'node:url';
import {join} from 'node:path';
const execute = promisify(execFile);
const commands = Object.freeze({play: 0, pause: 1, next: 4, previous: 5});
export const nativeMediaDirectory = fileURLToPath(new URL('../.native-media/', import.meta.url));
export function sessionKey(media) {
  // Chrome regenerates contentItemIdentifier on play/pause, so it is not a
  // stable track identifier. Spotify also changes duration precision between
  // updates. Use the source process and textual track metadata instead.
  return media ? JSON.stringify([media.bundleIdentifier, media.processIdentifier, media.title, media.artist, media.album]) : '';
}
export class MacMedia {
  constructor({directory = nativeMediaDirectory, run = execute} = {}) {
    this.directory = directory;
    this.run = run;
  }
  async invoke(...args) {
    const {stdout} = await this.run('/usr/bin/perl', [
      join(this.directory, 'source/bin/mediaremote-adapter.pl'),
      join(this.directory, 'build/MediaRemoteAdapter.framework'), ...args,
    ], {timeout: 8000, maxBuffer: 8 * 1024 * 1024});
    return stdout;
  }
  async get() {
    const media = JSON.parse(await this.invoke('get', '--now', '--micros'));
    if (media === null) return null;
    if (!media || typeof media.bundleIdentifier !== 'string' || typeof media.title !== 'string' || typeof media.playing !== 'boolean') {
      throw Error('Invalid native media response');
    }
    for (const [from,to] of [['elapsedTimeNowMicros','elapsedTimeNow'],['elapsedTimeMicros','elapsedTime'],['durationMicros','duration']]) {
      if (Number.isFinite(media[from])) media[to]=media[from]/1e6;
    }
    return media;
  }
  async send(action, expectedSession) {
    if (!Object.hasOwn(commands, action)) throw Error('Unsupported media action');
    const current = await this.get();
    if (!current) throw Error('No active Now Playing session');
    if (expectedSession && sessionKey(current) !== expectedSession) throw Error('The current player or track changed; command cancelled');
    // MediaRemote always targets the system player. The check reduces, but cannot
    // eliminate, a source-switch race between this read and the command.
    await this.invoke('send', String(commands[action]));
  }
}
