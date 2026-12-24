<settings: commentMode=javascript>
// ═══════════════════════════════════════════════════════════════
// md.vs — Markdown to HTML, written in Versscript
// ═══════════════════════════════════════════════════════════════
// The same Markdown subset as the Verslang site (md.vlang):
//   # headings with anchors, paragraphs, --- rules, ```fenced code```,
//   `code`, **bold**, *italic*, - / 1. lists, > quotes, | tables |, [links](x.md)
//
//   var page = mdRender(text, false)    // page.html, page.title
//   true as second argument: links become x.html (static build)

func mdEscape(s) {
    var r = replace(s, "&", "&amp;")
    r = replace(r, "<", "&lt;")
    r = replace(r, ">", "&gt;")
    return replace(r, "\"", "&quot;")
}

func mdSlug(s) {
    var out = ""
    var lastDash = true
    var low = toLower(s)
    for (var i = 0; i < length(low); i++) {
        var c = charAt(low, i)
        if ((c >= "a" && c <= "z") || (c >= "0" && c <= "9")) {
            out = out + c
            lastDash = false
        } else if ((c == " " || c == "-" || c == "_") && !lastDash) {
            out = out + "-"
            lastDash = true
        }
    }
    return out
}

// "page.md#x" -> "/page#x" (server) or "page.html#x" (static)
func mdHref(url, staticLinks) {
    if (startsWith(url, "http") || startsWith(url, "mailto:") || startsWith(url, "#")) {
        return mdEscape(url)
    }
    var hash = indexOf(url, "#")
    var path = url
    var frag = ""
    if (hash >= 0) {
        path = substring(url, 0, hash)
        frag = substring(url, hash)
    }
    if (!endsWith(path, ".md")) { return mdEscape(url) }
    var stem = substring(path, 0, length(path) - 3)
    if (staticLinks) { return mdEscape(stem + ".html" + frag) }
    return mdEscape("/" + stem + frag)
}

// Inline markup: `code`, **bold**, *italic*, [text](url)
func mdInline(s, staticLinks) {
    var out = ""
    var i = 0
    var n = length(s)
    while (i < n) {
        var c = charAt(s, i)
        if (c == "`") {
            var end = indexOf(s, "`", i + 1)
            if (end > i) {
                out = out + "<code>" + mdEscape(substring(s, i + 1, end)) + "</code>"
                i = end + 1
                continue
            }
        }
        if (c == "*" && charAt(s, i + 1) == "*") {
            var bclose = indexOf(s, "**", i + 2)
            if (bclose > i + 2) {
                out = out + "<strong>" + mdInline(substring(s, i + 2, bclose), staticLinks) + "</strong>"
                i = bclose + 2
                continue
            }
        }
        if (c == "*" && charAt(s, i + 1) != " " && charAt(s, i + 1) != "") {
            var eclose = indexOf(s, "*", i + 1)
            if (eclose > i + 1) {
                out = out + "<em>" + mdInline(substring(s, i + 1, eclose), staticLinks) + "</em>"
                i = eclose + 1
                continue
            }
        }
        if (c == "[") {
            var rb = indexOf(s, "]", i + 1)
            if (rb > i && charAt(s, rb + 1) == "(") {
                var rp = indexOf(s, ")", rb + 2)
                if (rp > rb) {
                    var label = mdInline(substring(s, i + 1, rb), staticLinks)
                    var url = mdHref(substring(s, rb + 2, rp), staticLinks)
                    out = out + "<a href=\"" + url + "\">" + label + "</a>"
                    i = rp + 1
                    continue
                }
            }
        }
        // copy plain text up to the next special character in one step
        var j = i + 1
        while (j < n) {
            var d = charAt(s, j)
            if (d == "`" || d == "*" || d == "[") { break }
            j++
        }
        out = out + mdEscape(substring(s, i, j))
        i = j
    }
    return out
}

func mdHeadingLevel(t) {
    var h = 0
    while (h < length(t) && charAt(t, h) == "#") { h++ }
    if (h == 0 || h > 6 || charAt(t, h) != " ") { return 0 }
    return h
}

func mdIsRule(t) {
    if (length(t) < 3) { return false }
    return replace(t, "-", "") == ""
}

func mdOrderedItem(t) {
    var i = 0
    while (i < length(t) && charAt(t, i) >= "0" && charAt(t, i) <= "9") { i++ }
    if (i == 0 || charAt(t, i) != "." || charAt(t, i + 1) != " ") { return 0 }
    return i + 2
}

