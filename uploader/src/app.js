import { ESPLoader, Transport } from "esptool-js";
import SparkMD5 from "spark-md5";
import { LANGS, language, pickLanguage, setLanguage, t } from "./i18n.js";

// Filled in by build.py
const CFG = JSON.parse(document.getElementById("cfg").textContent);
const $ = (id) => document.getElementById(id);
const TABLE_AT = 0x8000, TABLE_SIZE = 0xc00, APP_AT = 0x10000, DESC_AT = 0x10020;
const NVS_AT = 0x9000, NVS_SIZE = 0x4000;
const MB = 1024 * 1024;

const APP = window.uploader || null;              // the desktop program, see desk/preload.js
let current = null, choosing = false;
let loader = null, transport = null, port = null, slow = false, found = null, busy = false, lost = false, log = [];

/* ---------- screen ---------- */
const VIEWS = ["polacz", "sprawdz", "wgraj", "gotowe"];
// A screen is a function, so that it can be drawn again in another language
function show(make) { current = make; choosing = false; draw(make()); }
function draw({ view, number, unit = "", title, text, tiles = [], bar = null, tone = "" }) {
  document.documentElement.lang = language();
  VIEWS.forEach((v, i) => { $("nav-" + v).textContent = t("nav" + (i + 1)); });
  $("lang").textContent = language().toUpperCase();
  $("lang").disabled = busy;
  $("meter").setAttribute("aria-label", t("progress"));
  VIEWS.forEach((v) => $("nav-" + v).classList.toggle("on", v === view));
  $("block").className = tone;
  setNumber(number);
  $("unit").textContent = unit;
  $("title").textContent = title;
  $("title").className = title.length > 18 ? "tiny" : title.length > 13 ? "small" : "";
  $("text").textContent = text;
  $("meter").hidden = bar == null;
  if (bar != null) setBar(bar);
  setTiles(tiles);
}
function setNumber(text) {
  const n = $("number");
  n.style.fontSize = ""; n.textContent = text;
  if (n.scrollWidth > n.clientWidth) n.style.fontSize = Math.floor((150 * (n.clientWidth - 24)) / n.scrollWidth) + "px";
}
function setTiles(tiles) {
  $("tiles").replaceChildren(...tiles.map((tile) => {
    const b = document.createElement(tile.run ? "button" : "div");
    b.className = "tile " + (tile.kind || "");
    if (tile.color) b.style.background = tile.color;
    b.style.flexGrow = tile.grow || 1;
    const name = document.createElement("strong"); name.textContent = tile.name; b.append(name);
    if (tile.note) { const n = document.createElement("span"); n.textContent = tile.note; b.append(n); }
    if (tile.run) b.onclick = () => tile.run(b);
    return b;
  }));
}
// The languages take the place of the tiles until one is chosen
function chooseLanguage() {
  if (busy) return;
  if (choosing) return show(current);
  choosing = true;
  setTiles(LANGS.map(([code, name]) => ({ name, kind: "lang" + (code === language() ? " main" : ""),
    run: () => { setLanguage(code); show(current); } })));
}
function setBar(value) {
  $("fill").style.width = value * 100 + "%";
  $("meter").setAttribute("aria-valuenow", Math.round(value * 100));
}
function note(line) { log.push(line); if (log.length > 4000) log.splice(0, 1000); }

/* ---------- files ---------- */
const files = {};
async function unpack(name) {
  if (files[name]) return files[name];
  const text = atob($("f-" + name).textContent.trim());
  const packed = new Uint8Array(text.length);
  for (let i = 0; i < text.length; i++) packed[i] = text.charCodeAt(i);
  const stream = new Blob([packed]).stream().pipeThrough(new DecompressionStream("gzip"));
  return (files[name] = new Uint8Array(await new Response(stream).arrayBuffer()));
}
// The loader pads to 4 bytes before it writes
function padded(data) {
  if (data.length % 4 === 0) return data;
  const out = new Uint8Array(data.length + 4 - (data.length % 4)).fill(0xff);
  out.set(data);
  return out;
}
const md5 = (data) => SparkMD5.ArrayBuffer.hash(data.buffer.slice(data.byteOffset, data.byteOffset + data.byteLength));
const same = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);
const hex = (a) => Array.from(a, (v) => v.toString(16).padStart(2, "0")).join("");
const onPedal = (part, data) => loader.flashMd5sum(part.at, data.length).then((sum) => sum === md5(data));

/* ---------- steps ---------- */
function start(key) {
  found = null;
  show(() => ({
    view: "polacz", number: CFG.number, unit: t("unitVersion"), title: CFG.title, text: t(key || "steps"),
    tiles: [{ name: t("connect"), note: t("connectNote"), kind: "main", run: connect }],
  }));
}

