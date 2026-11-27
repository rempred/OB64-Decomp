'use strict';
const fs=require('fs'),path=require('path'),crypto=require('crypto');
const scope=require('./private_workspace');
const hash=bytes=>crypto.createHash('sha256').update(bytes).digest('hex').toUpperCase();
function open(workspace,first,listFile) {
  const file=scope.assertPrivatePath(workspace,path.resolve(listFile));
  const listBytes=fs.readFileSync(file);
  if(listBytes.length>16384)throw Error('batch list exceeds 16 KiB');
  const list=JSON.parse(listBytes.toString('utf8'));
  if(!Array.isArray(list)||list.length<1||list.length>7||list.some(x=>typeof x!=='string'||!x||x.length>260))throw Error('batch list requires 1..7 source paths');
  const paths=new Set(),contents=new Set();
  const members=[first,...list].map(value=>{
    const source=scope.assertPrivatePath(workspace,path.resolve(value));
    if(!source.toLowerCase().endsWith('.c'))throw Error('batch source must be C');
    const key=source.toLowerCase(),bytes=fs.readFileSync(source),sha256=hash(bytes);
    if(paths.has(key)||contents.has(sha256))throw Error('batch requires distinct sources and authored bytes');
    paths.add(key);contents.add(sha256);
    return {source,bytes,sha256};
  });
  const check=()=>{
    scope.assertPrivatePath(workspace,file);
    if(!fs.readFileSync(file).equals(listBytes))throw Error('batch list changed');
    for(const member of members) {
      scope.assertPrivatePath(workspace,member.source);
      if(!fs.readFileSync(member.source).equals(member.bytes))throw Error('batch source changed: '+member.source);
    }
  };
  const assertGuard=record=>{
    if(!record||record.listSha256!==hash(listBytes)||!Array.isArray(record.sources)
      ||JSON.stringify(record.sources)!==JSON.stringify(members.map(({source,sha256})=>({source,sha256}))))throw Error('batch supervisor source binding differs');
  };
  check();
  return {file,members,check,assertGuard,id:hash(Buffer.from(JSON.stringify({listSha256:hash(listBytes),members:members.map(({source,sha256})=>({source,sha256}))})))};
}
module.exports={open};