// Split a table row into cells; '|' inside `code` does not split.
func mdCells(t) {
    var body = t
    if (startsWith(body, "|")) { body = substring(body, 1) }
    if (endsWith(body, "|")) { body = substring(body, 0, length(body) - 1) }
    var cells = []
    var cur = ""
    var inCode = false
    for (var i = 0; i < length(body); i++) {
        var c = charAt(body, i)
        if (c == "`") { inCode = !inCode }
        if (c == "|" && !inCode) {
            push(cells, trim(cur))
            cur = ""
        } else {
            cur = cur + c
        }
    }
    push(cells, trim(cur))
    return cells
}

func mdRow(t, tag, staticLinks) {
    var out = "<tr>"
    var cells = mdCells(t)
    for (var i = 0; i < length(cells); i++) {
        out = out + "<" + tag + ">" + mdInline(cells[i], staticLinks) + "</" + tag + ">"
    }
    return out + "</tr>\n"
}

func mdRender(text, staticLinks) {
    var lines = split(replace(text, "\r", ""), "\n")
    var out = []
    var mode = ""            // "", "p", "ul", "ol", "quote", "table"
    var inCode = false
    var tableHeader = false
    var title = ""
    var closers = {"p": "</p>\n", "ul": "</li></ul>\n", "ol": "</li></ol>\n",
                   "quote": "</p></blockquote>\n", "table": "</tbody></table></div>\n"}

    for (var li = 0; li < length(lines); li++) {
        var s = lines[li]
        if (startsWith(s, "```")) {
            if (inCode) {
                push(out, "</code></pre>\n")
                inCode = false
            } else {
                if (mode != "") { push(out, closers[mode]); mode = "" }
                var lang = trim(substring(s, 3))
                if (lang != "") { push(out, "<pre><code class=\"language-" + mdEscape(lang) + "\">") }
                else { push(out, "<pre><code>") }
                inCode = true
            }
            continue
        }
        if (inCode) {
            push(out, mdEscape(s) + "\n")
            continue
        }
        var t = trim(s)
        if (t == "") {
            if (mode != "") { push(out, closers[mode]); mode = "" }
            continue
        }
        var level = mdHeadingLevel(t)
        if (level > 0) {
            if (mode != "") { push(out, closers[mode]); mode = "" }
            var h = substring(t, level + 1)
            if (level == 1 && title == "") { title = h }
            var id = mdSlug(h)
            var anchor = ""
            if (level > 1) { anchor = "<a class=\"anchor\" href=\"#" + id + "\">#</a>" }
            push(out, "<h" + level + " id=\"" + id + "\">" + mdInline(h, staticLinks) + anchor + "</h" + level + ">\n")
            continue
        }
        if (mdIsRule(t)) {
            if (mode != "") { push(out, closers[mode]); mode = "" }
            push(out, "<hr>\n")
            continue
        }
        if (startsWith(t, "|")) {
            if (mode != "table") {
                if (mode != "") { push(out, closers[mode]) }
                mode = "table"
                push(out, "<div class=\"table\"><table><thead>\n" + mdRow(t, "th", staticLinks) + "</thead><tbody>\n")
                tableHeader = true
                continue
            }
            if (tableHeader && replace(replace(replace(replace(t, "|", ""), "-", ""), ":", ""), " ", "") == "") {
                tableHeader = false
                continue
            }
            tableHeader = false
            push(out, mdRow(t, "td", staticLinks))
            continue
        }
        if (startsWith(t, ">")) {
            var q = trim(substring(t, 1))
            if (mode != "quote") {
                if (mode != "") { push(out, closers[mode]) }
                mode = "quote"
                push(out, "<blockquote><p>" + mdInline(q, staticLinks))
            } else {
                push(out, " " + mdInline(q, staticLinks))
            }
            continue
        }
        if (startsWith(t, "- ") || startsWith(t, "* ")) {
            if (mode != "ul") {
                if (mode != "") { push(out, closers[mode]) }
                mode = "ul"
                push(out, "<ul><li>")
            } else {
                push(out, "</li><li>")
            }
            push(out, mdInline(substring(t, 2), staticLinks))
            continue
        }
        var oi = mdOrderedItem(t)
        if (oi > 0) {
            if (mode != "ol") {
                if (mode != "") { push(out, closers[mode]) }
                mode = "ol"
                push(out, "<ol><li>")
            } else {
                push(out, "</li><li>")
            }
            push(out, mdInline(substring(t, oi), staticLinks))
            continue
        }
        if (mode == "ul" || mode == "ol" || mode == "p") {
            push(out, " " + mdInline(t, staticLinks))
            continue
        }
        if (mode != "") { push(out, closers[mode]) }
        mode = "p"
        push(out, "<p>" + mdInline(t, staticLinks))
    }
    if (inCode) { push(out, "</code></pre>\n") }
    if (mode != "") { push(out, closers[mode]) }
    return {"html": join(out, ""), "title": title}
}
