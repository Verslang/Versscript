<settings: commentMode=javascript>
// ═══════════════════════════════════════════════════════════════
// @docs/verss — the Versscript documentation site, written in Versscript
// ═══════════════════════════════════════════════════════════════
//   verss module docs:verss               serve on http://localhost:4412
//   verss module docs:verss run 8000      serve on another port
//   verss module docs:verss build out     write static HTML into ./out
//
// md.vs renders the Markdown, this file lays out the pages and serves
// them with the built-in `server` module. Pages are the .md files in
// docs/ (pages/ once installed), in the order of nav.txt.

Permissions {
    allow file
    allow net
}

import server
import file:"md.vs"

var MODULE_DIR = env.get("VERS_MODULE_DIR")
if (MODULE_DIR == null) { MODULE_DIR = "." }
var PORT = 4412

func pick(paths) {
    for (var i = 0; i < length(paths); i++) {
        if (file.exists(paths[i] + "/nav.txt")) { return paths[i] }
    }
    return paths[length(paths) - 1]
}
var PAGES = pick([MODULE_DIR + "/pages", MODULE_DIR + "/../../../docs", "docs"])

// nav.txt: Section|slug|Title per line
func loadNav() {
    var nav = []
    var lines = split(replace(file.read(PAGES + "/nav.txt"), "\r", ""), "\n")
    for (var i = 0; i < length(lines); i++) {
        var parts = split(lines[i], "|")
        if (length(parts) == 3 && !startsWith(lines[i], "#")) {
            push(nav, {"section": parts[0], "slug": parts[1], "title": parts[2]})
        }
    }
    return nav
}
var NAV = loadNav()

func navIndex(slug) {
    for (var i = 0; i < length(NAV); i++) {
        if (NAV[i].slug == slug) { return i }
    }
    return -1
}

func link(slug, staticLinks) {
    if (staticLinks) { return slug + ".html" }
    if (slug == "index") { return "/" }
    return "/" + slug
}

func layout(title, current, body, staticLinks) {
    var css = "/style.css"
    if (staticLinks) { css = "style.css" }
    var side = []
    var last = ""
    for (var i = 0; i < length(NAV); i++) {
        var e = NAV[i]
        if (e.section != last) {
            if (i > 0) { push(side, "</ul>") }
            push(side, "<h4>" + mdEscape(e.section) + "</h4><ul>")
            last = e.section
        }
        var on = ""
        if (i == current) { on = " class=\"on\"" }
        push(side, "<li><a href=\"" + link(e.slug, staticLinks) + "\"" + on + ">" + mdEscape(e.title) + "</a></li>")
    }
    push(side, "</ul>")

    var pager = ""
    if (current >= 0) {
        pager = "<nav class=\"pager\">"
        if (current > 0) {
            var p = NAV[current - 1]
            pager = pager + "<a class=\"prev\" href=\"" + link(p.slug, staticLinks) + "\"><small>Previous</small>" + mdEscape(p.title) + "</a>"
        }
        if (current + 1 < length(NAV)) {
            var nx = NAV[current + 1]
            pager = pager + "<a class=\"next\" href=\"" + link(nx.slug, staticLinks) + "\"><small>Next</small>" + mdEscape(nx.title) + "</a>"
        }
        pager = pager + "</nav>"
    }

    return join([
        "<!doctype html>\n<html lang=\"en\"><head><meta charset=\"utf-8\">",
        "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">",
        "<title>" + mdEscape(title) + " · Versscript docs</title>",
        "<link rel=\"stylesheet\" href=\"" + css + "\"></head>\n<body class=\"lang-verss\">\n",
        "<header class=\"top\"><a class=\"brand\" href=\"" + link("index", staticLinks) + "\"><span class=\"logo\">VS</span>Versscript <span class=\"ver\">2.0 docs</span></a>",
        "<input id=\"filter\" type=\"search\" placeholder=\"Filter pages  ( / )\" autocomplete=\"off\">",
        "<nav class=\"family\"><span>Family:</span><a href=\"http://localhost:4410/\">Verslang</a>",
        "<a class=\"on\" href=\"http://localhost:4412/\">Versscript</a><a href=\"http://localhost:4411/\">vtile</a></nav></header>\n",
        "<div class=\"layout\"><aside class=\"side\" id=\"side\">", join(side, ""), "</aside>\n",
        "<main class=\"content\"><article>\n", body, "</article>\n", pager,
        "<footer>Rendered by a Versscript program: <code>md.vs</code> turns Markdown into HTML and ",
        "<code>main.vs</code> serves it with the built-in <code>server</code> module.</footer>",
        "</main></div>\n<script>",
        "const f=document.getElementById('filter');",
        "f.addEventListener('input',()=>{const q=f.value.toLowerCase();",
        "document.querySelectorAll('#side li').forEach(li=>{li.style.display=li.textContent.toLowerCase().includes(q)?'':'none'});});",
        "document.addEventListener('keydown',e=>{if(e.key==='/'&&document.activeElement!==f){e.preventDefault();f.focus();}});",
        "</script></body></html>\n"
    ], "")
}

