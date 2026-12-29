'use strict';
// Exercise the production main process, preload bridge and renderer with an
// in-memory child process and a minimal DOM. No network, Electron or profile.
const assert = require('node:assert/strict');
const {EventEmitter} = require('node:events');
const {readFileSync} = require('node:fs');
const {join} = require('node:path');
const vm = require('node:vm');
const test = require('node:test');
const core = require('../tools/nemisis_launcher/core.cjs');
const dir = join(__dirname, '../tools/nemisis_launcher');
const src = file => readFileSync(join(dir, file), 'utf8');
const address = '127.0.0.1:28123';
const wait = 'MATCH_STATUS 1 28123 waiting outer-facility tdm 2 1 1 1 180 0 0 15 normal 10';
const play = 'MATCH_STATUS 1 28123 playing outer-facility tdm 2 2 2 2 128 3 2 0 normal 10';
const live = play.replace('STATUS 1', 'STATUS 2') + ' 2';
const rematch = 'MATCH_STATUS 2 28123 rematch outer-facility tdm 2 2 1 1 0 7 6 0 normal 10 2';

test('bounded, complete status lines only, no guessed protocol or seat counts', () => {
  const values = [];
  const receive = core.records(line => values.push(line));
  receive('x'.repeat(513) + wait + '\n' + wait.slice(0, 20));
  assert.deepEqual(values, []);
  receive(wait.slice(20) + '\r\n' + play + '\n');
  assert.deepEqual(values, [wait, play]);
  for (const bad of [wait + ' extra', wait.replace('1 28123','2 28123'), wait.replace('tdm','fake'),
                     wait.replace('1 1 1','3 1 3'), wait.replace('1 1 1','1 2 1'), wait.replace('180','1e2')]) {
    assert.equal(core.readStatus(bad, 28123), undefined);
  }
  assert.equal(core.readStatus(wait, 28124), undefined);
  assert.equal(core.readStatus(live, 28123).free, 2);
  assert.equal(core.readStatus(live.slice(0,-1)+'3', 28123), undefined);
  assert.equal(core.readParty('MATCH_PARTY 1 2130706433 28124 nysa tdm 2 2 2 2', address), undefined);
  assert.equal(core.readParty('MATCH_PARTY 1 2130706433 28123 nysa tdm 2 3 1 2', address), undefined);
  assert.equal(core.readJoin('MATCH_JOIN 1 2130706433 28123 full', '127.0.0.2:28123'), undefined);
  for (const phase of ['full','busy','timeout','lost','expired','incompatible','interrupted','map-error']) {
    const reply = core.readJoin('MATCH_JOIN 1 2130706433 28123 ' + phase, address);
    assert.ok(reply.terminal && reply.message.length > 10);
  }
});

test('rematch requires version 2, valid votes, and all unreserved seats including bots', () => {
  const parsed = core.readStatus(rematch, 28123);
  assert.equal(parsed.free, 2);
  assert.equal(parsed.prepared, 1);
  assert.equal(parsed.computers, 1);
  const finalShots = rematch.replace('0 7 6', '31 11 6');
  assert.equal(core.readStatus(finalShots, 28123).blue, 11);
  for (const bad of [rematch.replace('STATUS 2','STATUS 1').slice(0,-2),
                     rematch.slice(0,-1)+'1', rematch.replace('2 1 1 0', '2 3 1 0'),
                     rematch.replace('6 0 normal','6 12 normal'), finalShots.replace('11 6','12 6')]) {
    assert.equal(core.readStatus(bad, 28123), undefined, bad);
  }
  assert.equal(core.readStatus(play.replace('playing','finished'), 28123).free, 0);
  assert.ok(core.readJoin('MATCH_JOIN 1 2130706433 28123 finished', address).terminal);
});

class Element {
  constructor() {
    this.dataset = {};
    this.children = [];
    this.events = {};
    this.value = '';
    this.textContent = '';
  }
  addEventListener(name, fn) { this.events[name] = fn; }
  add(item) { this.children.push(item); }
  setAttribute(name, val) { this[name] = val; }
  replaceChildren(...items) { this.children = items; }
  append(...items) { this.children.push(...items); }
  reportValidity() { return this.value !== ''; }
  scrollIntoView() {}
  focus() {}
}

