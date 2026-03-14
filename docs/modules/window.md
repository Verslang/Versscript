# window Module

Graphical user interface — create windows, dialogs, forms, and desktop notifications.

> **Requires**: `gui` permission in settings.json

```versscript
import window
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `window.create(options)` | `object` | Create an HTML window (browser --app mode) |
| `window.alert(msg)` | `null` | Show alert dialog |
| `window.confirm(msg)` | `bool` | Show yes/no confirmation dialog |
| `window.prompt(msg, default?)` | `string` | Show text input dialog |
| `window.select(msg, choices)` | `string` | Show dropdown selection dialog |
| `window.fileDialog(type?, filter?)` | `string` | Open file picker (`"open"` or `"save"`) |
| `window.folderDialog(msg?)` | `string` | Open folder picker |
| `window.colorPicker()` | `string` | OS color picker, returns hex color |
| `window.list(title, items)` | `string` | Show selectable list dialog |
| `window.form(title, fields)` | `object` | Show multi-field form dialog |
| `window.progress(title, max)` | `object` | Show progress bar window |
| `window.table(title, data)` | `null` | Show data as a table dialog |
| `window.notification(title, msg)` | `null` | Show OS desktop notification |
| `window.app(options)` | `object` | Create a persistent app window |

## Window Object Methods

When you call `window.create(options)`, you get a window object with:

| Method | Returns | Description |
|--------|---------|-------------|
| `win.show()` | `null` | Show the window |
| `win.setTitle(title)` | `null` | Update title bar |
| `win.setSize(w, h)` | `null` | Resize window |
| `win.setHtml(html)` | `null` | Set HTML content |
| `win.loadFile(path)` | `null` | Load HTML file |
| `win.on(event, handler)` | `null` | Listen for events (`"close"`, etc.) |
| `win.close()` | `null` | Close the window |

## Create Options

```versscript
{
    title: "My Window",
    width: 800,
    height: 600,
    html: "<h1>Hello</h1>"
}
```

## Examples

### Simple dialogs
```versscript
import window

window.alert("Hello from Versscript!")

if (window.confirm("Continue?")) {
    var name = window.prompt("Enter your name:")
    window.alert("Hello, " + name + "!")
}
```

### File picker
```versscript
import window

var file = window.fileDialog("open", "*.vs")
if (file != null) {
    println("Selected: " + file)
}
```

### Color picker
```versscript
import window

var color = window.colorPicker()
println("Chosen color: " + color)  § e.g. #FF5500
```

### Multi-field form
```versscript
import window

var result = window.form("Settings", [
    { name: "username", label: "Username" },
    { name: "email", label: "Email" },
    { name: "theme", label: "Theme" }
])
println("Username: " + result.username)
println("Email: " + result.email)
```

### Notification
```versscript
import window

window.notification("Build Complete", "Your script compiled successfully!")
```

### Creating a window with HTML
```versscript
import window

var win = window.create({
    title: "My App",
    width: 600,
    height: 400,
    html: "<h1>Welcome</h1><p>This is a Versscript window.</p>"
})
win.show()
```

### Progress bar
```versscript
import window

var bar = window.progress("Processing", 100)
for (var i = 0; i <= 100; i++) {
    § ... do work ...
    bar.update(i)
}
bar.close()
```

## See Also

- [html](html.md) — Generate HTML content
- [css](css.md) — Generate CSS styles
