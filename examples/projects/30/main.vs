<settings: commentMode=javascript>
// Project 30: Web Scraper
import server
import html
import json
import string as str
import file
import time

// This project demonstrates HTML parsing concepts by scraping locally served pages
// For real web scraping, you'd use HTTP client modules

// Simple HTML tag extractor
func extractTags(htmlStr, tag) {
    var results = []
    var searchOpen = "<" + tag
    var searchClose = "</" + tag + ">"
    var pos = 0

    while (pos < length(htmlStr)) {
        var start = str.indexOf(str.slice(htmlStr, pos), searchOpen)
        if (start == -1) { break }
        start = start + pos

        // Find closing >
        var tagEnd = str.indexOf(str.slice(htmlStr, start), ">")
        if (tagEnd == -1) { break }
        tagEnd = tagEnd + start

        // Find closing tag
        var end = str.indexOf(str.slice(htmlStr, tagEnd), searchClose)
        if (end == -1) { break }
        end = end + tagEnd

        var content = str.slice(htmlStr, tagEnd + 1, end)
        results = results.concat([str.trim(content)])
        pos = end + length(searchClose)
    }
    return results
}

func extractLinks(htmlStr) {
    var links = []
    var pos = 0
    while (pos < length(htmlStr)) {
        var hrefStart = str.indexOf(str.slice(htmlStr, pos), 'href="')
        if (hrefStart == -1) { break }
        hrefStart = hrefStart + pos + 6
        var hrefEnd = str.indexOf(str.slice(htmlStr, hrefStart), '"')
        if (hrefEnd == -1) { break }
        hrefEnd = hrefEnd + hrefStart
        links = links.concat([str.slice(htmlStr, hrefStart, hrefEnd)])
        pos = hrefEnd + 1
    }
    return links
}

func stripTags(htmlStr) {
    var result = ""
    var inTag = false
    foreach (ch in htmlStr) {
        if (ch == "<") { inTag = true }
        else if (ch == ">") { inTag = false }
        else if (!inTag) { result = result + ch }
    }
    return str.trim(result)
}

// Demo: scrape a local HTML file
println("=== Web Scraper ===")
println("")
println("Modes:")
println("  1. Parse HTML file")
println("  2. Extract specific tags")
println("  3. Extract all links")
println("  4. Strip HTML to text")
println("  5. Demo with sample HTML")
println("")

var choice = prompt("Choose [1-5]: ")

if (choice == "5") {
    var sampleHTML = '<html><head><title>Sample Page</title></head><body><h1>Welcome</h1><p>This is a <a href="/about">test page</a> with <a href="https://example.com">links</a>.</p><h2>Features</h2><ul><li>Fast</li><li>Simple</li><li>Powerful</li></ul><p>Another paragraph here.</p></body></html>'

    println("\n--- Headings ---")
    var h1s = extractTags(sampleHTML, "h1")
    foreach (h in h1s) { println("  H1: " + h) }
    var h2s = extractTags(sampleHTML, "h2")
    foreach (h in h2s) { println("  H2: " + h) }

    println("\n--- Paragraphs ---")
    var ps = extractTags(sampleHTML, "p")
    foreach (p in ps) { println("  " + stripTags(p)) }

    println("\n--- Links ---")
    var links = extractLinks(sampleHTML)
    foreach (link in links) { println("  " + link) }

    println("\n--- List Items ---")
    var lis = extractTags(sampleHTML, "li")
    foreach (li in lis) { println("  • " + li) }

    println("\n--- Plain Text ---")
    println(stripTags(sampleHTML))

    // Export
    file.write("scraped.json", json.stringify({
        title: extractTags(sampleHTML, "title"),
        headings: h1s.concat(h2s),
        paragraphs: ps,
        links: links
    }, 2))
    println("\nResults saved to scraped.json")
}
else if (choice == "1") {
    var filePath = prompt("HTML file path: ")
    var content = file.read(filePath)
    println("Tags found:")
    var tags = ["h1", "h2", "h3", "p", "a", "li", "title"]
    foreach (tag in tags) {
        var found = extractTags(content, tag)
        if (length(found) > 0) {
            println("  <" + tag + ">: " + toString(length(found)) + " found")
        }
    }
}
else if (choice == "2") {
    var filePath = prompt("HTML file path: ")
    var tag = prompt("Tag name (e.g., h1, p, li): ")
    var content = file.read(filePath)
    var results = extractTags(content, tag)
    println("Found " + toString(length(results)) + " <" + tag + "> elements:")
    foreach (r in results) { println("  " + stripTags(r)) }
}
else if (choice == "3") {
    var filePath = prompt("HTML file path: ")
    var content = file.read(filePath)
    var links = extractLinks(content)
    println("Found " + toString(length(links)) + " links:")
    foreach (link in links) { println("  " + link) }
}
else if (choice == "4") {
    var filePath = prompt("HTML file path: ")
    var content = file.read(filePath)
    println(stripTags(content))
}
