# js Module

Generate JavaScript code programmatically.

```versscript
import js
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `js.function(name, params, body)` | `string` | Named function |
| `js.arrow(params, body)` | `string` | Arrow function |
| `js.var(name, value)` | `string` | `let` variable declaration |
| `js.constant(name, value)` | `string` | `const` declaration |
| `js.addEventListener(el, event, code)` | `string` | Event listener code |
| `js.querySelector(selector)` | `string` | `document.querySelector()` call |
| `js.querySelectorAll(selector)` | `string` | `document.querySelectorAll()` call |
| `js.getElementById(id)` | `string` | `document.getElementById()` call |
| `js.fetch(url, options?)` | `string` | `fetch()` API call code |
| `js.console(method, args)` | `string` | `console.log()` / `.error()` etc. |
| `js.class(name, methods)` | `string` | ES6 class definition |
| `js.iife(body)` | `string` | Immediately invoked function expression |
| `js.domReady(code)` | `string` | `DOMContentLoaded` wrapper |
| `js.stringify(value)` | `string` | `JSON.stringify()` call |
| `js.import(module, names?)` | `string` | ES module import |
| `js.export(name, isDefault?)` | `string` | ES module export |
| `js.async(name, params, body)` | `string` | Async function |
| `js.minify(code)` | `string` | Minify JavaScript |
| `js.codeblock(code)` | `string` | Wrap in `<script>` tag |

## Examples

### Generating functions
```versscript
import js

var fn = js.function("greet", ["name"], "return 'Hello, ' + name;")
println(fn)
§ function greet(name) { return 'Hello, ' + name; }

var arrow = js.arrow(["x", "y"], "x + y")
println(arrow)
§ (x, y) => x + y
```

### DOM manipulation code
```versscript
import js

var code = js.domReady(
    js.querySelector(".btn") +
    js.addEventListener("btn", "click", "alert('Clicked!')")
)
println(code)
```

### ES6 class
```versscript
import js

var cls = js.class("Animal", [
    { name: "constructor", params: ["name"], body: "this.name = name;" },
    { name: "speak", params: [], body: "return this.name + ' speaks';" }
])
println(cls)
```

### Module imports/exports
```versscript
import js

println(js.import("react", ["useState", "useEffect"]))
println(js.export("App", true))
```

## See Also

- [html](html.md) — Generate HTML content
- [css](css.md) — Generate CSS styles
