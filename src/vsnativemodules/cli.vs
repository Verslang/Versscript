// ============================================================================
// Versscript Native Module — cli
// CLI Application Builder — arg parsing, colors, prompts, progress bars
//
// Usage:
//   import cli
//
//   var app = cli.create("myapp", "1.0.0", "A cool CLI tool")
//   app.command("greet", "Greet someone", func(args) {
//       cli.print(cli.color("Hello, " + args.name + "!", "green"))
//   }).option("name", "n", "Name to greet", "World")
//   app.run(sys.args)
// ============================================================================

<settings: commentMode=javascript>

// ---- ANSI color codes ----
var colors = {
    reset: "\x1b[0m",
    bold: "\x1b[1m",
    dim: "\x1b[2m",
    italic: "\x1b[3m",
    underline: "\x1b[4m",
    blink: "\x1b[5m",
    inverse: "\x1b[7m",
    strikethrough: "\x1b[9m",
    // Foreground
    black: "\x1b[30m",
    red: "\x1b[31m",
    green: "\x1b[32m",
    yellow: "\x1b[33m",
    blue: "\x1b[34m",
    magenta: "\x1b[35m",
    cyan: "\x1b[36m",
    white: "\x1b[37m",
    gray: "\x1b[90m",
    // Background
    bgBlack: "\x1b[40m",
    bgRed: "\x1b[41m",
    bgGreen: "\x1b[42m",
    bgYellow: "\x1b[43m",
    bgBlue: "\x1b[44m",
    bgMagenta: "\x1b[45m",
    bgCyan: "\x1b[46m",
    bgWhite: "\x1b[47m"
}

// Color a string
var color = func(text, col) {
    if (hasProperty(colors, col)) {
        return colors[col] + text + colors.reset
    }
    return text
}

// Bold text
var bold = func(text) {
    return colors.bold + text + colors.reset
}

// Dim text
var dim = func(text) {
    return colors.dim + text + colors.reset
}

// Underline text
var underline = func(text) {
    return colors.underline + text + colors.reset
}

// Rainbow text
var rainbow = func(text) {
    var cols = ["red", "yellow", "green", "cyan", "blue", "magenta"]
    var result = ""
    for (var i = 0; i < length(text); i++) {
        result = result + colors[cols[i % length(cols)]] + text[i]
    }
    return result + colors.reset
}

// ---- Progress Bar ----
class ProgressBar {
    init(total, options) {
        this.total = total
        this.current = 0
        this.width = options != null && options.width != null ? options.width : 40
        this.complete = options != null && options.complete != null ? options.complete : "█"
        this.incomplete = options != null && options.incomplete != null ? options.incomplete : "░"
        this.prefix = options != null && options.prefix != null ? options.prefix : ""
    }

    update(value) {
        this.current = value
        this.render()
    }

    increment(amount) {
        if (amount == null) { amount = 1 }
        this.current = this.current + amount
        if (this.current > this.total) { this.current = this.total }
        this.render()
    }

    render() {
        var percent = this.current / this.total
        var filled = math.floor(percent * this.width)
        var empty = this.width - filled
        var bar = ""
        for (var i = 0; i < filled; i++) { bar = bar + this.complete }
        for (var i = 0; i < empty; i++) { bar = bar + this.incomplete }
        var pct = math.floor(percent * 100)
        var line = "\r" + this.prefix + " [" + bar + "] " + toString(pct) + "% (" + toString(this.current) + "/" + toString(this.total) + ")"
        sys.write(line)
        if (this.current >= this.total) { print("") }
    }
}

var progressBar = func(total, options) {
    return new ProgressBar(total, options)
}

// ---- Spinner ----
class Spinner {
    init(text, style) {
        this.text = text != null ? text : "Loading..."
        this.frames = ["⠋", "⠙", "⠹", "⠸", "⠼", "⠴", "⠦", "⠧", "⠇", "⠏"]
        if (style == "dots") { this.frames = ["⣾", "⣽", "⣻", "⢿", "⡿", "⣟", "⣯", "⣷"] }
        else if (style == "line") { this.frames = ["-", "\\", "|", "/"] }
        else if (style == "arrows") { this.frames = ["←", "↖", "↑", "↗", "→", "↘", "↓", "↙"] }
        this.frameIdx = 0
        this.running = false
    }

