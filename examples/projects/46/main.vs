<settings: commentMode=javascript>
// Project 46: Plugin Loader
import file
import json
import string as str

var pluginDir = "plugins"
var plugins = {}
var hooks = {}
var config = { debug: false }

func registerHook(name) {
    if (hooks[name] == null) {
        hooks[name] = []
    }
}

func addHook(hookName, pluginId, callback) {
    if (hooks[hookName] == null) { registerHook(hookName) }
    hooks[hookName] = hooks[hookName].concat([{
        plugin: pluginId,
        handler: callback
    }])
}

func runHook(hookName, data) {
    if (hooks[hookName] == null) { return data }
    var result = data
    foreach (h in hooks[hookName]) {
        result = h.handler(result)
        if (config.debug) {
            println("  [debug] Hook '" + hookName + "' executed by '" + h.plugin + "'")
        }
    }
    return result
}

func loadPlugin(id, definition) {
    if (plugins[id] != null) {
        println("Plugin '" + id + "' is already loaded.")
        return false
    }

    plugins[id] = {
        id: id,
        name: definition.name || id,
        version: definition.version || "1.0.0",
        description: definition.description || "",
        enabled: true,
        hooks: definition.hooks || {}
    }

    // Register plugin hooks
    var hookNames = object.keys(definition.hooks || {})
    foreach (hookName in hookNames) {
        addHook(hookName, id, definition.hooks[hookName])
    }

    println("Loaded plugin: " + plugins[id].name + " v" + plugins[id].version)
    return true
}

func unloadPlugin(id) {
    if (plugins[id] == null) {
        println("Plugin '" + id + "' not found.")
        return
    }

    // Remove hooks
    var hookNames = object.keys(hooks)
    foreach (name in hookNames) {
        hooks[name] = hooks[name].filter(func(h) { return h.plugin != id })
    }

    plugins[id] = null
    println("Unloaded: " + id)
}

// Register core hooks
registerHook("onInit")
registerHook("onMessage")
registerHook("onTransform")
registerHook("onShutdown")
registerHook("onCommand")

// Built-in plugins
loadPlugin("greeter", {
    name: "Greeter Plugin",
    version: "1.0.0",
    description: "Greets users on init",
    hooks: {
        onInit: func(data) {
            println("  👋 Welcome to the Plugin System!")
            return data
        },
        onMessage: func(msg) {
            if (str.lower(msg) == "hello") {
                println("  [Greeter] Hello there!")
            }
            return msg
        }
    }
})

loadPlugin("uppercaser", {
    name: "Uppercase Transform",
    version: "1.1.0",
    description: "Transforms text to uppercase",
    hooks: {
        onTransform: func(text) {
            return str.upper(text)
        }
    }
})

loadPlugin("word-counter", {
    name: "Word Counter",
    version: "1.0.0",
    description: "Counts words in messages",
    hooks: {
        onMessage: func(msg) {
            var words = str.split(msg, " ")
            println("  [WordCounter] " + toString(length(words)) + " words")
            return msg
        }
    }
})

loadPlugin("timestamper", {
    name: "Timestamp Plugin",
    version: "1.0.0",
    description: "Adds timestamps to messages",
    hooks: {
        onTransform: func(text) {
            return "[" + time.format(time.now(), "HH:mm:ss") + "] " + text
        }
    }
})

loadPlugin("reverser", {
    name: "Text Reverser",
    version: "1.0.0",
    description: "Reverses text transformation",
    hooks: {
        onTransform: func(text) {
            var reversed = ""
            for (var i = length(text) - 1; i >= 0; i--) {
                reversed = reversed + str.charAt(text, i)
            }
            return reversed
        }
    }
})

// Run init hooks
println("")
runHook("onInit", {})

println("\n╔═══════════════════════════════╗")
println("║       Plugin Loader           ║")
println("╚═══════════════════════════════╝")
println("")

forever {
    var input = prompt("plugins> ")
    if (input == "exit") {
        runHook("onShutdown", {})
        break
    }

    var parts = str.split(input, " ")
    var cmd = parts[0]

    if (cmd == "list") {
        println("\n  Loaded Plugins:")
        var ids = object.keys(plugins)
        foreach (id in ids) {
            if (plugins[id] == null) { continue }
            var p = plugins[id]
            var status = p.enabled ? "✔" : "✖"
            println("  " + status + " " + string.padEnd(p.name, 25) + string.padEnd("v" + p.version, 10) + p.description)
        }
    }
    else if (cmd == "hooks") {
        println("\n  Registered Hooks:")
        var hookNames = object.keys(hooks)
        foreach (name in hookNames) {
            var handlers = hooks[name]
            var pluginNames = handlers.map(func(h) { return h.plugin })
            println("  " + string.padEnd(name, 20) + toString(length(handlers)) + " handler(s): " + str.join(pluginNames, ", "))
        }
    }
    else if (cmd == "message") {
        var msg = str.join(parts.slice(1), " ")
        println("Processing message: \"" + msg + "\"")
        runHook("onMessage", msg)
    }
    else if (cmd == "transform") {
        var text = str.join(parts.slice(1), " ")
        var result = runHook("onTransform", text)
        println("Input:  " + text)
        println("Output: " + result)
    }
    else if (cmd == "unload") {
        unloadPlugin(parts[1])
    }
    else if (cmd == "enable") {
        if (plugins[parts[1]]) { plugins[parts[1]].enabled = true; println("Enabled: " + parts[1]) }
    }
    else if (cmd == "disable") {
        if (plugins[parts[1]]) { plugins[parts[1]].enabled = false; println("Disabled: " + parts[1]) }
    }
    else if (cmd == "debug") {
        config.debug = !config.debug
        println("Debug mode: " + (config.debug ? "ON" : "OFF"))
    }
    else if (cmd == "info") {
        var p = plugins[parts[1]]
        if (p != null) {
            println("  Name:        " + p.name)
            println("  Version:     " + p.version)
            println("  Description: " + p.description)
            println("  Enabled:     " + (p.enabled ? "Yes" : "No"))
            println("  Hooks:       " + str.join(object.keys(p.hooks), ", "))
        }
    }
    else if (cmd == "help") {
        println("  list              List all plugins")
        println("  hooks             Show registered hooks")
        println("  message <text>    Process text through onMessage hooks")
        println("  transform <text>  Transform text through onTransform hooks")
        println("  unload <id>       Unload a plugin")
        println("  info <id>         Plugin details")
        println("  debug             Toggle debug mode")
    }
}
