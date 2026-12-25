<settings: commentMode=javascript>
// Running programs, the http client and native DLLs need a permission.
// expect-output: shell: process.exec
// expect-output: exec: process.exec
// expect-output: system: process.exec
// expect-output: process: process.exec
// expect-output: http: net.http
// expect-output: cpp: cpp
// expect-output: granted: hi
func denied(label, f) {
    try { f(); println(label + ": NOT GATED") }
    catch (e) {
        var msg = toString(e)
        if (contains(msg, "process.exec")) { println(label + ": process.exec") }
        else if (contains(msg, "net.http")) { println(label + ": net.http") }
        else if (contains(msg, "cpp")) { println(label + ": cpp") }
        else { println(label + ": other error " + msg) }
    }
}
denied("shell", () => shell.exec("echo hi"))
denied("exec", () => exec.exec("echo hi"))
denied("system", () => system.exec("echo hi"))
denied("process", () => process.execCapture("echo hi"))
denied("http", () => http.get("http://127.0.0.1:9/"))
denied("cpp", () => cpp.load("nothing.dll"))
Permissions { allow process.exec }
println("granted: " + trim(shell.exec("echo hi")))
