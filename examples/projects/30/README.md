# Project 30 — Web Scraper

**Difficulty:** Advanced  
**Skills:** HTML parsing, string manipulation, data extraction, JSON export

## What You'll Build
An HTML parser that extracts tags, links, and text from HTML files, with JSON export.

## Features
- Extract elements by tag name (h1, p, li, etc.)
- Extract all href links
- Strip HTML to plain text
- Demo mode with sample HTML
- Export results to JSON

## How It Works

### Tag Extraction
Searches for opening and closing tags, captures content between them:
```vs
func extractTags(htmlStr, tag) {
    var searchOpen = "<" + tag
    var searchClose = "</" + tag + ">"
    // Find matching pairs and extract content
}
```

### HTML Stripping
```vs
func stripTags(htmlStr) {
    var inTag = false
    foreach (ch in htmlStr) {
        if (ch == "<") { inTag = true }
        else if (ch == ">") { inTag = false }
        else if (!inTag) { result = result + ch }
    }
}
```

## Running
```bash
verss run main.vs
```

## Challenge
- Add CSS selector support (e.g., `.class`, `#id`)
- Add attribute extraction
- Build a web crawler that follows links
