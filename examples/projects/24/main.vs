<settings: commentMode=javascript>
// Project 24: Blog Engine
import server
import html
import css
import json
import file
import time
import crypto

var postsFile = "posts.json"

func loadPosts() {
    if (file.exists(postsFile)) { return json.parse(file.read(postsFile)) }
    return []
}

func savePosts(posts) { file.write(postsFile, json.stringify(posts, 2)) }

var posts = loadPosts()

var styles = css.build([
    css.rule("*", { margin: "0", padding: "0", boxSizing: "border-box" }),
    css.rule("body", { fontFamily: "Georgia, serif", background: "#fafafa", color: "#333", lineHeight: "1.8" }),
    css.rule("header", { background: "#2c3e50", color: "#fff", padding: "2rem", textAlign: "center" }),
    css.rule("header h1", { fontSize: "2rem" }),
    css.rule("nav", { background: "#34495e", padding: "0.5rem", textAlign: "center" }),
    css.rule("nav a", { color: "#ecf0f1", margin: "0 1rem", textDecoration: "none" }),
    css.rule("main", { maxWidth: "800px", margin: "2rem auto", padding: "0 1rem" }),
    css.rule(".post", { background: "#fff", padding: "2rem", marginBottom: "2rem", borderRadius: "8px", boxShadow: "0 2px 8px rgba(0,0,0,0.1)" }),
    css.rule(".post h2", { color: "#2c3e50", marginBottom: "0.5rem" }),
    css.rule(".post .meta", { color: "#999", fontSize: "0.85rem", marginBottom: "1rem" }),
    css.rule(".post .content", { lineHeight: "1.8" }),
    css.rule("form", { background: "#fff", padding: "2rem", borderRadius: "8px", boxShadow: "0 2px 8px rgba(0,0,0,0.1)" }),
    css.rule("input, textarea", { width: "100%", padding: "0.75rem", marginBottom: "1rem", border: "1px solid #ddd", borderRadius: "4px", fontSize: "1rem" }),
    css.rule("textarea", { minHeight: "200px" }),
    css.rule("button", { padding: "0.75rem 2rem", background: "#2c3e50", color: "#fff", border: "none", borderRadius: "4px", cursor: "pointer", fontSize: "1rem" })
])

func layout(title, content) {
    var nav = html.element("nav", {},
        html.a("/", "Home") + html.a("/new", "New Post") + html.a("/api/posts", "API")
    )
    return html.document(title + " | Blog",
        html.style(styles),
        html.element("header", {}, html.element("h1", {}, "Versscript Blog")) + nav +
        html.element("main", {}, content)
    )
}

server.get("/", func(req) {
    var content = ""
    if (length(posts) == 0) {
        content = html.element("p", {}, "No posts yet. <a href='/new'>Write your first post!</a>")
    }
    // Show newest first
    for (var i = length(posts) - 1; i >= 0; i--) {
        var p = posts[i]
        content = content + html.div({class: "post"},
            html.element("h2", {}, html.a("/post/" + p.id, p.title)) +
            html.div({class: "meta"}, p.date + " · " + p.author) +
            html.div({class: "content"}, str.slice(p.content, 0, 200) + "...")
        )
    }
    return server.html(layout("Home", content))
})

server.get("/post/:id", func(req) {
    var id = req.params.id
    foreach (p in posts) {
        if (p.id == id) {
            var content = html.div({class: "post"},
                html.element("h2", {}, p.title) +
                html.div({class: "meta"}, p.date + " · " + p.author) +
                html.div({class: "content"}, p.content)
            )
            return server.html(layout(p.title, content))
        }
    }
    return server.html(layout("Not Found", "<p>Post not found.</p>"))
})

server.get("/new", func(req) {
    var form = html.element("form", {method: "POST", action: "/api/create"},
        html.element("input", {name: "title", placeholder: "Post title", required: "true"}, "") +
        html.element("input", {name: "author", placeholder: "Author name", required: "true"}, "") +
        html.element("textarea", {name: "content", placeholder: "Write your post..."}, "") +
        html.element("button", {type: "submit"}, "Publish")
    )
    return server.html(layout("New Post", form))
})

server.post("/api/create", func(req) {
    var data = json.parse(req.body)
    var post = {
        id: crypto.uuid(),
        title: data.title,
        author: data.author,
        content: data.content,
        date: time.format(time.now(), "YYYY-MM-DD")
    }
    posts = posts.concat([post])
    savePosts(posts)
    return server.redirect("/")
})

server.get("/api/posts", func(req) {
    return server.json(posts)
})

println("Blog running on http://localhost:3005")
server.listen(3005)
