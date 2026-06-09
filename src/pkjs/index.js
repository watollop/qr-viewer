var qrcode = require('./qrcode.js');

Pebble.addEventListener('showConfiguration', function() {
  var saved = localStorage.getItem('qr_text') || '';
  var html = [
    '<!DOCTYPE html><html>',
    '<head><meta name="viewport" content="width=device-width,initial-scale=1">',
    '<style>',
    'body{margin:0;font-family:sans-serif;background:#1a1a1a;color:#fff;',
    'display:flex;flex-direction:column;align-items:center;padding:24px;box-sizing:border-box}',
    'h2{margin:0 0 8px;font-size:22px}',
    'p{margin:0 0 16px;color:#aaa;font-size:13px;text-align:center}',
    'textarea{width:100%;max-width:400px;height:110px;background:#2a2a2a;color:#fff;',
    'border:1px solid #555;border-radius:8px;padding:12px;font-size:15px;',
    'resize:vertical;box-sizing:border-box;outline:none}',
    'textarea:focus{border-color:#3a86ff}',
    'button{margin-top:16px;padding:14px 0;background:#3a86ff;color:#fff;',
    'border:none;border-radius:8px;font-size:16px;font-weight:bold;',
    'cursor:pointer;width:100%;max-width:400px}',
    'button:active{background:#2563eb}',
    '</style></head>',
    '<body>',
    '<h2>QR Viewer</h2>',
    '<p>Enter the text or code to show on your watch</p>',
    '<textarea id="txt" placeholder="Text, URL, code...">' + saved.replace(/</g, '&lt;').replace(/>/g, '&gt;') + '</textarea>',
    '<button onclick="save()">Send to Watch</button>',
    '<script>',
    'function save(){',
    '  var v=document.getElementById("txt").value.trim();',
    '  if(!v)return;',
    '  location.href="pebblejs://close#"+encodeURIComponent(JSON.stringify({text:v}));',
    '}',
    '<\/script>',
    '</body></html>'
  ].join('');

  Pebble.openURL('data:text/html,' + encodeURIComponent(html));
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e.response) return;

  var payload;
  try { payload = JSON.parse(decodeURIComponent(e.response)); } catch(ex) { return; }

  var text = payload.text;
  if (!text) return;

  // Watch buffer is MAX_QR_BYTES (256) -> up to a 45x45 matrix (QR version 7).
  var MAX_BYTES = 256;

  // Generate QR matrix using qrcode-generator. qrcode(0, ...) auto-selects the
  // smallest version that fits; it throws if the text is too long.
  var qr = qrcode(0, 'L');
  qr.addData(text);
  try {
    qr.make();
  } catch (ex) {
    console.log('QR generation failed: ' + ex);
    return;
  }

  var size = qr.getModuleCount();
  var totalBits = size * size;
  var numBytes = Math.ceil(totalBits / 8);
  if (numBytes > MAX_BYTES) {
    console.log('QR too large for watch: ' + size + 'x' + size);
    return;
  }

  localStorage.setItem('qr_text', text);

  var data = [];
  for (var i = 0; i < numBytes; i++) data.push(0);

  for (var r = 0; r < size; r++) {
    for (var c = 0; c < size; c++) {
      var idx = r * size + c;
      if (qr.isDark(r, c)) {
        data[idx >> 3] |= (1 << (7 - (idx & 7)));
      }
    }
  }

  Pebble.sendAppMessage(
    { 10000: size, 10001: data },
    function() { console.log('QR sent, size=' + size); },
    function(err) { console.log('Send error: ' + JSON.stringify(err)); }
  );
});
