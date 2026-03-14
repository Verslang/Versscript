# discord Module

Build Discord bots in Versscript with real-time gateway events and API calls.

> **Requires**: `network` permission in settings.json

```versscript
import discord
```

## Intents

The `discord.Intents` object contains all gateway intent bit values:

| Constant | Value | Description |
|----------|-------|-------------|
| `discord.Intents.Guilds` | `1` | Guild create/update/delete, channels |
| `discord.Intents.GuildMembers` | `2` | Member add/remove (privileged) |
| `discord.Intents.GuildMessages` | `512` | Message events in guild channels |
| `discord.Intents.DirectMessages` | `4096` | Message events in DMs |
| `discord.Intents.MessageContent` | `32768` | Access message content (privileged) |
| `discord.Intents.GuildVoice` | `128` | Voice state events |
| `discord.Intents.GuildPresences` | `256` | Presence updates (privileged) |

Combine intents with `+`:

```versscript
var intents = discord.Intents.Guilds + discord.Intents.GuildMessages
```

## Client

| Function | Returns | Description |
|----------|---------|-------------|
| `discord.Client(intents)` | `object` | Create a new bot client |
| `client.login(token)` | `null` | Connect to Discord gateway |
| `client.on(event, handler)` | `null` | Listen for events |
| `client.destroy()` | `null` | Disconnect the bot |

## Events

| Event | Handler Receives | Description |
|-------|-----------------|-------------|
| `"ready"` | `(bot)` | Bot connected and ready |
| `"message"` | `(msg)` | Message received |

### Message Object

| Property / Method | Type | Description |
|-------------------|------|-------------|
| `msg.content` | `string` | Message text |
| `msg.author` | `string` | Author username |
| `msg.channel_id` | `string` | Channel ID |
| `msg.guild_id` | `string` | Guild (server) ID |
| `msg.reply(text)` | `null` | Reply to the message |
| `msg.react(emoji)` | `null` | Add reaction |
| `msg.delete()` | `null` | Delete the message |
| `msg.edit(text)` | `null` | Edit the message |
| `msg.channel.send(text)` | `null` | Send to the same channel |

## Examples

### Basic bot
```versscript
import discord

var intents = discord.Intents.Guilds + discord.Intents.GuildMessages
var bot = discord.Client(intents)

bot.on("ready", func(b) {
    println("Bot is online!")
})

bot.on("message", func(msg) {
    if (msg.content == "!ping") {
        msg.reply("Pong!")
    }
})

bot.login(env.get("DISCORD_TOKEN"))
```

### Command handler
```versscript
import discord

var intents = discord.Intents.Guilds + discord.Intents.GuildMessages
var bot = discord.Client(intents)

bot.on("message", func(msg) {
    if (msg.author == bot.user) { return }

    if (msg.content == "!hello") {
        msg.channel.send("Hello, " + msg.author + "!")
    }

    if (msg.content == "!react") {
        msg.react("👍")
    }
})

bot.login(env.get("DISCORD_TOKEN"))
```

### Loading token from .env
```versscript
import discord

env.load()
var token = env.get("DISCORD_TOKEN")

var bot = discord.Client(discord.Intents.Guilds + discord.Intents.GuildMessages)
bot.on("ready", func(b) {
    println("Logged in!")
})
bot.login(token)
```

## Notes

- **Privileged intents** (GuildMembers, GuildPresences, MessageContent) must be enabled in the [Discord Developer Portal](https://discord.com/developers/applications) under Bot → Privileged Gateway Intents.
- The bot uses a WebSocket gateway connection for real-time events.
- `msg.content` may be empty if the MessageContent intent is not enabled.

## See Also

- [env](env.md) — Load tokens from `.env` files
- [net](net.md) — Network utilities