async function release() {
  const t = transport;
  loader = transport = null;
  if (t) await Promise.race([t.disconnect().catch(() => {}), new Promise((r) => setTimeout(r, 2500))]);
}

class Told extends Error { constructor(key, values) { super(key + " " + JSON.stringify(values)); this.say = () => t(key, values); } }

async function connect() {
  if (busy) return;
  if (APP) APP.texts({ choosePort: t("choosePort"), cancel: t("cancel"), quitAsk: t("quitAsk"), quitStay: t("quitStay"), quitLeave: t("quitLeave") });
  try {
    port = await navigator.serial.requestPort();
  } catch (e) {
    if (e.name === "NotFoundError") return start("noPort");
    return failed(e);
  }
  busy = true; lost = false; log = [];
  show(() => ({ view: "sprawdz", number: "…", title: t("connecting"), text: t("searching"), bar: 0.1 }));
  try {
    await release();
    transport = new Transport(port, false);
    transport.trace = note;                       // the library prints to the console otherwise
    transport.setDeviceLostCallback(() => { lost = true; });
    loader = new ESPLoader({
      transport, baudrate: slow ? 115200 : 460800, romBaudrate: 115200,
      terminal: { clean() {}, writeLine: note, write: note },
    });
    const wrong = () => loader.chip && loader.chip.CHIP_NAME !== CFG.chip &&
      new Told("wrongChip", { c: loader.chip.CHIP_NAME, b: CFG.board });
    try { await loader.main("default_reset"); } catch (e) { throw wrong() || e; }
    if (wrong()) throw wrong();
    const size = ((await loader.readFlashId()) >> 16) & 0xff;
    if (2 ** size < CFG.flash) throw new Told("small", { b: CFG.board });
    setBar(0.5);
    await inspect();
  } catch (e) {
    busy = false;
    return failed(e);
  }
  busy = false;
  show(choose);
}

// What is on the board decides whether an update is enough
async function inspect() {
  const table = (await unpack("table")).slice(0, TABLE_SIZE);
  const image = new Uint8Array(TABLE_SIZE).fill(0xff); image.set(table);
  found = { table: same(await loader.readFlash(TABLE_AT, TABLE_SIZE), image), version: null, whole: true, ours: false };
  setBar(0.7);
  {
    const desc = await loader.readFlash(DESC_AT, 256);
    // builds before 1.0.0 have no version in the header, they are known by their hash
    const name = String.fromCharCode(...desc.slice(16, 48)).split("\0")[0];
    // an earlier version of this edition with another flash layout can still be updated: the settings stay where they are
    found.ours = name.startsWith(CFG.prefix);
    found.version = found.ours ? name.slice(CFG.prefix.length) : found.table ? CFG.known[hex(desc.slice(144, 176))] || null : null;
    if (found.version === CFG.number) {
      const part = CFG.parts.find((p) => p.name === "app");
      found.whole = await onPedal(part, padded(await unpack("app")));
    }
  }
  setBar(1);
  note("inspect " + JSON.stringify(found));
}

function choose() {
  const v = found.version;
  const clean = (!found.table && !found.ours) || !v || CFG.reset.includes(v);
  const now = v === CFG.number && found.whole;
  const back = !!v && newer(v, CFG.number);
  const update = {
    name: t(now ? "again" : "update"), note: t("updateNote"), kind: clean || back ? "" : "main",
    run: (b) => (clean || back ? confirm(b, t("updateAsk")) && write(false) : write(false)),
  };
  const full = { name: t("full"), note: t("fullNote"), kind: clean ? "main" : "", run: (b) => confirm(b, t("fullAsk")) && write(true) };
  const key = !found.table && !found.ours ? "tOther" : !v ? "tUnknown" : clean ? "tOld" : back ? "tNewer" : now ? "tCurrent" : !found.whole ? "tCut" : "tUpdate";
  return { view: "sprawdz", number: v || "?", unit: t("onBoard"), title: t(now ? "already" : "ready"), text: t(key, { v, b: CFG.board }),
    tiles: found.table || found.ours ? [update, full] : [full] };
}

const newer = (a, b) => {
  const x = a.split(".").map(Number), y = b.split(".").map(Number);
  for (let i = 0; i < 3; i++) if ((x[i] || 0) !== (y[i] || 0)) return (x[i] || 0) > (y[i] || 0);
  return false;
};

// The second click on the same tile goes on
function confirm(tile, question) {
  if (tile.dataset.sure) return true;
  tile.dataset.sure = 1;
  tile.querySelector("strong").textContent = t("sure");
  tile.querySelector("span").textContent = question;
  tile.classList.add("ask");
  return false;
}

