§ Versscript Documentation Website
§ A professional documentation site built entirely with Versscript
§ Run: verss run server.vs

<settings: commentMode=javascript>

import server
import html
import css

// ============================================================
// CSS Styles
// ============================================================

var primaryColor = "#6C5CE7"
var primaryDark = "#5A4BD1"
var bgColor = "#0F0F23"
var bgCard = "#1A1A2E"
var bgCode = "#16213E"
var textColor = "#E8E8F0"
var textMuted = "#9090B0"
var borderColor = "#2A2A4A"
var accentGreen = "#00D2FF"
var accentYellow = "#FDCB6E"

var stylesheet = css.build([
    // Reset & Base
    css.rule("*", {
        margin: "0",
        padding: "0",
        boxSizing: "border-box"
    }),
    css.rule("html", {
        scrollBehavior: "smooth"
    }),
    css.rule("body", {
        fontFamily: "'Inter', 'Segoe UI', system-ui, -apple-system, sans-serif",
        backgroundColor: bgColor,
        color: textColor,
        lineHeight: "1.7",
        fontSize: "16px"
    }),
    css.rule("a", {
        color: accentGreen,
        textDecoration: "none",
        transition: "color 0.2s ease"
    }),
    css.rule("a:hover", {
        color: accentYellow
    }),

    // Navigation
    css.rule(".navbar", {
        position: "fixed",
        top: "0",
        left: "0",
        right: "0",
        height: "64px",
        backgroundColor: "rgba(15, 15, 35, 0.95)",
        backdropFilter: "blur(20px)",
        borderBottom: "1px solid " + borderColor,
        display: "flex",
        alignItems: "center",
        padding: "0 2rem",
        zIndex: "1000"
    }),
    css.rule(".navbar-brand", {
        fontSize: "1.5rem",
        fontWeight: "800",
        color: "#fff",
        letterSpacing: "-0.02em"
    }),
    css.rule(".navbar-brand span", {
        color: primaryColor
    }),
    css.rule(".navbar-links", {
        display: "flex",
        gap: "2rem",
        marginLeft: "auto",
        listStyle: "none"
    }),
    css.rule(".navbar-links a", {
        color: textMuted,
        fontSize: "0.9rem",
        fontWeight: "500",
        transition: "color 0.2s"
    }),
    css.rule(".navbar-links a:hover", {
        color: "#fff"
    }),

    // Hero
    css.rule(".hero", {
        paddingTop: "140px",
        paddingBottom: "100px",
        textAlign: "center",
        background: "linear-gradient(180deg, " + bgColor + " 0%, " + bgCard + " 100%)"
    }),
    css.rule(".hero h1", {
        fontSize: "4rem",
        fontWeight: "900",
        letterSpacing: "-0.03em",
        marginBottom: "1.5rem",
        lineHeight: "1.1"
    }),
    css.rule(".hero h1 .highlight", {
        background: "linear-gradient(135deg, " + primaryColor + ", " + accentGreen + ")",
        backgroundClip: "text",
        WebkitBackgroundClip: "text",
        WebkitTextFillColor: "transparent"
    }),
    css.rule(".hero p", {
        fontSize: "1.25rem",
        color: textMuted,
        maxWidth: "600px",
        margin: "0 auto 2.5rem"
    }),
    css.rule(".hero-buttons", {
        display: "flex",
        gap: "1rem",
        justifyContent: "center",
        flexWrap: "wrap"
    }),
    css.rule(".btn", {
        display: "inline-flex",
        alignItems: "center",
        padding: "0.75rem 2rem",
        borderRadius: "8px",
        fontSize: "1rem",
        fontWeight: "600",
        cursor: "pointer",
        transition: "all 0.2s ease",
        border: "none",
        textDecoration: "none"
    }),
    css.rule(".btn-primary", {
        backgroundColor: primaryColor,
        color: "#fff"
    }),
    css.rule(".btn-primary:hover", {
        backgroundColor: primaryDark,
        color: "#fff",
        transform: "translateY(-2px)"
    }),
    css.rule(".btn-outline", {
        backgroundColor: "transparent",
        color: textColor,
        border: "2px solid " + borderColor
    }),
    css.rule(".btn-outline:hover", {
        borderColor: primaryColor,
        color: "#fff",
        transform: "translateY(-2px)"
    }),

    // Main container
    css.rule(".container", {
        maxWidth: "1200px",
        margin: "0 auto",
        padding: "0 2rem"
    }),

    // Section
    css.rule(".section", {
        padding: "5rem 0"
    }),
    css.rule(".section-title", {
        fontSize: "2.5rem",
        fontWeight: "800",
        textAlign: "center",
        marginBottom: "1rem",
        letterSpacing: "-0.02em"
    }),
    css.rule(".section-subtitle", {
        textAlign: "center",
        color: textMuted,
        fontSize: "1.1rem",
        marginBottom: "3.5rem",
        maxWidth: "600px",
        margin: "0 auto 3.5rem"
    }),

    // Feature grid
    css.rule(".features-grid", {
        display: "grid",
        gridTemplateColumns: "repeat(auto-fit, minmax(300px, 1fr))",
        gap: "1.5rem"
    }),
    css.rule(".feature-card", {
        backgroundColor: bgCard,
        borderRadius: "12px",
        padding: "2rem",
        border: "1px solid " + borderColor,
        transition: "border-color 0.3s, transform 0.3s"
    }),
    css.rule(".feature-card:hover", {
        borderColor: primaryColor,
        transform: "translateY(-4px)"
    }),
    css.rule(".feature-icon", {
        fontSize: "2rem",
        marginBottom: "1rem"
    }),
    css.rule(".feature-card h3", {
        fontSize: "1.25rem",
        fontWeight: "700",
        marginBottom: "0.5rem"
    }),
    css.rule(".feature-card p", {
        color: textMuted,
        fontSize: "0.95rem",
        lineHeight: "1.6"
    }),

    // Code block
    css.rule(".code-block", {
        backgroundColor: bgCode,
        borderRadius: "12px",
        padding: "1.5rem 2rem",
        fontFamily: "'JetBrains Mono', 'Fira Code', 'Cascadia Code', monospace",
        fontSize: "0.9rem",
        lineHeight: "1.8",
        overflowX: "auto",
        border: "1px solid " + borderColor,
        position: "relative"
    }),
    css.rule(".code-block .keyword", {
        color: "#C792EA"
    }),
    css.rule(".code-block .string", {
        color: "#C3E88D"
    }),
    css.rule(".code-block .function", {
        color: "#82AAFF"
    }),
    css.rule(".code-block .comment", {
        color: "#546E7A"
    }),
    css.rule(".code-block .number", {
        color: "#F78C6C"
    }),
    css.rule(".code-label", {
        position: "absolute",
        top: "0.75rem",
        right: "4.5rem",
        fontSize: "0.75rem",
        color: textMuted,
        fontFamily: "'Inter', sans-serif",
        textTransform: "uppercase",
        letterSpacing: "0.05em"
    }),
    css.rule(".copy-btn", {
        position: "absolute",
        top: "0.5rem",
        right: "0.5rem",
        background: "rgba(255,255,255,0.08)",
        border: "1px solid rgba(255,255,255,0.15)",
        borderRadius: "6px",
        color: textMuted,
        cursor: "pointer",
        padding: "0.35rem 0.6rem",
        fontSize: "0.75rem",
        fontFamily: "'Inter', sans-serif",
        transition: "all 0.2s ease",
        opacity: "0",
        zIndex: "2"
    }),
    css.rule(".code-block:hover .copy-btn", {
        opacity: "1"
    }),
    css.rule(".copy-btn:hover", {
        background: "rgba(255,255,255,0.15)",
        color: "#fff"
    }),
    css.rule(".copy-btn.copied", {
        color: accentGreen,
        borderColor: accentGreen
    }),

    // Code showcase section
    css.rule(".code-showcase", {
        display: "grid",
        gridTemplateColumns: "1fr 1fr",
        gap: "2rem",
        alignItems: "start"
    }),
    css.rule(".code-showcase-text h3", {
        fontSize: "1.75rem",
        fontWeight: "700",
        marginBottom: "1rem"
    }),
    css.rule(".code-showcase-text p", {
        color: textMuted,
        lineHeight: "1.7",
        marginBottom: "1.5rem"
    }),
    css.rule(".code-showcase-text ul", {
        listStyle: "none",
        padding: "0"
    }),
    css.rule(".code-showcase-text li", {
        padding: "0.4rem 0",
        color: textMuted,
        fontSize: "0.95rem"
    }),
    css.rule(".code-showcase-text li::before", {
        content: "'\\2713'",
        color: accentGreen,
        fontWeight: "bold",
        marginRight: "0.75rem"
    }),

    // Modules grid
    css.rule(".modules-grid", {
        display: "grid",
        gridTemplateColumns: "repeat(auto-fill, minmax(180px, 1fr))",
        gap: "1rem"
    }),
    css.rule(".module-card", {
        backgroundColor: bgCard,
        borderRadius: "10px",
        padding: "1.25rem",
        border: "1px solid " + borderColor,
        textAlign: "center",
        transition: "all 0.2s ease"
    }),
    css.rule(".module-card:hover", {
        borderColor: accentGreen,
        transform: "translateY(-2px)"
    }),
    css.rule(".module-card .module-name", {
        fontWeight: "700",
        fontSize: "1rem",
        marginBottom: "0.25rem",
        fontFamily: "'JetBrains Mono', monospace"
    }),
    css.rule(".module-card .module-desc", {
        fontSize: "0.8rem",
        color: textMuted
    }),

    // Install section
    css.rule(".install-section", {
        backgroundColor: bgCard,
        borderRadius: "16px",
        padding: "3rem",
        textAlign: "center",
        border: "1px solid " + borderColor
    }),
    css.rule(".install-section h2", {
        fontSize: "2rem",
        fontWeight: "800",
        marginBottom: "1rem"
    }),
    css.rule(".install-section p", {
        color: textMuted,
        marginBottom: "2rem"
    }),
    css.rule(".install-cmd", {
        display: "inline-block",
        backgroundColor: bgCode,
        padding: "1rem 2rem",
        borderRadius: "8px",
        fontFamily: "'JetBrains Mono', monospace",
        fontSize: "1rem",
        color: accentGreen,
        border: "1px solid " + borderColor
    }),

    // Footer
    css.rule(".footer", {
        padding: "3rem 0",
        borderTop: "1px solid " + borderColor,
        textAlign: "center",
        color: textMuted,
        fontSize: "0.9rem"
    }),
    css.rule(".footer a", {
        color: textMuted
    }),
    css.rule(".footer a:hover", {
        color: "#fff"
    }),

    // Responsive
    css.media("(max-width: 768px)", css.build([
        css.rule(".hero h1", { fontSize: "2.5rem" }),
        css.rule(".code-showcase", { gridTemplateColumns: "1fr" }),
        css.rule(".navbar-links", { display: "none" }),
        css.rule(".section", { padding: "3rem 0" })
    ]))
])

