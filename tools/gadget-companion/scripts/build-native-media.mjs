// Build the experimental helper from a reviewed, pinned upstream revision.
import {execFileSync} from 'node:child_process';
import {mkdirSync, existsSync, cpSync, rmSync} from 'node:fs';
import {fileURLToPath} from 'node:url';
import {join} from 'node:path';
export const revision = '14eed9389241d06e29f7326c19e9ebc6ec8a5f36';
const root = fileURLToPath(new URL('../.native-media/', import.meta.url));
const source = join(root, 'source');
const run = (bin, args) => execFileSync(bin, args, {stdio: 'inherit'});
if (process.platform !== 'darwin') throw Error('The native media helper requires macOS.');
mkdirSync(root, {recursive: true});
if (!existsSync(join(source, '.git'))) run('git', ['clone', 'https://github.com/ungive/mediaremote-adapter.git', source]);
run('git', ['-C', source, 'checkout', '--detach', revision]);
run('cmake', ['-S', source, '-B', join(root, 'build'), '-DCMAKE_BUILD_TYPE=Release']);
run('cmake', ['--build', join(root, 'build'), '--target', 'MediaRemoteAdapter', '-j', '4']);

// Only runtime files are shipped, never source checkouts or private captures.
const runtime = join(root, 'native-media');
rmSync(runtime, {recursive:true, force:true});
mkdirSync(join(runtime, 'source/bin'), {recursive:true});
mkdirSync(join(runtime, 'build'), {recursive:true});
cpSync(join(source, 'bin/mediaremote-adapter.pl'), join(runtime, 'source/bin/mediaremote-adapter.pl'));
cpSync(join(source, 'LICENSE'), join(runtime, 'LICENSE'));
cpSync(join(root, 'build/MediaRemoteAdapter.framework'), join(runtime, 'build/MediaRemoteAdapter.framework'), {recursive:true, verbatimSymlinks:true});
