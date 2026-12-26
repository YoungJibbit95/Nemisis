const {contextBridge, ipcRenderer} = require('electron');
contextBridge.exposeInMainWorld('nemisis', { call:(op,arg)=>ipcRenderer.invoke('call',op,arg), onServer:cb=>ipcRenderer.on('server-state',(_e,state)=>cb(state)), onError:cb=>ipcRenderer.on('game-error',(_e,message)=>cb(message)), onProgress:cb=>ipcRenderer.on('install-progress',(_e,p)=>cb(p)) });