    tick() {
        var frame = this.frames[this.frameIdx % length(this.frames)]
        sys.write("\r" + frame + " " + this.text)
        this.frameIdx = this.frameIdx + 1
    }

    stop(finalText) {
        this.running = false
        if (finalText != null) {
            print("\r" + color("✓", "green") + " " + finalText)
        } else {
            print("")
        }
    }

    fail(failText) {
        this.running = false
        print("\r" + color("✗", "red") + " " + (failText != null ? failText : this.text))
    }
}

var spinner = func(text, style) {
    return new Spinner(text, style)
}

// ---- Table rendering ----
var table = func(data, options) {
    if (length(data) == 0) { return "" }
    
    var cols = keys(data[0])
    var widths = {}
    
    // Header widths
    for (var i = 0; i < length(cols); i++) {
        widths[cols[i]] = length(cols[i])
    }
    
    // Data widths
    for (var i = 0; i < length(data); i++) {
        for (var j = 0; j < length(cols); j++) {
            var w = length(toString(data[i][cols[j]]))
            if (w > widths[cols[j]]) { widths[cols[j]] = w }
        }
    }
    
    // Build separator
    var sep = "+"
    for (var i = 0; i < length(cols); i++) {
        sep = sep + "-"
        for (var j = 0; j < widths[cols[i]]; j++) { sep = sep + "-" }
        sep = sep + "-+"
    }
    
    // Build header
    var header = "|"
    for (var i = 0; i < length(cols); i++) {
        var cell = " " + bold(cols[i])
        var padding = widths[cols[i]] - length(cols[i])
        for (var j = 0; j < padding; j++) { cell = cell + " " }
        header = header + cell + " |"
    }
    
    var result = sep + "\n" + header + "\n" + sep + "\n"
    
    // Build rows
    for (var i = 0; i < length(data); i++) {
        var row = "|"
        for (var j = 0; j < length(cols); j++) {
            var val = toString(data[i][cols[j]])
            var cell = " " + val
            var padding = widths[cols[j]] - length(val)
            for (var k = 0; k < padding; k++) { cell = cell + " " }
            row = row + cell + " |"
        }
        result = result + row + "\n"
    }
    result = result + sep
    
    print(result)
    return result
}

// ---- Command class ----
class Command {
    init(name, description, handler) {
        this.name = name
        this.description = description
        this.handler = handler
        this.options = []
        this.subcommands = []
        this.aliases = []
    }

    option(name, short, description, defaultValue) {
        this.options.push({
            name: name,
            short: short,
            description: description,
            defaultValue: defaultValue
        })
        return this
    }

    alias(name) {
        this.aliases.push(name)
        return this
    }

    subcommand(name, description, handler) {
        var sub = new Command(name, description, handler)
        this.subcommands.push(sub)
        return sub
    }
}

// ---- Arg parser ----
var parseArgs = func(args, options) {
    var parsed = { _positional: [] }
    
    // Set defaults
    for (var i = 0; i < length(options); i++) {
        parsed[options[i].name] = options[i].defaultValue
    }
    
    var i = 0
    while (i < length(args)) {
        var arg = args[i]
        var matched = false
        
        if (arg.startsWith("--")) {
            var name = arg.slice(2)
            var eqIdx = name.indexOf("=")
            if (eqIdx >= 0) {
                parsed[name.slice(0, eqIdx)] = name.slice(eqIdx + 1)
                matched = true
            } else {
                // Check if boolean flag or value
                for (var j = 0; j < length(options); j++) {
                    if (options[j].name == name) {
                        if (i + 1 < length(args) && !args[i + 1].startsWith("-")) {
                            i = i + 1
                            parsed[name] = args[i]
                        } else {
                            parsed[name] = true
                        }
                        matched = true
                        break
                    }
                }
                if (!matched) { parsed[name] = true; matched = true }
            }
        } else if (arg.startsWith("-") && length(arg) == 2) {
            var short = arg[1]
            for (var j = 0; j < length(options); j++) {
                if (options[j].short == short) {
                    if (i + 1 < length(args) && !args[i + 1].startsWith("-")) {
                        i = i + 1
                        parsed[options[j].name] = args[i]
                    } else {
                        parsed[options[j].name] = true
                    }
                    matched = true
                    break
                }
            }
        }
        
        if (!matched) {
            parsed._positional.push(arg)
        }
        i = i + 1
    }
    
    return parsed
}

