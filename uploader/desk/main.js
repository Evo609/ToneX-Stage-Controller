// The uploader page in a window of its own. The page talks to the board with Web Serial; this side only
// picks the port.
const { app, BrowserWindow, dialog, Menu, shell, ipcMain } = require("electron");
const path = require("path");

const ESPRESSIF = 0x303a;
let texts = { choosePort: "Which port is the board on?", cancel: "Cancel", quitAsk: "The board is being written. Quit anyway?", quitStay: "Keep writing", quitLeave: "Quit" };
let win = null;

// Nothing here needs the network
app.commandLine.appendSwitch("disable-component-update");

// Decimal in current versions of Electron, hexadecimal in some older ones
const isBoard = (port) => [String(ESPRESSIF), ESPRESSIF.toString(16)].includes(String(port.vendorId || "").toLowerCase());
const nameOf = (port) => [port.displayName, port.portName].filter(Boolean).join("  ");

function selectPort(event, ports, _contents, callback) {
  event.preventDefault();
  const boards = ports.filter(isBoard);
  if (boards.length === 1) return callback(boards[0].portId);
  const list = (boards.length ? boards : ports).slice(0, 8);
  if (!list.length) return callback("");
  const chosen = dialog.showMessageBoxSync(win, { type: "question", message: texts.choosePort, buttons: [...list.map(nameOf), texts.cancel], cancelId: list.length, defaultId: 0, noLink: true });
  callback(chosen < list.length ? list[chosen].portId : "");
}

function open() {
  win = new BrowserWindow({
    width: 900, height: 600, minWidth: 560, minHeight: 400, useContentSize: true, backgroundColor: "#15110e", show: false,
    title: app.getName(), icon: path.join(__dirname, "icon.png"),
    webPreferences: { preload: path.join(__dirname, "preload.js"), contextIsolation: true, sandbox: true, nodeIntegration: false, spellcheck: false },
  });
  const session = win.webContents.session;
  const own = (url) => String(url || "").startsWith("file://");
  session.setSpellCheckerEnabled(false);
  session.webRequest.onBeforeRequest((d, done) => done({ cancel: !/^(file|blob|data|devtools|chrome)/.test(d.url) }));
  session.on("select-serial-port", selectPort);
  session.setPermissionCheckHandler((_w, permission, origin) => ["serial", "clipboard-sanitized-write", "screen-wake-lock"].includes(permission) && own(origin));
  session.setPermissionRequestHandler((contents, permission, done) => done(["clipboard-sanitized-write", "screen-wake-lock"].includes(permission) && own(contents.getURL())));
  session.setDevicePermissionHandler((d) => d.deviceType === "serial" && own(d.origin));
  win.webContents.setWindowOpenHandler(() => ({ action: "deny" }));
  win.webContents.on("will-navigate", (e) => e.preventDefault());
  // closing while a board is written
  win.webContents.on("will-prevent-unload", (e) => {
    const answer = dialog.showMessageBoxSync(win, { type: "warning", message: texts.quitAsk, buttons: [texts.quitStay, texts.quitLeave], defaultId: 0, cancelId: 0, noLink: true });
    if (answer === 1) e.preventDefault();
  });
  win.once("ready-to-show", () => win.show());
  win.on("closed", () => { win = null; });
  win.loadFile(path.join(__dirname, "Uploader.html"));
}

if (!app.requestSingleInstanceLock()) app.quit();
else {
  app.on("second-instance", () => { if (win) { if (win.isMinimized()) win.restore(); win.focus(); } });
  ipcMain.on("texts", (_e, t) => { for (const k of Object.keys(texts)) if (t && typeof t[k] === "string") texts[k] = t[k].slice(0, 200); });
  app.whenReady().then(() => {
    Menu.setApplicationMenu(process.platform === "darwin" ? Menu.buildFromTemplate([{ role: "appMenu" }, { role: "editMenu" }, { role: "windowMenu" }]) : null);
    open();
  });
  app.on("window-all-closed", () => app.quit());
}
