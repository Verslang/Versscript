<settings: commentMode=javascript>
// Project 08: Chat Server
import server
import html
import css
import json
import time

var messages = []
var maxHistory = 100

var styles = css.build([
    css.rule("*", { margin: "0", padding: "0", boxSizing: "border-box" }),
    css.rule("body", { fontFamily: "sans-serif", background: "#1a1a2e", color: "#eee", height: "100vh", display: "flex", flexDirection: "column" }),
    css.rule("#chat", { flex: "1", overflowY: "auto", padding: "1rem" }),
    css.rule(".msg", { marginBottom: "0.5rem", padding: "0.5rem 1rem", background: "#16213e", borderRadius: "8px" }),
    css.rule(".msg .name", { fontWeight: "bold", color: "#e94560" }),
    css.rule(".msg .time", { fontSize: "0.75rem", color: "#888", marginLeft: "0.5rem" }),
    css.rule("#form", { display: "flex", padding: "0.5rem", background: "#0f3460" }),
    css.rule("#form input", { flex: "1", padding: "0.75rem", border: "none", borderRadius: "4px", fontSize: "1rem" }),
    css.rule("#form button", { padding: "0.75rem 1.5rem", marginLeft: "0.5rem", background: "#e94560", color: "#fff", border: "none", borderRadius: "4px", cursor: "pointer" })
])

var clientScript = '
var name = prompt("Enter your name:") || "Anon";
var chat = document.getElementById("chat");
function send() {
    var inp = document.getElementById("inp");
    if (!inp.value.trim()) return;
    fetch("/send", { method: "POST", headers: {"Content-Type":"application/json"}, body: JSON.stringify({name: name, text: inp.value}) });
    inp.value = "";
}
function poll() {
    fetch("/messages").then(r => r.json()).then(msgs => {
        chat.innerHTML = msgs.map(m => "<div class=msg><span class=name>" + m.name + "</span><span class=time>" + m.time + "</span><br>" + m.text + "</div>").join("");
        chat.scrollTop = chat.scrollHeight;
    });
}
setInterval(poll, 1000);
poll();
document.getElementById("inp").addEventListener("keydown", function(e) { if(e.key==="Enter") send(); });
'

server.get("/", func(req) {
    var body = html.div({id: "chat"}, "") + html.element("div", {id: "form"},
        html.element("input", {id: "inp", placeholder: "Type a message...", autocomplete: "off"}, "") +
        html.element("button", {onclick: "send()"}, "Send")
    )
    return server.html(html.document("Chat", html.style(styles), body + html.script(clientScript)))
})

server.get("/messages", func(req) {
    return server.json(messages)
})

server.post("/send", func(req) {
    var data = json.parse(req.body)
    var msg = { name: data.name, text: data.text, time: time.format(time.now(), "HH:mm:ss") }
    messages = messages.concat([msg])
    if (length(messages) > maxHistory) {
        messages = messages.slice(length(messages) - maxHistory)
    }
    return server.json({ ok: true })
})

println("Chat server running on http://localhost:3002")
server.listen(3002)
