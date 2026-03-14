# Project 13 — Discord Bot

**Difficulty:** Intermediate  
**Skills:** Discord API, event handling, command parsing, random generation

## What You'll Build
A Discord bot with fun commands: dice rolls, coin flips, 8-ball, polls, and more.

## Prerequisites
1. Create a bot at [Discord Developer Portal](https://discord.com/developers/applications)
2. Copy the bot token
3. Invite the bot to your server with message permissions

## Commands
| Command | Description |
|---------|------------|
| `!help` | List all commands |
| `!ping` | Check bot latency |
| `!uptime` | Show how long bot has been running |
| `!roll <sides>` | Roll a die (default: d6) |
| `!flip` | Flip a coin |
| `!8ball <question>` | Ask the magic 8-ball |
| `!poll <question>` | Start a reaction poll |
| `!say <text>` | Make the bot say something |
| `!info` | Bot information |

## How It Works

### Step 1: Connect to Discord
```vs
discord.login(TOKEN)
discord.on("ready", func(bot) { ... })
```

### Step 2: Parse Commands
```vs
discord.on("message", func(msg) {
    if (!str.startsWith(msg.content, prefix)) { return null }
    var parts = str.split(content, " ")
    var cmd = str.lower(parts[0])
})
```

### Step 3: Respond
```vs
discord.send(msg.channelId, "Pong!")
```

## Running
```bash
verss run main.vs
```
The bot will prompt for your token, then connect to Discord.

## Challenge
- Add moderation commands (kick, ban, mute)
- Add a leveling system with XP
- Add slash command support with `discord.registerCommand()`