// ============================================================
// Copy-to-clipboard script (injected into all pages)
// ============================================================
var copyScript = "<script>document.addEventListener('DOMContentLoaded',function(){document.querySelectorAll('.code-block').forEach(function(block){var btn=document.createElement('button');btn.className='copy-btn';btn.textContent='Copy';btn.addEventListener('click',function(){var pre=block.querySelector('pre');var text=pre?pre.textContent:block.textContent;navigator.clipboard.writeText(text).then(function(){btn.textContent='Copied!';btn.classList.add('copied');setTimeout(function(){btn.textContent='Copy';btn.classList.remove('copied')},2000)})});block.appendChild(btn)})});</script>"

// ============================================================
// HTML Page Builder
// ============================================================

func buildModuleCard(name, desc) {
    return html.element("div", {class: "module-card"},
        html.element("div", {class: "module-name"}, name) +
        html.element("div", {class: "module-desc"}, desc)
    )
}

func buildFeatureCard(icon, title, description) {
    return html.element("div", {class: "feature-card"},
        html.element("div", {class: "feature-icon"}, icon) +
        html.element("h3", {}, title) +
        html.element("p", {}, description)
    )
}

func highlightCode(code) {
    § Simple syntax highlighter for Versscript code
    var result = html.escape(code)
    § This returns the escaped code as-is for the pre block
    return result
}

