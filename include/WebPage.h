#ifndef WEB_PAGE_h
#define WEB_PAGE_h

// Page served at http://<hostname>.local/ : a live mirror of the TFT.
// The board sends one JSON text message on connect ({w, h, fg, bg}), then binary
// frames of w*h bits (1 = eye pixel, row by row, most significant bit first).
static const char WEB_PAGE[] = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>ESP32 Eyes</title>
<style>
  html, body { margin: 0; height: 100%; background: #111; color: #999;
               font: 14px system-ui, sans-serif; }
  body { display: flex; flex-direction: column; align-items: center; justify-content: center; gap: 12px; }
  #screen { width: min(95vw, 1136px); aspect-ratio: 284 / 76; image-rendering: pixelated;
            background: #000; border: 6px solid #222; border-radius: 8px; }
  #status::before { content: "\25CF  "; color: var(--dot, #a33); }
</style>
</head>
<body>
<canvas id="screen" width="284" height="76"></canvas>
<div id="status">connecting&hellip;</div>
<script>
const canvas = document.getElementById('screen');
const ctx = canvas.getContext('2d');
const statusEl = document.getElementById('status');
let info = null, image = null, fg = [0, 0, 255], bg = [0, 0, 0];

function hexToRgb(h) { return [1, 3, 5].map(i => parseInt(h.substr(i, 2), 16)); }
function setStatus(text, ok) {
  statusEl.textContent = text;
  statusEl.style.setProperty('--dot', ok ? '#3a3' : '#a33');
}

function draw(bits) {
  if (!info) return;
  const px = image.data;
  for (let i = 0, n = info.w * info.h; i < n; i++) {
    const c = (bits[i >> 3] & (0x80 >> (i & 7))) ? fg : bg;
    const o = i * 4;
    px[o] = c[0]; px[o + 1] = c[1]; px[o + 2] = c[2]; px[o + 3] = 255;
  }
  ctx.putImageData(image, 0, 0);
}

function connect() {
  const ws = new WebSocket(`ws://${location.host}/ws`);
  ws.binaryType = 'arraybuffer';
  ws.onopen = () => setStatus('live', true);
  ws.onmessage = (e) => {
    if (typeof e.data === 'string') {
      info = JSON.parse(e.data);
      canvas.width = info.w; canvas.height = info.h;
      canvas.style.aspectRatio = `${info.w} / ${info.h}`;
      fg = hexToRgb(info.fg); bg = hexToRgb(info.bg);
      image = ctx.createImageData(info.w, info.h);
    } else {
      draw(new Uint8Array(e.data));
    }
  };
  ws.onclose = () => { setStatus('disconnected, retrying…', false); setTimeout(connect, 2000); };
  ws.onerror = () => ws.close();
}
connect();
</script>
</body>
</html>
)rawliteral";

#endif
