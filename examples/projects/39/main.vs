<settings: commentMode=javascript>
// Project 39: Regex Tester (Web)
import server
import html
import css
import json
import string as str

var port = 3007

var styles = css.create({
    "*": { margin: "0", padding: "0", boxSizing: "border-box" },
    body: {
        fontFamily: "'SF Mono', 'Fira Code', monospace",
        background: "#0a0a1a",
        color: "#e0e0e0",
        minHeight: "100vh",
        display: "flex",
        justifyContent: "center",
        paddingTop: "40px"
    },
    ".container": {
        width: "800px", maxWidth: "95%"
    },
    "h1": { color: "#7c6cf0", marginBottom: "30px", textAlign: "center" },
    ".field": { marginBottom: "20px" },
    "label": { display: "block", color: "#888", marginBottom: "6px", fontSize: "13px" },
    "input, textarea": {
        width: "100%", padding: "12px 16px",
        background: "#12122a", border: "1px solid #333",
        borderRadius: "8px", color: "#fff", fontSize: "15px",
        fontFamily: "'SF Mono', monospace", outline: "none"
    },
    "input:focus, textarea:focus": { borderColor: "#7c6cf0" },
    "textarea": { minHeight: "150px", resize: "vertical" },
    ".flags": { display: "flex", gap: "15px", marginTop: "8px" },
    ".flags label": { display: "flex", alignItems: "center", gap: "5px", cursor: "pointer", color: "#ccc" },
    "#results": {
        background: "#12122a", borderRadius: "8px",
        padding: "20px", marginTop: "20px", border: "1px solid #222",
        minHeight: "100px"
    },
    ".match": { background: "#7c6cf044", borderRadius: "3px", padding: "1px 3px", color: "#b8aaff" },
    ".info": { color: "#888", fontSize: "13px", marginTop: "10px" },
    ".group": {
        background: "#1a1a3a", padding: "8px 12px", borderRadius: "6px",
        marginTop: "6px", fontSize: "13px"
    },
    ".error": { color: "#ff5555" },
    ".btn": {
        background: "#7c6cf0", color: "#fff", border: "none",
        padding: "10px 24px", borderRadius: "8px", cursor: "pointer",
        fontSize: "14px", marginTop: "10px"
    },
    ".btn:hover": { background: "#6b5cd0" },
    ".cheatsheet": {
        background: "#12122a", borderRadius: "8px", padding: "20px",
        marginTop: "30px", border: "1px solid #222"
    },
    ".cheatsheet h3": { color: "#7c6cf0", marginBottom: "10px" },
    ".cheatsheet table": { width: "100%", borderCollapse: "collapse" },
    ".cheatsheet td": { padding: "5px 10px", borderBottom: "1px solid #1a1a3a", fontSize: "13px" },
    ".cheatsheet td:first-child": { color: "#ffb86c", fontFamily: "monospace", width: "80px" }
})

var script = "
const patternInput = document.getElementById('pattern');
const textInput = document.getElementById('text');
const results = document.getElementById('results');
const flagG = document.getElementById('flag-g');
const flagI = document.getElementById('flag-i');
const flagM = document.getElementById('flag-m');

function testRegex() {
    const pattern = patternInput.value;
    const text = textInput.value;
    if (!pattern || !text) { results.innerHTML = '<span class=\"info\">Enter a pattern and text to test.</span>'; return; }

    let flags = '';
    if (flagG.checked) flags += 'g';
    if (flagI.checked) flags += 'i';
    if (flagM.checked) flags += 'm';

    try {
        const regex = new RegExp(pattern, flags);
        const matches = [...text.matchAll(new RegExp(pattern, flags.includes('g') ? flags : flags + 'g'))];
        
        if (matches.length === 0) {
            results.innerHTML = '<span class=\"info\">No matches found.</span>';
            return;
        }

        let highlighted = text;
        let offset = 0;
        let matchDetails = '';

        for (let i = matches.length - 1; i >= 0; i--) {
            const m = matches[i];
            const start = m.index;
            const end = start + m[0].length;
            highlighted = highlighted.slice(0, start) + '<span class=\"match\">' + highlighted.slice(start, end) + '</span>' + highlighted.slice(end);
        }

        matchDetails = '<div class=\"info\">' + matches.length + ' match(es) found</div>';
        matches.forEach((m, i) => {
            matchDetails += '<div class=\"group\">Match ' + (i+1) + ': \"' + m[0] + '\" at index ' + m.index;
            if (m.length > 1) {
                for (let g = 1; g < m.length; g++) {
                    matchDetails += '<br>&nbsp;&nbsp;Group ' + g + ': \"' + (m[g] || '') + '\"';
                }
            }
            matchDetails += '</div>';
        });

        results.innerHTML = '<pre style=\"white-space:pre-wrap;margin-bottom:15px\">' + highlighted + '</pre>' + matchDetails;
    } catch(e) {
        results.innerHTML = '<span class=\"error\">Invalid regex: ' + e.message + '</span>';
    }
}

