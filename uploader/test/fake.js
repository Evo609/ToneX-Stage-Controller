// An ESP32-S3 at the other end of the cable: ROM loader, then the stub
window.FLASH = new Uint8Array(16 * 1024 * 1024).fill(0xff);
window.FK = { chip: 9, size: 0x18, dead: false, dieAt: 0, corrupt: false, writes: [], opens: [], noPort: false, resets: 0 };
(() => {
  let ctl, stub = false, rx = [], inpkt = false, esc = false, defl = null, rd = null, total = 0;
  const u32 = (a, i) => (a[i] | (a[i + 1] << 8) | (a[i + 2] << 16) | (a[i + 3] << 24)) >>> 0;
  const le = (v) => [v & 255, (v >>> 8) & 255, (v >>> 16) & 255, (v >>> 24) & 255];
  const send = (d) => { const o = [0xc0]; for (const b of d) b === 0xc0 ? o.push(0xdb, 0xdc) : b === 0xdb ? o.push(0xdb, 0xdd) : o.push(b); o.push(0xc0); try { ctl.enqueue(new Uint8Array(o)); } catch (e) {} };
  const reply = (op, data = [], val = 0, st = 0) => { const t = stub ? [st, 0] : [st, 0, 0, 0]; send([1, op, (data.length + t.length) & 255, (data.length + t.length) >> 8, ...le(val), ...data, ...t]); };
  function handle(p) {
    if (FK.dead) return;
    if (rd) { const acked = u32(p, 0); if (acked >= rd.size) { const m = SparkMD5.ArrayBuffer.hash(FLASH.slice(rd.at, rd.at + rd.size).buffer, true); send([...m].map((c) => c.charCodeAt(0))); rd = null; } else next(); return; }
    const op = p[1], d = p.slice(8);
    switch (op) {
      case 0x08: for (let i = 0; i < (stub ? 1 : 8); i++) reply(op, [], stub ? 0 : 0x20120707); break;
      case 0x14: reply(op, [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ...le(FK.chip), 0, 0, 0, 0]); break;
      case 0x0a: reply(op, [], u32(d, 0) === 0x60002058 ? (FK.size << 16) | 0x40c8 : 0); break;
      case 0x06: reply(op); if (u32(d, 4)) { stub = true; setTimeout(() => send([0x4f, 0x48, 0x41, 0x49]), 5); } break;
      case 0x10: defl = { size: u32(d, 0), at: u32(d, 12), inf: new pako.Inflate(), out: [] };
        // erases like the real one
        FLASH.fill(0xff, defl.at & ~4095, (defl.at + defl.size + 4095) & ~4095); FK.writes.push([defl.at, defl.size]); reply(op); break;
      case 0x11: { const n = u32(d, 0), body = d.slice(16, 16 + n); let c = 0xef; for (const b of body) c ^= b; if (c !== u32(p, 4)) { reply(op, [], 0, 1); break; }
        defl.inf.onData = (x) => { FLASH.set(x, defl.at + (defl.pos || 0)); defl.pos = (defl.pos || 0) + x.length; }; defl.inf.push(body);
        // pako keeps the tail until it is full: take it out so that a cut cable leaves half a file
        total += n; if (FK.dieAt && total > FK.dieAt) { FK.dieAt = 0; FK.dead = true; try { ctl.error(new DOMException("The device has been lost.", "NetworkError")); } catch (e) {} return; } reply(op); break; }
      case 0x12: if (FK.corrupt) FLASH[defl.at + 100] ^= 1; reply(op); break;
      case 0x13: { const s = SparkMD5.ArrayBuffer.hash(FLASH.slice(u32(d, 0), u32(d, 0) + u32(d, 4)).buffer, true); reply(op, [...s].map((c) => c.charCodeAt(0))); break; }
      case 0xd2: rd = { at: u32(d, 0), size: u32(d, 4), pos: 0 }; reply(op); setTimeout(next, 2); break;
      default: reply(op);
    }
  }
  function next() { const n = Math.min(4096, rd.size - rd.pos); if (n > 0) { send(FLASH.slice(rd.at + rd.pos, rd.at + rd.pos + n)); rd.pos += n; } }
  function feed(b) { for (const x of b) { if (x === 0xc0) { if (inpkt && rx.length) { const p = new Uint8Array(rx); rx = []; inpkt = false; handle(p); } else { inpkt = true; rx = []; } } else if (esc) { rx.push(x === 0xdc ? 0xc0 : 0xdb); esc = false; } else if (x === 0xdb) esc = true; else rx.push(x); } }
  const port = {
    readable: null, writable: null, getInfo: () => ({ usbVendorId: 0x303a, usbProductId: 0x1001 }),
    async open(o) { if (FK.busyPort) throw new DOMException("Failed to open serial port.", "NetworkError"); FK.opens.push(o.baudRate); rx = []; inpkt = false;
      port.readable = new ReadableStream({ start(c) { ctl = c; } }); port.writable = new WritableStream({ write(c) { feed(c); } }); },
    async close() { port.readable = port.writable = null; }, async setSignals() {},
  };
  window.replug = () => { stub = false; rd = null; defl = null; FK.dead = false; total = 0; };
  Object.defineProperty(navigator, "serial", { value: { requestPort: async () => { if (FK.noPort) throw new DOMException("No port selected by the user.", "NotFoundError"); return port; }, addEventListener() {} }, configurable: true });
})();
