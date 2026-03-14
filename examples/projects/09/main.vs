<settings: commentMode=javascript>
// Project 09: File Manager (CLI)
import file
import path
import json
import os

var cwd = os.cwd()

func formatSize(bytes) {
    if (bytes < 1024) { return toString(bytes) + " B" }
    if (bytes < 1048576) { return toString(math.round(bytes / 1024)) + " KB" }
    return toString(math.round(bytes / 1048576)) + " MB"
}

func listDir(dir) {
    var items = file.list(dir)
    println("")
    println("  Directory: " + dir)
    println("  " + string.repeat("-", 60))
    println("  " + string.padEnd("Name", 30) + string.padEnd("Size", 12) + "Type")
    println("  " + string.repeat("-", 60))
    foreach (item in items) {
        var fullPath = dir + "/" + item
        var info = file.info(fullPath)
        var sizeStr = info.isDirectory ? "<DIR>" : formatSize(info.size)
        var typeStr = info.isDirectory ? "Folder" : path.ext(item)
        println("  " + string.padEnd(item, 30) + string.padEnd(sizeStr, 12) + typeStr)
    }
    println("")
}

func showHelp() {
    println("")
    println("  Commands:")
    println("    ls              List current directory")
    println("    cd <dir>        Change directory")
    println("    cat <file>      Show file contents")
    println("    touch <file>    Create empty file")
    println("    mkdir <dir>     Create directory")
    println("    rm <file>       Delete file")
    println("    cp <src> <dst>  Copy file")
    println("    mv <src> <dst>  Move/rename file")
    println("    size <file>     Show file size")
    println("    find <pattern>  Search for files")
    println("    pwd             Print working directory")
    println("    help            Show this help")
    println("    exit            Quit")
    println("")
}

println("=== Versscript File Manager ===")
println("Type 'help' for commands")

forever {
    var input = prompt(cwd + " > ")
    var parts = string.split(input, " ")
    var cmd = parts[0]

    if (cmd == "exit" || cmd == "quit") {
        println("Goodbye!")
        break
    }

    if (cmd == "help") { showHelp() }
    else if (cmd == "pwd") { println(cwd) }
    else if (cmd == "ls") { listDir(cwd) }
    else if (cmd == "cd") {
        if (length(parts) < 2) { println("Usage: cd <dir>") }
        else {
            var target = parts[1]
            if (target == "..") {
                cwd = path.dirname(cwd)
            } else {
                var newPath = cwd + "/" + target
                if (file.exists(newPath)) { cwd = newPath }
                else { println("Directory not found: " + target) }
            }
        }
    }
    else if (cmd == "cat") {
        if (length(parts) < 2) { println("Usage: cat <file>") }
        else { println(file.read(cwd + "/" + parts[1])) }
    }
    else if (cmd == "touch") {
        if (length(parts) < 2) { println("Usage: touch <file>") }
        else { file.write(cwd + "/" + parts[1], ""); println("Created " + parts[1]) }
    }
    else if (cmd == "mkdir") {
        if (length(parts) < 2) { println("Usage: mkdir <dir>") }
        else { file.mkdir(cwd + "/" + parts[1]); println("Created directory " + parts[1]) }
    }
    else if (cmd == "rm") {
        if (length(parts) < 2) { println("Usage: rm <file>") }
        else { file.delete(cwd + "/" + parts[1]); println("Deleted " + parts[1]) }
    }
    else if (cmd == "cp") {
        if (length(parts) < 3) { println("Usage: cp <src> <dst>") }
        else { file.copy(cwd + "/" + parts[1], cwd + "/" + parts[2]); println("Copied.") }
    }
    else if (cmd == "mv") {
        if (length(parts) < 3) { println("Usage: mv <src> <dst>") }
        else { file.move(cwd + "/" + parts[1], cwd + "/" + parts[2]); println("Moved.") }
    }
    else if (cmd == "size") {
        if (length(parts) < 2) { println("Usage: size <file>") }
        else {
            var info = file.info(cwd + "/" + parts[1])
            println(formatSize(info.size))
        }
    }
    else if (cmd == "find") {
        if (length(parts) < 2) { println("Usage: find <pattern>") }
        else {
            var items = file.list(cwd)
            foreach (item in items) {
                if (string.contains(item, parts[1])) {
                    println("  " + item)
                }
            }
        }
    }
    else { println("Unknown command: " + cmd + ". Type 'help' for commands.") }
}
