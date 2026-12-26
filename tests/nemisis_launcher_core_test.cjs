'use strict';
const assert = require('node:assert/strict');
const core = require('../tools/nemisis_launcher/core.cjs');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const base = {map:'aurelia',mode:'tdm',team:2,bots:3,score:10,seconds:180,port:0,bind:'127.0.0.1',difficulty:'normal'};
assert.deepEqual(core.validate(base,['127.0.0.1']),['--bind=127.0.0.1','--match-server=0','--round=aurelia,tdm,2,10,180','--match-bots=3','--bot-difficulty=normal']);
assert.equal(core.address(' 192.168.10.3:02715 '),'192.168.10.3:2715');
for(const ip of ['0.0.0.0:5','0.1.2.3:9','127.0.0.1:0','256.2.3.4:10','192.168.1.1:65536','host:1','1.2.3.4:2 extra','224.0.0.1:80']) assert.throws(()=>core.address(ip), ip);
for(const value of [{team:3},{bots:4},{difficulty:'god'},{bind:'0.0.0.0'},{port:65536},{score:0},{seconds:3601},{mode:'other'}]) assert.throws(()=>core.validate({...base,...value},['127.0.0.1']));
assert.doesNotThrow(()=>core.validate({...base,map:'helion',team:6,bots:11,difficulty:'hard'},['127.0.0.1']));
assert.throws(()=>core.validate({...base,map:'nysa',team:6},['127.0.0.1']));
assert.throws(()=>core.validate({...base,mode:'duel',team:2},['127.0.0.1']));
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'nemisis-cwd-'));
try { assert.equal(core.runtimeCwd(dir,false),core.ROOT); fs.mkdirSync(path.join(dir,'assets'));fs.mkdirSync(path.join(dir,'configs'));assert.equal(core.runtimeCwd(dir,false),dir);fs.writeFileSync(path.join(dir,'CMakeCache.txt'),'');assert.equal(core.runtimeCwd(dir,false),core.ROOT);assert.equal(core.runtimeCwd(dir,true),dir);assert.equal(core.runtimeCwd(path.join(core.ROOT,'build','playtest-vulkan'),false),core.ROOT); } finally { fs.rmSync(dir,{recursive:true,force:true}); }
console.log('IPv4, port, map/mode, bot count, difficulty and bind validation passed.');
