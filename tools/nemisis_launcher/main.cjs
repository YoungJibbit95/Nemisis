'use strict';
const {app, BrowserWindow, ipcMain, dialog, clipboard} = require('electron');
const fs = require('node:fs');
const path = require('node:path');
const {spawn} = require('node:child_process');
const core = require('./core.cjs');
const installer = require('./installer.cjs');
app.setName('Nemisis Launcher'); app.disableHardwareAcceleration();
if (process.env.NEMISIS_UI_TEST_DATA) app.setPath('userData', process.env.NEMISIS_UI_TEST_DATA);
let win, server = null, serverState = {state:'offline', message:'Kein verwalteter Server läuft.'};
let data = {servers:[], folder:'', installRoot:'', source:'local', configured:false};
let installed = null, release = null, installing = false, setupBusy = false;
let lastSeries = null;
function saveSeries(config) {
  const validated = core.seriesConfig(config);
  const dir = app.getPath('userData');
  fs.mkdirSync(dir, {recursive:true});
  const file = path.join(dir,'series.json');
  fs.writeFileSync(file + '.tmp', JSON.stringify(validated, null, 2));
  fs.renameSync(file + '.tmp', file);
  lastSeries = validated;
  return validated;
}
async function setupOperation(fn) { if (setupBusy) throw Error('Bitte die laufende Einrichtungsaktion abwarten.'); setupBusy=true; try {return await fn();} finally {setupBusy=false;} }
function save() { fs.mkdirSync(app.getPath('userData'), {recursive:true}); fs.writeFileSync(path.join(app.getPath('userData'), 'settings.json'), JSON.stringify(data, null, 2)); }
function publish() { if (win && !win.isDestroyed()) win.webContents.send('server-state', serverState); }
function runtimeFolder() { if (installing) throw Error('Bitte die Installation abwarten.'); if (process.env.NEMISIS_MATCH_BIN) return process.env.NEMISIS_MATCH_BIN; if (data.source === 'installed' && !installed) throw Error('Die Installation wurde nicht gefunden. Bitte den Installationsort prüfen.'); return data.source === 'installed' ? installed.directory : data.folder; }
let currentJoin = 0;
let checking;
let joinState = null;
const unavailable = new Map();
function deny(address, message, phase) {
  if (!unavailable.has(address) && unavailable.size >= 100) unavailable.delete(unavailable.keys().next().value);
  unavailable.set(address, {message, phase});
}
function connectionBlock(address) {
  if (address === serverState.address &&
      (serverState.state !== 'online' || !serverState.match?.free)) return serverState.message;
  if (joinState?.destination === address &&
      ['starting','connecting','handshake','loading','reconnecting'].includes(joinState.phase))
    return 'Ein Beitritt läuft bereits. Warte auf die Rückmeldung des Spiels.';
}
function versionChanged() {
  for (const [address, block] of unavailable) {
    if (['incompatible','map-error'].includes(block.phase)) unavailable.delete(address);
  }
  changes();
  return {data, installed};
}
function changes() {
  if (win && !win.isDestroyed()) win.webContents.send('join-blocks', Object.fromEntries(unavailable));
}
const feedbackEnvironment = () => ({...process.env, NEMISIS_MATCH_FEEDBACK:'1'});

