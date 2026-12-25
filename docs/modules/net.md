# net Module

Network utilities — HTTP requests, file downloads, and network diagnostics.

> **Permission:** every request needs a `net` permission (`net.http`, `net.download`, ...); `net.resolve` needs `allow net`.

```versscript
import net
```

## Functions

| Function | Returns | Description |
|----------|---------|-------------|
| `net.get(url)` | `string` | HTTP GET request, returns response body |
| `net.post(url, body)` | `string` | HTTP POST request with body string |
| `net.download(url, path)` | `bool` | Download file from URL to local path |
| `net.ping(host)` | `bool` | Ping a host, returns true if reachable |
| `net.ip()` | `string` | Get local IP address |
| `net.hostname()` | `string` | Get local hostname |

## Examples

### HTTP requests
```versscript
import net

var data = net.get("https://httpbin.org/get")
println(data)

var response = net.post("https://httpbin.org/post", "name=vers")
println(response)
```

### Downloading files
```versscript
import net

var ok = net.download("https://example.com/file.zip", "downloads/file.zip")
if (ok) {
    println("Download complete!")
}
```

### Network diagnostics
```versscript
import net

println("Hostname: " + net.hostname())
println("IP: " + net.ip())

if (net.ping("google.com")) {
    println("Google is reachable")
}
```

## See Also

- [http](http.md) — Higher-level HTTP module with `fetch()`
- [server](server.md) — HTTP server creation
