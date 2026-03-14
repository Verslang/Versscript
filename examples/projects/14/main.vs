<settings: commentMode=javascript>
// Project 14: URL Shortener
import server
import html
import css
import json
import crypto
import file

var dbFile = "urls.json"

func loadURLs() {
    if (file.exists(dbFile)) { return json.parse(file.read(dbFile)) }
    return {}
}

func saveURLs(urls) {
    file.write(dbFile, json.stringify(urls, 2))
}

var urls = loadURLs()

func genCode() {
    var chars = "abcdefghijklmnopqrstuvwxyz0123456789"
    var code = ""
    for (var i = 0; i < 6; i++) {
        code = code + chars[random.int(0, length(chars) - 1)]
    }
    return code
}

var styles = css.build([
    css.rule("*", { margin: "0", padding: "0", boxSizing: "border-box" }),
    css.rule("body", { fontFamily: "sans-serif", background: "#0f0f23", color: "#eee", display: "flex", justifyContent: "center", alignItems: "center", minHeight: "100vh" }),
    css.rule(".container", { background: "#1a1a3e", padding: "2rem", borderRadius: "12px", width: "500px" }),
    css.rule("h1", { marginBottom: "1rem", color: "#6c5ce7" }),
    css.rule("input", { width: "100%", padding: "0.75rem", marginBottom: "0.75rem", border: "1px solid #333", borderRadius: "6px", fontSize: "1rem", background: "#111", color: "#eee" }),
    css.rule("button", { width: "100%", padding: "0.75rem", background: "#6c5ce7", color: "#fff", border: "none", borderRadius: "6px", fontSize: "1rem", cursor: "pointer" }),
    css.rule(".result", { marginTop: "1rem", padding: "1rem", background: "#0d0d1a", borderRadius: "6px", wordBreak: "break-all" }),
    css.rule(".stats", { marginTop: "1.5rem", fontSize: "0.85rem", color: "#888" })
])

var clientScript = '
function shorten() {
    var url = document.getElementById("url").value;
    if (!url) return;
    fetch("/api/shorten", { method: "POST", headers: {"Content-Type":"application/json"}, body: JSON.stringify({url: url}) })
        .then(r => r.json())
        .then(data => {
            document.getElementById("result").innerHTML = "Short URL: <a href=\\"/" + data.code + "\\" style=\\"color:#6c5ce7\\">" + location.origin + "/" + data.code + "</a>";
        });
}
'

server.get("/", func(req) {
    var body = html.div({class: "container"},
        html.element("h1", {}, "URL Shortener") +
        html.element("input", {id: "url", placeholder: "Paste your long URL here..."}, "") +
        html.element("button", {onclick: "shorten()"}, "Shorten") +
        html.div({id: "result", class: "result"}, "") +
        html.div({class: "stats"}, "Total URLs: " + toString(length(object.keys(urls))))
    )
    return server.html(html.document("URL Shortener", html.style(styles), body + html.script(clientScript)))
})

server.post("/api/shorten", func(req) {
    var data = json.parse(req.body)
    var code = genCode()
    urls[code] = { url: data.url, clicks: 0, created: time.format(time.now(), "YYYY-MM-DD") }
    saveURLs(urls)
    return server.json({ code: code, short: "/" + code })
})

server.get("/api/stats", func(req) {
    return server.json(urls)
})

// Redirect handler — catch-all for short codes
server.get("/:code", func(req) {
    var code = req.params.code
    if (urls[code] != null) {
        urls[code].clicks = urls[code].clicks + 1
        saveURLs(urls)
        return server.redirect(urls[code].url)
    }
    return server.html("<h1>404 — Not Found</h1>")
})

println("URL Shortener running on http://localhost:3003")
server.listen(3003)
