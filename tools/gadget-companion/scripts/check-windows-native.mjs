import assert from 'node:assert/strict';
import {WindowsNative} from '../src/native-windows.mjs';
import {SystemCollector} from '../src/system.mjs';
if(process.platform!=='win32')throw Error('Run this check on Windows');
const native=new WindowsNative();
try{
  const collector=new SystemCollector({native});
  const first=await collector.sample();
  assert(first.total_mib>0);assert(first.mem_mib>=0);assert(first.cores>0);
  assert(first.disk_total_mib>0);assert(first.mt0_pid>=0);
  await new Promise(resolve=>setTimeout(resolve,1000));
  const next=await collector.sample();assert(next.cpu>=0&&next.cpu<=100);
  assert(Buffer.byteLength(JSON.stringify(next))<=2048);
  // Hosted runners have no interactive media session. Real playback is a VM check.
  console.log('PASS: native Windows process, memory, CPU, disk and wire format');
}finally{native.close();}
