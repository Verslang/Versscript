<settings: commentMode=javascript>
// Project 31: Form Builder (Web)
import server
import html
import css
import json
import file
import crypto

var formsFile = "forms.json"
var forms = {}
if (file.exists(formsFile)) { forms = json.parse(file.read(formsFile)) }

var styles = css.build([
    css.rule("*", { margin: "0", padding: "0", boxSizing: "border-box" }),
    css.rule("body", { fontFamily: "sans-serif", background: "#f5f5f5", padding: "2rem" }),
    css.rule(".container", { maxWidth: "600px", margin: "0 auto" }),
    css.rule("h1", { color: "#333", marginBottom: "1.5rem" }),
    css.rule(".field", { marginBottom: "1rem" }),
    css.rule("label", { display: "block", marginBottom: "0.3rem", fontWeight: "bold", color: "#555" }),
    css.rule("input, textarea, select", { width: "100%", padding: "0.75rem", border: "1px solid #ddd", borderRadius: "6px", fontSize: "1rem" }),
    css.rule("button", { padding: "0.75rem 2rem", background: "#6c5ce7", color: "#fff", border: "none", borderRadius: "6px", cursor: "pointer", fontSize: "1rem" }),
    css.rule(".form-card", { background: "#fff", padding: "2rem", borderRadius: "12px", boxShadow: "0 2px 8px rgba(0,0,0,0.1)", marginBottom: "1rem" }),
    css.rule(".success", { background: "#d4edda", color: "#155724", padding: "1rem", borderRadius: "6px", marginBottom: "1rem" })
])

func buildFormHTML(formDef) {
    var fields = ""
    foreach (f in formDef.fields) {
        var input = ""
        if (f.type == "text" || f.type == "email" || f.type == "number") {
            input = html.element("input", { type: f.type, name: f.name, placeholder: f.placeholder || "", required: f.required ? "true" : "" }, "")
        } else if (f.type == "textarea") {
            input = html.element("textarea", { name: f.name, rows: "4", placeholder: f.placeholder || "" }, "")
        } else if (f.type == "select") {
            var opts = ""
            foreach (o in f.options) {
                opts = opts + html.element("option", { value: o }, o)
            }
            input = html.element("select", { name: f.name }, opts)
        }
        fields = fields + html.div({ class: "field" }, html.element("label", {}, f.label) + input)
    }
    return fields
}

// Form builder CLI
println("=== Form Builder ===")
println("  1. Create new form")
println("  2. Start form server")
var mode = prompt("Choose: ")

if (mode == "1") {
    var formName = prompt("Form name: ")
    var fields = []
    println("Add fields (type 'done' when finished):")
    forever {
        var fieldName = prompt("Field name (or 'done'): ")
        if (fieldName == "done") { break }
        var label = prompt("Label: ")
        var type = prompt("Type (text/email/number/textarea/select): ")
        var field = { name: fieldName, label: label, type: type, required: true }
        if (type == "select") {
            var options = str.split(prompt("Options (comma-separated): "), ",")
            field.options = options
        }
        field.placeholder = prompt("Placeholder: ")
        fields = fields.concat([field])
    }
    var id = crypto.uuid()
    forms[id] = { name: formName, fields: fields, submissions: [] }
    file.write(formsFile, json.stringify(forms, 2))
    println("Form created! ID: " + id)
    println("URL: http://localhost:3006/form/" + id)
}

if (mode == "2" || mode == "1") {
    server.get("/", func(req) {
        var list = ""
        var ids = object.keys(forms)
        foreach (id in ids) {
            list = list + html.div({ class: "form-card" },
                html.element("h3", {}, forms[id].name) +
                html.element("p", {}, toString(length(forms[id].submissions)) + " submissions") +
                html.a("/form/" + id, "Open Form") + " | " +
                html.a("/results/" + id, "View Results")
            )
        }
        if (list == "") { list = "<p>No forms yet. Create one first.</p>" }
        return server.html(html.document("Form Builder", html.style(styles),
            html.div({ class: "container" }, html.element("h1", {}, "📝 Form Builder") + list)))
    })

    server.get("/form/:id", func(req) {
        var form = forms[req.params.id]
        if (form == null) { return server.html("<h1>Form not found</h1>") }
        var formHTML = html.element("form", { method: "POST", action: "/submit/" + req.params.id },
            buildFormHTML(form) + html.element("button", { type: "submit" }, "Submit")
        )
        return server.html(html.document(form.name, html.style(styles),
            html.div({ class: "container" }, html.div({ class: "form-card" },
                html.element("h1", {}, form.name) + formHTML))))
    })

    server.post("/submit/:id", func(req) {
        var form = forms[req.params.id]
        var data = json.parse(req.body)
        data.submittedAt = time.format(time.now(), "YYYY-MM-DD HH:mm:ss")
        form.submissions = form.submissions.concat([data])
        file.write(formsFile, json.stringify(forms, 2))
        return server.html(html.document("Submitted", html.style(styles),
            html.div({ class: "container" }, html.div({ class: "success" }, "✅ Form submitted successfully!") +
            html.a("/form/" + req.params.id, "Submit another"))))
    })

    server.get("/results/:id", func(req) {
        var form = forms[req.params.id]
        if (form == null) { return server.html("<h1>Not found</h1>") }
        var content = html.element("h1", {}, form.name + " — Results")
        foreach (sub in form.submissions) {
            content = content + html.div({ class: "form-card" }, html.element("pre", {}, json.stringify(sub, 2)))
        }
        return server.html(html.document("Results", html.style(styles),
            html.div({ class: "container" }, content)))
    })

    println("Form server on http://localhost:3006")
    server.listen(3006)
}
