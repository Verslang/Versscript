<settings: commentMode=javascript>
// Project 34: Config Manager
import file
import json
import string as str

var configDir = ".config"
var profilesDir = configDir + "/profiles"

func ensureDirs() {
    file.mkdir(configDir)
    file.mkdir(profilesDir)
}

func loadConfig(name) {
    var path = profilesDir + "/" + name + ".json"
    if (file.exists(path)) { return json.parse(file.read(path)) }
    return {}
}

func saveConfig(name, config) {
    file.write(profilesDir + "/" + name + ".json", json.stringify(config, 2))
}

func setNested(obj, keyPath, value) {
    var keys = str.split(keyPath, ".")
    var current = obj
    for (var i = 0; i < length(keys) - 1; i++) {
        if (current[keys[i]] == null) { current[keys[i]] = {} }
        current = current[keys[i]]
    }
    current[keys[length(keys) - 1]] = value
    return obj
}

func getNested(obj, keyPath) {
    var keys = str.split(keyPath, ".")
    var current = obj
    foreach (k in keys) {
        if (current == null) { return null }
        current = current[k]
    }
    return current
}

func flattenObj(obj, prefix) {
    var result = []
    var keys = object.keys(obj)
    foreach (k in keys) {
        var fullKey = prefix != "" ? prefix + "." + k : k
        if (typeof(obj[k]) == "object" && !array.isArray(obj[k])) {
            result = result.concat(flattenObj(obj[k], fullKey))
        } else {
            result = result.concat([{ key: fullKey, value: obj[k] }])
        }
    }
    return result
}

ensureDirs()
println("=== Config Manager ===")
println("Manage application configurations with nested keys and profiles.")

var activeProfile = "default"
var config = loadConfig(activeProfile)
println("Active profile: " + activeProfile)

forever {
    var input = prompt("config[" + activeProfile + "]> ")
    var parts = str.split(input, " ")
    var cmd = parts[0]

    if (cmd == "exit") { break }
    else if (cmd == "get") {
        var val = getNested(config, parts[1])
        println("  " + parts[1] + " = " + json.stringify(val))
    }
    else if (cmd == "set") {
        var value = str.join(parts.slice(2), " ")
        // Try to parse as JSON, otherwise use as string
        try { value = json.parse(value) } catch(e) {}
        config = setNested(config, parts[1], value)
        saveConfig(activeProfile, config)
        println("  Set " + parts[1] + " = " + json.stringify(value))
    }
    else if (cmd == "delete") {
        config = setNested(config, parts[1], null)
        saveConfig(activeProfile, config)
        println("  Deleted " + parts[1])
    }
    else if (cmd == "list") {
        var flat = flattenObj(config, "")
        foreach (entry in flat) {
            println("  " + string.padEnd(entry.key, 30) + json.stringify(entry.value))
        }
    }
    else if (cmd == "profile") {
        if (length(parts) > 1) {
            activeProfile = parts[1]
            config = loadConfig(activeProfile)
            println("Switched to profile: " + activeProfile)
        } else {
            var profiles = file.list(profilesDir)
            println("Profiles:")
            foreach (p in profiles) { println("  " + str.replace(p, ".json", "")) }
        }
    }
    else if (cmd == "export") {
        println(json.stringify(config, 2))
    }
    else if (cmd == "import") {
        var filePath = parts[1]
        config = json.parse(file.read(filePath))
        saveConfig(activeProfile, config)
        println("Imported from " + filePath)
    }
    else if (cmd == "diff") {
        var other = loadConfig(parts[1])
        var flat1 = flattenObj(config, "")
        var flat2 = flattenObj(other, "")
        println("Diff: " + activeProfile + " vs " + parts[1])
        foreach (e in flat1) {
            var otherVal = getNested(other, e.key)
            if (json.stringify(otherVal) != json.stringify(e.value)) {
                println("  ~ " + e.key + ": " + json.stringify(e.value) + " → " + json.stringify(otherVal))
            }
        }
    }
    else if (cmd == "help") {
        println("  get <key>         Get a value (dot notation)")
        println("  set <key> <val>   Set a value")
        println("  delete <key>      Delete a key")
        println("  list              List all key-value pairs")
        println("  profile [name]    Switch or list profiles")
        println("  export            Print config as JSON")
        println("  import <file>     Import JSON file")
        println("  diff <profile>    Compare with another profile")
    }
}
