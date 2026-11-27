'use strict';
const fs=require('fs'),path=require('path'),assert=require('assert');
const api=require('../tools/lib/matching/watch_batch');
const parent=path.resolve(__dirname,'../build');fs.mkdirSync(parent,{recursive:true});
const root=fs.mkdtempSync(path.join(parent,'watch-batch-unit-'));
const workspace={matchingRoot:root};
const a=path.join(root,'a.c'),b=path.join(root,'b.c'),list=path.join(root,'list.json');
fs.writeFileSync(a,'int f(void){return 1;}');fs.writeFileSync(b,'int f(void){return 2;}');
const set=value=>fs.writeFileSync(list,JSON.stringify(value));let checks=0;
const rejects=(fn,re)=>{assert.throws(fn,re);checks++;};
set([b]);const batch=api.open(workspace,a,list);batch.check();checks++;
batch.assertGuard({listSha256:require('crypto').createHash('sha256').update(fs.readFileSync(list)).digest('hex').toUpperCase(),sources:batch.members.map(({source,sha256})=>({source,sha256}))});checks++;
rejects(()=>batch.assertGuard({listSha256:'wrong',sources:[]}),/binding differs/);
assert.deepStrictEqual(batch.members.map(x=>x.source),[a,b]);checks++;
const stat=fs.statSync(a);fs.writeFileSync(a,'int f(void){return 3;}');fs.utimesSync(a,stat.atime,stat.mtime);
rejects(()=>batch.check(),/source changed/);fs.writeFileSync(a,'int f(void){return 1;}');
set([a]);rejects(()=>api.open(workspace,a,list),/distinct/);
fs.writeFileSync(b,fs.readFileSync(a));set([b]);rejects(()=>api.open(workspace,a,list),/distinct/);fs.writeFileSync(b,'int f(void){return 2;}');
for(const value of [[],Array(8).fill(b),{},[null],[9]]){set(value);rejects(()=>api.open(workspace,a,list),/requires/);}
set([path.resolve(__filename)]);rejects(()=>api.open(workspace,a,list),/below/);
set([b]);const c=api.open(workspace,a,list);set([a]);rejects(()=>c.check(),/list changed/);
const hard=path.join(root,'hard.c');fs.linkSync(b,hard);set([hard]);rejects(()=>api.open(workspace,a,list),/hardlinks/);
fs.writeFileSync(list,' '.repeat(16385));rejects(()=>api.open(workspace,a,list),/16 KiB/);
// Execute the exact production completion closure with an injected store reply
// loss, including the case where SQLite committed before the transport failed.
const code=fs.readFileSync(path.resolve(__dirname,'../tools/match.js'),'utf8').replace(/\r\n/g,'\n');
const start=code.indexOf('    return ()=>{\n      const results=[];');
const end=code.indexOf('\n    };\n  });',start);
assert(start>=0&&end>start);
const closure=code.slice(start,end+7).trim().replace(/^return /,'');
for(const failIndex of [-1,0,1]) {
  const vm=require('vm'),publications=[],committed=[];
  const sandbox={pendingMembers:[0,1,2].map(i=>({pending:{completion:{index:i}},memberTimings:{}})),
    batchIdentity:{id:'test',count:3},workspace:{storeOptions:{},nativeConcurrency:'parallel'},
    context:{acceptedFingerprint:'historical'},inputs:{id:'genuine-new-id'},provenance:{scope:'shared'},
    timings:{},options:{},performance,measure:(_name,fn)=>fn(),comparisonSummary:x=>({status:x.compile.status,cached:false}),
    print:x=>publications.push(x),process:{uptime:()=>1},require:()=>({requestStore:request=>{
      committed.push(request.index);
      if(request.index===failIndex)throw Error('lost reply after commit');
      return {run:{status:'compiled'},comparison:{}};
    }})};
  const complete=vm.runInNewContext('('+closure.replace(/;$/,'')+')',sandbox);
  if(failIndex<0){complete();assert.equal(publications[0].status,'complete');assert.equal(publications[0].results[0].inputSetId,'genuine-new-id');}
  else {assert.throws(complete,/lost reply/);assert.equal(publications[0].acknowledgedCount,failIndex);assert.equal(publications[0].indeterminateIndex,failIndex);assert.equal(committed.length,failIndex+1);}
  checks++;
}
// Dispose only explicit files this successful test created. unlink detaches the
// deliberate hardlink itself; rmdir is nonrecursive and refuses unexpected data.
for(const file of [hard,list,a,b])fs.unlinkSync(file);
fs.rmdirSync(root);
console.log(JSON.stringify({checks,status:'pass',fixturesRemoved:true}));
