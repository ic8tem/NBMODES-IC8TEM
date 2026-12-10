// IC8TEM-Claude (9/12, voce 91): finto server TCI per la prova del regolatore AGC. Niente radio.
// Uso: node tcisim-agc.js <porta> <secondi> <registro>
// Fa l'eco dei comandi «set» (come ExpertSDR), risponde alle letture con il valore che conosce,
// e scrive nel registro ogni comando ricevuto (agc_gain in evidenza).
const net = require("net");
const crypto = require("crypto");
const fs = require("fs");
const port = +(process.argv[2] || 40991);
const secs = +(process.argv[3] || 120);
const logf = process.argv[4] || "tcisim-agc.log";
const log = s => fs.appendFileSync(logf, new Date().toISOString().slice(11, 23) + " " + s + "\n");

// stato: nome comando + argomenti "chiave" -> valore
const state = new Map([
  ["vfo:0,0", "14074000"], ["vfo:0,1", "14074000"], ["modulation:0", "usb"], ["split_enable:0", "false"],
  ["rx_enable:1", "false"], ["trx:0", "false"], ["agc_gain:0", "40"], ["agc_mode:0", "normal"], ["drive:0", "50"],
]);
// quanti argomenti fanno da chiave per ogni comando
const keyArgs = {vfo: 2, modulation: 1, split_enable: 1, rx_enable: 1, trx: 1, agc_gain: 1, agc_mode: 1, drive: 1,
                 rx_sensors_enable: 0, tx_sensors_enable: 0, audio_start: 1, audio_stop: 1, tune: 1, rx_channel_enable: 2};

function frame(text) {
  const p = Buffer.from(text);
  const h = p.length < 126 ? Buffer.from([0x81, p.length]) : Buffer.from([0x81, 126, p.length >> 8, p.length & 255]);
  return Buffer.concat([h, p]);
}

// audio RX finto: rumore 48 kHz stereo float32; con agc_gain 40 il livello sulla barretta è ~18 dB,
// ogni dB di agc_gain in più alza il livello di 1 dB (come farebbe la radio)
function gauss() { let u = 0, v = 0; while (!u) u = Math.random(); v = Math.random(); return Math.sqrt(-2 * Math.log(u)) * Math.cos(2 * Math.PI * v); }
function audioFrame() {
  const g = +(state.get("agc_gain:0") || 40);
  const rms = Math.pow(10, (18 + (g - 40)) / 20) / 32768;
  const n = 960, b = Buffer.alloc(64 + n * 2 * 4);
  b.writeUInt32LE(0, 0); b.writeUInt32LE(48000, 4); b.writeUInt32LE(3, 8); b.writeUInt32LE(0, 12);
  b.writeUInt32LE(0, 16); b.writeUInt32LE(n * 2, 20); b.writeUInt32LE(1, 24); b.writeUInt32LE(2, 28);
  for (let i = 0; i < n; ++i) { const s = rms * gauss(); b.writeFloatLE(s, 64 + 8 * i); b.writeFloatLE(s, 68 + 8 * i); }
  const h = Buffer.from([0x82, 126, b.length >> 8, b.length & 255]);   // lunghezza minima (16 bit)
  return Buffer.concat([h, b]);
}

let lastGainLog = "";
function handle(sock, cmd) {
  const [name, rest] = cmd.split(":");
  const args = rest ? rest.split(",") : [];
  log((name === "agc_gain" ? ">>> " : "    ") + cmd + ";");
  if (name === "audio_start" && !sock.audioTimer) sock.audioTimer = setInterval(() => sock.write(audioFrame()), 20);
  if (name === "audio_stop" && sock.audioTimer) { clearInterval(sock.audioTimer); sock.audioTimer = null; }
  const k = keyArgs[name];
  if (k === undefined) { if (["start", "stop"].includes(name)) sock.write(frame(name + ";")); return; }
  const key = name + (k ? ":" + args.slice(0, k).join(",") : "");
  if (args.length > k) state.set(key, args.slice(k).join(","));
  const v = state.get(key);
  sock.write(frame(name + ":" + args.slice(0, k).concat(v !== undefined ? [v] : []).join(",") + ";"));
}

const server = net.createServer(sock => {
  let buf = Buffer.alloc(0), open = false;
  sock.on("error", () => {});
  sock.on("close", () => { if (sock.audioTimer) clearInterval(sock.audioTimer); });
  sock.on("data", d => {
    buf = Buffer.concat([buf, d]);
    if (!open) {
      const s = buf.toString("latin1"), end = s.indexOf("\r\n\r\n");
      if (end < 0) return;
      const key = /Sec-WebSocket-Key: *(.+)\r\n/i.exec(s)[1].trim();
      const acc = crypto.createHash("sha1").update(key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").digest("base64");
      sock.write("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: " + acc + "\r\n\r\n");
      open = true; buf = buf.slice(end + 4);
      log("collegato");
      const hello = "protocol:ExpertSDR3,1.9;device:SunSDR2PRO;receive_only:false;trx_count:2;channels_count:2;" +
        "vfo_limits:10000,30000000;if_limits:-48000,48000;modulations_list:am,sam,dsb,lsb,usb,cw,nfm,digl,digu,wfm,drm;" +
        "vfo:0,0,14074000;vfo:0,1,14074000;modulation:0,usb;split_enable:0,false;rx_enable:1,false;trx:0,false;" +
        "agc_mode:0,normal;agc_gain:0,40;start;ready;";
      sock.write(frame(hello));
      // SIM_MANOPOLA=<secondi>:<dB>: dopo <secondi> l'«operatore» gira la manopola del guadagno a <dB>
      const man = /^(\d+):(\d+)$/.exec(process.env.SIM_MANOPOLA || "");
      if (man) setTimeout(() => {
        state.set("agc_gain:0", man[2]);
        log("<<< manopola: agc_gain:0," + man[2] + ";");
        sock.write(frame("agc_gain:0," + man[2] + ";"));
      }, +man[1] * 1000);
    }
    while (buf.length >= 2) {
      const op = buf[0] & 15, masked = buf[1] & 128;
      let len = buf[1] & 127, off = 2;
      if (len === 126) { if (buf.length < 4) return; len = buf.readUInt16BE(2); off = 4; }
      else if (len === 127) { if (buf.length < 10) return; len = Number(buf.readBigUInt64BE(2)); off = 10; }
      const mlen = masked ? 4 : 0;
      if (buf.length < off + mlen + len) return;
      const mask = buf.slice(off, off + mlen), p = Buffer.from(buf.slice(off + mlen, off + mlen + len));
      if (masked) for (let i = 0; i < p.length; ++i) p[i] ^= mask[i & 3];
      buf = buf.slice(off + mlen + len);
      if (op === 8) { sock.end(); return; }
      if (op === 9) { sock.write(Buffer.concat([Buffer.from([0x8a, p.length]), p])); continue; }
      if (op === 1) p.toString().split(";").map(c => c.trim()).filter(Boolean).forEach(c => handle(sock, c.toLowerCase()));
    }
  });
});
server.listen(port, "127.0.0.1", () => log("in ascolto su " + port + " per " + secs + " s"));
setTimeout(() => { log("fine"); process.exit(0); }, secs * 1000);
