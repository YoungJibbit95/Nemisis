const {contextBridge, ipcRenderer} = require('electron');
contextBridge.exposeInMainWorld('nemisis', {
  call: (op, arg) => ipcRenderer.invoke('call', op, arg),
  onServer: cb => ipcRenderer.on('server-state', (_e, state) => cb(state)),
  onJoin: cb => ipcRenderer.on('join-state', (_e, state) => cb(state)),
  onBlocks: cb => ipcRenderer.on('join-blocks', (_e, blocks) => cb(blocks)),
  onError: cb => ipcRenderer.on('game-error', (_e, message) => cb(message)),
  onProgress: cb => ipcRenderer.on('install-progress', (_e, p) => cb(p))
});
