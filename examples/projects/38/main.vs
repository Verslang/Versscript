<settings: commentMode=javascript>
// Project 38: Inventory System
import file
import json
import string as str
import time
import math

var dataFile = "inventory.json"
var data = { items: [], transactions: [] }

func load() {
    if (file.exists(dataFile)) { data = json.parse(file.read(dataFile)) }
}

func save() {
    file.write(dataFile, json.stringify(data, 2))
}

func findItem(sku) {
    foreach (item in data.items) {
        if (item.sku == sku) { return item }
    }
    return null
}

func generateSKU(category) {
    var prefix = str.upper(str.substring(category, 0, 3))
    var num = toString(length(data.items) + 1001)
    return prefix + "-" + num
}

func addTransaction(sku, type, qty, note) {
    data.transactions = data.transactions.concat([{
        sku: sku,
        type: type,
        quantity: qty,
        note: note,
        timestamp: time.format(time.now(), "YYYY-MM-DD HH:mm")
    }])
}

load()
println("╔═══════════════════════════════╗")
println("║      Inventory System         ║")
println("╚═══════════════════════════════╝")

forever {
    var input = prompt("\ninventory> ")
    var parts = str.split(input, " ")
    var cmd = parts[0]

    if (cmd == "exit") { break }
    else if (cmd == "add") {
        var name = prompt("Product name: ")
        var category = prompt("Category: ")
        var price = toNumber(prompt("Price: "))
        var qty = toNumber(prompt("Initial quantity: "))
        var minStock = toNumber(prompt("Min stock alert: "))
        var sku = generateSKU(category)
        data.items = data.items.concat([{
            sku: sku, name: name, category: category,
            price: price, quantity: qty, minStock: minStock
        }])
        addTransaction(sku, "IN", qty, "Initial stock")
        save()
        println("Added: " + name + " (SKU: " + sku + ")")
    }
    else if (cmd == "stock") {
        var sku = prompt("SKU: ")
        var item = findItem(sku)
        if (item == null) { println("Item not found."); continue }
        var type = prompt("Type (in/out): ")
        var qty = toNumber(prompt("Quantity: "))
        var note = prompt("Note: ")
        if (type == "in") {
            item.quantity = item.quantity + qty
            addTransaction(sku, "IN", qty, note)
        } else {
            if (qty > item.quantity) { println("Insufficient stock!"); continue }
            item.quantity = item.quantity - qty
            addTransaction(sku, "OUT", qty, note)
        }
        save()
        println("Updated: " + item.name + " → " + toString(item.quantity) + " units")
    }
    else if (cmd == "list") {
        println("\n  " + string.padEnd("SKU", 12) + string.padEnd("Name", 20) + string.padEnd("Cat", 12) + string.padEnd("Qty", 8) + string.padEnd("Price", 10) + "Status")
        println("  " + str.repeat("─", 70))
        foreach (item in data.items) {
            var status = item.quantity <= item.minStock ? "LOW!" : "OK"
            println("  " + string.padEnd(item.sku, 12) + string.padEnd(item.name, 20) + string.padEnd(item.category, 12) + string.padEnd(toString(item.quantity), 8) + string.padEnd("$" + toString(item.price), 10) + status)
        }
    }
    else if (cmd == "search") {
        var query = str.lower(prompt("Search: "))
        foreach (item in data.items) {
            if (str.includes(str.lower(item.name), query) || str.includes(str.lower(item.category), query)) {
                println("  " + item.sku + "  " + item.name + "  qty:" + toString(item.quantity))
            }
        }
    }
    else if (cmd == "alerts") {
        println("\n  Low Stock Alerts:")
        var hasAlerts = false
        foreach (item in data.items) {
            if (item.quantity <= item.minStock) {
                hasAlerts = true
                println("  ⚠ " + item.sku + " " + item.name + ": " + toString(item.quantity) + "/" + toString(item.minStock))
            }
        }
        if (!hasAlerts) { println("  No alerts. All stock levels OK.") }
    }
    else if (cmd == "value") {
        var totalValue = 0
        var totalItems = 0
        foreach (item in data.items) {
            var val = item.price * item.quantity
            totalValue = totalValue + val
            totalItems = totalItems + item.quantity
            println("  " + string.padEnd(item.name, 25) + toString(item.quantity) + " × $" + toString(item.price) + " = $" + toString(val))
        }
        println("  " + str.repeat("─", 50))
        println("  Total Items: " + toString(totalItems))
        println("  Total Value: $" + toString(math.round(totalValue * 100) / 100))
    }
    else if (cmd == "history") {
        var sku = prompt("SKU (or 'all'): ")
        foreach (t in data.transactions) {
            if (sku == "all" || t.sku == sku) {
                var arrow = t.type == "IN" ? "+" : "-"
                println("  [" + t.timestamp + "] " + t.sku + " " + arrow + toString(t.quantity) + " " + t.note)
            }
        }
    }
    else if (cmd == "categories") {
        var cats = {}
        foreach (item in data.items) {
            if (cats[item.category] == null) { cats[item.category] = 0 }
            cats[item.category] = cats[item.category] + 1
        }
        var keys = object.keys(cats)
        foreach (k in keys) {
            println("  " + string.padEnd(k, 20) + toString(cats[k]) + " items")
        }
    }
    else if (cmd == "help") {
        println("  add          Add new product")
        println("  stock        Stock in/out")
        println("  list         List all items")
        println("  search       Search by name/category")
        println("  alerts       Low stock warnings")
        println("  value        Calculate inventory value")
        println("  history      Transaction history")
        println("  categories   Items per category")
    }
}
