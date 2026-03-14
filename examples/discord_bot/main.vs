// ===================================
// Versscript Discord Test Bot
// ===================================
// A simple bot that responds to commands
// 
// Setup:
//   1. Go to https://discord.com/developers/applications
//   2. Create a New Application → name it anything
//   3. Copy the Application ID from the General Information page
//   4. Go to "Bot" tab → click "Reset Token" → copy the token
//   5. Paste into the .env file:
//        DISCORD_TOKEN=your_token_here
//        APPLICATION_ID=your_app_id_here
//   6. Enable these Privileged Gateway Intents:
//      - MESSAGE CONTENT INTENT
//      - SERVER MEMBERS INTENT (optional)
//   7. Go to OAuth2 → URL Generator:
//      - Scopes: bot, applications.commands
//      - Permissions: Send Messages, Read Message History, Add Reactions
//   8. Copy the invite URL and open it to add the bot to your server
//   9. Run: verss run main.vs --dev
//
// Prefix Commands:
//   !ping        — Responds with Pong + latency
//   !hello       — Greets the user
//   !info        — Shows bot info
//   !say <text>  — Bot repeats your message
//   !roll        — Rolls a random number 1-100
//   !coinflip    — Flips a coin
//   !uptime      — Shows how long the bot has been running
//   !help        — Shows all commands
//
// Slash Commands:
//   /ping        — Responds with Pong
//   /say <text>  — Bot repeats your message
//   /roll [sides]— Rolls a die (default 100)
// ===================================

<settings: commentMode=javascript>

Permissions: allow net

import discord
import math
import time
import env

// Load token from .env file
env.load()
var token = env.get("DISCORD_TOKEN")
var appId = env.get("APPLICATION_ID")

if (token == "" || token == null) {
    println("ERROR: No DISCORD_TOKEN found!")
    println("Create a .env file with: DISCORD_TOKEN=your_bot_token_here")
    println("")
    println("Get a token from: https://discord.com/developers/applications")
}

if (appId == "" || appId == null) {
    println("WARNING: No APPLICATION_ID found in .env — slash commands will not be registered.")
    println("Add APPLICATION_ID=your_app_id to your .env file")
}

// Bot config
var PREFIX = "!"
var startTime = time.now()
var commandCount = 0

// Create Discord client with required intents
// NOTE: If you enable "MESSAGE CONTENT INTENT" in the Discord Developer Portal,
//       you can add discord.Intents.MessageContent to read message text.
//       Without it, msg.content will be empty for non-bot messages.
var client = discord.Client({
    intents: discord.Intents.Guilds + discord.Intents.GuildMessages + discord.Intents.MessageContent
})

// ── Ready Event ──
client.on("ready", func(bot) {
    println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━")
    println("  Bot is online!")
    println("  Logged in as: " + bot.user.username)
    println("  Prefix: " + PREFIX)
    println("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━")
    println("")

    // Register slash commands (bulk overwrite)
    if (appId != "" && appId != null) {
        println("Registering slash commands...")

        var pingCmd = discord.SlashCommandBuilder()
            .setName("ping")
            .setDescription("Check if the bot is alive")

        var sayCmd = discord.SlashCommandBuilder()
            .setName("say")
            .setDescription("Make the bot say something")
            .addStringOption("text", "The message to repeat", true, null)

        var rollCmd = discord.SlashCommandBuilder()
            .setName("roll")
            .setDescription("Roll a random number")
            .addIntegerOption("sides", "Max number (default 100)", false, {
                min_value: 2,
                max_value: 1000
            })

        discord.registerCommands(token, appId, [pingCmd, sayCmd, rollCmd])
        println("Slash commands registered!")
    }

    println("Waiting for commands...")
})