func buildPage() {
    var nav = html.element("nav", {class: "navbar"},
        html.element("a", {href: "/", class: "navbar-brand"},
            "Vers" + html.element("span", {}, "script")
        ) +
        html.element("ul", {class: "navbar-links"},
            html.element("li", {}, html.a("#features", "Features")) +
            html.element("li", {}, html.a("#modules", "Modules")) +
            html.element("li", {}, html.a("#examples", "Examples")) +
            html.element("li", {}, html.a("#install", "Get Started")) +
            html.element("li", {}, html.a("/docs", "Docs"))
        )
    )

    var hero = html.element("section", {class: "hero"},
        html.element("div", {class: "container"},
            html.element("h1", {},
                "Build anything with" + html.element("br", {}, "") +
                html.element("span", {class: "highlight"}, "Versscript")
            ) +
            html.element("p", {},
                "A modern, expressive programming language with 500+ built-in functions, " +
                "HTTP servers, native C++ interop, and everything you need in one binary."
            ) +
            html.element("div", {class: "hero-buttons"},
                html.a("#install", "Get Started", {class: "btn btn-primary"}) +
                html.a("#examples", "See Examples", {class: "btn btn-outline"})
            )
        )
    )

    var features = html.element("section", {class: "section", id: "features"},
        html.element("div", {class: "container"},
            html.element("h2", {class: "section-title"}, "Why Versscript?") +
            html.element("p", {class: "section-subtitle"},
                "Everything you need, nothing you don't. One language, one binary, infinite possibilities."
            ) +
            html.element("div", {class: "features-grid"},
                buildFeatureCard("&#9889;", "Lightning Fast",
                    "Built in C++20 with a hand-crafted lexer and parser. Compiles to self-contained executables that run anywhere.") +
                buildFeatureCard("&#128230;", "500+ Built-in Functions",
                    "Math, crypto, JSON, regex, HTTP, file I/O, database, and more — all included without any dependencies.") +
                buildFeatureCard("&#127760;", "Full-Stack Web",
                    "Build complete web applications with the built-in HTTP server, HTML/CSS/JS generation modules, and routing.") +
                buildFeatureCard("&#128274;", "Security First",
                    "Fine-grained permission system lets you sandbox scripts. Control file access, network, exec, and more.") +
                buildFeatureCard("&#9889;", "Native C++ Interop",
                    "Load and call C++ DLLs directly from Versscript. Compile, load, and call native functions seamlessly.") +
                buildFeatureCard("&#128268;", "Community Modules",
                    "Import third-party modules with import @author:module. Build and share reusable packages.")
            )
        )
    )

    var exampleCode = '§ Build a web server in 10 lines\nimport server\nimport html\n\nvar app = server.create(3000)\n\nserver.route(app, "GET", "/", func(req) {\n    var page = html.document("Hello",\n        "",\n        html.element("h1", {}, "Hello, Versscript!")\n    )\n    return {status: 200, body: page}\n})\n\nserver.listen(app)'

    var examples = html.element("section", {class: "section", id: "examples"},
        html.element("div", {class: "container"},
            html.element("div", {class: "code-showcase"},
                html.element("div", {class: "code-showcase-text"},
                    html.element("h3", {}, "Simple. Powerful. Expressive.") +
                    html.element("p", {},
                        "Write clean, readable code that does exactly what you need. " +
                        "No boilerplate, no configuration files, no package managers."
                    ) +
                    html.element("ul", {},
                        html.element("li", {}, "Clean, semicolon-optional syntax") +
                        html.element("li", {}, "First-class functions and closures") +
                        html.element("li", {}, "Classes with inheritance") +
                        html.element("li", {}, "Built-in HTTP server and client") +
                        html.element("li", {}, "HTML, CSS, JS generation modules") +
                        html.element("li", {}, "File I/O with 25+ operations") +
                        html.element("li", {}, "Compile to standalone .exe") +
                        html.element("li", {}, ".env and project config support")
                    )
                ) +
                html.element("div", {class: "code-block"},
                    html.element("div", {class: "code-label"}, "versscript") +
                    html.element("pre", {}, highlightCode(exampleCode))
                )
            )
        )
    )

    var modules = html.element("section", {class: "section", id: "modules"},
        html.element("div", {class: "container"},
            html.element("h2", {class: "section-title"}, "Built-in Modules") +
            html.element("p", {class: "section-subtitle"},
                "Everything included. No package manager required."
            ) +
            html.element("div", {class: "modules-grid"},
                buildModuleCard("crypto", "SHA-256, AES, UUID") +
                buildModuleCard("server", "HTTP server & routing") +
                buildModuleCard("html", "HTML generation") +
                buildModuleCard("css", "CSS generation") +
                buildModuleCard("js", "JavaScript codegen") +
                buildModuleCard("cpp", "Native C++ interop") +
                buildModuleCard("http", "HTTP client") +
                buildModuleCard("db", "Key-value database") +
                buildModuleCard("json", "JSON parse/stringify") +
                buildModuleCard("math", "500+ math functions") +
                buildModuleCard("regex", "Regular expressions") +
                buildModuleCard("file", "File I/O (25+ ops)") +
                buildModuleCard("string", "String utilities") +
                buildModuleCard("os", "System information") +
                buildModuleCard("path", "Path manipulation") +
                buildModuleCard("time", "Date & time") +
                buildModuleCard("ram", "Memory management") +
                buildModuleCard("define", "Type definitions")
            )
        )
    )

    var install = html.element("section", {class: "section", id: "install"},
        html.element("div", {class: "container"},
            html.element("div", {class: "install-section"},
                html.element("h2", {}, "Get Started in Seconds") +
                html.element("p", {},
                    "Initialize a new project and start building immediately."
                ) +
                html.element("div", {class: "install-cmd"}, "verss init") +
                html.element("br", {}, "") +
                html.element("br", {}, "") +
                html.element("div", {style: "display: flex; gap: 1rem; justify-content: center; flex-wrap: wrap;"},
                    html.a("/docs", "Read the Docs", {class: "btn btn-primary"}) +
                    html.a("/docs/modules", "Browse Modules", {class: "btn btn-outline"})
                )
            )
        )
    )

    var footer = html.element("footer", {class: "footer"},
        html.element("div", {class: "container"},
            html.element("p", {},
                "Built with " + html.element("span", {style: "color: #e74c3c"}, "&#10084;") +
                " using Versscript &mdash; " +
                html.a("/docs", "Documentation") + " &middot; " +
                html.a("#modules", "Modules") + " &middot; " +
                html.a("#features", "Features")
            )
        )
    )

    var head = html.link("https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700;800;900&family=JetBrains+Mono:wght@400;500;700&display=swap", "stylesheet") + "\n" +
              html.style(stylesheet)

    var body = nav + hero + features + examples + modules + install + footer + copyScript

    return html.document("Versscript — Modern Programming Language", head, body)
}

// ============================================================
// Documentation page
// ============================================================

