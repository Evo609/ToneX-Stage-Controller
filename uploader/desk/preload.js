const { contextBridge, ipcRenderer } = require("electron");
contextBridge.exposeInMainWorld("uploader", { texts: (t) => ipcRenderer.send("texts", t) });