// null when the page does not exist
func renderPage(slug, staticLinks) {
    var idx = navIndex(slug)
    if (idx < 0) { return null }
    var path = PAGES + "/" + slug + ".md"
    if (!file.exists(path)) { return null }
    var page = mdRender(file.read(path), staticLinks)
    var title = page.title
    if (title == "") { title = NAV[idx].title }
    return layout(title, idx, page.html, staticLinks)
}

func notFound(path) {
    return layout("Not found", -1, "<h1>Page not found</h1><p>There is no page at <code>" + mdEscape(path) +
                  "</code>. Pick one from the list on the left.</p>", false)
}

func validSlug(s) {
    if (length(s) == 0 || length(s) > 64) { return false }
    for (var i = 0; i < length(s); i++) {
        var c = charAt(s, i)
        var ok = (c >= "a" && c <= "z") || (c >= "A" && c <= "Z") || (c >= "0" && c <= "9") || c == "-" || c == "_"
        if (!ok) { return false }
    }
    return true
}

func handle(req, res) {
    var path = req.path
    if (path == "/style.css") {
        return {"status": 200, "type": "text/css; charset=utf-8", "body": file.read(MODULE_DIR + "/style.css")}
    }
    if (path == "/favicon.ico") { return {"status": 204, "body": ""} }
    var slug = substring(path, 1)
    if (path == "/") { slug = "index" }
    if (endsWith(slug, ".html")) { slug = substring(slug, 0, length(slug) - 5) }
    var html = null
    if (validSlug(slug)) { html = renderPage(slug, false) }
    println(path + "  " + toString(html != null))
    if (html == null) { return {"status": 404, "body": notFound(path)} }
    return {"status": 200, "body": html}
}

func buildStatic(out) {
    file.mkdir(out)
    for (var i = 0; i < length(NAV); i++) {
        var html = renderPage(NAV[i].slug, true)
        if (html == null) {
            println("warning: missing page " + NAV[i].slug)
        } else {
            file.write(out + "/" + NAV[i].slug + ".html", html)
            println("  wrote " + out + "/" + NAV[i].slug + ".html")
        }
    }
    file.write(out + "/style.css", file.read(MODULE_DIR + "/style.css"))
    println("built " + toString(length(NAV)) + " pages into " + out)
}

var cmd = ""
if (length(ARGV) > 0) { cmd = ARGV[0] }
if (cmd == "build") {
    var out = "docs-html"
    if (length(ARGV) > 1) { out = ARGV[1] }
    buildStatic(out)
} else if (cmd == "help" || cmd == "--help") {
    println("usage: verss module docs:verss [run [port] | build [dir]]")
} else {
    if (cmd == "run" && length(ARGV) > 1) { PORT = toInt(ARGV[1]) }
    var srv = server.create(PORT, "127.0.0.1")
    server.route(srv, "GET", "*", handle)
    println("Versscript docs: http://localhost:" + toString(PORT) + "/   (Ctrl+C to stop)")
    server.start(srv)
}
