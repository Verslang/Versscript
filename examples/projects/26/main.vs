<settings: commentMode=javascript>
// Project 26: Text Adventure Game
import string as str
import random

var inventory = []
var health = 100
var gold = 0
var currentRoom = "start"

var rooms = {
    start: {
        name: "Village Square",
        desc: "You stand in a quiet village. A fountain gurgles in the center. Paths lead north to the forest, east to the market, and south to the tavern.",
        exits: { north: "forest", east: "market", south: "tavern" },
        items: []
    },
    forest: {
        name: "Dark Forest",
        desc: "Tall trees block the sunlight. You hear rustling in the bushes. A path leads deeper north, or south back to the village.",
        exits: { north: "cave", south: "start" },
        items: ["sword"],
        enemy: { name: "Wolf", hp: 30, atk: 10 }
    },
    cave: {
        name: "Dragon's Cave",
        desc: "A massive cave entrance looms before you. Heat radiates from within. The air smells of sulfur.",
        exits: { south: "forest" },
        items: ["treasure"],
        enemy: { name: "Dragon", hp: 100, atk: 25 }
    },
    market: {
        name: "Market",
        desc: "Colorful stalls line the street. A merchant waves you over. Paths lead west to the village or north to the blacksmith.",
        exits: { west: "start", north: "blacksmith" },
        items: ["potion"]
    },
    blacksmith: {
        name: "Blacksmith",
        desc: "The forge glows red-hot. The blacksmith offers to sell you a shield for 50 gold.",
        exits: { south: "market" },
        items: []
    },
    tavern: {
        name: "Tavern",
        desc: "A warm fire crackles. The innkeeper nods. You could rest here to restore health. Path leads north back to village.",
        exits: { north: "start" },
        items: []
    }
}

func showRoom() {
    var room = rooms[currentRoom]
    println("")
    println("=== " + room.name + " ===")
    println(room.desc)
    if (length(room.items) > 0) {
        println("Items here: " + str.join(room.items, ", "))
    }
    println("Exits: " + str.join(object.keys(room.exits), ", "))
    println("HP: " + toString(health) + "  Gold: " + toString(gold) + "  Inventory: [" + str.join(inventory, ", ") + "]")
}

func fight(enemy) {
    println("⚔️  A " + enemy.name + " attacks! (HP: " + toString(enemy.hp) + ")")
    var eHP = enemy.hp
    while (eHP > 0 && health > 0) {
        var action = prompt("(a)ttack or (r)un? ")
        if (action == "r") {
            println("You flee!")
            return false
        }
        var dmg = random.int(10, 25)
        if (array.includes(inventory, "sword")) { dmg = dmg + 15 }
        eHP = eHP - dmg
        println("You deal " + toString(dmg) + " damage! Enemy HP: " + toString(math.max(0, eHP)))

        if (eHP > 0) {
            var eDmg = random.int(5, enemy.atk)
            if (array.includes(inventory, "shield")) { eDmg = math.max(0, eDmg - 10) }
            health = health - eDmg
            println(enemy.name + " hits you for " + toString(eDmg) + "! Your HP: " + toString(health))
        }
    }
    if (health <= 0) {
        println("💀 You have been defeated...")
        return null
    }
    var loot = random.int(20, 50)
    gold = gold + loot
    println("🏆 Victory! You earned " + toString(loot) + " gold!")
    return true
}

println("=== VERSSCRIPT QUEST ===")
println("A text adventure game. Type commands to play.")
println("Commands: go <direction>, take <item>, use <item>, look, inventory, quit")

showRoom()

forever {
    var input = str.lower(prompt("\n> "))
    var parts = str.split(input, " ")
    var cmd = parts[0]

    if (cmd == "quit" || cmd == "exit") {
        println("Thanks for playing! Final score: " + toString(gold) + " gold")
        break
    }

    else if (cmd == "look") { showRoom() }

    else if (cmd == "go" || cmd == "north" || cmd == "south" || cmd == "east" || cmd == "west") {
        var dir = cmd
        if (cmd == "go" && length(parts) > 1) { dir = parts[1] }
        var room = rooms[currentRoom]
        if (room.exits[dir] != null) {
            currentRoom = room.exits[dir]
            showRoom()
            // Enemy encounter
            var newRoom = rooms[currentRoom]
            if (newRoom.enemy != null) {
                var won = fight(newRoom.enemy)
                if (health <= 0) { println("GAME OVER"); break }
                if (won) { rooms[currentRoom].enemy = null }
            }
        } else {
            println("You can't go " + dir + ".")
        }
    }

    else if (cmd == "take") {
        var item = parts[1]
        var room = rooms[currentRoom]
        if (array.includes(room.items, item)) {
            inventory = inventory.concat([item])
            var newItems = []
            foreach (i in room.items) { if (i != item) { newItems = newItems.concat([i]) } }
            rooms[currentRoom].items = newItems
            println("Picked up: " + item)
        } else { println("No '" + item + "' here.") }
    }

    else if (cmd == "use") {
        var item = parts[1]
        if (item == "potion" && array.includes(inventory, "potion")) {
            health = math.min(100, health + 50)
            var newInv = []
            var removed = false
            foreach (i in inventory) {
                if (i == "potion" && !removed) { removed = true }
                else { newInv = newInv.concat([i]) }
            }
            inventory = newInv
            println("🧪 Used potion! HP: " + toString(health))
        } else if (item == "treasure" && array.includes(inventory, "treasure")) {
            gold = gold + 200
            println("💰 The treasure is worth 200 gold!")
        } else { println("Can't use that.") }
    }

    else if (cmd == "inventory" || cmd == "inv") {
        println("Inventory: [" + str.join(inventory, ", ") + "]")
        println("HP: " + toString(health) + "  Gold: " + toString(gold))
    }

    else if (cmd == "rest" && currentRoom == "tavern") {
        health = 100
        println("😴 You rest and recover. HP: 100")
    }

    else if (cmd == "buy" && currentRoom == "blacksmith") {
        if (gold >= 50) {
            gold = gold - 50
            inventory = inventory.concat(["shield"])
            println("🛡️ Bought a shield! (-50 gold)")
        } else { println("Not enough gold. Need 50.") }
    }

    else { println("Unknown command. Try: go, take, use, look, inventory, quit") }
}
