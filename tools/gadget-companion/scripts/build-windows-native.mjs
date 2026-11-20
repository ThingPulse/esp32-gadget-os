import {execFileSync} from 'node:child_process';
import {fileURLToPath} from 'node:url';
import {rmSync} from 'node:fs';
const root=fileURLToPath(new URL('../',import.meta.url));
const arch=process.argv.find(arg=>arg.startsWith('--arch='))?.slice(7)||process.arch;
if(!['x64','arm64'].includes(arch))throw Error('Choose x64 or arm64');
const output=root+'.native-media/native-media';
rmSync(output,{recursive:true,force:true});
execFileSync('dotnet',['publish',root+'native/windows/GadgetNative.csproj','-c','Release','-r',`win-${arch}`,'--self-contained','true','-o',output],{stdio:'inherit'});