async function write(full) {
  if (busy) return;
  busy = true;
  let lock = null;
  const step = (p, text) => { setNumber(Math.floor(p * 100)); setBar(p); if (text) $("text").textContent = text; };
  show(() => ({ view: "wgraj", number: "0", unit: t("percent"), title: t("writing"), text: t("preparing"), bar: 0, tiles: steps(0) }));
  try {
    try { lock = await navigator.wakeLock.request("screen"); } catch (e) { /* only a convenience */ }
    await new Promise((r) => setTimeout(r, 50));
    const jobs = [];
    for (const part of CFG.parts) {
      const data = padded(await unpack(part.name));
      // an update writes only what differs and never touches the settings
      // the boot choice is always reset: the application goes to the first slot
      if (!full && part.name !== "app" && part.name !== "ota" && (await onPedal(part, data))) continue;
      jobs.push({ address: part.at, data, name: part.name });
    }
    if (full) jobs.push({ address: NVS_AT, data: new Uint8Array(NVS_SIZE).fill(0xff), name: "settings" });
    // The application last, its start marks a version as installed; settings before it
    jobs.sort((a, b) => (a.name === "app") - (b.name === "app"));
    note("jobs " + jobs.map((j) => j.name).join(" "));

    const total = jobs.reduce((n, j) => n + j.data.length, 0);
    let before = 0;
    setTiles(steps(1));
    for (const job of jobs) {
      step((before / total) * 0.97, t("dont"));
      await loader.writeFlash({
        fileArray: [{ data: job.data, address: job.address }], flashMode: "keep", flashFreq: "keep", flashSize: "keep",
        eraseAll: false, compress: true,
        reportProgress: (_, sent, size) => step(((before + (job.data.length * sent) / size) / total) * 0.97),
      });
      before += job.data.length;
    }
    setTiles(steps(2));
    step(0.98, t("checking"));
    for (const job of jobs)
      if ((await loader.flashMd5sum(job.address, job.data.length)) !== md5(job.data))
        throw new Told("mismatch", { p: job.name });
    step(1);
    slow = false;
    try { await loader.after("hard_reset"); } catch (e) { note("reset " + e); }
    await release();
    busy = false;
    show(() => ({ view: "gotowe", number: CFG.number, unit: t("written"), title: t("done"), tone: "ok", text: t("doneText"),
      tiles: [{ name: t("next"), note: t("nextNote"), run: () => start() }] }));
  } catch (e) {
    busy = false;
    await failed(e);
  } finally {
    if (lock) lock.release().catch(() => {});
    busy = false;
  }
}

const STEPS = [["s1", "#2EC4B6"], ["s2", "#F5A524"], ["s3", "#8B9DFF"]];
const steps = (n) => STEPS.map(([key, color], i) => ({ name: t(key), note: t(i < n ? "sDone" : i === n ? "sNow" : "sWait"), kind: i <= n ? "lit" : "off", color: i <= n ? color : "" }));

async function failed(error) {
  const message = String((error && error.message) || error);
  note("ERROR " + message);
  await release();
  const key = /Failed to open|already open|Access/i.test(message) ? "ePort" : lost || /lost|disconnected|break/i.test(message) ? "eLost" :
    /Failed to connect/i.test(message) ? "eNoAnswer" : "eBroken";
  if (!(error instanceof Told)) slow = true;
  show(() => ({ view: "polacz", number: "!", title: t("failed"), tone: "err",
    text: (error instanceof Told ? error.say() : t(key)) + "\n" + t("safe"),
    tiles: [{ name: t("retry"), kind: "main", grow: 2, run: connect }, { name: t("details"), note: t("copy"), run: copyLog }] }));
}

async function copyLog(tile) {
  const text = CFG.title + " " + CFG.number + "\n" + navigator.userAgent + "\n" + log.slice(-300).join("\n");
  try { await navigator.clipboard.writeText(text); tile.querySelector("span").textContent = t("copied"); }
  catch (e) { tile.querySelector("span").textContent = t("copyFail"); }
}

/* ---------- page ---------- */
function fit() {
  const scale = Math.min(innerWidth / 860, innerHeight / 560, 1.6);
  $("device").style.transform = "scale(" + Math.max(scale, 0.35) + ")";
}
addEventListener("resize", fit); fit();
pickLanguage();
$("lang").onclick = chooseLanguage;
addEventListener("beforeunload", (e) => { if (busy) { e.preventDefault(); e.returnValue = ""; } });
if ("serial" in navigator) {
  navigator.serial.addEventListener("disconnect", (e) => { if (e.target === port || e.port === port) lost = true; });
  start();
} else {
  show(() => ({ view: "polacz", number: "!", title: t("badBrowser"), tone: "err", text: t("badBrowserText") }));
}