async function startWindow(manager, files = new Map(), checkServer = async () => ({phase:'open',round:'18446744073709551614'})) {
  const controls = new Map(Array.from(src('index.html').matchAll(/\bid="([^"]+)"/g), m => [m[1],new Element()]));
  const get = id => { assert.ok(controls.has(id), 'missing #' + id); return controls.get(id); };
  const handlers = {}, children = [], timers = new Map();
  const window = {scrollTo() {}};
  const document = {getElementById:get, createElement:() => new Element(), querySelectorAll:() => [], body:new Element()};
  const app = Object.assign(new EventEmitter(), {
    setName(){}, disableHardwareAcceleration(){}, getPath:() => dir, whenReady:() => Promise.resolve()
  });
  const ipcRenderer = Object.assign(new EventEmitter(), {
    invoke: (key,...args) => handlers[key](null,...args)
  });
  const electron = {
    app, ipcRenderer, clipboard:{ writeText(value) { window.copied = value; } },
    ipcMain:{handle: (key,fn) => {handlers[key]=fn;}},
    contextBridge:{exposeInMainWorld: (key,val) => {window[key]=val;}},
    BrowserWindow: class {
      isDestroyed() {return false;}
      loadFile() {}
      webContents = {setWindowOpenHandler(){}, on(){}, send:(key,value) => ipcRenderer.emit(key,null,value)};
    }
  };
  const modules = {
    electron, 'node:path':require('node:path'), 'node:child_process':{}, './installer.cjs':{},
    'node:fs':{
      readFileSync:file => files.get(file) ?? JSON.stringify({configured:true, servers:[{name:'Home',address}]}),
      mkdirSync(){},
      writeFileSync(file, value) { files.set(file,value); },
      renameSync(source,target) { files.set(target,files.get(source)); files.delete(source); }
    },
    './core.cjs':{...core, checkServer,
      interfaces:() => ['127.0.0.1'], launch(name,args,folder,options) {
      const proc = Object.assign(new EventEmitter(), {
        stdout:new EventEmitter(), stderr:new EventEmitter(), name,args,options,unref(){},
        kill(){ this.emit('exit',null,'SIGTERM'); }
      });
      children.push(proc);
      return proc;
    }}
  };
  const context = {
    __dirname:dir, require:id => {assert.ok(Object.hasOwn(modules,id), id);return modules[id];},
    process:{env:{NEMISIS_MANAGER:manager?'1':'0'},platform:'win32'},
    setTimeout(fn,ms){const timer={unref(){}};timers.set(timer,{fn,ms});return timer;},
    clearTimeout(timer){timers.delete(timer);}
  };
  vm.runInNewContext(src('main.cjs'),context);
  await Promise.resolve();
  vm.runInNewContext(src('preload.cjs'),context);
  for (const [k,v] of Object.entries({map:'outer-facility',mode:'tdm',team:'2',bots:'1',score:'10',seconds:'180',
                                      fillAfter:'15',bind:'127.0.0.1',port:'0'})) get(k).value=v;
  await vm.runInNewContext(src('app.js'),{window,document,Option:class {}});
  const submit = () => get('setup').events.submit({preventDefault(){}});
  return {get, children, timers, submit, call:window.nemisis.call, document, window};
}

const first = {map:'aurelia',mode:'duel',team:1,score:7,seconds:4,bots:0};
const second = {map:'nysa',mode:'tdm',team:2,score:11,seconds:5,bots:2};
const plan = {series:[first,second],bind:'127.0.0.1',port:0,difficulty:'hard',fillAfter:15};
const progress = 'MATCH_SERIES 1 28123 1 1 2 aurelia duel 1 7 4 0 nysa tdm 2 11 5 2';
const result = 'MATCH_SERIES_RESULT 1 28123 1 1 3 2 0';
const swapped = 'MATCH_SERIES 1 28123 2 2 2 nysa tdm 2 11 5 2 aurelia duel 1 7 4 0';

test('a late preflight cannot launch a removed address or a superseded managed round', async () => {
  let answer;
  const {call,children,get,submit} = await startWindow(true, new Map(), () => new Promise(resolve => {answer=resolve;}));
  const pending = call('join', address);
  assert.equal(await call('join',address),false);
  await call('remove-server',address);
  answer({phase:'open',round:'23'});
  assert.equal(await pending,false);
  assert.ok(get('join-feedback').hidden);
  assert.equal(children.length,0);
  await submit();
  const send = line => children[0].stdout.emit('data', line+'\n');
  send('MATCH_LISTEN 28123');
  send('MATCH_ADMISSION 1 28123 23');
  send(wait);
  const stale = call('join', address);
  send('MATCH_ADMISSION 1 28123 24');
  send(wait);
  answer({phase:'open',round:'23',map:'outer-facility',mode:'tdm',size:2,players:1,ready:1,computers:1});
  assert.equal(await stale,false);
  assert.match(get('join-message').textContent,/Runde hat gewechselt/);
  assert.equal(children.length,1);
  await call('stop');
});

test('an early exit or setup failure returns to the saved retry path', async () => {
  const {call,children,get,document} = await startWindow(false);
  await call('join', address);
  children[0].emit('close',1);
  assert.equal(document.body.dataset.view,'servers');
  assert.equal(get('address').value,address);
  assert.match(get('join-message').textContent,/Spieldaten/);
  await call('join', address);
  children[1].stdout.emit('data','MATCH_JOIN 1 2130706433 28123 setup-error\n');
  assert.match(get('join-message').textContent,/Spieldaten/);
  assert.equal(get('join-direct').textContent,'Erneut versuchen');
  await call('join', address);
  children[2].emit('close',2);
  assert.match(get('join-message').textContent,/Spielversion/);
});

test('series applies global options once and validates every entry before launch', async () => {
  const {children,call} = await startWindow(true);
  for (const series of [null, [], [first], Array(65).fill(second), [first, null],
      ...[{team:1},{map:'orison'},{score:0},{seconds:3601},{mode:'duel'},{bots:4},{bots:null}]
        .map(invalid => [first,{...second,...invalid}])]) {
    await assert.rejects(call('start',{...plan,series}), /Runde/);
  }
  assert.equal(children.length,0);
  assert.equal(core.validate({...plan,series:Array(64).fill(first)},[plan.bind]).length,68);
  assert.deepEqual(core.validate(plan,[plan.bind]), [
    '--bind=127.0.0.1','--match-server=0','--series-round=aurelia,duel,1,7,4,0',
    '--series-round=nysa,tdm,2,11,5,2','--bot-difficulty=hard','--fill-after=15'
  ]);
});

test('series metadata is tied to port, schedule and run, including replays', () => {
  const update = (line,current) => core.seriesUpdate(line,28123,plan.series,current);
  for (const bad of [swapped,progress.replace('28123','28124'),progress+' extra',progress.replace('11 5','10 5'),
                     progress.replace('1 1 2','1 0 2'),progress.replace('1 1 2','1 1 64'),result]) {
    assert.equal(update(bad),undefined);
  }
  const current = update(progress);
  for (const bad of [progress,result+' extra',result.replace('1 1 3','1 2 3'),result.replace('3 2 0','8 2 0'),
                     result.replace('3 2 0','3 2 2')]) assert.equal(update(bad,current),undefined);
  const recorded = update(result,current);
  assert.equal(update(result,recorded),undefined);
  const secondRun = update(swapped,recorded);
  assert.equal(update(result,secondRun),undefined);
  const replay = update(swapped.replace('2 2 2','3 2 2'),secondRun);
  assert.equal(replay.run,3);
  assert.equal(replay.index,2);
  assert.equal(replay.replay,true);
  assert.equal(replay.results.length,1);
  assert.equal(update(swapped,replay),undefined);
});

test('edit series, save, restore after restart, then display results without leaking stale scores', async () => {
  const files = new Map();
  const {get,submit,children} = await startWindow(true, files);
  const set = row => {for (const [k,v] of Object.entries(row)) get(k).value = String(v);};
  set(first);
  get('series-add').onclick();
  set(second);
  get('fillAfter').value = '0';
  get('setup').events.change();
  assert.match(get('fill-disabled').textContent,/nur zum Serienstart/);
  assert.match(get('seat-hint').textContent,/Serienstart.*2 Spieler.*nächsten Runde.*Rückspiel.*Bots/);
  get('fillAfter').value = '15';
  get('fillAfter').events.change();
  assert.match(get('seat-hint').textContent,/Wartezeit.*Rundenwechsel/);
  get('series-prev').onclick();
  assert.match(get('series-rows').children[0].children[0].textContent,/Nysa/);
  get('series-next').onclick();
  get('series-rows').children[0].onclick();
  assert.equal(get('map').value,'aurelia');
  assert.equal(get('seconds').value,'4');
  await get('series-save').onclick();
  assert.equal(files.size,1);
  get('series-remove').onclick();
  assert.equal(get('fill-disabled').textContent,'Aus · auf alle Spieler warten');
  assert.equal(get('series-editor').hidden,true);
  assert.equal(get('map').value,'nysa');
  get('series-load').onclick();
  await submit();
  assert.deepEqual(children[0].args.filter(s=>s.startsWith('--series-round=')),[
    '--series-round=aurelia,duel,1,7,4,0','--series-round=nysa,tdm,2,11,5,2'
  ]);
  const send = line => children[0].stdout.emit('data',line+'\n');
  send('MATCH_LISTEN 28123');
  send(progress);
  send('MATCH_STATUS 2 28123 playing aurelia duel 1 2 2 0 3 2 0 0 normal 7 0');
  assert.match(get('series-position').textContent,/1 von 2/);
  assert.match(get('series-upcoming').textContent,/Nysa-3.*11 Pkt.*5 s.*2 Bots/);
  send(result);
  send(result);
  assert.equal(get('series-results').children.length,1);
  send(swapped);
  assert.ok(get('match-details').hidden && get('test').disabled);
  send('MATCH_STATUS 2 28123 playing aurelia duel 1 2 2 0 3 2 0 0 normal 7 0');
  assert.ok(get('match-details').hidden);
  send('MATCH_STATUS 2 28123 playing nysa tdm 2 2 2 2 5 0 0 0 normal 11 2');
  assert.equal(get('match-score').textContent,'0 : 0');
  assert.equal(get('match-map').textContent,'Nysa-3');
  assert.match(get('series-upcoming').textContent,/Aurelia.*7 Pkt.*4 s.*0 Bots/);
  send('MATCH_SERIES_RESULT 1 28123 2 2 1 2 1');
  assert.equal(get('series-results').children.length,2);
  assert.match(get('series-results').children[0].children[1].textContent,/Abgebrochen.*1 : 2/);
  assert.equal(get('series-results').children[1].children[1].textContent,'3 : 2');
  send(swapped.replace('2 2 2','3 2 2'));
  assert.match(get('series-position').textContent,/Partie 3.*Rückspiel/);
  await get('stop').onclick();
  const restarted = await startWindow(true, files);
  const control = restarted.get;
  assert.equal(control('series-editor').hidden,true);
  assert.equal(control('series-load').hidden,false);
  control('series-load').onclick();
  assert.equal(control('series-rows').children.length,2);
  assert.equal(control('map').value,'aurelia');
  control('series-rows').children[1].onclick();
  assert.equal(control('bots').value,'2');
  assert.equal(control('seconds').value,'5');
  assert.equal(control('saved').children.length,1);
  const [file] = files.keys();
  files.set(file, JSON.stringify({...plan,series:[first,{...second,bots:4}]}));
  assert.ok((await startWindow(true,files)).get('series-load').hidden);
});

test('copy and join running host, reserve a seat, show live counts and return to server selection', async () => {
  const {get,children,submit,document,window} = await startWindow(true);
  await submit();
  const send = line => children[0].stdout.emit('data', line+'\n');
  send('MATCH_LISTEN 28123');
  send(live);
  assert.equal(get('test').disabled, false);
  await get('copy').onclick();
  assert.equal(window.copied, address);
  get('address').value = window.copied;
  await get('join-direct').onclick();
  assert.equal(children[1].args[0], '--join='+address);
  assert.equal(children[1].args[1], '--join-round=18446744073709551614');
  send(live.replace('2 2 2 128','3 2 1 128').slice(0,-1)+'1');
  assert.match(get('match-countdown').textContent, /1 Spieler lädt/);
  const client = line => children[1].stdout.emit('data', line+'\n');
  client('MATCH_JOIN 1 2130706433 28123 loading');
  assert.match(get('join-message').textContent,/reserviert/);
  client('MATCH_JOIN 1 2130706433 28123 playing');
  client('MATCH_PARTY 1 2130706433 28123 outer-facility tdm 2 3 3 1');
  assert.match(get('join-message').textContent,/Team Deathmatch · 2 gegen 2 · 3 Spieler · 3 bereit · 1 Bot$/);
  client('MATCH_JOIN 1 2130706433 28123 lost');
  assert.equal(document.body.dataset.view,'servers');
  assert.equal(get('address').value,address);
  assert.match(get('join-message').textContent,/Verbindung/);
  client('MATCH_JOIN 1 2130706433 28123 connecting');
  client('MATCH_JOIN 1 2130706433 28123 playing');
  assert.equal(get('join-message').textContent,'Verbunden. Das Match läuft.');
  client('MATCH_JOIN 1 2130706433 28123 left');
  assert.match(get('join-message').textContent,/getrennt/);
});

test('same launcher and game carry the result, vote, cancellation and reset into round two', async () => {
  const {get,children,submit,document,call} = await startWindow(true);
  await submit();
  const send = line => children[0].stdout.emit('data', line+'\n');
  send('MATCH_LISTEN 28123');
  send(live);
  await call('join', address);
  const client = phase => children[1].stdout.emit('data', 'MATCH_JOIN 1 2130706433 28123 ' + phase + '\n');
  const party = ready => children[1].stdout.emit('data', 'MATCH_PARTY 1 2130706433 28123 outer-facility tdm 2 2 ' + ready + ' 1\n');
  client('playing');
  party(2);
  send(rematch);
  client('rematch');
  assert.doesNotMatch(get('join-message').textContent, /2 bereit/);
  party(1);
  assert.equal(get('match-score').textContent, '7 : 6');
  assert.equal(get('match-clock').textContent, 'Endstand');
  assert.match(get('server-message').textContent, /Rückspiel · 2 Spielerplätze frei/);
  assert.match(get('match-countdown').textContent, /Zusage/);
  assert.deepEqual(get('roster-meter').children.map(x=>x.className), ['person','pending','bot','']);
  assert.ok(!get('test').disabled && !get('saved').children[0].children[1].disabled);
  assert.match(get('join-message').textContent, /Rückspiel.*1 bereit/);
  assert.equal(get('join-feedback').dataset.warning, false);
  assert.equal(document.body.dataset.view,'server');
  client('ready');
  party(2);
  send(rematch.replace('2 1 1 0','2 2 1 0'));
  assert.match(get('join-message').textContent, /Rückspiel bereit.*2 bereit/);
  assert.match(get('match-countdown').textContent, /Alle.*bereit/);
  assert.deepEqual(get('roster-meter').children.map(x=>x.className), ['person','person','bot','']);
  client('rematch');
  party(1);
  send(rematch);
  assert.match(get('join-message').textContent, /Entscheide.*1 bereit/);
  assert.equal(get('match-score').textContent, '7 : 6');
  const full = rematch.replace('2 1 1 0','4 2 0 0').slice(0,-1)+'0';
  send(full);
  assert.ok(get('test').disabled && get('saved').children[0].children[1].disabled);
  await assert.rejects(call('join',address), /belegt/);
  send(rematch);
  assert.equal(get('test').disabled, false);
  client('ready');
  client('waiting');
  assert.doesNotMatch(get('join-message').textContent, /1 bereit/);
  send(wait);
  client('playing');
  send(live.replace('128 3 2','180 0 0'));
  assert.equal(get('match-score').textContent,'0 : 0');
  assert.equal(get('match-clock').textContent,'3:00 · Ziel 10');
  assert.equal(get('match-countdown').textContent,'');
  assert.match(get('join-message').textContent,/Match läuft/);
  assert.equal(children.length,2);
  client('rematch');
  client('left');
  assert.match(get('join-message').textContent,/getrennt/);
  assert.doesNotMatch(get('join-message').textContent,/bereit/);
  send(rematch);
  await get('test').onclick();
  assert.equal(children[2].args[0], '--join='+address);
  client('ready');
  assert.match(get('join-message').textContent,/gestartet/);
});

for (const manager of [false,true]) test((manager?'LocalMatch':'Launcher') + ' live host, backfill, expiry and direct join', async () => {
  const {get,children,timers,submit,call,document} = await startWindow(manager);
  assert.equal(document.body.dataset.view,manager?'server':'home');
  await submit();
  const proc = children[0];
  const send = line => proc.stdout.emit('data',line+'\r\n');
  const joinButton = get('saved').children[0].children[1];
  assert.ok(proc.args.includes('--fill-after=15'));
  assert.equal(proc.options.env.NEMISIS_MATCH_FEEDBACK,'1');
  proc.stderr.emit('data','MATCH_LISTEN 19\n');
  proc.stdout.emit('data','MATCH_LISTEN 28');
  assert.equal(get('online-address').value,'');
  send('123');
  assert.equal(get('online-address').value,address);
  assert.ok(get('test').disabled && joinButton.disabled);
  send(wait);
  assert.match(get('match-mode').textContent,/Team Deathmatch · 2 gegen 2/);
  assert.match(get('match-roster').textContent,/^1 Spieler · 1 bereit · 1 Bot/);
  assert.match(get('match-countdown').textContent,/15 s/);
  assert.ok(!get('test').disabled && !joinButton.disabled);
  send(wait.replace('1 1 1 180','2 2 1 180'));
  assert.match(get('match-roster').textContent,/^2 Spieler · 2 bereit · 1 Bot/);
  send(play);
  assert.ok(get('test').disabled && joinButton.disabled);
  assert.equal(get('match-score').textContent,'3 : 2');
  assert.match(get('match-clock').textContent,/2:08/);
  assert.match(get('match-roster').textContent,/^2 Spieler · 2 bereit · 2 Bots/);
  send(play.replace('2 2 2 128','1 1 3 128'));
  assert.match(get('match-roster').textContent,/^1 Spieler · 1 bereit · 3 Bots/);
  assert.deepEqual(get('roster-meter').children.map(x=>x.className),['person','bot','bot','bot']);
  assert.equal(get('match-countdown').textContent,'');
  send(wait);
  Array.from(timers.values()).find(t => t.ms===4500).fn();
  assert.ok(get('test').disabled && get('match-details').hidden && joinButton.disabled);
  await assert.rejects(call('join',address),/veraltet/);
  send(wait);
  await call('join',address);
  assert.equal(children[1].args[0],'--join='+address);
  children[1].stdout.emit('data','MATCH_JOIN 1 2130706433 28123 incompatible\n');
  assert.match(get('join-message').textContent,/Spielversionen/);
  assert.equal(get('join-direct').disabled,false);
  assert.equal(get('join-direct').textContent,'Erneut versuchen');
  get('address').value = '127.0.0.1:28456';
  get('address').events.input();
  assert.equal(get('join-direct').disabled,false);
  assert.ok(!get('test').disabled && !joinButton.disabled);
  assert.equal(joinButton.textContent,'Erneut versuchen');
  await call('stop');
  send(wait);
  assert.ok(get('test').disabled && get('share').hidden && !joinButton.disabled);
  assert.equal(joinButton.textContent,'Erneut versuchen');
  await submit();
  children[2].stdout.emit('data','MATCH_LISTEN 28123\n'+wait+'\n');
  assert.ok(!get('test').disabled && !joinButton.disabled);
  await call('stop');
  assert.equal(timers.size,0);
});
