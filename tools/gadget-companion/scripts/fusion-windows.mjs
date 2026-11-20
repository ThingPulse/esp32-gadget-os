#!/usr/bin/env node
import {access,lstat,readdir,readFile,mkdir,writeFile,rm,realpath} from 'node:fs/promises';
import {join,resolve,extname} from 'node:path';
import {fileURLToPath} from 'node:url';
import {execFileSync} from 'node:child_process';

export async function inspectTemplate(template,destination){
  template=await realpath(template);destination=resolve(destination);
  if(!template.endsWith('.vmwarevm')||!destination.endsWith('.vmwarevm'))throw Error('Use .vmwarevm bundles for template and destination.');
  if(destination===template||destination.startsWith(template+'/'))throw Error('Destination must be outside the template.');
  try{await lstat(destination);throw Error('Destination already exists; nothing will be overwritten.');}catch(e){if(e.code!=='ENOENT')throw e;}
  const entries=await readdir(template);
  const vmx=entries.filter(name=>extname(name)==='.vmx');
  if(vmx.length!==1)throw Error('Template must contain exactly one VM configuration.');
  async function check(directory){
    for(const entry of await readdir(directory,{withFileTypes:true})){
      if(entry.isSymbolicLink())throw Error('Use a self-contained template without symlinks.');
      if(entry.name==='.gadget-copy-incomplete'||/\.(lck|vmss|vmsn)$/i.test(entry.name))throw Error('Shut down the template completely; locks, suspended state and snapshots are not supported.');
      if(entry.isDirectory())await check(join(directory,entry.name));
    }
  }
  await check(template);
  const config=await readFile(join(template,vmx[0]),'utf8');
  for(const match of config.matchAll(/^\s*[^#\n]*fileName\s*=\s*"([^"]+\.vmdk)"/gim)){
    if(match[1].includes('/')||match[1].includes('\\'))throw Error('Disk references must be inside the template bundle.');
    await access(join(template,match[1]));
  }
  return {template,destination,vmx:join(destination,vmx[0])};
}
async function main(){
  const args=process.argv.slice(2);
  if(args.includes('--help')||!args.length){console.log('Usage: node scripts/fusion-windows.mjs --template /path/Windows-ARM-Template.vmwarevm --destination /path/Test.vmwarevm [--no-start] [--dry-run]\nCopies a powered-off, self-contained Windows ARM template. Never overwrites or resets a VM.');return;}
  const options={};
  for(let i=0;i<args.length;i++){
    const arg=args[i];
    if(['--no-start','--dry-run'].includes(arg))options[arg]=true;
    else if(['--template','--destination'].includes(arg)&&args[i+1]&&!args[i+1].startsWith('--'))options[arg]=args[++i];
    else throw Error('Unknown or incomplete option: '+arg);
  }
  if(!options['--template']||!options['--destination'])throw Error('Specify --template and --destination.');
  if(process.platform!=='darwin'||process.arch!=='arm64')throw Error('Windows ARM in Fusion requires an Apple silicon Mac.');
  const fusion='/Applications/VMware Fusion.app';
  await access(fusion).catch(()=>{throw Error('Install VMware Fusion in /Applications first.');});
  const plan=await inspectTemplate(options['--template'],options['--destination']);
  const running=execFileSync(join(fusion,'Contents/Library/vmrun'),['list'],{encoding:'utf8'});
  if(running.includes(plan.template+'/'))throw Error('Template is running. Shut down Windows first.');
  console.log(`Copy: ${plan.template}\nTo:   ${plan.destination}`);
  if(options['--dry-run'])return;
  // mkdir is exclusive, so even a concurrent invocation cannot overwrite a VM.
  await mkdir(plan.destination);
  const marker=join(plan.destination,'.gadget-copy-incomplete');await writeFile(marker,'Copy in progress. Do not boot this VM until the script succeeds.\n');
  execFileSync('/usr/bin/ditto',[plan.template,plan.destination],{stdio:'inherit'});
  await rm(marker);
  console.log('Fresh copy ready. In Fusion, unlock it if asked and choose “I copied it”. Keep the template shut down.');
  if(!options['--no-start'])execFileSync('/usr/bin/open',['-a',fusion,plan.vmx],{stdio:'inherit'});
}
if(process.argv[1]&&resolve(process.argv[1])===fileURLToPath(import.meta.url))main().catch(e=>{console.error(e.message);process.exitCode=1;});
