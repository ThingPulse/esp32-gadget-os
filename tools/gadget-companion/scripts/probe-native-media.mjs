import {WindowsNative} from '../src/native-windows.mjs';
import {mkdir, writeFile} from 'node:fs/promises';
import {join, resolve} from 'node:path';
import {setTimeout as delay} from 'node:timers/promises';
import {MacMedia, nativeMediaDirectory, sessionKey} from '../src/media-macos.mjs';
const [command = 'snapshot', ...args] = process.argv.slice(2);
const media = process.platform==='win32' ? new WindowsNative() : new MacMedia();
const summary = value => {
  if (!value) return {available: false};
  const {artworkData, ...rest} = value;
  return {...rest, artworkBytes: artworkData ? Buffer.from(artworkData, 'base64').length : 0};
};
const escape = text => String(text ?? '').replace(/[&<>"']/g, c => ({'&':'&amp;', '<':'&lt;', '>':'&gt;', '"':'&quot;', "'":'&#39;'}[c]));
async function snapshot() {
  const value = await media.get();
  const directory = resolve(args[0] || join(nativeMediaDirectory, 'capture'));
  await mkdir(directory, {recursive: true, mode: 0o700});
  await writeFile(join(directory, 'metadata.json'), JSON.stringify(summary(value), null, 2) + '\n', {mode: 0o600});
  let artwork = '';
  if (value?.artworkData && ['image/jpeg', 'image/png'].includes(value.artworkMimeType)) {
    const bytes = Buffer.from(value.artworkData, 'base64');
    const name = value.artworkMimeType === 'image/jpeg' ? 'artwork.jpg' : 'artwork.png';
    await writeFile(join(directory, name), bytes, {mode: 0o600});
    artwork = `<img alt="Current artwork" src="data:${value.artworkMimeType};base64,${bytes.toString('base64')}">`;
  }
  await writeFile(join(directory, 'preview.html'), `<!doctype html><meta charset="utf-8"><title>Native Now Playing capture</title><style>body{background:#101820;color:#fff;font:18px system-ui;max-width:420px;margin:60px auto;padding:24px}img{width:320px;height:320px;object-fit:contain;border-radius:18px}small,p{color:#b7c9d5}</style><small>System Now Playing · native capture</small><p>${escape(value?.bundleIdentifier || 'No active media')}</p>${artwork}<h1>${escape(value?.title || 'Start playback and capture again')}</h1><h2>${escape(value?.artist)}</h2><p>${escape(value?.album)}</p><p>${value ? (value.playing ? 'Playing' : 'Paused') : 'Unavailable'} · ${escape(new Date().toISOString())}</p><small>Snapshot only. No browser extension or Spotify login.</small>`, {mode: 0o600});
  console.log(JSON.stringify(summary(value), null, 2));
  console.log(`Preview: ${join(directory, 'preview.html')}`);
}
async function testControls() {
  const before = await media.get();
  if (!before) throw Error('Start media playback first');
  const key = sessionKey(before);
  const changed = !before.playing;
  let attempted = false;
  async function waitFor(playing) {
    for (let i = 0; i < 12; ++i) {
      await delay(250);
      const current = await media.get();
      if (sessionKey(current) !== key) throw Error('Player or track changed during test');
      if (current.playing === playing) return;
    }
    throw Error(`Playback did not become ${playing ? 'playing' : 'paused'}`);
  }
  try {
    attempted = true;
    await media.send(changed ? 'play' : 'pause', key);
    await waitFor(changed);
    console.log(`Verified ${changed ? 'play' : 'pause'}: ${before.bundleIdentifier}`);
  } finally {
    if (attempted) {
      await media.send(before.playing ? 'play' : 'pause', key);
      await waitFor(before.playing);
      console.log(`Verified restoration to ${before.playing ? 'playing' : 'paused'}`);
    }
  }
}
try {
  if (command === 'snapshot') await snapshot();
  else if (command === 'test-controls') await testControls();
  else if (command === 'watch') {
    console.log('Watching the system player; Ctrl-C to stop.');
    let previous = '';
    while (true) {
      const current = summary(await media.get());
      const identity = JSON.stringify([current.bundleIdentifier, current.title, current.artist, current.playing, current.artworkBytes]);
      if (identity !== previous) {console.log(JSON.stringify(current, null, 2)); previous = identity;}
      await delay(1000);
    }
  } else if (['play', 'pause', 'next', 'previous'].includes(command)) {
    await media.send(command, sessionKey(await media.get()));
    console.log('Command delivered; the player determines whether this action is supported.');
  } else throw Error('Usage: probe-native-media.mjs [snapshot [output-directory]|watch|test-controls|play|pause|next|previous]');
} catch (error) {
  console.error(error.message);
  process.exitCode = 1;
}

finally {media.close?.();}
