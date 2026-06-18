// Minimal MQTT 3.1.1 client over WebSocket for browser demos.
// Supports CONNECT, SUBSCRIBE QoS0, PUBLISH QoS0, PINGREQ and DISCONNECT.
(function () {
  function utf8(s) { return new TextEncoder().encode(s); }
  function encString(s) {
    const b = utf8(s);
    const out = new Uint8Array(2 + b.length);
    out[0] = (b.length >> 8) & 255; out[1] = b.length & 255; out.set(b, 2);
    return out;
  }
  function encRemainingLength(n) {
    const bytes = [];
    do { let d = n % 128; n = Math.floor(n / 128); if (n > 0) d |= 128; bytes.push(d); } while (n > 0);
    return new Uint8Array(bytes);
  }
  function concat(parts) {
    const len = parts.reduce((n, p) => n + p.length, 0);
    const out = new Uint8Array(len); let o = 0;
    for (const p of parts) { out.set(p, o); o += p.length; }
    return out;
  }
  function packet(type, body) { return concat([new Uint8Array([type]), encRemainingLength(body.length), body]); }
  function readString(buf, off) {
    const len = (buf[off] << 8) | buf[off + 1];
    const start = off + 2; const end = start + len;
    return [new TextDecoder().decode(buf.slice(start, end)), end];
  }

  class MiniMqttWs {
    constructor(url, opts = {}) {
      this.url = url;
      this.clientId = opts.clientId || ('web-' + Math.random().toString(16).slice(2));
      this.keepaliveSec = opts.keepaliveSec || 30;
      this.ws = null; this.connected = false; this.packetId = 1; this.handlers = {};
      this.onmessage = null; this.onstate = null; this.pingTimer = null;
    }
    setState(s) { if (this.onstate) this.onstate(s); }
    connect() {
      return new Promise((resolve, reject) => {
        this.ws = new WebSocket(this.url, 'mqtt');
        this.ws.binaryType = 'arraybuffer';
        this.ws.onopen = () => {
          const proto = encString('MQTT');
          const vh = concat([proto, new Uint8Array([4, 2, 0, this.keepaliveSec])]);
          const pl = encString(this.clientId);
          this.ws.send(packet(0x10, concat([vh, pl])));
          this.setState('connecting');
        };
        this.ws.onerror = () => reject(new Error('WebSocket error'));
        this.ws.onclose = () => { this.connected = false; clearInterval(this.pingTimer); this.setState('disconnected'); };
        this.ws.onmessage = ev => {
          const buf = new Uint8Array(ev.data);
          const type = buf[0] >> 4;
          let mul = 1, val = 0, pos = 1, digit;
          do { digit = buf[pos++]; val += (digit & 127) * mul; mul *= 128; } while (digit & 128);
          const body = buf.slice(pos, pos + val);
          if (type === 2) { // CONNACK
            if (body[1] === 0) {
              this.connected = true; this.setState('connected');
              this.pingTimer = setInterval(() => this.sendRaw(packet(0xC0, new Uint8Array())), this.keepaliveSec * 500);
              resolve();
            } else reject(new Error('MQTT CONNACK code ' + body[1]));
          } else if (type === 3) {
            let off = 0; let topic; [topic, off] = readString(body, off);
            const payload = new TextDecoder().decode(body.slice(off));
            if (this.onmessage) this.onmessage(topic, payload);
          }
        };
      });
    }
    sendRaw(bytes) { if (this.ws && this.ws.readyState === WebSocket.OPEN) this.ws.send(bytes); }
    subscribe(topic) {
      const id = this.packetId++ & 0xffff;
      const body = concat([new Uint8Array([id >> 8, id & 255]), encString(topic), new Uint8Array([0])]);
      this.sendRaw(packet(0x82, body));
    }
    publish(topic, payload) {
      const bytes = typeof payload === 'string' ? utf8(payload) : payload;
      const body = concat([encString(topic), bytes]);
      this.sendRaw(packet(0x30, body));
    }
    disconnect() { this.sendRaw(packet(0xE0, new Uint8Array())); if (this.ws) this.ws.close(); }
  }
  window.MiniMqttWs = MiniMqttWs;
})();