function game(args, destination) {
  const folder = runtimeFolder();
  const options = {
    cwd: core.runtimeCwd(folder, data.source === 'installed' && !process.env.NEMISIS_MATCH_BIN),
    stdio: destination ? ['ignore','pipe','ignore'] : 'ignore',
    detached: process.platform !== 'win32'
  };
  if (destination) options.env = feedbackEnvironment();
  const child = core.launch('nemisis_game', args, folder, options);
  const attempt = destination ? ++currentJoin : 0;
  let terminal = false, timer, party;
  const voting = phase => phase === 'rematch' || phase === 'ready';
  function report(phase, message, done = false) {
    if (terminal || attempt !== currentJoin) return;
    if (timer) clearTimeout(timer);
    terminal = done;
    if (['busy','full','incompatible','expired','timeout','lost','map-error','setup-error','changed'].includes(phase)) {
      if (unavailable.get(destination)?.phase === 'stopped' && ['timeout','lost'].includes(phase)) {
        message = 'Der lokale Server wurde beendet. Starte ihn erneut oder wähle einen anderen Server.';
      } else {
        deny(destination, message, phase);
      }
      changes();
    }
    // At the result boundary "ready" changes from loaded maps to votes.
    // Await the client's fresh roster before showing counts for the new phase.
    if (done || phase === 'retry' || phase === 'reconnecting' || phase === 'left' || phase === 'connecting' ||
        voting(phase) !== voting(joinState?.phase)) party = undefined;
    joinState = {destination, phase, message, party};
    if (win && !win.isDestroyed()) win.webContents.send('join-state', joinState);
  }
  if (destination) {
    report('starting', 'Spiel wird gestartet …');
    // Rendering the first frame can take longer than a handshake. Only the
    // client may conclude that the host timed out or rejected admission.
    timer = setTimeout(() => report('unknown', 'Noch keine Rückmeldung. Prüfe den Beitritt im Spielfenster.'), 15000);
    timer.unref();
    child.stdout?.on('data', core.records(line => {
      if (attempt !== currentJoin) return;
      const status = core.readJoin(line, destination);
      // The same game process may retry from its in-game address book.
      if (status?.phase === 'connecting') terminal = false;
      if (terminal) return;
      if (['playing','rematch','ready'].includes(status?.phase) && unavailable.delete(destination)) changes();
      if (status) report(status.phase, status.message, status.terminal);
      const roster = core.readParty(line, destination);
      if (roster && joinState) {
        party = roster;
        report(joinState.phase, joinState.message);
      }
    }));
    child.stdout?.unref?.();
    child.once('close', code => {
      if (code === 2 && ['starting','unknown'].includes(joinState?.phase))
        report('incompatible', 'Der Spielclient unterstützt diesen Beitritt nicht. Prüfe die Spielversion.', true);
      else if (['starting','unknown','connecting','handshake','loading'].includes(joinState?.phase))
        report('setup-error', core.joinMessages['setup-error'], true);
      else report('closed', 'Spiel geschlossen. Keine aktive Verbindung.', true);
    });
  }
  child.on('error', e => {
    if (destination && attempt !== currentJoin) return;
    const message = 'Spiel konnte nicht gestartet werden: ' + e.message;
    if (destination) report('error', message, true);
    if (win && !win.isDestroyed()) win.webContents.send('game-error', message);
  });
  child.unref();
}

