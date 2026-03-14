<settings: commentMode=javascript>
// Project 41: RPG Battle System
import random
import math
import string as str
import time

var classes = {
    warrior: { hp: 120, atk: 18, def: 14, spd: 8, skills: ["Slash", "Shield Bash", "War Cry"] },
    mage: { hp: 80, atk: 25, def: 6, spd: 12, skills: ["Fireball", "Ice Shard", "Heal"] },
    rogue: { hp: 90, atk: 20, def: 8, spd: 18, skills: ["Backstab", "Poison", "Evade"] },
    paladin: { hp: 110, atk: 15, def: 16, spd: 6, skills: ["Smite", "Holy Shield", "Restore"] }
}

func createChar(name, className) {
    var base = classes[className]
    return {
        name: name, class: className,
        hp: base.hp, maxHp: base.hp,
        atk: base.atk, def: base.def, spd: base.spd,
        skills: base.skills, level: 1, xp: 0,
        effects: [], mana: 50, maxMana: 50
    }
}

func createEnemy(name, hp, atk, def, spd, xpReward) {
    return {
        name: name, hp: hp, maxHp: hp,
        atk: atk, def: def, spd: spd,
        skills: ["Attack"], xpReward: xpReward,
        effects: [], mana: 30, maxMana: 30
    }
}

func hpBar(current, max, width) {
    var filled = math.floor(current / max * width)
    if (filled < 0) { filled = 0 }
    return "[" + str.repeat("█", filled) + str.repeat("░", width - filled) + "] " + toString(current) + "/" + toString(max)
}

func calcDamage(attacker, defender, multiplier) {
    var base = attacker.atk * multiplier
    var reduced = base - defender.def * 0.5
    var variance = random.int(math.floor(reduced * 0.8), math.floor(reduced * 1.2))
    if (variance < 1) { variance = 1 }
    return variance
}

func isCritical() {
    return random.int(1, 100) <= 15
}

func applyDamage(target, dmg) {
    target.hp = target.hp - dmg
    if (target.hp < 0) { target.hp = 0 }
}

func useSkill(user, target, skillName) {
    var msg = ""
    if (skillName == "Slash" || skillName == "Attack") {
        var dmg = calcDamage(user, target, 1.0)
        var crit = isCritical()
        if (crit) { dmg = math.floor(dmg * 1.8); msg = " CRITICAL!" }
        applyDamage(target, dmg)
        println("  " + user.name + " uses " + skillName + "! " + toString(dmg) + " damage!" + msg)
    }
    else if (skillName == "Shield Bash") {
        var dmg = calcDamage(user, target, 0.7)
        applyDamage(target, dmg)
        target.effects = target.effects.concat(["stunned"])
        println("  " + user.name + " uses Shield Bash! " + toString(dmg) + " dmg + Stun!")
        user.mana = user.mana - 15
    }
    else if (skillName == "War Cry") {
        user.atk = user.atk + 5
        println("  " + user.name + " uses War Cry! ATK +5!")
        user.mana = user.mana - 10
    }
    else if (skillName == "Fireball") {
        var dmg = calcDamage(user, target, 1.8)
        applyDamage(target, dmg)
        println("  " + user.name + " casts Fireball! " + toString(dmg) + " fire damage!")
        user.mana = user.mana - 20
    }
    else if (skillName == "Ice Shard") {
        var dmg = calcDamage(user, target, 1.3)
        applyDamage(target, dmg)
        target.spd = math.floor(target.spd * 0.7)
        println("  " + user.name + " casts Ice Shard! " + toString(dmg) + " dmg + Slow!")
        user.mana = user.mana - 15
    }
    else if (skillName == "Heal" || skillName == "Restore") {
        var heal = math.floor(user.atk * 1.2)
        user.hp = math.min(user.hp + heal, user.maxHp)
        println("  " + user.name + " heals for " + toString(heal) + " HP!")
        user.mana = user.mana - 20
    }
    else if (skillName == "Backstab") {
        var dmg = calcDamage(user, target, 2.0)
        applyDamage(target, dmg)
        println("  " + user.name + " uses Backstab! " + toString(dmg) + " damage!")
        user.mana = user.mana - 15
    }
    else if (skillName == "Poison") {
        target.effects = target.effects.concat(["poisoned"])
        println("  " + user.name + " applies Poison! Target is poisoned!")
        user.mana = user.mana - 10
    }
    else if (skillName == "Evade") {
        user.effects = user.effects.concat(["evading"])
        println("  " + user.name + " prepares to evade!")
        user.mana = user.mana - 10
    }
    else if (skillName == "Smite") {
        var dmg = calcDamage(user, target, 1.5)
        applyDamage(target, dmg)
        println("  " + user.name + " uses Smite! " + toString(dmg) + " holy damage!")
        user.mana = user.mana - 15
    }
    else if (skillName == "Holy Shield") {
        user.def = user.def + 8
        println("  " + user.name + " raises Holy Shield! DEF +8!")
        user.mana = user.mana - 15
    }
}

