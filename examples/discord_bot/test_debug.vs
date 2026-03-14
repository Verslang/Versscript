import discord
import env

println("1. Modules loaded")

env.load()
var token = env.get("DISCORD_TOKEN")
println("2. Token loaded: " + toString(len(token)) + " chars")

var client = discord.Client({
    intents: discord.Intents.Guilds + discord.Intents.GuildMessages
})
println("3. Client created")

client.on("ready", func(bot) {
    println("4. BOT IS READY: " + bot.user.username)
})

client.on("error", func(err) {
    println("ERROR EVENT: " + err)
})

println("5. About to call login...")
client.login(token)
println("6. Login returned (should not see this while connected)")