patternInput.addEventListener('input', testRegex);
textInput.addEventListener('input', testRegex);
flagG.addEventListener('change', testRegex);
flagI.addEventListener('change', testRegex);
flagM.addEventListener('change', testRegex);
"

var page = html.doc("Regex Tester",
    html.style(styles) +
    html.div({ class: "container" },
        html.h1("Regex Tester") +
        html.div({ class: "field" },
            html.tag("label", {}, "Pattern") +
            html.tag("input", { id: "pattern", placeholder: "Enter regex pattern...", value: "\\b\\w+@\\w+\\.\\w+\\b" })
        ) +
        html.div({ class: "flags" },
            html.tag("label", {}, html.tag("input", { type: "checkbox", id: "flag-g", checked: "checked" }) + " Global (g)") +
            html.tag("label", {}, html.tag("input", { type: "checkbox", id: "flag-i" }) + " Case-insensitive (i)") +
            html.tag("label", {}, html.tag("input", { type: "checkbox", id: "flag-m" }) + " Multiline (m)")
        ) +
        html.div({ class: "field" },
            html.tag("label", {}, "Test String") +
            html.tag("textarea", { id: "text", placeholder: "Enter text to test against..." }, "Contact us at hello@example.com or support@test.org\nVisit https://versscript.dev for more info.")
        ) +
        html.div({ id: "results" }, "<span class='info'>Enter a pattern and text to test.</span>") +
        html.div({ class: "cheatsheet" },
            html.h3("Quick Reference") +
            html.tag("table", {},
                html.tag("tr", {}, html.tag("td", {}, ".") + html.tag("td", {}, "Any character")) +
                html.tag("tr", {}, html.tag("td", {}, "\\d") + html.tag("td", {}, "Digit (0-9)")) +
                html.tag("tr", {}, html.tag("td", {}, "\\w") + html.tag("td", {}, "Word character")) +
                html.tag("tr", {}, html.tag("td", {}, "\\s") + html.tag("td", {}, "Whitespace")) +
                html.tag("tr", {}, html.tag("td", {}, "*") + html.tag("td", {}, "0 or more")) +
                html.tag("tr", {}, html.tag("td", {}, "+") + html.tag("td", {}, "1 or more")) +
                html.tag("tr", {}, html.tag("td", {}, "?") + html.tag("td", {}, "0 or 1")) +
                html.tag("tr", {}, html.tag("td", {}, "[abc]") + html.tag("td", {}, "Character class")) +
                html.tag("tr", {}, html.tag("td", {}, "(...)") + html.tag("td", {}, "Capture group")) +
                html.tag("tr", {}, html.tag("td", {}, "^") + html.tag("td", {}, "Start of string")) +
                html.tag("tr", {}, html.tag("td", {}, "$") + html.tag("td", {}, "End of string")) +
                html.tag("tr", {}, html.tag("td", {}, "\\b") + html.tag("td", {}, "Word boundary"))
            )
        )
    ) +
    html.tag("script", {}, script)
)

var app = server.create(port)
app.get("/", func(req, res) {
    res.html(page)
})

println("Regex Tester running at http://localhost:" + toString(port))
app.listen()