// ── Message Event ──
client.on("messageCreate", func(msg) {
    // Ignore messages from bots (including ourselves)
    var author = msg.author
    if (author != null) {
        if (author.bot == true) {
            return null
        }
    }

    var content = msg.content

    // Only process messages that start with the prefix
    if (len(content) < 1) {
        return null
    }

    // Check prefix
    var firstChar = substring(content, 0, 1)
    if (firstChar != PREFIX) {
        return null
    }

    // Parse command and arguments
    var withoutPrefix = substring(content, 1, len(content))
    var parts = split(withoutPrefix, " ")
    var command = toLower(parts[0])
    
    commandCount = commandCount + 1
    println("[CMD] " + command + " from " + msg.author.username)

    // ── !ping ──
    if (command == "ping") {
        var now = time.now()
        msg.reply("Pong! Bot is alive and responding.")
        return null
    }

    // ── !hello ──
    if (command == "hello") {
        var username = msg.author.username
        msg.reply("Hey there, **" + username + "**! Welcome! 👋")
        return null
    }

    // ── !info ──
    if (command == "info") {
        var upSeconds = (time.now() - startTime) / 1000
        var upMinutes = math.floor(upSeconds / 60)
        var info = "**Versscript Discord Bot**\n"
        info = info + "• Language: Versscript\n"
        info = info + "• Commands handled: " + toString(commandCount) + "\n"
        info = info + "• Uptime: " + toString(upMinutes) + " minutes\n"
        info = info + "• Prefix: `" + PREFIX + "`"
        msg.reply(info)
        return null
    }

    // ── !say <text> ──
    if (command == "say") {
        if (len(parts) < 2) {
            msg.reply("Usage: `!say <message>`")
            return null
        }
        // Join all parts after "say"
        var text = ""
        for (var i = 1; i < len(parts); i = i + 1) {
            if (i > 1) {
                text = text + " "
            }
            text = text + parts[i]
        }
        msg.channel.send(text)
        return null
    }

    // ── !roll ──
    if (command == "roll") {
        var roll = math.floor(math.random() * 100) + 1
        msg.reply("🎲 You rolled a **" + toString(roll) + "**!")
        return null
    }

    // ── !coinflip ──
    if (command == "coinflip") {
        var flip = math.random()
        if (flip > 0.5) {
            msg.reply("🪙 **Heads!**")
        } else {
            msg.reply("🪙 **Tails!**")
        }
        return null
    }

    // ── !uptime ──
    if (command == "uptime") {
        var totalSec = (time.now() - startTime) / 1000
        var hours = math.floor(totalSec / 3600)
        var mins = math.floor((totalSec - hours * 3600) / 60)
        var secs = math.floor(totalSec - hours * 3600 - mins * 60)
        msg.reply("⏱ Uptime: **" + toString(hours) + "h " + toString(mins) + "m " + toString(secs) + "s**")
        return null
    }

    // ── !help ──
    if (command == "help") {
        var help = "**📋 Bot Commands:**\n"
        help = help + "`!ping` — Check if bot is alive\n"
        help = help + "`!hello` — Get a greeting\n"
        help = help + "`!info` — Bot information\n"
        help = help + "`!say <text>` — Make the bot say something\n"
        help = help + "`!roll` — Roll a number 1-100\n"
        help = help + "`!coinflip` — Flip a coin\n"
        help = help + "`!uptime` — Bot uptime\n"
        help = help + "`!help` — This message"
        msg.reply(help)
        return null
    }

    // Unknown command
    msg.reply("Unknown command: `" + PREFIX + command + "`. Try `!help`")
})

// ── Interaction (Slash Command) Event ──
client.on("interactionCreate", func(interaction) {
    if (!interaction.isCommand()) {
        return null
    }

    var cmd = interaction.commandName
    println("[SLASH] /" + cmd + " from " + interaction.user.username)
    commandCount = commandCount + 1

    // /ping
    if (cmd == "ping") {
        interaction.reply("🏓 Pong! Bot is alive and responding.", null)
        return null
    }

    // /say <text>
    if (cmd == "say") {
        var text = interaction.getOption("text")
        if (text == null || text == "") {
            interaction.reply("You need to provide some text!", { ephemeral: true })
            return null
        }
        interaction.reply(text, null)
        return null
    }

    // /roll [sides]
    if (cmd == "roll") {
        var sides = interaction.getOption("sides")
        if (sides == null) { sides = 100 }
        var roll = math.floor(math.random() * sides) + 1
        interaction.reply("🎲 You rolled a **" + toString(roll) + "** (1-" + toString(sides) + ")!", null)
        return null
    }
})

// ── Error Event ──
client.on("error", func(err) {
    println("[ERROR] " + err)
})

// ── Start the bot ──
println("Starting Discord bot...")
println("Connecting to Discord gateway...")
println("")
client.login(token)
