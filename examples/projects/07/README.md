# Project 07 — Static Site Generator

**Difficulty:** Beginner  
**Skills:** File I/O, HTML generation, CSS generation, loops

## What You'll Build
A static site generator that takes page definitions and outputs complete HTML files with navigation, styling, and a footer.

## How It Works

### Step 1: Set Up Output Folder
```vs
var outputDir = "site"
file.mkdir(outputDir)
```
Creates a `site/` directory where generated HTML files will go.

### Step 2: Define Styles with CSS Module
```vs
var styles = css.build([
    css.rule("body", { fontFamily: "Georgia, serif", maxWidth: "800px", ... }),
    ...
])
```
The `css` module lets you build stylesheets programmatically.

### Step 3: Define Your Pages
```vs
var pages = [
    { slug: "index", title: "Home", body: "<p>Welcome...</p>" },
    ...
]
```
Each page is an object with a URL slug, title, and HTML body content.

### Step 4: Build Each Page
```vs
func buildPage(pg) {
    var nav = html.element("nav", {}, ...)
    return html.document(pg.title, html.style(styles), nav + ... + footer)
}
```
The `html` module constructs a complete HTML document with head, style, and body.

### Step 5: Write Files
```vs
foreach (pg in pages) {
    file.write(outputDir + "/" + pg.slug + ".html", buildPage(pg))
}
```
Loops through all pages and writes each to a file.

## Running
```bash
verss run main.vs
```
Then open `site/index.html` in a browser.

## Challenge
- Add a template system with header/footer partials
- Parse Markdown content instead of raw HTML
- Add a blog index page that lists all posts