// ---- CLI App class ----
class CLIApp {
    init(name, version, description) {
        this.name = name
        this.version = version
        this.description = description
        this.commands = []
        this.globalOptions = []
    }

    command(name, description, handler) {
        var cmd = new Command(name, description, handler)
        this.commands.push(cmd)
        return cmd
    }

    option(name, short, description, defaultValue) {
        this.globalOptions.push({
            name: name,
            short: short,
            description: description,
            defaultValue: defaultValue
        })
        return this
    }

    help() {
        print("")
        print(bold(this.name) + " v" + this.version)
        if (this.description != null) { print(dim(this.description)) }
        print("")
        print(bold("USAGE:"))
        print("  " + this.name + " <command> [options]")
        print("")

        if (length(this.commands) > 0) {
            print(bold("COMMANDS:"))
            for (var i = 0; i < length(this.commands); i++) {
                var cmd = this.commands[i]
                var aliases = ""
                if (length(cmd.aliases) > 0) { aliases = " (" + cmd.aliases.join(", ") + ")" }
                print("  " + color(cmd.name, "cyan") + aliases + " - " + cmd.description)
            }
            print("")
        }

        if (length(this.globalOptions) > 0) {
            print(bold("OPTIONS:"))
            for (var i = 0; i < length(this.globalOptions); i++) {
                var opt = this.globalOptions[i]
                var shortFlag = opt.short != null ? "-" + opt.short + ", " : "    "
                print("  " + shortFlag + "--" + opt.name + "  " + dim(opt.description))
            }
            print("")
        }
    }

    run(args) {
        if (args == null || length(args) == 0) {
            this.help()
            return
        }

        var cmdName = args[0]

        // Built-in commands
        if (cmdName == "--help" || cmdName == "-h" || cmdName == "help") {
            this.help()
            return
        }
        if (cmdName == "--version" || cmdName == "-v") {
            print(this.name + " v" + this.version)
            return
        }

        // Find command
        for (var i = 0; i < length(this.commands); i++) {
            var cmd = this.commands[i]
            if (cmd.name == cmdName) {
                var parsedArgs = parseArgs(args.slice(1), cmd.options)
                cmd.handler(parsedArgs)
                return
            }
            // Check aliases
            for (var j = 0; j < length(cmd.aliases); j++) {
                if (cmd.aliases[j] == cmdName) {
                    var parsedArgs = parseArgs(args.slice(1), cmd.options)
                    cmd.handler(parsedArgs)
                    return
                }
            }
        }

        print(color("Unknown command: " + cmdName, "red"))
        this.help()
    }
}

// ---- Prompt / Input helpers ----
var prompt = func(message) {
    sys.write(message + " ")
    return input()
}

var confirm = func(message) {
    var answer = prompt(message + " (y/n)")
    return answer == "y" || answer == "Y" || answer == "yes" || answer == "Yes"
}

var select = func(message, choices) {
    print(message)
    for (var i = 0; i < length(choices); i++) {
        print("  " + color(toString(i + 1), "cyan") + ") " + choices[i])
    }
    var answer = prompt("Choice:")
    var idx = toInt(answer) - 1
    if (idx >= 0 && idx < length(choices)) { return choices[idx] }
    return null
}

var password = func(message) {
    sys.write(message + " ")
    // Simple password input (characters hidden is OS-dependent)
    return input()
}

// ---- Utility ----
var clear = func() {
    sys.write("\x1b[2J\x1b[H")
}

var banner = func(text, ch) {
    if (ch == null) { ch = "=" }
    var line = ""
    for (var i = 0; i < length(text) + 4; i++) { line = line + ch }
    print(line)
    print(ch + " " + bold(text) + " " + ch)
    print(line)
}

// ---- Factory ----
var create = func(name, version, description) {
    return new CLIApp(name, version, description)
}
