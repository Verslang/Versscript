<settings: commentMode=javascript>
// Project 07: Static Site Generator
import file
import html
import css
import json
import path

var outputDir = "site"
file.mkdir(outputDir)

var styles = css.build([
    css.rule("body", { fontFamily: "Georgia, serif", maxWidth: "800px", margin: "0 auto", padding: "2rem", backgroundColor: "#fefefe", color: "#333", lineHeight: "1.8" }),
    css.rule("h1", { color: "#2c3e50", borderBottom: "2px solid #3498db", paddingBottom: "0.5rem" }),
    css.rule("h2", { color: "#2980b9" }),
    css.rule("nav a", { marginRight: "1rem", color: "#3498db", textDecoration: "none" }),
    css.rule("footer", { marginTop: "3rem", paddingTop: "1rem", borderTop: "1px solid #ddd", color: "#999", fontSize: "0.85rem" })
])

// Content pages — add your own!
var pages = [
    { slug: "index", title: "Home", body: "<p>Welcome to my site, built with Versscript's static site generator!</p><p>Edit the pages array in main.vs to add your own content.</p>" },
    { slug: "about", title: "About", body: "<p>This site was generated entirely by Versscript. No frameworks, no dependencies.</p>" },
    { slug: "blog", title: "Blog", body: "<h2>First Post</h2><p>This is my first blog post. Versscript makes it easy to generate static sites.</p><h2>Getting Started</h2><p>Just edit the pages array and re-run the generator!</p>" }
]

func buildPage(pg) {
    var nav = html.element("nav", {},
        html.a("index.html", "Home") + html.a("about.html", "About") + html.a("blog.html", "Blog")
    )
    var footer = html.element("footer", {}, "Generated with Versscript")
    return html.document(pg.title, html.style(styles), nav + html.element("h1", {}, pg.title) + pg.body + footer)
}

println("=== Static Site Generator ===")
foreach (pg in pages) {
    var outPath = outputDir + "/" + pg.slug + ".html"
    file.write(outPath, buildPage(pg))
    println("  [OK] " + outPath)
}
println("Done! Open site/index.html in your browser.")
