<settings: commentMode=javascript>
// Project 12: JSON Database
import file
import json
import crypto
import time

var dbPath = "database.json"

func loadDB() {
    if (file.exists(dbPath)) {
        return json.parse(file.read(dbPath))
    }
    return { tables: {} }
}

func saveDB(db) {
    file.write(dbPath, json.stringify(db, 2))
}

func createTable(db, name) {
    if (db.tables[name] != null) {
        println("Table '" + name + "' already exists.")
        return db
    }
    db.tables[name] = []
    saveDB(db)
    println("Created table '" + name + "'.")
    return db
}

func insert(db, table, record) {
    if (db.tables[table] == null) {
        println("Table '" + table + "' not found.")
        return db
    }
    record.id = crypto.uuid()
    record.createdAt = time.format(time.now(), "YYYY-MM-DD HH:mm:ss")
    db.tables[table] = db.tables[table].concat([record])
    saveDB(db)
    println("Inserted record " + record.id)
    return db
}

func findAll(db, table) {
    if (db.tables[table] == null) {
        println("Table '" + table + "' not found.")
        return []
    }
    return db.tables[table]
}

func findWhere(db, table, key, value) {
    var all = findAll(db, table)
    var results = []
    foreach (record in all) {
        if (record[key] == value) {
            results = results.concat([record])
        }
    }
    return results
}

func deleteWhere(db, table, key, value) {
    if (db.tables[table] == null) { return db }
    var kept = []
    var removed = 0
    foreach (record in db.tables[table]) {
        if (record[key] != value) {
            kept = kept.concat([record])
        } else { removed = removed + 1 }
    }
    db.tables[table] = kept
    saveDB(db)
    println("Deleted " + toString(removed) + " record(s).")
    return db
}

func showTable(db, table) {
    var records = findAll(db, table)
    if (length(records) == 0) {
        println("  (empty)")
        return null
    }
    foreach (record in records) {
        println("  " + json.stringify(record))
    }
    return null
}

// Interactive CLI
println("=== JSON Database ===")
println("Commands: create <table>, insert <table>, find <table>, where <table> <key> <value>,")
println("          delete <table> <key> <value>, tables, show <table>, drop <table>, exit")

var db = loadDB()

forever {
    var input = prompt("db> ")
    var parts = string.split(input, " ")
    var cmd = parts[0]

    if (cmd == "exit") { break }
    else if (cmd == "tables") {
        var keys = object.keys(db.tables)
        println("Tables: " + json.stringify(keys))
    }
    else if (cmd == "create") {
        db = createTable(db, parts[1])
    }
    else if (cmd == "insert") {
        var table = parts[1]
        println("Enter fields (key=value), empty line to finish:")
        var record = {}
        forever {
            var field = prompt("  field: ")
            if (field == "") { break }
            var kv = string.split(field, "=")
            record[kv[0]] = kv[1]
        }
        db = insert(db, table, record)
    }
    else if (cmd == "show") { showTable(db, parts[1]) }
    else if (cmd == "find") {
        var records = findAll(db, parts[1])
        println("Found " + toString(length(records)) + " record(s).")
        foreach (r in records) { println("  " + json.stringify(r)) }
    }
    else if (cmd == "where") {
        var results = findWhere(db, parts[1], parts[2], parts[3])
        println("Found " + toString(length(results)) + " match(es).")
        foreach (r in results) { println("  " + json.stringify(r)) }
    }
    else if (cmd == "delete") { db = deleteWhere(db, parts[1], parts[2], parts[3]) }
    else if (cmd == "drop") {
        db.tables[parts[1]] = null
        saveDB(db)
        println("Dropped table '" + parts[1] + "'.")
    }
    else { println("Unknown command. Type a command or 'exit'.") }
}
