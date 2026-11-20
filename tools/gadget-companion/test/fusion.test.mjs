import test from 'node:test';
import assert from 'node:assert/strict';
import {mkdtemp,mkdir,writeFile,rm} from 'node:fs/promises';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {inspectTemplate} from '../scripts/fusion-windows.mjs';
test('Fusion copy refuses existing targets, external disks and non-shutdown templates',async()=>{
  const root=await mkdtemp(join(tmpdir(),'fusion-test-'));const source=join(root,'Base.vmwarevm'),target=join(root,'Test.vmwarevm');
  try{
    await mkdir(source);await writeFile(join(source,'base.vmx'),'nvme0:0.fileName = "disk.vmdk"');await writeFile(join(source,'disk.vmdk'),'');
    assert.equal((await inspectTemplate(source,target)).destination,target);
    await mkdir(target);await assert.rejects(inspectTemplate(source,target),/already exists/);await rm(target,{recursive:true});
    await mkdir(join(source,'base.vmx.lck'));await assert.rejects(inspectTemplate(source,target),/Shut down/);await rm(join(source,'base.vmx.lck'),{recursive:true});
    await writeFile(join(source,'base.vmx'),'nvme0:0.fileName = "../external.vmdk"');await assert.rejects(inspectTemplate(source,target),/inside the template/);
  }finally{await rm(root,{recursive:true,force:true});}
});
