<settings: commentMode=javascript>
// Project 43: Template Engine
import file
import string as str
import json

// Template syntax:
// {{ variable }}         - Variable interpolation
// {% if condition %}     - Conditional
// {% for item in list %} - Loop
// {% endif %}            - End conditional
// {% endfor %}           - End loop
// {# comment #}          - Comment (stripped)

func parseTemplate(template, context) {
    var result = template

    // Remove comments
    while (str.includes(result, "{#")) {
        var start = str.indexOf(result, "{#")
        var end = str.indexOf(result, "#}")
        if (end < 0) { break }
        result = str.substring(result, 0, start) + str.substring(result, end + 2)
    }

    // Process for loops
    while (str.includes(result, "{% for")) {
        var forStart = str.indexOf(result, "{% for")
        var forTagEnd = str.indexOf(result, "%}", forStart) + 2
        var endForStart = str.indexOf(result, "{% endfor %}")

        if (endForStart < 0) { break }

        var before = str.substring(result, 0, forStart)
        var after = str.substring(result, endForStart + 12)

        // Parse: {% for item in list %}
        var tag = str.substring(result, forStart + 6, forTagEnd - 2)
        tag = str.trim(tag)
        var tagParts = str.split(tag, " ")
        var itemName = tagParts[0]
        var listName = tagParts[2]

        var body = str.substring(result, forTagEnd, endForStart)
        var list = resolveVar(listName, context)

        var loopResult = ""
        if (list != null) {
            for (var i = 0; i < length(list); i++) {
                var loopCtx = {}
                // Copy context
                var keys = object.keys(context)
                foreach (k in keys) { loopCtx[k] = context[k] }
                loopCtx[itemName] = list[i]
                loopCtx["loop"] = { index: i, first: i == 0, last: i == length(list) - 1 }
                loopResult = loopResult + parseTemplate(body, loopCtx)
            }
        }

        result = before + loopResult + after
    }

    // Process if/else
    while (str.includes(result, "{% if")) {
        var ifStart = str.indexOf(result, "{% if")
        var ifTagEnd = str.indexOf(result, "%}", ifStart) + 2
        var endIfStart = str.indexOf(result, "{% endif %}")

        if (endIfStart < 0) { break }

        var before = str.substring(result, 0, ifStart)
        var after = str.substring(result, endIfStart + 11)

        var condition = str.trim(str.substring(result, ifStart + 5, ifTagEnd - 2))
        var body = str.substring(result, ifTagEnd, endIfStart)

        // Check for else
        var elseBody = ""
        if (str.includes(body, "{% else %}")) {
            var elseIdx = str.indexOf(body, "{% else %}")
            elseBody = str.substring(body, elseIdx + 10)
            body = str.substring(body, 0, elseIdx)
        }

        var condValue = resolveVar(condition, context)
        if (condValue) {
            result = before + parseTemplate(body, context) + after
        } else {
            result = before + parseTemplate(elseBody, context) + after
        }
    }

    // Variable interpolation {{ var }}
    while (str.includes(result, "{{")) {
        var start = str.indexOf(result, "{{")
        var end = str.indexOf(result, "}}")
        if (end < 0) { break }

        var varName = str.trim(str.substring(result, start + 2, end))
        var value = resolveVar(varName, context)
        result = str.substring(result, 0, start) + toString(value) + str.substring(result, end + 2)
    }

    return result
}

func resolveVar(name, context) {
    var parts = str.split(name, ".")
    var current = context
    foreach (part in parts) {
        if (current == null) { return "" }
        current = current[part]
    }
    if (current == null) { return "" }
    return current
}

// Demo
println("╔═══════════════════════════════╗")
println("║       Template Engine         ║")
println("╚═══════════════════════════════╝")
println("")

// Example template
var template = "<!DOCTYPE html>\n<html>\n<head><title>{{ title }}</title></head>\n<body>\n  <h1>{{ title }}</h1>\n  <p>Welcome, {{ user.name }}!</p>\n  \n  {# This is a comment and will be removed #}\n  \n  {% if user.admin %}\n  <p>You have admin access.</p>\n  {% else %}\n  <p>Standard user access.</p>\n  {% endif %}\n  \n  <h2>Items:</h2>\n  <ul>\n  {% for item in items %}\n    <li>{{ item.name }} - ${{ item.price }}{% if loop.last %} (last item){% endif %}</li>\n  {% endfor %}\n  </ul>\n  \n  <p>Total items: {{ itemCount }}</p>\n</body>\n</html>"

var context = {
    title: "My Store",
    user: { name: "Alice", admin: true },
    items: [
        { name: "Widget", price: "9.99" },
        { name: "Gadget", price: "24.99" },
        { name: "Doohickey", price: "14.50" }
    ],
    itemCount: 3
}

println("Template:")
println("─────────")
println(template)
println("\nContext:")
println("────────")
println(json.stringify(context, 2))
println("\nRendered:")
println("─────────")
println(parseTemplate(template, context))

// Interactive mode
println("\n─────────────────────────────")
println("Interactive mode: render .tpl files")
println("")

forever {
    var input = prompt("template> ")
    if (input == "exit") { break }

    if (str.startsWith(input, "render ")) {
        var parts = str.split(input, " ")
        var tplFile = parts[1]
        var ctxFile = parts[2]
        if (file.exists(tplFile) && file.exists(ctxFile)) {
            var tpl = file.read(tplFile)
            var ctx = json.parse(file.read(ctxFile))
            println(parseTemplate(tpl, ctx))
        } else {
            println("File not found. Usage: render template.tpl context.json")
        }
    }
    else if (input == "demo") {
        println(parseTemplate(template, context))
    }
    else if (input == "help") {
        println("  render <template.tpl> <context.json>  Render a template")
        println("  demo                                   Run demo template")
        println("  exit                                   Exit")
        println("")
        println("  Template Syntax:")
        println("  {{ variable }}          Variable output")
        println("  {{ obj.prop }}          Nested access")
        println("  {%% if cond %%}...{%% endif %%}  Conditional")
        println("  {%% for x in list %%}...{%% endfor %%}  Loop")
        println("  {# comment #}          Comment")
    }
}
