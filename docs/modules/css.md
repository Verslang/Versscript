# css Module

Generate CSS styles and rules programmatically.

```versscript
import css
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `css.rule(selector, props)` | `string` | CSS rule block |
| `css.build(rules)` | `string` | Combine multiple rules into stylesheet |
| `css.media(query, rules)` | `string` | `@media` query block |
| `css.keyframes(name, frames)` | `string` | `@keyframes` animation |
| `css.var(name, value)` | `string` | CSS custom property declaration |
| `css.inline(props)` | `string` | Inline style string |
| `css.import(url)` | `string` | `@import` statement |
| `css.fontFace(family, src)` | `string` | `@font-face` rule |
| `css.gradient(type, colors)` | `string` | CSS gradient value |
| `css.rgba(r, g, b, a)` | `string` | `rgba()` color value |
| `css.hsl(h, s, l)` | `string` | `hsl()` color value |
| `css.minify(css)` | `string` | Minify CSS string |
| `css.codeblock(code)` | `string` | Wrap CSS in `<style>` for embedding |

## Examples

### Building a stylesheet
```versscript
import css

var styles = css.build([
    css.rule("body", {
        margin: "0",
        fontFamily: "Arial, sans-serif",
        background: "#f5f5f5"
    }),
    css.rule(".container", {
        maxWidth: "1200px",
        margin: "0 auto",
        padding: "20px"
    }),
    css.rule("h1", {
        color: "#333",
        fontSize: "2em"
    })
])
file.write("styles.css", styles)
```

### Media queries
```versscript
import css

var responsive = css.media("max-width: 768px",
    css.rule(".container", {
        padding: "10px",
        fontSize: "14px"
    })
)
println(responsive)
```

### Animations
```versscript
import css

var fadeIn = css.keyframes("fadeIn", {
    from: { opacity: "0" },
    to: { opacity: "1" }
})
println(fadeIn)
```

### Colors and gradients
```versscript
import css

println(css.rgba(255, 100, 50, 0.8))
println(css.hsl(210, 100, 50))
println(css.gradient("linear", ["#ff0000", "#0000ff"]))
```

## See Also

- [html](html.md) — Generate HTML content
- [js](js.md) — Generate JavaScript code
