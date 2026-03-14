<settings: commentMode=javascript>
// Project 33: Mini Shell
import os
import file
import string as str
import path
import time
import json

var cwd = os.cwd()
var history = []
var aliases = { ll: "ls -l", cls: "clear", ...: "cd .." }
var env = { USER: "versscript", SHELL: "vsh", HOME: cwd }

func expandAliases(input) {
    var parts = str.split(input, " ")
    if (aliases[parts[0]] != null) {
        return aliases[parts[0]] + " " + str.join(parts.slice(1), " ")
    }
    return input
}

println("╔══════════════════════════════╗")
println("║    Versscript Shell (vsh)    ║")
println("╚══════════════════════════════╝")
println("Type 'help' for commands")

forever {
    var input = prompt("\x1b[36mvsh\x1b[0m:\x1b[34m" + cwd + "\x1b[0m$ ")
    if (str.trim(input) == "") { continue }

    history = history.concat([input])
    input = expandAliases(input)
    var parts = str.split(input, " ")
    var cmd = parts[0]
    var args = parts.slice(1)

    if (cmd == "exit") { println("Goodbye!"); break }

    else if (cmd == "help") {
        println("Built-in commands:")
        println("  cd <dir>      Change directory")
        println("  ls            List files")
        println("  pwd           Print working directory")
        println("  echo <text>   Print text")
        println("  cat <file>    Display file")
        println("  touch <file>  Create file")
        println("  mkdir <dir>   Create directory")
        println("  rm <file>     Delete file")
        println("  cp <s> <d>    Copy file")
        println("  mv <s> <d>    Move file")
        println("  env           Show environment")
        println("  export K=V    Set env variable")
        println("  alias K=V     Set alias")
        println("  history       Command history")
        println("  clear         Clear screen")
        println("  whoami        Current user")
        println("  date          Current date/time")
        println("  wc <file>     Word count")
        println("  head <file>   First 10 lines")
        println("  grep <pat> <file>  Search in file")
    }

    else if (cmd == "cd") {
        if (length(args) == 0) { cwd = env.HOME }
        else if (args[0] == "..") { cwd = path.dirname(cwd) }
        else {
            var target = cwd + "/" + args[0]
            if (file.exists(target)) { cwd = target }
            else { println("vsh: cd: " + args[0] + ": No such directory") }
        }
    }

    else if (cmd == "ls") {
        var items = file.list(cwd)
        foreach (item in items) { println("  " + item) }
    }
    else if (cmd == "pwd") { println(cwd) }
    else if (cmd == "echo") { println(str.join(args, " ")) }
    else if (cmd == "cat") { println(file.read(cwd + "/" + args[0])) }
    else if (cmd == "touch") { file.write(cwd + "/" + args[0], ""); println("created") }
    else if (cmd == "mkdir") { file.mkdir(cwd + "/" + args[0]); println("created") }
    else if (cmd == "rm") { file.delete(cwd + "/" + args[0]); println("removed") }
    else if (cmd == "cp") { file.copy(cwd + "/" + args[0], cwd + "/" + args[1]) }
    else if (cmd == "mv") { file.move(cwd + "/" + args[0], cwd + "/" + args[1]) }
    else if (cmd == "env") { println(json.stringify(env, 2)) }
    else if (cmd == "export") {
        var kv = str.split(args[0], "=")
        env[kv[0]] = kv[1]
        println(kv[0] + "=" + kv[1])
    }
    else if (cmd == "alias") {
        var kv = str.split(args[0], "=")
        aliases[kv[0]] = kv[1]
    }
    else if (cmd == "history") {
        for (var i = 0; i < length(history); i++) {
            println("  " + toString(i + 1) + "  " + history[i])
        }
    }
    else if (cmd == "clear") { print("\x1b[2J\x1b[H") }
    else if (cmd == "whoami") { println(env.USER) }
    else if (cmd == "date") { println(time.format(time.now(), "YYYY-MM-DD HH:mm:ss")) }
    else if (cmd == "wc") {
        var content = file.read(cwd + "/" + args[0])
        var lines = str.split(content, "\n")
        var words = str.split(content, " ")
        println("  " + toString(length(lines)) + " lines, " + toString(length(words)) + " words, " + toString(length(content)) + " bytes")
    }
    else if (cmd == "head") {
        var content = file.read(cwd + "/" + args[0])
        var lines = str.split(content, "\n")
        var count = math.min(10, length(lines))
        for (var i = 0; i < count; i++) { println(lines[i]) }
    }
    else if (cmd == "grep") {
        var pattern = args[0]
        var content = file.read(cwd + "/" + args[1])
        var lines = str.split(content, "\n")
        foreach (line in lines) {
            if (str.contains(line, pattern)) { println("  " + line) }
        }
    }
    else { println("vsh: " + cmd + ": command not found") }
}
