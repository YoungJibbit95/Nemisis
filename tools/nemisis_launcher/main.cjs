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
async function setupOperation(fn) { if (setupBusy) throw Error('Bitte die laufende Einrichtungsaktion abwarten.'); setupBusy=true; try {return await fn();} finally {setupBusy=false;} }
function save() { fs.mkdirSync(app.getPath('userData'), {recursive:true}); fs.writeFileSync(path.join(app.getPath('userData'), 'settings.json'), JSON.stringify(data, null, 2)); }
function publish() { if (win && !win.isDestroyed()) win.webContents.send('server-state', serverState); }
function runtimeFolder() { if (installing) throw Error('Bitte die Installation abwarten.'); if (process.env.NEMISIS_MATCH_BIN) return process.env.NEMISIS_MATCH_BIN; if (data.source === 'installed' && !installed) throw Error('Die Installation wurde nicht gefunden. Bitte den Installationsort prüfen.'); return data.source === 'installed' ? installed.directory : data.folder; }
function game(args) {
  const folder=runtimeFolder();
  const child = core.launch('nemisis_game', args, folder, {cwd: core.runtimeCwd(folder,data.source==='installed'&&!process.env.NEMISIS_MATCH_BIN), stdio:'ignore', detached: process.platform !== 'win32'});
  child.on('error', e => { if (win && !win.isDestroyed()) win.webContents.send('game-error', `Spiel konnte nicht gestartet werden: ${e.message}`); });
  child.unref();
}
function start(c) {
  if (server) throw Error('Bitte zuerst den laufenden Server beenden.');
  const args = core.validate(c);
  const folder=runtimeFolder();
  const child = core.launch('nemisis_match_server', args, folder, {cwd: core.runtimeCwd(folder,data.source==='installed'&&!process.env.NEMISIS_MATCH_BIN), stdio:['ignore','pipe','pipe']});
  server = child;
  serverState = {state:'starting', message:'Server startet …'}; publish();
  let output = '', ready = false;
  const timer = setTimeout(() => { if (!ready && server === child) { serverState = {state:'error', message:'Server meldet keine Startbereitschaft innerhalb von 45 Sekunden.'}; child.kill(); publish(); } }, 45000);
  const consume = chunk => {
    output = (output + chunk.toString()).slice(-16000);
    const found = /^MATCH_LISTEN (\d+)\r?\n/m.exec(output);
    if (!ready && found && +found[1] > 0 && +found[1] <= 65535) {
      ready = true; clearTimeout(timer); serverState = {state:'online', address:`${c.bind}:${+found[1]}`, message:'Server läuft. Adresse zum Beitreten kopieren.'}; publish();
    }
  };
  child.stdout.on('data',consume); child.stderr.on('data',consume);
  child.on('error', e => { clearTimeout(timer); if(server === child) server = null; serverState = {state:'error', message:`Serverstart fehlgeschlagen: ${e.message}`}; publish(); });
  child.on('exit', (code, signal) => { clearTimeout(timer); if(server === child) server = null; if (serverState.state !== 'error') serverState = {state: code === 0 || signal ? 'offline' : 'error', message:code === 0 || signal ? 'Server beendet.' : `Server beendet (${code}). ${output.trim().slice(-600)}`}; publish(); });
}
ipcMain.handle('call', async (_event, op, arg) => {
  switch(op) {
    case 'state': return {data, installed, interfaces:core.interfaces(), server:serverState, defaults:process.env.NEMISIS_MATCH_DEFAULTS ? JSON.parse(process.env.NEMISIS_MATCH_DEFAULTS) : null, difficulty:process.env.NEMISIS_BOT_DIFFICULTY || 'normal', view:process.env.NEMISIS_MANAGER === '1' ? 'server' : (!data.configured && !process.env.NEMISIS_UI_TEST_READY ? 'install' : 'home')};
    case 'save-server': { const addr=core.address(arg.address); const name=String(arg.name || addr).trim().slice(0,60) || addr; if (data.servers.length >= 100 && !data.servers.some(s=>s.address===addr)) throw Error('Höchstens 100 Server speichern.'); data.servers = data.servers.filter(s=>s.address!==addr); data.servers.push({name,address:addr}); save(); return data; }
    case 'remove-server': data.servers = data.servers.filter(s=>s.address!==core.address(arg)); save(); return data;
    case 'join': game([`--join=${core.address(arg)}`]); return true;
    case 'play': game(['--game']); return true;
    case 'start': start(arg); return serverState;
    case 'stop': if(!server) throw Error('Kein verwalteter Server läuft.'); serverState = {state:'stopping',message:'Server wird beendet …'}; publish(); server.kill(); return serverState;
    case 'copy': clipboard.writeText(core.address(arg)); return true;
    case 'folder': return setupOperation(async()=>{ const result = await dialog.showOpenDialog(win,{properties:['openDirectory'],title:'Ordner mit vorhandenen Nemisis-Programmen auswählen'}); if (!result.canceled && result.filePaths.length) { const folder=result.filePaths[0]; core.binary('nemisis_game',folder); data.folder=folder; data.source='local'; data.configured=true; save();} return data; });
    case 'install-root': return setupOperation(async()=>{ const result=await dialog.showOpenDialog(win,{properties:['openDirectory','createDirectory'],title:'Installationsort für Nemisis auswählen'}); if(!result.canceled && result.filePaths.length){const root=result.filePaths[0];const found=await installer.current(root);data.installRoot=root;installed=found;if(found){data.source='installed';data.configured=true;}else if(data.source==='installed'){data.source=data.folder?'local':'installed';}save();} return {data,installed}; });
    case 'check-release': return setupOperation(async()=>{release=null;release=await installer.checkRelease();return release ? {version:release.version,size:release.size,newer:installer.isNewer(release,installed)} : null;});
    case 'install-release': return setupOperation(async()=>{if(server) throw Error('Bitte zuerst den Server beenden.'); if(!data.installRoot || !release) throw Error('Bitte Installationsort wählen und zuerst nach Updates suchen.');if(!installer.isNewer(release,installed)) throw Error('Diese Version ist bereits installiert oder älter.');installing=true; try {installed=await installer.install(data.installRoot,release,p=>{if(win&&!win.isDestroyed())win.webContents.send('install-progress',p);});data.source='installed';data.configured=true;save();return {data,installed};} finally {installing=false;} });
    case 'rollback': return setupOperation(async()=>{if(server) throw Error('Bitte zuerst den Server beenden.'); if(!data.installRoot) throw Error('Bitte einen Installationsort wählen.'); installing=true;try{installed=await installer.rollback(data.installRoot);data.source='installed';data.configured=true;save();return {data,installed};}finally{installing=false;} });
    case 'legacy': { const py=process.env.NEMISIS_PYTHON; if(!py) throw Error('Python konnte nicht gefunden werden.'); const child=spawn(py,['-Es','-B',path.join(core.ROOT,'tools','launch_local_match.py'),'--legacy'],{cwd:core.ROOT,windowsHide:true,stdio:'ignore',detached:process.platform!=='win32'}); child.on('error',e=>{serverState={...serverState,message:e.message};publish();}); child.unref(); return true; }
    default: throw Error('Unbekannte Aktion.');
  }
});
app.whenReady().then(async () => {
  try { const file=path.join(app.getPath('userData'),'settings.json'); const loaded=JSON.parse(fs.readFileSync(file,'utf8')); if(Array.isArray(loaded.servers)) data.servers=loaded.servers.filter(s=>{try {core.address(s.address); return typeof s.name==='string';}catch{return false;}}).slice(0,100); if(typeof loaded.folder==='string') data.folder=loaded.folder; if(typeof loaded.installRoot==='string') data.installRoot=loaded.installRoot; data.source=loaded.source==='installed'?'installed':'local';data.configured=loaded.configured===true; } catch {}
  if(data.installRoot) try { installed=await installer.current(data.installRoot); } catch {}
  win=new BrowserWindow({width:1280,height:820,minWidth:760,minHeight:560,backgroundColor:'#09111a',autoHideMenuBar:true,webPreferences:{preload:path.join(__dirname,'preload.cjs'),contextIsolation:true,nodeIntegration:false,sandbox:true,devTools:false}});
  win.webContents.setWindowOpenHandler(()=>({action:'deny'})); win.webContents.on('will-navigate',e=>e.preventDefault());
  await win.loadFile(path.join(__dirname,'index.html'));
  if(process.env.NEMISIS_UI_SCREENSHOT) { await new Promise(resolve=>setTimeout(resolve,3500)); const image=await win.webContents.capturePage(); fs.writeFileSync(process.env.NEMISIS_UI_SCREENSHOT,image.toPNG()); app.quit(); }
});
app.on('window-all-closed',()=>app.quit());
app.on('before-quit',()=>{if(server) server.kill();});
