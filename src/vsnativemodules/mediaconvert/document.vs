// ================================================================
// Convert Module — Document / Data Conversions
// CSV, JSON, Markdown, text encoding conversions
// (Pure Versscript — no FFmpeg needed)
// ================================================================

<settings: commentMode=javascript>

// ============================================================
// CSV ↔ JSON
// ============================================================

/// Convert CSV to JSON array
/// @param input string — Path to CSV file
/// @param output string|null — Output JSON path (null = return data only)
/// @param opts object|null — {delimiter: ",", hasHeader: true}
/// @returns object — {success, data, outputFile}
exports.csvToJson = func(input, output, opts) {
    if (opts == null) { opts = {} }
    var delimiter = opts.delimiter || ","
    var hasHeader = opts.hasHeader != false

    var content = file.read(input)
    var rawLines = split(content, "\n")
    var result = []
    var headers = []
    var i = 0

    foreach (rawLine in rawLines) {
        var line = string.replace(rawLine, "\r", "")
        if (length(line) > 0) {
            var fields = split(line, delimiter)

            if (hasHeader && i == 0) {
                headers = fields
            } else if (hasHeader && length(headers) > 0) {
                var row = {}
                var j = 0
                foreach (h in headers) {
                    var val = ""
                    if (j < length(fields)) { val = trim(fields[j]) }
                    row[trim(h)] = val
                    j = j + 1
                }
                result.push(row)
            } else {
                result.push(fields)
            }
        }
        i = i + 1
    }

    if (output != null) {
        file.write(output, json.stringify(result, true))
    }

    return { success: true, data: result, outputFile: output }
}

/// Convert JSON array to CSV
/// @param input string — Path to JSON file
/// @param output string|null — Output CSV path
/// @param opts object|null — {delimiter: ","}
/// @returns object — {success, outputFile}
exports.jsonToCsv = func(input, output, opts) {
    if (opts == null) { opts = {} }
    var delimiter = opts.delimiter || ","

    var content = file.read(input)
    var data = json.parse(content)

    if (typeof(data) != "array" || length(data) == 0) {
        throw "convert.document.jsonToCsv: Input must be a JSON array with at least one object."
    }

    // Collect all keys from all objects
    var allKeys = []
    foreach (row in data) {
        if (typeof(row) == "object") {
            var rowKeys = keys(row)
            foreach (k in rowKeys) {
                if (indexOf(allKeys, k) == -1) { allKeys.push(k) }
            }
        }
    }

    var csvLines = []
    csvLines.push(join(allKeys, delimiter))

    foreach (row in data) {
        var vals = []
        foreach (k in allKeys) {
            var v = row[k]
            if (v == null) { v = "" }
            var s = toString(v)
            // Quote if contains delimiter or newline
            if (indexOf(s, delimiter) != -1 || indexOf(s, "\n") != -1 || indexOf(s, "\"") != -1) {
                s = "\"" + string.replace(s, "\"", "\"\"") + "\""
            }
            vals.push(s)
        }
        csvLines.push(join(vals, delimiter))
    }

    var csv = join(csvLines, "\n")
    if (output != null) {
        file.write(output, csv)
    }

    return { success: true, outputFile: output, data: csv }
}

// ============================================================
// Markdown → HTML
// ============================================================

/// Convert Markdown to basic HTML
/// @param input string — Path to .md file
/// @param output string|null — Output .html path
/// @param opts object|null — {wrapHtml: true, title: "Document"}
/// @returns object — {success, html, outputFile}
exports.markdownToHtml = func(input, output, opts) {
    if (opts == null) { opts = {} }
    var wrapHtml = opts.wrapHtml != false
    var title = opts.title || "Document"

    var md = file.read(input)
    var html = _convertMarkdown(md)

    if (wrapHtml) {
        html = "<!DOCTYPE html>\n<html>\n<head>\n<meta charset=\"UTF-8\">\n<title>" + title + "</title>\n</head>\n<body>\n" + html + "\n</body>\n</html>"
    }

    if (output != null) {
        file.write(output, html)
    }

    return { success: true, html: html, outputFile: output }
}

/// Internal Markdown→HTML converter
var _convertMarkdown = func(md) {
    var mdLines = split(md, "\n")
    var result = []
    var inCodeBlock = false

    foreach (rawLine in mdLines) {
        var line = string.replace(rawLine, "\r", "")

        // Code blocks
        if (startsWith(line, "```")) {
            if (inCodeBlock) {
                result.push("</code></pre>")
                inCodeBlock = false
            } else {
                result.push("<pre><code>")
                inCodeBlock = true
            }
        } else if (inCodeBlock) {
            result.push(line)
        } else if (startsWith(line, "######")) {
            result.push("<h6>" + trim(substring(line, 6)) + "</h6>")
        } else if (startsWith(line, "#####")) {
            result.push("<h5>" + trim(substring(line, 5)) + "</h5>")
        } else if (startsWith(line, "####")) {
            result.push("<h4>" + trim(substring(line, 4)) + "</h4>")
        } else if (startsWith(line, "###")) {
            result.push("<h3>" + trim(substring(line, 3)) + "</h3>")
        } else if (startsWith(line, "##")) {
            result.push("<h2>" + trim(substring(line, 2)) + "</h2>")
        } else if (startsWith(line, "#")) {
            result.push("<h1>" + trim(substring(line, 1)) + "</h1>")
        } else if (line == "---" || line == "***" || line == "___") {
            result.push("<hr>")
        } else if (startsWith(line, "- ") || startsWith(line, "* ")) {
            result.push("<li>" + trim(substring(line, 2)) + "</li>")
        } else if (length(trim(line)) == 0) {
            result.push("")
        } else {
            line = _inlineFormat(line)
            result.push("<p>" + line + "</p>")
        }
    }

    return join(result, "\n")
}

/// Inline Markdown formatting (bold, italic, code, links)
var _inlineFormat = func(text) {
    text = regex.replace(text, "\\*\\*(.+?)\\*\\*", "<strong>$1</strong>")
    text = regex.replace(text, "__(.+?)__", "<strong>$1</strong>")
    text = regex.replace(text, "\\*(.+?)\\*", "<em>$1</em>")
    text = regex.replace(text, "_(.+?)_", "<em>$1</em>")
    text = regex.replace(text, "`(.+?)`", "<code>$1</code>")
    text = regex.replace(text, "\\[(.+?)\\]\\((.+?)\\)", "<a href=\"$2\">$1</a>")
    return text
}

// ============================================================
// Text Operations
// ============================================================

/// Copy text file
exports.textCopy = func(input, output) {
    var content = file.read(input)
    file.write(output, content)
    return { success: true, inputFile: input, outputFile: output }
}

/// Convert text to uppercase
exports.textToUpper = func(input, output) {
    var content = file.read(input)
    file.write(output, toUpper(content))
    return { success: true, inputFile: input, outputFile: output }
}

/// Convert text to lowercase
exports.textToLower = func(input, output) {
    var content = file.read(input)
    file.write(output, toLower(content))
    return { success: true, inputFile: input, outputFile: output }
}
