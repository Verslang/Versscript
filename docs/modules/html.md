# html Module

Generate HTML content programmatically. Build elements, documents, and common tags.

```versscript
import html
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `html.element(tag, attrs?, content?)` | `string` | Create any HTML element |
| `html.document(title, body)` | `string` | Full HTML5 document |
| `html.doctype()` | `string` | `<!DOCTYPE html>` |
| `html.comment(text)` | `string` | HTML comment `<!-- text -->` |
| `html.escape(str)` | `string` | Escape HTML special characters |
| `html.unescape(str)` | `string` | Unescape HTML entities |
| `html.tag(name, content?, attrs?)` | `string` | Generic tag shorthand |
| `html.link(href, rel?)` | `string` | `<link>` element |
| `html.script(src_or_code, inline?)` | `string` | `<script>` element |
| `html.style(css)` | `string` | `<style>` element |
| `html.img(src, alt?)` | `string` | `<img>` element |
| `html.a(href, text)` | `string` | `<a>` anchor element |
| `html.list(items, ordered?)` | `string` | `<ul>` or `<ol>` list |
| `html.table(data)` | `string` | `<table>` from 2D array |
| `html.form(fields, action?)` | `string` | `<form>` with inputs |
| `html.input(type, name, attrs?)` | `string` | `<input>` element |
| `html.meta(name, content)` | `string` | `<meta>` element |
| `html.attrs(obj)` | `string` | Convert object to attribute string |
| `html.render(elements)` | `string` | Join/render array of elements |
| `html.codeblock(code, lang?)` | `string` | `<pre><code>` block |

## Examples

### Building a page
```versscript
import html

var page = html.document("My Page",
    html.element("h1", {}, "Hello World") +
    html.element("p", { class: "intro" }, "Welcome to my site.") +
    html.a("https://example.com", "Visit") +
    html.img("logo.png", "Logo")
)
file.write("index.html", page)
```

### Lists and tables
```versscript
import html

var menu = html.list(["Home", "About", "Contact"])
var data = html.table([
    ["Name", "Age"],
    ["Alice", "30"],
    ["Bob", "25"]
])
println(menu + data)
```

### Escaping
```versscript
import html

var safe = html.escape("<script>alert('xss')</script>")
println(safe)  § &lt;script&gt;alert(&#39;xss&#39;)&lt;/script&gt;
```

## See Also

- [css](css.md) — Generate CSS styles
- [js](js.md) — Generate JavaScript code
- [server](server.md) — Serve HTML pages
