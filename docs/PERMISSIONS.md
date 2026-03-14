# Versscript Permissions Reference

## Overview

Versscript includes a permission system that allows scripts to declare and control what system resources they can access. This provides security sandboxing for untrusted scripts.

## Usage

```versscript
Permissions {
    allow fileRead
    allow fileWrite
    deny exec
    deny network
}
```

## Permission Categories

### File System
| Permission | Description |
|------------|-------------|
| `fileRead` | Read files from disk |
| `fileWrite` | Write files to disk |
| `fileDelete` | Delete files |
| `fileList` | List directory contents |
| `fileMkdir` | Create directories |
| `fileCopy` | Copy files |
| `fileMove` | Move/rename files |
| `fileStat` | Get file metadata |
| `fileAppend` | Append to files |

### Network
| Permission | Description |
|------------|-------------|
| `network` | General network access |
| `httpGet` | HTTP GET requests |
| `httpPost` | HTTP POST requests |
| `httpPut` | HTTP PUT requests |
| `httpDelete` | HTTP DELETE requests |
| `httpFetch` | HTTP fetch with options |
| `websocket` | WebSocket connections |
| `dns` | DNS resolution |
| `net.download` | Download files from the internet |

### Server
| Permission | Description |
|------------|-------------|
| `serverCreate` | Create HTTP servers |
| `serverListen` | Start listening |
| `serverRoute` | Add routes |
| `serverStop` | Stop servers |
| `clientConnect` | Client connections |
| `clientSend` | Send data |

### System
| Permission | Description |
|------------|-------------|
| `exec` | Execute system commands |
| `env` | Access environment variables |
| `processInfo` | Process information |
| `exit` | Exit the process |
| `sleep` | Sleep/delay |
| `platform` | OS platform info |

### Database
| Permission | Description |
|------------|-------------|
| `dbRead` | Read from database |
| `dbWrite` | Write to database |
| `dbDelete` | Delete from database |
| `dbKeys` | List database keys |
| `dbClear` | Clear database |
| `dbSave` | Save database to disk |
| `dbLoad` | Load database from disk |

### Crypto
| Permission | Description |
|------------|-------------|
| `cryptoHash` | Hashing functions |
| `cryptoRandom` | Random generation |
| `cryptoUuid` | UUID generation |

### Memory
| Permission | Description |
|------------|-------------|
| `memoryAlloc` | Allocate memory blocks |
| `memoryFree` | Free memory blocks |
| `memoryRead` | Read from memory |
| `memoryWrite` | Write to memory |

### Instances
| Permission | Description |
|------------|-------------|
| `instanceCreate` | Create new instances |
| `instanceStop` | Stop instances |
| `instanceList` | List running instances |
| `instanceJoin` | Wait for instances |

### Module System
| Permission | Description |
|------------|-------------|
| `moduleLoad` | Load modules |
| `import` | Import files/modules |

### Runtime
| Permission | Description |
|------------|-------------|
| `runtimeModify` | Modify functions at runtime |
| `runtimeDelete` | Delete variables at runtime |
| `eval` | Evaluate code strings |

---

## Special Permissions

| Permission | Description |
|------------|-------------|
| `all` | Grant all permissions |
| `none` | Deny all permissions |

```versscript
§ Grant everything
Permissions {
    allow all
}

§ Deny everything, then whitelist
Permissions {
    deny all
    allow fileRead
    allow println
}
```

---

## Settings Block Permissions

The modern way to declare permissions is via the `<settings:>` block:

```versscript
<settings:
  CommentMode: "double-slash"
  Permissions: net.download, file.execute, file.read
>
```

### Modern Permission Names (settings block)

| Permission | Description |
|------------|-------------|
| `file.read` | Read files |
| `file.write` | Write files |
| `file.delete` | Delete files |
| `file.execute` | Execute/run files |
| `file` | All file operations |
| `net.http` | HTTP requests |
| `net.download` | Download files from internet |
| `net.tcp` | TCP connections |
| `net.websocket` | WebSocket connections |
| `net` | All network operations |
| `sys.exec` | Execute system commands |
| `sys.env` | Environment variables |
| `sys` | All system operations |
| `db` | All database operations |
| `crypto` | All crypto operations |
| `server` | All server operations |
| `memory` | All memory operations |
| `ui.window` | Create windows |
| `ui.dialog` | Show dialogs |
| `*` | All permissions |

### Native Builtins That Require Permissions

| Function | Required Permission |
|----------|-------------------|
| `download(url, path)` | `net.download` |
| `run(filePath)` | `file.execute` |
| `open(filePath)` | `file.execute` |
| `exec(command)` | `sys.exec` |

---

## Community Module Requirements

All community modules (`vs_modules/`) **must** include a `<settings:>` block. Modules without a settings block will fail to load with an error.

```versscript
// vs_modules/@author/mymodule/main.vs
<settings:
  CommentMode: "double-slash"
  Permissions: file.read
  Description: "My utility module"
>

exports.hello = func() {
    return "Hello from community module!"
}
```

---

## Dev Mode

When running with `--dev` flag, all permissions are automatically granted:

```bash
verss run --dev script.vs
```

---

## Sandbox

In addition to permissions, the sandbox system controls:

- **Allowed paths** — Restrict file access to specific directories
- **Allowed hosts** — Restrict network access to specific hosts
- **Allowed commands** — Restrict which system commands can be executed
- **Max iterations** — Limit loop iterations to prevent infinite loops
- **Resource limits** — Memory and CPU usage limits

---

## Settings Override

Permissions can be affected by the settings hierarchy:
1. Script `Permissions {}` block
2. `.vconf` or `verscript_config.json` project settings
3. CLI `--dev` flag (grants all permissions)
