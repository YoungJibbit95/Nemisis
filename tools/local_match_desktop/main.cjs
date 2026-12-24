'use strict';

const { app, BrowserWindow, Menu, dialog, session } = require('electron');
const { spawn } = require('node:child_process');
const { join } = require('node:path');
const { createInterface } = require('node:readline');

const tools = join(__dirname, '..');
const windows = process.platform === 'win32';
let backend;
let mainWindow;
let quitting = false;
let timeout;

app.setName('Nemisis Local Match');
app.setPath('userData', join(app.getPath('appData'), 'Nemisis Local Match'));
app.disableHardwareAcceleration();
if (windows) app.setAppUserModelId('Nemisis.LocalMatch');

function fail(reason) {
  if (quitting) return;
  quitting = true;
  clearTimeout(timeout);
  dialog.showErrorBox('Local Match', reason);
  app.quit();
}

async function openWindow(url) {
  // Only accept the random loopback address delivered through our own pipe.
  if (!/^http:\/\/127\.0\.0\.1:[1-9]\d{0,4}\/#[\w-]{43}$/.test(url)) {
    throw Error('Invalid launcher endpoint');
  }
  const origin = new URL(url).origin;
  const isolated = session.fromPartition('local-match', { cache: false });
  isolated.setPermissionCheckHandler(() => false);
  isolated.setPermissionRequestHandler((_contents, _permission, done) => done(false));
  isolated.on('will-download', event => event.preventDefault());
  isolated.webRequest.onBeforeRequest((request, done) => {
    done({ cancel: !request.url.startsWith(origin + '/') && !request.url.startsWith('blob:' + origin + '/') });
  });
  const window = new BrowserWindow({
    title: 'Nemisis Local Match',
    width: 1376, height: 886, minWidth: 760, minHeight: 540,
    show: false, backgroundColor: '#0a1019', autoHideMenuBar: true,
    webPreferences: {
      session: isolated, nodeIntegration: false, contextIsolation: true,
      sandbox: true, webSecurity: true, webviewTag: false, devTools: false,
      spellcheck: false, backgroundThrottling: true
    }
  });
  mainWindow = window;
  const page = window.webContents;
  page.setWindowOpenHandler(() => ({ action: 'deny' }));
  page.on('will-navigate', event => event.preventDefault());
  page.on('will-redirect', event => event.preventDefault());
  page.on('will-attach-webview', event => event.preventDefault());
  page.on('render-process-gone', () => fail('The launcher stopped responding. Open Local Match again.'));
  window.on('closed', () => { mainWindow = null; app.quit(); });
  window.once('ready-to-show', () => { clearTimeout(timeout); window.show(); });
  await window.loadURL(url);
}

function start() {
  if (process.platform === 'darwin') {
    Menu.setApplicationMenu(Menu.buildFromTemplate([
      { role: 'appMenu' }, { role: 'editMenu' }, { role: 'windowMenu' }
    ]));
  } else Menu.setApplicationMenu(null);

  const python = process.env.NEMISIS_PYTHON || (windows ? 'py.exe' : 'python3');
  const args = ['-Es', '-B', '-u', join(tools, 'local_match_web.py'), '--electron'];
  if (process.env.NEMISIS_MATCH_BIN) args.push('--bin', process.env.NEMISIS_MATCH_BIN);
  if (windows && python === 'py.exe') args.unshift('-3');
  backend = spawn(python, args, {
    cwd: join(tools, '..'), windowsHide: true, stdio: ['pipe', 'pipe', 'ignore']
  });
  timeout = setTimeout(() => fail('Local Match took too long to start. Check the game checkout.'), 20000);
  backend.stdin.on('error', () => {});
  backend.once('error', () => fail('Python 3.10 or later is required. See tools/LocalMatch.md.'));
  const ready = createInterface({ input: backend.stdout });
  let online = false;
  ready.once('line', line => {
    online = true;
    openWindow(line).catch(() => fail('The Local Match window could not open. Restart the launcher.'));
  });
  backend.once('exit', code => {
    if (quitting) return;
    if (online && code === 0) app.quit();
    else fail('Local Match service stopped. Check Python 3.10+ and the Nemisis game files.');
  });
}

if (!app.requestSingleInstanceLock()) {
  app.quit();
} else {
  app.on('second-instance', () => {
    if (mainWindow?.isMinimized()) mainWindow.restore();
    mainWindow?.focus();
  });
  app.on('before-quit', () => {
    quitting = true;
    clearTimeout(timeout);
    // The launcher service owns no game or match lifetime. Close its pipe only.
    backend?.stdin.end();
  });
  app.whenReady().then(start).catch(() => fail('Local Match could not initialize.'));
}
