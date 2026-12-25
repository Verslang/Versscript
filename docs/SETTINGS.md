# Settings & Configuration

Versscript has a powerful multi-level configuration system that controls how scripts behave. Settings can be defined in multiple places, with higher-priority sources overriding lower ones.

## Priority Hierarchy (highest → lowest)

| Priority | Source | File/Syntax |
|----------|--------|-------------|
| 1 (highest) | CLI flags | `verss run script.vs -commentMode:javascript` |
| 2 | Script settings block | `<settings: key=value>` in source |
| 3 | Project config (.vconf) | `versscript.vconf` or `versscript.vsettings` |
| 4 | Project manifest | `verscript_config.json` |
| 5 (lowest) | User global config | `~/.versscript/config.vconf` |

---

## 1. Script Settings Block (`<settings:>`)

Inline settings that apply to a single script file. Place at the top of your `.vs` file.

> **Optional since 2.0.** Without a settings block the script still runs with defaults
> (comment style detected automatically) and Versscript prints:
> a warning such as `no <settings:> block in script.vs - running with enforced defaults`. Use `-nowarn` to silence it or
> `--werror` to make it fail. Unknown keys and bad values are reported as warnings with a
> "did you mean" suggestion. The multi-line form is also accepted:
>
> ```
> <settings:>
>     commentMode = javascript
>     strictMode = true
> </settings:>
> ```

### Syntax

```versscript
<settings: key=value>
<settings: key1=value1, key2=value2>
```

Or with colon separator:

```versscript
<settings: key:value>
```

### Available Settings

| Setting | Values | Default | Description |
|---------|--------|---------|-------------|
| `commentMode` | `versscript`, `javascript`, `python`, `lua`, `c`, `hash` | `versscript` | Which comment syntax to use |
| `CommentMode` | Same as above | Same | Case-insensitive alias |
| `strictMode` | `true`, `false` | `false` | Enable strict type checking |
| `devMode` | `true`, `false` | `false` | Enable development mode (extra logging) |
| `runtime` | `mutable`, `locked` | `mutable` | Whether the runtime can be modified |
| `functions` | `mutable`, `immutable` | `mutable` | Whether functions can be redefined |
| `ram` | Number (MB) | `256` | Memory limit for ram module |
| `instances` | `single`, `parallel` | `single` | Instance execution mode |
| `maxIterations` | Number | `1000000` | Loop iteration safety limit |
| `SecurityMode` | `Normal`, `Strict` | `Normal` | Security enforcement level |
| `profile` | `dev`, `server`, `secure`, `production` | None | Apply a preset profile |

### Comment Modes

The `commentMode` setting changes which comment syntax the lexer recognizes:

| Mode | Line Comment | Block Comment |
|------|-------------|---------------|
| `versscript` | `§ comment` | None |
| `javascript` / `c` | `// comment` | `/* block */` |
| `python` / `hash` | `# comment` | None |
| `lua` | `-- comment` | `--[[ block ]]` |

### Examples

```versscript
§ Default Versscript mode
<settings: commentMode=versscript>

§ This is a section comment
println("Hello")
```

```versscript
// JavaScript-style comments
<settings: commentMode=javascript>

// Line comment
/* Block comment */
println("Hello")
```

```versscript
# Python-style comments
<settings: commentMode=python>

# This is a comment
println("Hello")
```

```versscript
// Strict production mode
<settings: commentMode=javascript, strictMode=true, runtime=locked>

const API_KEY = "abc123"
// API_KEY = "new"  ← would fail in strict mode
```

---

## 2. Project Configuration (`.vconf`)

Project-level settings stored in `versscript.vconf` (or `versscript.vsettings`). Versscript automatically searches for this file starting from the script's directory, walking up to 10 parent directories.

### Syntax

```ini
# This is a comment
; This is also a comment

# Simple key=value
commentMode=javascript
strictMode=true
devMode=false
ram=512

# Block syntax for grouped settings
performance {
    monitor=true
    maxIterations=5000000
}

network {
    tcp=true
    timeout=30000
}

# Permissions directive
Permissions: file.read file.write net.http

# Profile directive (applies a preset)
profile:server
```

### Block Syntax

Blocks create dotted key names automatically:

```ini
database {
    host=localhost
    port=5432
    name=myapp
}
```

This is equivalent to:

```ini
database.host=localhost
database.port=5432
database.name=myapp
```

### File Search Order

When you run `verss run my/project/main.vs`, Versscript searches for config files:

1. `my/project/versscript.vconf`
2. `my/project/versscript.vsettings`
3. `my/versscript.vconf`
4. `my/versscript.vsettings`
5. `versscript.vconf`
6. `versscript.vsettings`
7. ... (up to 10 levels)

---

## 3. Project Manifest (`verscript_config.json`)

A JSON file that defines project metadata. Versscript extracts specific fields from it:

