<settings: commentMode=javascript>

// Project 05: Web Server
// Build a complete web server with routing and HTML

import server
import html
import css

var app = server.create(3000)

// CSS styles
var styles = css.build([
    css.rule("body", {
        fontFamily: "Arial, sans-serif",
        backgroundColor: "#1a1a2e",
        color: "#eee",
        margin: "0",
        padding: "2rem"
    }),
    css.rule("h1", {
        color: "#00d2ff",
        borderBottom: "2px solid #333",
        paddingBottom: "0.5rem"
    }),
    css.rule("nav a", {
        color: "#6c5ce7",
        marginRight: "1rem",
        textDecoration: "none"
    }),
    css.rule(".card", {
        backgroundColor: "#16213e",
        padding: "1.5rem",
        borderRadius: "8px",
        marginTop: "1rem",
        border: "1px solid #333"
    })
])

func page(title, content) {
    var nav = html.element("nav", {},
        html.a("/", "Home") +
        html.a("/about", "About") +
        html.a("/contact", "Contact")
    )
    return html.document(title,
        html.style(styles),
        nav + html.element("h1", {}, title) + content
    )
}

// Routes
server.route(app, "GET", "/", func(req) {
    var body = html.element("div", {class: "card"},
        html.element("p", {}, "Welcome to my Versscript web server!") +
        html.element("p", {}, "This server was built with just a few lines of code.")
    )
    return {status: 200, body: page("Home", body)}
})

server.route(app, "GET", "/about", func(req) {
    var body = html.element("div", {class: "card"},
        html.element("p", {}, "Built entirely with Versscript.") +
        html.element("p", {}, "Uses the built-in server, html, and css modules.")
    )
    return {status: 200, body: page("About", body)}
})

server.route(app, "GET", "/contact", func(req) {
    var body = html.element("div", {class: "card"},
        html.element("p", {}, "Email: hello@example.com") +
        html.element("p", {}, "GitHub: github.com/Verslang/Versscript")
    )
    return {status: 200, body: page("Contact", body)}
})

println("Server running at http://localhost:3000")
server.listen(app)