function start(c) {
  if (server) throw Error('Bitte zuerst den laufenden Server beenden.');
  const args = core.validate(c);
  const plan = c.series === undefined ? null : core.seriesConfig(c);
  let series, round;
  const folder = runtimeFolder();
  const child = core.launch('nemisis_match_server', args, folder, {
    cwd: core.runtimeCwd(folder, data.source === 'installed' && !process.env.NEMISIS_MATCH_BIN),
    stdio:['ignore','pipe','pipe'], env:feedbackEnvironment()
  });
  server = child;
  serverState = {state:'starting', message:'Server startet …'};
  publish();
  let output = '', port = 0, timer;
  const active = () => server === child && ['starting','online'].includes(serverState.state);
  function refreshDeadline() {
    clearTimeout(timer);
    timer = setTimeout(() => {
      if (!active()) return;
      if (!port) {
        serverState = {state:'error', message:'Server meldet keine Startbereitschaft innerhalb von 45 Sekunden.'};
        child.kill();
      } else {
        const message = serverState.match
          ? 'Die letzte Servermeldung ist veraltet. Der aktuelle Beitrittsstatus ist unbekannt.'
          : 'Der Prozess läuft, liefert aber keine Live-Daten. Prüfe die Serverversion.';
        serverState = {state:'online', address:serverState.address, message};
      }
      publish();
    }, port ? 4500 : 45000);
    timer.unref();
  }
  refreshDeadline();
  child.stdout.on('data', core.records(line => {
    if (!active()) return;
    if (!port) {
      const match = /^MATCH_LISTEN ([1-9]\d{0,4})$/.exec(line);
      if (!match || Number(match[1]) > 65535) return;
      port = Number(match[1]);
      serverState = {state:'online', address:c.bind + ':' + port, message:'Server gestartet. Warte auf die erste Statusmeldung …'};
      if (plan) {
        try { serverState.savedSeries = saveSeries(plan); }
        catch { if (win && !win.isDestroyed()) win.webContents.send('game-error','Serie läuft, konnte aber nicht gespeichert werden.'); }
      }
      unavailable.delete(serverState.address);
      changes();
    } else {
      if (line.startsWith('MATCH_ADMISSION ')) {
        const admission = /^MATCH_ADMISSION 1 (\d+) ([1-9]\d{0,19})$/.exec(line);
        if (admission && Number(admission[1]) === port) round = admission[2];
        return;
      }
      if (plan && line.startsWith('MATCH_SERIES')) {
        const update = core.seriesUpdate(line, port, plan.series, series);
        if (!update) return;
        if (series && update.run !== series.run)
          serverState = {state:'online', address:serverState.address, message:'Die nächste Runde wird vorbereitet.'};
        series = update;
        serverState = {...serverState, series};
        publish();
        return;
      }
      const match = core.readStatus(line, port);
      if (!match) return;
      if (series && (match.map !== series.round.map || match.mode !== series.round.mode ||
          match.size !== series.round.team || match.score !== series.round.score ||
          match.remaining > series.round.seconds)) return;
      const vacancies = match.free === 1 ? '1 Spielerplatz frei' : match.free + ' Spielerplätze frei';
      const message = match.phase === 'playing' ? (match.free
        ? 'Runde läuft. Beim Beitritt übernimmst du einen Botplatz.'
        : 'Runde läuft. Aktuell ist kein Platz frei.') :
        match.phase === 'rematch' ? (series ? 'Abstimmung · ' : 'Rückspiel · ') + (match.free ? vacancies : 'Alle Plätze belegt') :
        match.phase === 'finished' ? 'Runde beendet. Die nächste Lobby wird vorbereitet.' :
        !match.free ? 'Alle Plätze belegt. Warte auf die Spielbereitschaft.' :
        'Lobby offen · ' + vacancies;
      serverState = {state:'online', address:serverState.address, message, match, series, round};
      const block = unavailable.get(serverState.address);
      if (match.free && ['busy', 'full', 'expired'].includes(block?.phase)) {
        unavailable.delete(serverState.address);
        changes();
      }
    }
    refreshDeadline();
    publish();
  }));
  child.stderr.on('data', chunk => { output = (output + chunk.toString()).slice(-600); });
  child.on('error', e => {
    if (server !== child) return;
    if (!child.pid) { clearTimeout(timer); server = null; }
    serverState = server ? {...serverState, state:'online', message:e.message}
                         : {state:'error', message:'Serverstart fehlgeschlagen: ' + e.message};
    publish();
  });
  child.on('exit', (code, signal) => {
    clearTimeout(timer);
    if (server !== child) return;
    server = null;
    if (serverState.state === 'error') return;
    if (serverState.address) {
      deny(serverState.address, 'Der verwaltete Server wurde beendet.', 'stopped');
      changes();
    }
    const normal = serverState.state === 'stopping' || code === 0;
    serverState = normal ? {state:'offline', message:'Server beendet.', series}
      : {state:'error', message:'Server beendet (' + (signal || code) + '). ' + output.trim(), series};
    publish();
  });
}
ipcMain.handle('call', async (_event, op, arg) => {
  switch(op) {
    case 'save-series': return saveSeries(arg);
    case 'last-series': return lastSeries;
    case 'state': return {data, installed, interfaces:core.interfaces(), server:serverState, joinState, defaults:process.env.NEMISIS_MATCH_DEFAULTS ? JSON.parse(process.env.NEMISIS_MATCH_DEFAULTS) : null, difficulty:process.env.NEMISIS_BOT_DIFFICULTY || 'normal', view:process.env.NEMISIS_MANAGER === '1' ? 'server' : (!data.configured && !process.env.NEMISIS_UI_TEST_READY ? 'install' : 'home')};
    case 'save-server': { const addr=core.address(arg.address); const name=String(arg.name || addr).trim().slice(0,60) || addr; if (data.servers.length >= 100 && !data.servers.some(s=>s.address===addr)) throw Error('Höchstens 100 Server speichern.'); data.servers = data.servers.filter(s=>s.address!==addr); data.servers.push({name,address:addr}); save(); return data; }
    case 'remove-server': {
      const address = core.address(arg);
      if (checking?.destination === address) {
        checking = null;
        if (win && !win.isDestroyed()) win.webContents.send('join-state', null);
      }
      unavailable.delete(address);
      data.servers = data.servers.filter(s=>s.address!==address);
      save();
      changes();
      return data;
    }
    case 'join': {
      const destination = core.address(arg);
      const blocked = connectionBlock(destination);
      if (blocked) throw Error(blocked);
      if (checking?.destination === destination) return false;
      if (checking) throw Error('Eine Serverprüfung läuft bereits.');
      const attempt = checking = {destination};
      const expected = destination === serverState.address ? serverState.round : undefined;
      let result;
      if (win && !win.isDestroyed())
        win.webContents.send('join-state', {destination, phase:'checking', message:'Prüfe Spielversion, Runde und freie Plätze …'});
      try {
        result = await core.checkServer(destination);
        if (checking !== attempt) return false;
      } catch (error) {
        if (checking !== attempt) return false;
        if (win && !win.isDestroyed()) win.webContents.send('join-state', null);
        throw error;
      } finally {
        if (checking === attempt) checking = null;
      }
      const changed = expected && (expected !== result.round || serverState.round !== expected);
      const phase = result.phase === 'open' && changed ? 'changed' : result.phase;
      if (phase !== 'open') {
        const message = core.joinMessages[phase];
        deny(destination, message, phase);
        changes();
        joinState = {destination, phase, message, party:result.round ? {...result, prepared:result.ready} : undefined};
        if (win && !win.isDestroyed()) win.webContents.send('join-state', joinState);
        return false;
      }
      try {
        const after = connectionBlock(destination);
        if (after) throw Error(after);
        if (unavailable.delete(destination)) changes();
        game([`--join=${destination}`, `--join-round=${result.round}`], destination);
      } catch (error) {
        if (win && !win.isDestroyed()) win.webContents.send('join-state', null);
        throw error;
      }
      return true;
    }
    case 'join-blocks': return Object.fromEntries(unavailable);
    case 'play': game(['--game']); return true;
    case 'start': start(arg); return serverState;
    case 'stop': if(!server) throw Error('Kein verwalteter Server läuft.'); serverState = {state:'stopping',address:serverState.address,message:'Server wird beendet …'}; publish(); server.kill(); return serverState;
    case 'copy': clipboard.writeText(core.address(arg)); return true;
    case 'folder': return setupOperation(async()=>{ const result = await dialog.showOpenDialog(win,{properties:['openDirectory'],title:'Ordner mit vorhandenen Nemisis-Programmen auswählen'}); if (!result.canceled && result.filePaths.length) { const folder=result.filePaths[0]; core.binary('nemisis_game',folder); data.folder=folder; data.source='local'; data.configured=true; save(); versionChanged();} return data; });
    case 'install-root': return setupOperation(async()=>{ const result=await dialog.showOpenDialog(win,{properties:['openDirectory','createDirectory'],title:'Installationsort für Nemisis auswählen'}); if(!result.canceled && result.filePaths.length){const root=result.filePaths[0];const found=await installer.current(root);data.installRoot=root;installed=found;if(found){data.source='installed';data.configured=true;versionChanged();}else if(data.source==='installed'){data.source=data.folder?'local':'installed';}save();} return {data,installed}; });
    case 'check-release': return setupOperation(async()=>{release=null;release=await installer.checkRelease();return release ? {version:release.version,size:release.size,newer:installer.isNewer(release,installed)} : null;});
    case 'install-release': return setupOperation(async()=>{if(server) throw Error('Bitte zuerst den Server beenden.'); if(!data.installRoot || !release) throw Error('Bitte Installationsort wählen und zuerst nach Updates suchen.');if(!installer.isNewer(release,installed)) throw Error('Diese Version ist bereits installiert oder älter.');installing=true; try {installed=await installer.install(data.installRoot,release,p=>{if(win&&!win.isDestroyed())win.webContents.send('install-progress',p);});data.source='installed';data.configured=true;save();return versionChanged();} finally {installing=false;} });
    case 'rollback': return setupOperation(async()=>{if(server) throw Error('Bitte zuerst den Server beenden.'); if(!data.installRoot) throw Error('Bitte einen Installationsort wählen.'); installing=true;try{installed=await installer.rollback(data.installRoot);data.source='installed';data.configured=true;save();return versionChanged();}finally{installing=false;} });
    case 'legacy': { const py=process.env.NEMISIS_PYTHON; if(!py) throw Error('Python konnte nicht gefunden werden.'); const child=spawn(py,['-Es','-B',path.join(core.ROOT,'tools','launch_local_match.py'),'--legacy'],{cwd:core.ROOT,windowsHide:true,stdio:'ignore',detached:process.platform!=='win32'}); child.on('error',e=>{serverState={...serverState,message:e.message};publish();}); child.unref(); return true; }
    default: throw Error('Unbekannte Aktion.');
  }
});
app.whenReady().then(async () => {
  try { lastSeries = core.seriesConfig(JSON.parse(fs.readFileSync(path.join(app.getPath('userData'),'series.json'),'utf8'))); }
  catch { /* Missing or invalid series never replaces single-round settings. */ }
  try { const file=path.join(app.getPath('userData'),'settings.json'); const loaded=JSON.parse(fs.readFileSync(file,'utf8')); if(Array.isArray(loaded.servers)) data.servers=loaded.servers.filter(s=>{try {core.address(s.address); return typeof s.name==='string';}catch{return false;}}).slice(0,100); if(typeof loaded.folder==='string') data.folder=loaded.folder; if(typeof loaded.installRoot==='string') data.installRoot=loaded.installRoot; data.source=loaded.source==='installed'?'installed':'local';data.configured=loaded.configured===true; } catch {}
  if(data.installRoot) try { installed=await installer.current(data.installRoot); } catch {}
  win=new BrowserWindow({width:1280,height:820,minWidth:760,minHeight:560,backgroundColor:'#09111a',autoHideMenuBar:true,webPreferences:{preload:path.join(__dirname,'preload.cjs'),contextIsolation:true,nodeIntegration:false,sandbox:true,devTools:false}});
  win.webContents.setWindowOpenHandler(()=>({action:'deny'})); win.webContents.on('will-navigate',e=>e.preventDefault());
  await win.loadFile(path.join(__dirname,'index.html'));
  if(process.env.NEMISIS_UI_SCREENSHOT) { await new Promise(resolve=>setTimeout(resolve,3500)); const image=await win.webContents.capturePage(); fs.writeFileSync(process.env.NEMISIS_UI_SCREENSHOT,image.toPNG()); app.quit(); }
});
app.on('window-all-closed',()=>app.quit());
app.on('before-quit',()=>{if(server) server.kill();});
