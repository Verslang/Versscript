# http Module

HTTP client for making web requests. Uses PowerShell `Invoke-WebRequest` on Windows and `curl` on Linux/macOS.

> **Permission:** `http.get`, `http.post` and `http.fetch` need `Permissions { allow net.http }` (or `allow net`).

```versscript
import http
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `http.get(url)` | `object` | HTTP GET request. Returns `{url, status, body, headers}` |
| `http.post(url, body)` | `object` | HTTP POST request. Returns `{url, status, body}` |
| `http.fetch(url, options?)` | `object` | Flexible fetch API. Returns `{url, ok, status, body}` |

## Examples

### Simple GET request
```versscript
import http

var response = http.get("https://api.github.com/zen")
println(response.body)
```

### POST with JSON body
```versscript
import http

var data = '{"name": "Versscript", "version": "1.0"}'
var response = http.post("https://httpbin.org/post", data)
println(response.body)
```

### Fetching API data
```versscript
import http
import json

var response = http.get("https://api.github.com/repos/octocat/Hello-World")
var repo = json.parse(response.body)
println("Stars: " + repo.stargazers_count)
```

## See Also

- [net](net.md) — Lower-level networking (download, ping, IP)
- [server](server.md) — Creating HTTP servers