```json
{
    "name": "my-project",
    "version": "1.0.0",
    "main": "main.vs",
    "commentMode": "javascript"
}
```

### Recognized Fields

| Field | Maps To | Description |
|-------|---------|-------------|
| `name` | `project.name` | Project name |
| `version` | `project.version` | Project version |
| `main` | `project.main` | Entry point file |
| `commentMode` | `CommentMode` setting | Comment syntax mode |

### Accessing in Scripts

```versscript norun
<settings: commentMode=javascript>

println(project.name)        // "my-project"
println(project.version)     // "1.0.0"
println(project.main)        // "main.vs"
println(project.configPath)  // "/path/to/verscript_config.json"
```

---

## 4. Environment Variables (`.env`)

Versscript automatically loads `.env` files found alongside `versscript.vconf`:

```env
# .env file
DATABASE_URL=postgres://localhost:5432/mydb
API_KEY=sk-abc123
DEBUG=true
PORT=3000
```

### Accessing in Scripts

```versscript
<settings: commentMode=javascript>

println(env.get("DATABASE_URL"))  // "postgres://localhost:5432/mydb"
println(env.get("API_KEY"))       // "sk-abc123"
println(env.has("DEBUG"))         // true
println(env.keys())               // ["DATABASE_URL", "API_KEY", "DEBUG", "PORT"]

// Falls back to system environment variables
println(env.get("PATH"))          // system PATH
```

---

## 5. CLI Overrides

Override any setting from the command line with `-key:value`:

```bash
# Override comment mode
verss run main.vs -commentMode:javascript

# Override multiple settings
verss run main.vs -strictMode:true -ram:1024 -profile:production

# Override with development mode
verss run main.vs -devMode:true
```

CLI overrides have the **highest priority** and override everything else.

---

## 6. Profiles

Profiles are named presets that apply multiple settings at once.

### Available Profiles

| Profile | Settings Applied |
|---------|-----------------|
| `dev` / `development` | `runtime=mutable`, `functions=mutable`, `devMode=true`, permissions overridden |
| `server` | `instances=parallel`, `performance.monitor=true`, `network.tcp=true` |
| `secure` | `SecurityMode=Strict`, `Permissions=Strict` |
| `production` | `runtime=locked`, `functions=immutable`, `SecurityMode=Strict` |

### Using Profiles

In `.vconf`:
```ini
profile:server
```

In `<settings:>`:
```versscript
<settings: profile=server>
```

From CLI:
```bash
verss run server.vs -profile:server
```

---

## 7. Permissions

Permissions control access to system resources. They can be set in `.vconf` or `<settings:>`:

### In `.vconf`
```ini
Permissions: file.read file.write net.http
```

### Permission Categories

| Permission | Grants Access To |
|------------|-----------------|
| `file.read` | Read files from disk |
| `file.write` | Write files to disk |
| `file.delete` | Delete files |
| `file.execute` | Execute files |
| `net.http` | HTTP requests through `import http` |
| `net.tcp.connect`, `net.tcp.listen`, `net.udp` | Sockets and servers |
| `net.download` | Download files |
| `sys.clipboard.read`, `sys.clipboard.write` | System clipboard access |
| `input.keyboard`, `input.mouse` | Reading and simulating input |

| `process.exec` | Running programs (`shell`, `exec`, `system`, `process`) |
| `cpp` | Loading native DLLs (`cpp.load`) |

See [Permissions](permissions.md) for the full list.

### Wildcards

```ini
# Allow everything
Permissions: allow *

# Deny everything
Permissions: deny *

# Allow specific categories
Permissions: file.read file.write net.http
```

---

## 8. User Global Config

System-wide settings stored in `~/.versscript/config.vconf`:

- **Windows**: `%USERPROFILE%\.versscript\config.vconf`
- **macOS/Linux**: `~/.versscript/config.vconf`

This file uses the same `.vconf` syntax and applies to ALL scripts as the lowest-priority default.

```ini
# ~/.versscript/config.vconf
commentMode=javascript
devMode=true

Permissions: file.read file.write
```

---

## Complete Example

```ini
# versscript.vconf — Project configuration
commentMode=javascript
strictMode=false

# Use server profile
profile:server

# RAM allocation
ram=512

# Performance settings
performance {
    monitor=true
    maxIterations=10000000
}

# Permissions
Permissions: file.read file.write net.http net.tcp
```

```versscript norun
// main.vs — Uses project settings + inline overrides
<settings: devMode=true>

// commentMode is "javascript" from .vconf
// devMode is "true" from inline settings (overrides .vconf)
// profile "server" is applied from .vconf

import server
import html

var app = server.create(3000)

server.route(app, "GET", "/", func(req) {
    return {status: 200, body: "Hello, VersOS!"}
})

server.listen(app)
```