func buildDocsPage() {
    var nav = html.element("nav", {class: "navbar"},
        html.element("a", {href: "/", class: "navbar-brand"},
            "Vers" + html.element("span", {}, "script")
        ) +
        html.element("ul", {class: "navbar-links"},
            html.element("li", {}, html.a("/", "Home")) +
            html.element("li", {}, html.a("/docs", "Language")) +
            html.element("li", {}, html.a("/docs/modules", "Modules")) +
            html.element("li", {}, html.a("/docs/permissions", "Permissions"))
        )
    )

    var docsStyle = css.build([
        css.rule(".docs-content", {
            maxWidth: "800px",
            margin: "0 auto",
            paddingTop: "100px",
            paddingBottom: "4rem",
            padding: "100px 2rem 4rem"
        }),
        css.rule(".docs-content h1", {
            fontSize: "2.5rem",
            fontWeight: "800",
            marginBottom: "2rem",
            borderBottom: "2px solid " + borderColor,
            paddingBottom: "1rem"
        }),
        css.rule(".docs-content h2", {
            fontSize: "1.75rem",
            fontWeight: "700",
            marginTop: "3rem",
            marginBottom: "1rem",
            color: primaryColor
        }),
        css.rule(".docs-content h3", {
            fontSize: "1.25rem",
            fontWeight: "600",
            marginTop: "2rem",
            marginBottom: "0.75rem"
        }),
        css.rule(".docs-content p", {
            marginBottom: "1rem",
            color: textMuted,
            lineHeight: "1.8"
        }),
        css.rule(".docs-content code", {
            backgroundColor: bgCode,
            padding: "0.2rem 0.5rem",
            borderRadius: "4px",
            fontFamily: "'JetBrains Mono', monospace",
            fontSize: "0.9em",
            color: accentGreen
        }),
        css.rule(".docs-content pre", {
            backgroundColor: bgCode,
            padding: "1.5rem",
            borderRadius: "8px",
            overflowX: "auto",
            marginBottom: "1.5rem",
            border: "1px solid " + borderColor,
            fontFamily: "'JetBrains Mono', monospace",
            fontSize: "0.9rem",
            lineHeight: "1.7"
        }),
        css.rule(".docs-content pre code", {
            backgroundColor: "transparent",
            padding: "0"
        }),
        css.rule(".docs-content table", {
            width: "100%",
            borderCollapse: "collapse",
            marginBottom: "1.5rem"
        }),
        css.rule(".docs-content th", {
            textAlign: "left",
            padding: "0.75rem 1rem",
            borderBottom: "2px solid " + borderColor,
            fontWeight: "600",
            color: "#fff"
        }),
        css.rule(".docs-content td", {
            padding: "0.75rem 1rem",
            borderBottom: "1px solid " + borderColor,
            color: textMuted
        }),
        css.rule(".docs-content td code", {
            fontSize: "0.85em"
        }),
        css.rule(".docs-content ul, .docs-content ol", {
            paddingLeft: "1.5rem",
            marginBottom: "1rem",
            color: textMuted
        }),
        css.rule(".docs-content li", {
            marginBottom: "0.5rem"
        }),
        css.rule(".docs-nav", {
            display: "flex",
            gap: "1rem",
            marginBottom: "2rem",
            flexWrap: "wrap"
        }),
        css.rule(".docs-nav a", {
            padding: "0.5rem 1rem",
            borderRadius: "6px",
            backgroundColor: bgCard,
            border: "1px solid " + borderColor,
            fontSize: "0.9rem",
            color: textMuted
        }),
        css.rule(".docs-nav a:hover", {
            borderColor: primaryColor,
            color: "#fff"
        })
    ])

    var content = html.element("div", {class: "docs-content"},
        html.element("div", {class: "docs-nav"},
            html.a("/docs", "Learn Versscript") +
            html.a("/docs/modules", "Module Reference") +
            html.a("/docs/permissions", "Permissions")
        ) +
        html.element("h1", {}, "Learn Versscript") +
        html.element("p", {}, "Welcome! This guide will teach you Versscript from scratch. Follow along section by section, or jump to what you need.") +

        // ── Table of Contents ──
        html.element("div", {style: "background:" + bgCard + ";border:1px solid " + borderColor + ";border-radius:10px;padding:1.5rem 2rem;margin-bottom:2rem"},
            html.element("h3", {style: "margin-top:0;font-size:1.1rem"}, "&#128218; Table of Contents") +
            html.element("ol", {style: "columns:2;column-gap:2rem"},
                html.element("li", {}, html.a("#hello", "Hello World")) +
                html.element("li", {}, html.a("#variables", "Variables & Types")) +
                html.element("li", {}, html.a("#operators", "Operators")) +
                html.element("li", {}, html.a("#control", "Control Flow")) +
                html.element("li", {}, html.a("#functions", "Functions")) +
                html.element("li", {}, html.a("#arrays", "Arrays & Objects")) +
                html.element("li", {}, html.a("#classes", "Classes & Inheritance")) +
                html.element("li", {}, html.a("#modules", "Importing Modules")) +
                html.element("li", {}, html.a("#strings", "String Operations")) +
                html.element("li", {}, html.a("#files", "File I/O")) +
                html.element("li", {}, html.a("#webserver", "Building a Web Server")) +
                html.element("li", {}, html.a("#permissions", "Permissions & Security")) +
                html.element("li", {}, html.a("#env", "Environment & Config")) +
                html.element("li", {}, html.a("#next", "What&rsquo;s Next?"))
            )
        ) +

        // ── 1. Hello World ──
        html.element("h2", {id: "hello"}, "1. Hello World") +
        html.element("p", {}, "Create a file called <code>hello.vs</code> and write your first line of Versscript:") +
        html.element("div", {class: "code-block"},
            html.element("div", {class: "code-label"}, "hello.vs") +
            html.element("pre", {}, "println(\"Hello, Versscript!\")")
        ) +
        html.element("p", {}, "Run it from your terminal:") +
        html.element("div", {class: "code-block"},
            html.element("div", {class: "code-label"}, "terminal") +
            html.element("pre", {}, "verss run hello.vs")
        ) +
        html.element("p", {}, "<code>println()</code> prints a line to the console. That&rsquo;s it &mdash; no imports, no boilerplate, no semicolons needed.") +

        // ── 2. Variables & Types ──
        html.element("h2", {id: "variables"}, "2. Variables &amp; Types") +
        html.element("p", {}, "Versscript has three ways to declare variables:") +
        html.element("div", {class: "code-block"},
            html.element("div", {class: "code-label"}, "versscript") +
            html.element("pre", {}, "var name = \"Alice\"     § mutable variable\nlet count = 0           § mutable (alias for var)\nconst MAX = 100         § immutable constant\n\nname = \"Bob\"            § OK — var is mutable\n§ MAX = 200             § ERROR — const can't be changed")
        ) +
        html.element("p", {}, "Versscript has these built-in types:") +
        html.element("table", {},
            html.element("tr", {},
                html.element("th", {}, "Type") +
                html.element("th", {}, "Example") +
                html.element("th", {}, "Notes")
            ) +
            html.element("tr", {},
                html.element("td", {}, "<code>int</code>") +
                html.element("td", {}, "<code>42</code>") +
                html.element("td", {}, "Whole numbers")
            ) +
            html.element("tr", {},
                html.element("td", {}, "<code>float</code>") +
                html.element("td", {}, "<code>3.14</code>") +
                html.element("td", {}, "Decimal numbers")
            ) +
            html.element("tr", {},
                html.element("td", {}, "<code>string</code>") +
                html.element("td", {}, "<code>\"hello\"</code>") +
                html.element("td", {}, "Text (double quotes)")
            ) +
            html.element("tr", {},
                html.element("td", {}, "<code>bool</code>") +
                html.element("td", {}, "<code>true</code>, <code>false</code>") +
                html.element("td", {}, "Boolean values")
            ) +
            html.element("tr", {},
                html.element("td", {}, "<code>array</code>") +
                html.element("td", {}, "<code>[1, 2, 3]</code>") +
                html.element("td", {}, "Ordered collection")
            ) +
            html.element("tr", {},
                html.element("td", {}, "<code>object</code>") +
                html.element("td", {}, "<code>{key: \"val\"}</code>") +
                html.element("td", {}, "Key-value pairs")
            ) +
            html.element("tr", {},
                html.element("td", {}, "<code>null</code>") +
                html.element("td", {}, "<code>null</code>") +
                html.element("td", {}, "No value")
            )
        ) +

        // ── 3. Operators ──
        html.element("h2", {id: "operators"}, "3. Operators") +
        html.element("div", {class: "code-block"},
            html.element("div", {class: "code-label"}, "versscript") +
            html.element("pre", {}, "§ Arithmetic\nvar sum = 10 + 5        § 15\nvar diff = 10 - 5       § 5\nvar prod = 10 * 5       § 50\nvar div = 10 / 3        § 3.333...\nvar mod = 10 % 3        § 1\nvar pow = 2 ** 8        § 256\n\n§ Comparison\nvar eq = (5 == 5)       § true\nvar ne = (5 != 3)       § true\nvar gt = (10 > 5)       § true\n\n§ Logical\nvar both = true && false  § false\nvar either = true || false  § true\nvar not_ = !true          § false\n\n§ String concatenation\nvar msg = \"Hello\" + \" \" + \"World\"")
        ) +

        // ── 4. Control Flow ──
        html.element("h2", {id: "control"}, "4. Control Flow") +
        html.element("h3", {}, "If / Else") +
        html.element("div", {class: "code-block"},
            html.element("div", {class: "code-label"}, "versscript") +
            html.element("pre", {}, "var age = 18\n\nif (age >= 18) {\n    println(\"Adult\")\n} else if (age >= 13) {\n    println(\"Teenager\")\n} else {\n    println(\"Child\")\n}")
        ) +
        html.element("h3", {}, "For Loops") +
        html.element("div", {class: "code-block"},
            html.element("div", {class: "code-label"}, "versscript") +
            html.element("pre", {}, "§ Classic for loop\nfor (var i = 0; i < 5; i = i + 1) {\n    println(\"i = \" + toString(i))\n}\n\n§ For-in loop (iterate arrays)\nvar fruits = [\"apple\", \"banana\", \"cherry\"]\nfor (fruit in fruits) {\n    println(fruit)\n}")
        ) +
        html.element("h3", {}, "While Loop") +
        html.element("div", {class: "code-block"},
            html.element("div", {class: "code-label"}, "versscript") +
            html.element("pre", {}, "var n = 1\nwhile (n <= 5) {\n    println(n)\n    n = n + 1\n}")
        ) +
        html.element("h3", {}, "Switch") +
        html.element("div", {class: "code-block"},
            html.element("div", {class: "code-label"}, "versscript") +
            html.element("pre", {}, "var day = \"Monday\"\nswitch (day) {\n    case \"Monday\":\n        println(\"Start of the week\")\n    case \"Friday\":\n        println(\"Almost weekend!\")\n    default:\n        println(\"Regular day\")\n}")
        ) +

        // ── 5. Functions ──
        html.element("h2", {id: "functions"}, "5. Functions") +
        html.element("p", {}, "Define functions with <code>func</code>. Functions are first-class &mdash; you can store them in variables, pass them as arguments, and return them.") +
        html.element("div", {class: "code-block"},
            html.element("div", {class: "code-label"}, "versscript") +
            html.element("pre", {}, "§ Named function\nfunc greet(name) {\n    return \"Hello, \" + name + \"!\"\n}\nprintln(greet(\"World\"))\n\n§ Anonymous function (lambda)\nvar double = func(x) { return x * 2 }\nprintln(double(21))  § 42\n\n§ Higher-order function\nfunc apply(fn, value) {\n    return fn(value)\n}\nprintln(apply(double, 5))  § 10\n\n§ Default parameters\nfunc power(base, exp) {\n    if (exp == null) { exp = 2 }\n    return math.pow(base, exp)\n}")
        ) +

        // ── 6. Arrays & Objects ──
        html.element("h2", {id: "arrays"}, "6. Arrays &amp; Objects") +
        html.element("h3", {}, "Arrays") +
        html.element("div", {class: "code-block"},
            html.element("div", {class: "code-label"}, "versscript") +
            html.element("pre", {}, "var nums = [1, 2, 3, 4, 5]\nprintln(nums[0])          § 1\nprintln(len(nums))        § 5\n\npush(nums, 6)             § Add to end\nvar last = pop(nums)      § Remove from end\n\n§ Array functions\nvar doubled = map(nums, func(x) { return x * 2 })\nvar evens = filter(nums, func(x) { return x % 2 == 0 })\nvar total = reduce(nums, func(a, b) { return a + b }, 0)\n\nprintln(doubled)  § [2, 4, 6, 8, 10]\nprintln(evens)    § [2, 4]\nprintln(total)    § 15")
        ) +
        html.element("h3", {}, "Objects") +
        html.element("div", {class: "code-block"},
            html.element("div", {class: "code-label"}, "versscript") +
            html.element("pre", {}, "var person = {\n    name: \"Alice\",\n    age: 30,\n    greet: func() {\n        return \"Hi, I'm \" + this.name\n    }\n}\n\nprintln(person.name)      § Alice\nprintln(person[\"age\"])    § 30\nprintln(person.greet())   § Hi, I'm Alice\n\n§ Get keys\nvar keys_ = keys(person)\nprintln(keys_)  § [\"name\", \"age\", \"greet\"]")
        ) +

        // ── 7. Classes ──
        html.element("h2", {id: "classes"}, "7. Classes &amp; Inheritance") +
        html.element("p", {}, "Versscript supports classes with constructors, methods, and single inheritance via <code>extends</code>.") +
        html.element("div", {class: "code-block"},
            html.element("div", {class: "code-label"}, "versscript") +
            html.element("pre", {}, "class Animal {\n    func constructor(name, sound) {\n        this.name = name\n        this.sound = sound\n    }\n\n    func speak() {\n        return this.name + \" says \" + this.sound\n    }\n}\n\nclass Dog extends Animal {\n    func constructor(name) {\n        super.constructor(name, \"Woof!\")\n    }\n\n    func fetch(item) {\n        return this.name + \" fetches the \" + item\n    }\n}\n\nvar rex = new Dog(\"Rex\")\nprintln(rex.speak())         § Rex says Woof!\nprintln(rex.fetch(\"ball\"))   § Rex fetches the ball")
        ) +

        // ── 8. Modules ──
        html.element("h2", {id: "modules"}, "8. Importing Modules") +
        html.element("p", {}, "Versscript has 30+ built-in modules. Import them by name:") +
        html.element("div", {class: "code-block"},
            html.element("div", {class: "code-label"}, "versscript") +
            html.element("pre", {}, "§ Built-in modules\nimport math\nimport json\nimport crypto\n\nprintln(math.sqrt(144))           § 12\nprintln(json.stringify({a: 1}))   § {\"a\":1}\nprintln(crypto.uuid())            § random UUID\n\n§ Import with alias\nimport server -as srv\n\n§ Import from file\nimport file:\"mylib.vs\"\n\n§ Import community module\nimport @lonidev:utils")
        ) +
        html.element("p", {}, "See all available modules in the " + html.a("/docs/modules", "Module Reference") + ".") +

        // ── 9. String Operations ──
        html.element("h2", {id: "strings"}, "9. String Operations") +
        html.element("div", {class: "code-block"},
            html.element("div", {class: "code-label"}, "versscript") +
            html.element("pre", {}, "var text = \"Hello, World!\"\n\nprintln(len(text))                § 13\nprintln(toUpper(text))            § HELLO, WORLD!\nprintln(toLower(text))            § hello, world!\nprintln(substring(text, 0, 5))    § Hello\nprintln(contains(text, \"World\"))  § true\nprintln(replace(text, \"World\", \"Versscript\"))  § Hello, Versscript!\nprintln(split(text, \", \"))        § [\"Hello\", \"World!\"]\nprintln(trim(\"  spaces  \"))       § \"spaces\"\nprintln(startsWith(text, \"Hello\"))  § true")
        ) +

        // ── 10. File I/O ──
        html.element("h2", {id: "files"}, "10. File I/O") +
        html.element("div", {class: "code-block"},
            html.element("div", {class: "code-label"}, "versscript") +
            html.element("pre", {}, "import file\n\n§ Write a file\nfile.write(\"data.txt\", \"Hello from Versscript!\")\n\n§ Read a file\nvar content = file.read(\"data.txt\")\nprintln(content)\n\n§ Append to a file\nfile.append(\"log.txt\", \"New log entry\\n\")\n\n§ Check if file exists\nif (file.exists(\"data.txt\")) {\n    println(\"File found!\")\n}\n\n§ List directory contents\nvar files = file.list(\".\")\nfor (f in files) {\n    println(f)\n}")
        ) +
        html.element("p", {}, "<strong>Note:</strong> File operations require the <code>fileRead</code> / <code>fileWrite</code> permission. See " + html.a("#permissions", "Permissions") + ".") +

        // ── 11. Web Server ──
        html.element("h2", {id: "webserver"}, "11. Building a Web Server") +
        html.element("p", {}, "You can build a full web server with just a few lines:") +
        html.element("div", {class: "code-block"},
            html.element("div", {class: "code-label"}, "versscript") +
            html.element("pre", {}, "import server\nimport html\nimport css\n\nvar app = server.create(3000)\n\nvar style = css.build([\n    css.rule(\"body\", {\n        fontFamily: \"Arial, sans-serif\",\n        background: \"#1a1a2e\",\n        color: \"#fff\",\n        textAlign: \"center\",\n        paddingTop: \"4rem\"\n    })\n])\n\nserver.route(app, \"GET\", \"/\", func(req) {\n    var page = html.document(\"My App\",\n        html.style(style),\n        html.element(\"h1\", {}, \"Welcome!\") +\n        html.element(\"p\", {}, \"Built with Versscript\")\n    )\n    return {status: 200, body: page}\n})\n\nserver.route(app, \"GET\", \"/api/hello\", func(req) {\n    return {\n        status: 200,\n        body: json.stringify({message: \"Hello!\"}),\n        headers: {\"Content-Type\": \"application/json\"}\n    }\n})\n\nserver.listen(app)\nprintln(\"Server running on http://localhost:3000\")")
        ) +

        // ── 12. Permissions ──
        html.element("h2", {id: "permissions"}, "12. Permissions &amp; Security") +
        html.element("p", {}, "Versscript sandboxes scripts by default. You must declare what your script is allowed to do:") +
        html.element("div", {class: "code-block"},
            html.element("div", {class: "code-label"}, "versscript") +
            html.element("pre", {}, "<permissions>\n    allow fileRead\n    allow fileWrite\n    allow network\n    deny exec\n</permissions>\n\n§ Or in settings block:\n<settings>\n    permissions: allow fileRead, allow network\n</settings>")
        ) +
        html.element("p", {}, "Use <code>--dev</code> flag to bypass permissions during development: <code>verss run --dev script.vs</code>") +
        html.element("p", {}, "Full details in the " + html.a("/docs/permissions", "Permissions Reference") + ".") +

        // ── 13. Environment ──
        html.element("h2", {id: "env"}, "13. Environment &amp; Config") +
        html.element("div", {class: "code-block"},
            html.element("div", {class: "code-label"}, "versscript") +
            html.element("pre", {}, "import env\n\n§ Load .env file (auto-detects from script directory)\nenv.load()\n\n§ Read environment variables\nvar apiKey = env.get(\"API_KEY\")\nvar dbHost = env.get(\"DB_HOST\", \"localhost\")  § with default\n\n§ Set environment variable\nenv.set(\"MY_VAR\", \"hello\")\n\n§ Check if variable exists\nif (env.has(\"API_KEY\")) {\n    println(\"API key is set\")\n}")
        ) +

        // ── 14. What's Next ──
        html.element("h2", {id: "next"}, "14. What&rsquo;s Next?") +
        html.element("p", {}, "You now know the fundamentals of Versscript! Here are some next steps:") +
        html.element("ul", {},
            html.element("li", {}, html.a("/docs/modules", "Module Reference") + " &mdash; Explore all 30+ built-in modules") +
            html.element("li", {}, html.a("/docs/permissions", "Permissions Guide") + " &mdash; Learn about the security sandbox") +
            html.element("li", {}, "Try <code>verss init</code> to scaffold a new project") +
            html.element("li", {}, "Try <code>verss compile script.vs</code> to build a standalone <code>.exe</code>")
        )
    )

    var head = html.link("https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700;800;900&family=JetBrains+Mono:wght@400;500;700&display=swap", "stylesheet") + "\n" +
              html.style(stylesheet + "\n" + docsStyle)

    return html.document("Documentation — Versscript", head, nav + content + copyScript)
}

