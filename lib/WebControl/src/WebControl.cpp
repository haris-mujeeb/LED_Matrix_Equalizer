#include "WebControl.h"

#include <WebServer.h>

namespace {

// Builds its buttons from /api/status, so new effects show up automatically.
const char kPage[] PROGMEM = R"HTML(<!doctype html>
<html><head><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1">
<title>LED Matrix</title><style>
body{font-family:system-ui,sans-serif;background:#111;color:#eee;margin:0 auto;padding:16px;max-width:480px}
h1{font-size:1.3em;margin:0 0 8px}h2{font-size:.95em;color:#aaa;margin:18px 0 6px;font-weight:500}
.row{display:flex;flex-wrap:wrap;gap:8px}
button{flex:1 1 auto;padding:12px 10px;border:0;border-radius:8px;background:#2a2a2a;color:#eee;font-size:1em}
button.on{background:#2f7cf6}input[type=range]{width:100%}
#msg{color:#888;font-size:.85em;margin-top:16px;min-height:1.2em;white-space:pre-wrap}
</style></head><body>
<h1>LED Matrix</h1>
<h2>Mode</h2><div class=row id=modes></div>
<h2>Effect</h2><div class=row id=effects></div>
<div class=row style="margin-top:8px"><button onclick="cmd('prev')">&#9664; Prev</button><button onclick="cmd('next')">Next &#9654;</button></div>
<h2>Brightness <span id=bv></span></h2><input type=range id=b min=0 max=255>
<h2>Speed <span id=sv></span></h2><input type=range id=s min=1 max=10>
<div id=msg></div>
<script>
const $=i=>document.getElementById(i);
async function cmd(c){try{const r=await fetch('/api/cmd?c='+encodeURIComponent(c));$('msg').textContent=await r.text();}catch(e){$('msg').textContent='offline';}load();}
function btns(el,items,cur,fn){el.replaceChildren();for(const n of items){const b=document.createElement('button');b.textContent=n;if(n==cur)b.className='on';b.onclick=()=>fn(n);el.appendChild(b);}}
async function load(){let st;try{st=await(await fetch('/api/status')).json();}catch(e){$('msg').textContent='offline';return;}
btns($('modes'),Object.keys(st.modes),st.mode,n=>cmd('mode '+n));
btns($('effects'),st.modes[st.mode]||[],st.effect,n=>cmd('effect '+n));
if(document.activeElement!=$('b'))$('b').value=st.brightness;$('bv').textContent=st.brightness;
if(document.activeElement!=$('s'))$('s').value=st.speed;$('sv').textContent=st.speed;}
$('b').oninput=e=>$('bv').textContent=e.target.value;$('b').onchange=e=>cmd('brightness '+e.target.value);
$('s').oninput=e=>$('sv').textContent=e.target.value;$('s').onchange=e=>cmd('speed '+e.target.value);
load();setInterval(load,3000);
</script></body></html>)HTML";

}  // namespace

WebControl::~WebControl() { delete server_; }

void WebControl::begin(uint16_t port, CommandFn onCommand, StatusFn onStatus) {
  port_ = port;
  onCommand_ = onCommand;
  onStatus_ = onStatus;
  configured_ = true;
}

void WebControl::start() {
  server_ = new WebServer(port_);
  server_->on("/", HTTP_GET, [this]() { server_->send_P(200, "text/html", kPage); });
  server_->on("/api/status", HTTP_GET, [this]() {
    server_->sendHeader("Cache-Control", "no-store");
    server_->send(200, "application/json", onStatus_());
  });
  server_->on("/api/cmd", [this]() {
    if (!server_->hasArg("c")) {
      server_->send(400, "text/plain", "ERR missing ?c=<command>");
      return;
    }
    const String reply = onCommand_(server_->arg("c"));
    server_->send(reply.startsWith("ERR") ? 400 : 200, "text/plain", reply);
  });
  server_->onNotFound([this]() { server_->send(404, "text/plain", "not found"); });
  server_->begin();
  Serial.printf("[web] control page on port %u\n", port_);
}

void WebControl::handle(bool networkUp) {
  if (!configured_) return;
  if (!server_) {
    if (networkUp) start();
    return;
  }
  server_->handleClient();
}