func processEffects(char) {
    if (char.effects.indexOf("poisoned") >= 0) {
        var dot = math.floor(char.maxHp * 0.05)
        applyDamage(char, dot)
        println("  " + char.name + " takes " + toString(dot) + " poison damage!")
    }
}

func enemyTurn(enemy, player) {
    if (enemy.effects.indexOf("stunned") >= 0) {
        println("  " + enemy.name + " is stunned!")
        enemy.effects = enemy.effects.filter(func(e) { return e != "stunned" })
        return
    }
    var dmg = calcDamage(enemy, player, 1.0)
    if (player.effects.indexOf("evading") >= 0) {
        if (random.int(1, 100) <= 60) {
            println("  " + player.name + " evades the attack!")
            player.effects = player.effects.filter(func(e) { return e != "evading" })
            return
        }
        player.effects = player.effects.filter(func(e) { return e != "evading" })
    }
    applyDamage(player, dmg)
    println("  " + enemy.name + " attacks! " + toString(dmg) + " damage!")
}

func checkLevelUp(player) {
    var needed = player.level * 50
    if (player.xp >= needed) {
        player.level = player.level + 1
        player.xp = player.xp - needed
        player.maxHp = player.maxHp + 10
        player.hp = player.maxHp
        player.atk = player.atk + 3
        player.def = player.def + 2
        player.maxMana = player.maxMana + 10
        player.mana = player.maxMana
        println("\n  ★ LEVEL UP! Now level " + toString(player.level) + "! ★")
        println("  HP:" + toString(player.maxHp) + " ATK:" + toString(player.atk) + " DEF:" + toString(player.def))
    }
}

// Game Start
println("╔═══════════════════════════════╗")
println("║      RPG Battle System        ║")
println("╚═══════════════════════════════╝")
println("\nChoose your class:")
println("  1. Warrior  (HP:120 ATK:18 DEF:14)")
println("  2. Mage     (HP:80  ATK:25 DEF:6)")
println("  3. Rogue    (HP:90  ATK:20 DEF:8)")
println("  4. Paladin  (HP:110 ATK:15 DEF:16)")

var classChoice = prompt("\nClass (1-4): ")
var className = "warrior"
if (classChoice == "2") { className = "mage" }
else if (classChoice == "3") { className = "rogue" }
else if (classChoice == "4") { className = "paladin" }

var playerName = prompt("Character name: ")
var player = createChar(playerName, className)

var enemies = [
    createEnemy("Slime", 30, 8, 3, 4, 20),
    createEnemy("Goblin", 50, 12, 5, 10, 35),
    createEnemy("Wolf", 60, 15, 6, 14, 40),
    createEnemy("Skeleton", 70, 14, 10, 8, 50),
    createEnemy("Orc", 100, 18, 12, 6, 70),
    createEnemy("Dark Mage", 80, 24, 8, 12, 80),
    createEnemy("Dragon", 200, 28, 18, 10, 150)
]

var battleNum = 0

forever {
    // Select enemy
    var ei = math.min(battleNum, length(enemies) - 1)
    var enemy = createEnemy(enemies[ei].name, enemies[ei].maxHp, enemies[ei].atk, enemies[ei].def, enemies[ei].spd, enemies[ei].xpReward)

    println("\n═══ Battle " + toString(battleNum + 1) + ": " + enemy.name + " appears! ═══")

    // Battle loop
    while (player.hp > 0 && enemy.hp > 0) {
        println("\n  " + player.name + " " + hpBar(player.hp, player.maxHp, 15) + "  Mana: " + toString(player.mana))
        println("  " + enemy.name + "  " + hpBar(enemy.hp, enemy.maxHp, 15))

        println("\n  Actions:")
        println("  1. Attack")
        for (var i = 0; i < length(player.skills); i++) {
            println("  " + toString(i + 2) + ". " + player.skills[i])
        }

        var action = prompt("  > ")
        println("")

        if (action == "1") {
            useSkill(player, enemy, "Attack")
        } else {
            var si = toNumber(action) - 2
            if (si >= 0 && si < length(player.skills)) {
                useSkill(player, enemy, player.skills[si])
            }
        }

        processEffects(enemy)
        if (enemy.hp <= 0) { break }

        enemyTurn(enemy, player)
        processEffects(player)
    }

    if (player.hp <= 0) {
        println("\n  ✖ " + player.name + " has fallen in battle!")
        println("  Game Over! Reached battle " + toString(battleNum + 1))
        break
    }

    println("\n  ✔ " + enemy.name + " defeated! +" + toString(enemy.xpReward) + " XP")
    player.xp = player.xp + enemy.xpReward
    player.mana = math.min(player.mana + 15, player.maxMana)
    checkLevelUp(player)
    battleNum = battleNum + 1

    var cont = prompt("\nContinue? (y/n): ")
    if (cont != "y") { break }
}

println("\nFinal Stats: Lv." + toString(player.level) + " " + player.name + " (" + player.class + ")")
println("Battles won: " + toString(battleNum))