func buildModulesPage() {
    var nav = html.element("nav", {class: "navbar"},
        html.element("a", {href: "/", class: "navbar-brand"},
            "Vers" + html.element("span", {}, "script")
        ) +
        html.element("ul", {class: "navbar-links"},
            html.element("li", {}, html.a("/", "Home")) +
            html.element("li", {}, html.a("/docs", "Language")) +
            html.element("li", {}, html.a("/docs/modules", "Modules")) +
            html.element("li", {}, html.a("/docs/permissions", "Permissions"))
        )
    )

    var docsStyle = css.build([
        css.rule(".docs-content", {
            maxWidth: "800px",
            margin: "0 auto",
            paddingTop: "100px",
            paddingBottom: "4rem",
            padding: "100px 2rem 4rem"
        }),
        css.rule(".docs-content h1", { fontSize: "2.5rem", fontWeight: "800", marginBottom: "2rem", borderBottom: "2px solid " + borderColor, paddingBottom: "1rem" }),
        css.rule(".docs-content h2", { fontSize: "1.75rem", fontWeight: "700", marginTop: "3rem", marginBottom: "1rem", color: primaryColor }),
        css.rule(".docs-content h3", { fontSize: "1.25rem", fontWeight: "600", marginTop: "2rem", marginBottom: "0.75rem" }),
        css.rule(".docs-content p", { marginBottom: "1rem", color: textMuted, lineHeight: "1.8" }),
        css.rule(".docs-content code", { backgroundColor: bgCode, padding: "0.2rem 0.5rem", borderRadius: "4px", fontFamily: "'JetBrains Mono', monospace", fontSize: "0.9em", color: accentGreen }),
        css.rule(".docs-content pre", { backgroundColor: bgCode, padding: "1.5rem", borderRadius: "8px", overflowX: "auto", marginBottom: "1.5rem", border: "1px solid " + borderColor, fontFamily: "'JetBrains Mono', monospace", fontSize: "0.9rem", lineHeight: "1.7" }),
        css.rule(".docs-content pre code", { backgroundColor: "transparent", padding: "0" }),
        css.rule(".docs-content table", { width: "100%", borderCollapse: "collapse", marginBottom: "1.5rem" }),
        css.rule(".docs-content th", { textAlign: "left", padding: "0.75rem 1rem", borderBottom: "2px solid " + borderColor, fontWeight: "600", color: "#fff" }),
        css.rule(".docs-content td", { padding: "0.75rem 1rem", borderBottom: "1px solid " + borderColor, color: textMuted }),
        css.rule(".docs-content td code", { fontSize: "0.85em" }),
        css.rule(".docs-nav", { display: "flex", gap: "1rem", marginBottom: "2rem", flexWrap: "wrap" }),
        css.rule(".docs-nav a", { padding: "0.5rem 1rem", borderRadius: "6px", backgroundColor: bgCard, border: "1px solid " + borderColor, fontSize: "0.9rem", color: textMuted }),
        css.rule(".docs-nav a:hover", { borderColor: primaryColor, color: "#fff" })
    ])

    func moduleSection(name, desc, funcs) {
        var rows = ""
        foreach (f in funcs) {
            rows = rows + html.element("tr", {},
                html.element("td", {}, html.element("code", {}, f[0])) +
                html.element("td", {}, f[1])
            )
        }
        return html.element("h2", {}, name) +
            html.element("p", {}, desc) +
            html.element("table", {},
                html.element("tr", {},
                    html.element("th", {}, "Function") +
                    html.element("th", {}, "Description")
                ) + rows
            )
    }

    var content = html.element("div", {class: "docs-content"},
        html.element("div", {class: "docs-nav"},
            html.a("/docs", "Language Reference") +
            html.a("/docs/modules", "Modules") +
            html.a("/docs/permissions", "Permissions")
        ) +
        html.element("h1", {}, "Modules Reference") +

        moduleSection("crypto", "Cryptographic functions for hashing, encryption, and UUID generation.", [
            ["crypto.sha256(data)", "SHA-256 hash"],
            ["crypto.md5(data)", "MD5 hash"],
            ["crypto.uuid()", "Generate UUID v4"],
            ["crypto.randomBytes(n)", "Random hex bytes"],
            ["crypto.hmac(data, key)", "HMAC-SHA256"],
            ["crypto.encrypt(data, key)", "AES encrypt"],
            ["crypto.decrypt(data, key)", "AES decrypt"]
        ]) +

        moduleSection("html", "HTML generation and templating.", [
            ["html.element(tag, attrs?, content?)", "Create HTML element"],
            ["html.document(title, head?, body)", "Full HTML5 document"],
            ["html.escape(str)", "Escape HTML special chars"],
            ["html.link(href, rel?)", "Create &lt;link&gt; element"],
            ["html.script(src, inline?)", "Create &lt;script&gt; element"],
            ["html.img(src, alt?, attrs?)", "Create &lt;img&gt; element"],
            ["html.a(href, text, attrs?)", "Create &lt;a&gt; element"],
            ["html.list(items, ordered?)", "Create list from array"],
            ["html.table(rows, headers?)", "Create table from 2D array"],
            ["html.render(tmpl, data)", "Template with {{key}}"]
        ]) +

        moduleSection("css", "CSS generation and utilities.", [
            ["css.rule(selector, props)", "Create CSS rule block"],
            ["css.build(rules)", "Combine rules into stylesheet"],
            ["css.media(query, rules)", "Create @media query"],
            ["css.keyframes(name, frames)", "Create @keyframes"],
            ["css.var(name, value?)", "CSS custom property"],
            ["css.inline(props)", "Inline style string"],
            ["css.gradient(type, ...colors)", "CSS gradient"],
            ["css.rgba(r, g, b, a?)", "rgba color string"],
            ["css.minify(css)", "CSS minification"]
        ]) +

        moduleSection("js", "JavaScript code generation.", [
            ["js.function(name, params, body)", "Create JS function"],
            ["js.arrow(params, body)", "Arrow function"],
            ["js.addEventListener(elem, event, fn)", "Event listener"],
            ["js.querySelector(selector)", "querySelector code"],
            ["js.domReady(code)", "DOMContentLoaded wrapper"],
            ["js.fetch(url, options?)", "Fetch API call"],
            ["js.async(name, params, body)", "Async function"],
            ["js.minify(code)", "JS minification"]
        ]) +

        moduleSection("cpp", "C++ native module loader.", [
            ["cpp.compile(source, output)", "Compile C++ to DLL"],
            ["cpp.load(dllPath)", "Load shared library"],
            ["cpp.call(handle, func, ...args)", "Call exported function"],
            ["cpp.unload(handle)", "Unload library"],
            ["cpp.hasFunction(handle, name)", "Check if function exists"],
            ["cpp.boilerplate()", "Get module boilerplate"]
        ]) +

        moduleSection("server", "HTTP server creation and routing.", [
            ["server.create(port)", "Create HTTP server"],
            ["server.route(srv, method, path, fn)", "Define route"],
            ["server.static(srv, path, dir)", "Serve static files"],
            ["server.listen(srv)", "Start listening"],
            ["server.stop(srv)", "Stop server"]
        ]) +

        moduleSection("db", "In-memory key-value database with file persistence.", [
            ["db.set(key, value)", "Store a value"],
            ["db.get(key)", "Retrieve a value"],
            ["db.has(key)", "Check if key exists"],
            ["db.delete(key)", "Delete a key"],
            ["db.keys()", "List all keys"],
            ["db.save(file)", "Save to file"],
            ["db.load(file)", "Load from file"]
        ]) +

        moduleSection("file", "File system operations (built-in, no import needed).", [
            ["file.read(path)", "Read file contents"],
            ["file.write(path, content)", "Write to file"],
            ["file.exists(path)", "Check if file exists"],
            ["file.list(dir)", "List directory"],
            ["file.mkdir(dir)", "Create directory"],
            ["file.copy(src, dst)", "Copy file"],
            ["file.self()", "Current script path"],
            ["file.lines(path)", "Read as line array"],
            ["file.search(path, query)", "Search in file"]
        ]) +

        html.element("p", {style: "text-align: center; margin-top: 3rem; color: " + textMuted},
            "Plus 20+ more modules: json, math, regex, string, path, os, time, process, ram, define, and more."
        )
    )

    var head = html.link("https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700;800;900&family=JetBrains+Mono:wght@400;500;700&display=swap", "stylesheet") + "\n" +
              html.style(stylesheet + "\n" + docsStyle)

    return html.document("Modules — Versscript", head, nav + content + copyScript)
}

