import {spawn} from 'node:child_process';
import {fileURLToPath} from 'node:url';
import {join} from 'node:path';

// One local helper per client, started lazily and restarted after failure.
export class WindowsNative {
  constructor({directory = fileURLToPath(new URL('../.native-media/native-media/',import.meta.url)), spawnProcess = spawn, timeout = 10000} = {}) {
    Object.assign(this,{directory,spawnProcess,timeout}); this.pending=new Map(); this.sequence=0;
  }
  request(method, values={}) {
    if (!this.child) {
      const child=this.spawnProcess(join(this.directory,'GadgetNative.exe'),[],{stdio:['pipe','pipe','pipe'],windowsHide:true});
      this.child=child; let buffer='';
      const fail=error=>{if(this.child!==child)return;this.child=null;child.kill();for(const item of this.pending.values()){clearTimeout(item.timer);item.reject(error);}this.pending.clear();};
      child.stdout.setEncoding('utf8');
      child.on('error',fail);child.on('exit',()=>fail(Error('Windows helper exited')));
      child.stdin.on('error',fail);child.stderr.resume();
      child.stdout.on('data',data=>{
        buffer+=data.toString('utf8');
        if(buffer.length>8*1024*1024){fail(Error('Windows helper response too large'));return;}
        let end;
        while((end=buffer.indexOf('\n'))>=0){const line=buffer.slice(0,end);buffer=buffer.slice(end+1);try{
          const value=JSON.parse(line),item=this.pending.get(value.id);if(!item)continue;
          this.pending.delete(value.id);clearTimeout(item.timer);value.error?item.reject(Error(value.error)):item.resolve(value.result);
        }catch{fail(Error('Invalid Windows helper response'));return;}}
      });
    }
    return new Promise((resolve,reject)=>{
      const id=++this.sequence;
      const timer=setTimeout(()=>this.close(Error('Windows helper timed out')),this.timeout);
      this.pending.set(id,{resolve,reject,timer});
      this.child.stdin.write(JSON.stringify({id,method,...values})+'\n');
    });
  }
  get(){return this.request('get');}
  send(action,expectedSession){
    if(!['play','pause','next','previous'].includes(action))return Promise.reject(Error('Unsupported media action'));
    return this.request('send',{action,expected:JSON.parse(expectedSession)});
  }
  close(error=Error('Windows helper stopped')){
    const child=this.child;this.child=null;child?.kill();
    for(const item of this.pending.values()){clearTimeout(item.timer);item.reject(error);}this.pending.clear();
  }
}
export const windowsSystem = new WindowsNative();
