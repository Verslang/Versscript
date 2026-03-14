<settings: commentMode=javascript>
// Project 11: Markdown Parser
import string as str
import file
import html

func parseLine(line) {
    // Headers
    if (str.startsWith(line, "### ")) { return "<h3>" + str.slice(line, 4) + "</h3>" }
    if (str.startsWith(line, "## ")) { return "<h2>" + str.slice(line, 3) + "</h2>" }
    if (str.startsWith(line, "# ")) { return "<h1>" + str.slice(line, 2) + "</h1>" }

    // Horizontal rule
    if (line == "---" || line == "***") { return "<hr>" }

    // Unordered list
    if (str.startsWith(line, "- ") || str.startsWith(line, "* ")) {
        return "<li>" + str.slice(line, 2) + "</li>"
    }

    // Blockquote
    if (str.startsWith(line, "> ")) {
        return "<blockquote>" + str.slice(line, 2) + "</blockquote>"
    }

    // Empty line
    if (str.trim(line) == "") { return "" }

    // Paragraph
    return "<p>" + line + "</p>"
}

func parseInline(text) {
    var result = text

    // Bold **text**
    while (str.contains(result, "**")) {
        var start = str.indexOf(result, "**")
        var rest = str.slice(result, start + 2)
        var end = str.indexOf(rest, "**")
        if (end == -1) { break }
        var bold = str.slice(rest, 0, end)
        result = str.slice(result, 0, start) + "<strong>" + bold + "</strong>" + str.slice(rest, end + 2)
    }

    // Italic *text*
    while (str.contains(result, "*")) {
        var start = str.indexOf(result, "*")
        var rest = str.slice(result, start + 1)
        var end = str.indexOf(rest, "*")
        if (end == -1) { break }
        var italic = str.slice(rest, 0, end)
        result = str.slice(result, 0, start) + "<em>" + italic + "</em>" + str.slice(rest, end + 1)
    }

    // Code `text`
    while (str.contains(result, "`")) {
        var start = str.indexOf(result, "`")
        var rest = str.slice(result, start + 1)
        var end = str.indexOf(rest, "`")
        if (end == -1) { break }
        var code = str.slice(rest, 0, end)
        result = str.slice(result, 0, start) + "<code>" + code + "</code>" + str.slice(rest, end + 1)
    }

    return result
}

func parseMarkdown(md) {
    var lines = str.split(md, "\n")
    var output = ""
    var inList = false

    foreach (line in lines) {
        var parsed = parseLine(line)

        // Wrap consecutive LIs in UL
        if (str.startsWith(parsed, "<li>")) {
            if (!inList) { output = output + "<ul>"; inList = true }
        } else {
            if (inList) { output = output + "</ul>"; inList = false }
        }

        output = output + parseInline(parsed) + "\n"
    }
    if (inList) { output = output + "</ul>" }
    return output
}

// Main
println("=== Markdown Parser ===")
println("  1. Parse a file")
println("  2. Parse inline text")
var choice = prompt("Choose: ")

if (choice == "1") {
    var filePath = prompt("Markdown file path: ")
    var md = file.read(filePath)
    var result = parseMarkdown(md)
    var outPath = str.replace(filePath, ".md", ".html")
    var doc = html.document("Parsed Markdown", html.style("body{font-family:sans-serif;max-width:800px;margin:2rem auto;padding:1rem}code{background:#f0f0f0;padding:2px 6px;border-radius:3px}blockquote{border-left:3px solid #ccc;padding-left:1rem;color:#666}"), result)
    file.write(outPath, doc)
    println("Saved to " + outPath)
} else {
    var text = prompt("Enter markdown: ")
    println(parseMarkdown(text))
}