func buildPermissionsPage() {
    var nav = html.element("nav", {class: "navbar"},
        html.element("a", {href: "/", class: "navbar-brand"},
            "Vers" + html.element("span", {}, "script")
        ) +
        html.element("ul", {class: "navbar-links"},
            html.element("li", {}, html.a("/", "Home")) +
            html.element("li", {}, html.a("/docs", "Language")) +
            html.element("li", {}, html.a("/docs/modules", "Modules")) +
            html.element("li", {}, html.a("/docs/permissions", "Permissions"))
        )
    )

    var docsStyle = css.build([
        css.rule(".docs-content", { maxWidth: "800px", margin: "0 auto", padding: "100px 2rem 4rem" }),
        css.rule(".docs-content h1", { fontSize: "2.5rem", fontWeight: "800", marginBottom: "2rem", borderBottom: "2px solid " + borderColor, paddingBottom: "1rem" }),
        css.rule(".docs-content h2", { fontSize: "1.75rem", fontWeight: "700", marginTop: "3rem", marginBottom: "1rem", color: primaryColor }),
        css.rule(".docs-content p", { marginBottom: "1rem", color: textMuted, lineHeight: "1.8" }),
        css.rule(".docs-content code", { backgroundColor: bgCode, padding: "0.2rem 0.5rem", borderRadius: "4px", fontFamily: "'JetBrains Mono', monospace", fontSize: "0.9em", color: accentGreen }),
        css.rule(".docs-content pre", { backgroundColor: bgCode, padding: "1.5rem", borderRadius: "8px", overflowX: "auto", marginBottom: "1.5rem", border: "1px solid " + borderColor, fontFamily: "'JetBrains Mono', monospace", fontSize: "0.9rem", lineHeight: "1.7" }),
        css.rule(".docs-content pre code", { backgroundColor: "transparent", padding: "0" }),
        css.rule(".docs-content table", { width: "100%", borderCollapse: "collapse", marginBottom: "1.5rem" }),
        css.rule(".docs-content th", { textAlign: "left", padding: "0.75rem 1rem", borderBottom: "2px solid " + borderColor, fontWeight: "600", color: "#fff" }),
        css.rule(".docs-content td", { padding: "0.75rem 1rem", borderBottom: "1px solid " + borderColor, color: textMuted }),
        css.rule(".docs-content td code", { fontSize: "0.85em" }),
        css.rule(".docs-nav", { display: "flex", gap: "1rem", marginBottom: "2rem", flexWrap: "wrap" }),
        css.rule(".docs-nav a", { padding: "0.5rem 1rem", borderRadius: "6px", backgroundColor: bgCard, border: "1px solid " + borderColor, fontSize: "0.9rem", color: textMuted }),
        css.rule(".docs-nav a:hover", { borderColor: primaryColor, color: "#fff" })
    ])

    func permTable(category, perms) {
        var rows = ""
        foreach (p in perms) {
            rows = rows + html.element("tr", {},
                html.element("td", {}, html.element("code", {}, p[0])) +
                html.element("td", {}, p[1])
            )
        }
        return html.element("h2", {}, category) +
            html.element("table", {},
                html.element("tr", {},
                    html.element("th", {}, "Permission") +
                    html.element("th", {}, "Description")
                ) + rows
            )
    }

    var content = html.element("div", {class: "docs-content"},
        html.element("div", {class: "docs-nav"},
            html.a("/docs", "Language Reference") +
            html.a("/docs/modules", "Modules") +
            html.a("/docs/permissions", "Permissions")
        ) +
        html.element("h1", {}, "Permissions Reference") +

        html.element("p", {}, "Versscript includes a permission system to control what system resources scripts can access.") +

        html.element("pre", {}, html.element("code", {},
            "Permissions {\n    allow fileRead\n    allow network\n    deny exec\n}"
        )) +

        permTable("File System", [
            ["fileRead", "Read files from disk"],
            ["fileWrite", "Write files to disk"],
            ["fileDelete", "Delete files"],
            ["fileList", "List directory contents"],
            ["fileMkdir", "Create directories"],
            ["fileCopy", "Copy files"],
            ["fileMove", "Move/rename files"],
            ["fileStat", "Get file metadata"],
            ["fileAppend", "Append to files"]
        ]) +

        permTable("Network", [
            ["network", "General network access"],
            ["httpGet", "HTTP GET requests"],
            ["httpPost", "HTTP POST requests"],
            ["httpPut", "HTTP PUT requests"],
            ["httpDelete", "HTTP DELETE requests"],
            ["httpFetch", "HTTP fetch with options"],
            ["websocket", "WebSocket connections"],
            ["dns", "DNS resolution"]
        ]) +

        permTable("Server", [
            ["serverCreate", "Create HTTP servers"],
            ["serverListen", "Start listening"],
            ["serverRoute", "Add routes"],
            ["serverStop", "Stop servers"],
            ["clientConnect", "Client connections"],
            ["clientSend", "Send data"]
        ]) +

        permTable("System", [
            ["exec", "Execute system commands"],
            ["env", "Access environment variables"],
            ["processInfo", "Process information"],
            ["exit", "Exit the process"],
            ["sleep", "Sleep/delay"],
            ["platform", "OS platform info"]
        ]) +

        permTable("Database", [
            ["dbRead", "Read from database"],
            ["dbWrite", "Write to database"],
            ["dbDelete", "Delete from database"],
            ["dbKeys", "List database keys"],
            ["dbClear", "Clear database"],
            ["dbSave", "Save database to disk"],
            ["dbLoad", "Load database from disk"]
        ]) +

        permTable("Special", [
            ["all", "Grant all permissions"],
            ["none", "Deny all permissions"]
        ]) +

        html.element("h2", {}, "Dev Mode") +
        html.element("p", {}, "Run with " + html.element("code", {}, "--dev") + " flag to grant all permissions:") +
        html.element("pre", {}, html.element("code", {}, "verss run --dev script.vs"))
    )

    var head = html.link("https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700;800;900&family=JetBrains+Mono:wght@400;500;700&display=swap", "stylesheet") + "\n" +
              html.style(stylesheet + "\n" + docsStyle)

    return html.document("Permissions — Versscript", head, nav + content + copyScript)
}

// ============================================================
// Server Setup
// ============================================================

var app = server.create(4000)

// Home page
server.route(app, "GET", "/", func(req) {
    return {status: 200, body: buildPage(), headers: {contentType: "text/html"}}
})

// Docs pages
server.route(app, "GET", "/docs", func(req) {
    return {status: 200, body: buildDocsPage(), headers: {contentType: "text/html"}}
})

server.route(app, "GET", "/docs/modules", func(req) {
    return {status: 200, body: buildModulesPage(), headers: {contentType: "text/html"}}
})

server.route(app, "GET", "/docs/permissions", func(req) {
    return {status: 200, body: buildPermissionsPage(), headers: {contentType: "text/html"}}
})

println("===========================================")
println("  Versscript Documentation Server")
println("  http://localhost:4000")
println("===========================================")
println("")
println("  Pages:")
println("    /              - Home")
println("    /docs           - Language Reference")
println("    /docs/modules   - Modules Reference")
println("    /docs/permissions - Permissions")
println("")

server.listen(app)
