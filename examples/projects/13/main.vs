<settings: commentMode=javascript>
// Project 13: Discord Bot
import discord
import string as str
import time
import json
import math
import random

var TOKEN = prompt("Enter your Discord bot token: ")

var prefix = "!"
var startTime = time.now()

// Bot data
var warns = {}
var polls = {}

func uptime() {
    var diff = time.now() - startTime
    var hours = math.floor(diff / 3600000)
    var mins = math.floor((diff % 3600000) / 60000)
    return toString(hours) + "h " + toString(mins) + "m"
}

discord.login(TOKEN)

discord.on("ready", func(bot) {
    println("Bot online as " + bot.username + "#" + bot.discriminator)
    discord.setActivity("playing", prefix + "help | Versscript Bot")
})

discord.on("message", func(msg) {
    if (msg.author.bot) { return null }
    if (!str.startsWith(msg.content, prefix)) { return null }

    var content = str.slice(msg.content, length(prefix))
    var parts = str.split(content, " ")
    var cmd = str.lower(parts[0])

    // Help
    if (cmd == "help") {
        discord.send(msg.channelId, "**Commands:**\n" +
            "`!ping` — Latency check\n" +
            "`!uptime` — Bot uptime\n" +
            "`!roll <sides>` — Roll a die\n" +
            "`!flip` — Flip a coin\n" +
            "`!8ball <question>` — Magic 8-ball\n" +
            "`!poll <question>` — Start a poll\n" +
            "`!say <text>` — Echo text\n" +
            "`!info` — Bot info\n" +
            "`!avatar <@user>` — Get avatar URL")
    }

    // Ping
    else if (cmd == "ping") {
        discord.send(msg.channelId, "Pong! Uptime: " + uptime())
    }

    // Uptime
    else if (cmd == "uptime") {
        discord.send(msg.channelId, "Uptime: " + uptime())
    }

    // Roll
    else if (cmd == "roll") {
        var sides = 6
        if (length(parts) > 1) { sides = toNumber(parts[1]) }
        var result = random.int(1, sides)
        discord.send(msg.channelId, "🎲 Rolled a **" + toString(result) + "** (d" + toString(sides) + ")")
    }

    // Flip
    else if (cmd == "flip") {
        var result = random.int(0, 1) == 0 ? "Heads" : "Tails"
        discord.send(msg.channelId, "🪙 **" + result + "!**")
    }

    // 8ball
    else if (cmd == "8ball") {
        var answers = ["Yes!", "No.", "Maybe...", "Absolutely!", "Ask again later.", "Without a doubt.", "Very doubtful.", "It is certain.", "Don't count on it.", "My sources say no.", "Outlook good!", "Reply hazy, try again."]
        var answer = answers[random.int(0, length(answers) - 1)]
        discord.send(msg.channelId, "🎱 " + answer)
    }

    // Poll
    else if (cmd == "poll") {
        var question = str.join(parts.slice(1), " ")
        discord.send(msg.channelId, "📊 **Poll:** " + question + "\n\nReact with 👍 or 👎 to vote!")
    }

    // Say
    else if (cmd == "say") {
        var text = str.join(parts.slice(1), " ")
        discord.send(msg.channelId, text)
    }

    // Info
    else if (cmd == "info") {
        discord.send(msg.channelId, "**Versscript Discord Bot**\nRuntime: Versscript\nUptime: " + uptime() + "\nPrefix: `" + prefix + "`")
    }

    else {
        discord.send(msg.channelId, "Unknown command. Use `" + prefix + "help` for a list.")
    }
})
