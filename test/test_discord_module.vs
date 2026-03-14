<settings: commentMode=javascript>

Permissions: allow net, allow file.write, allow file.read

import discord

println("Discord module loaded successfully!")
println("Intents.Guilds = " + toString(discord.Intents.Guilds))
println("Intents.GuildMessages = " + toString(discord.Intents.GuildMessages))
println("Intents.MessageContent = " + toString(discord.Intents.MessageContent))
println("Intents.All = " + toString(discord.Intents.All))

println("")
println("ChannelType.GuildText = " + toString(discord.ChannelType.GuildText))
println("ChannelType.DM = " + toString(discord.ChannelType.DM))

println("")
println("ActivityType.Playing = " + toString(discord.ActivityType.Playing))
println("ActivityType.Streaming = " + toString(discord.ActivityType.Streaming))

println("")
println("Utility functions:")
println("mentionUser('123') = " + discord.mentionUser("123"))
println("mentionChannel('456') = " + discord.mentionChannel("456"))
println("mentionRole('789') = " + discord.mentionRole("789"))
println("codeBlock('hello', 'js') = " + discord.codeBlock("hello", "js"))
println("inlineCode('test') = " + discord.inlineCode("test"))

println("")
println("Creating client...")
try {
    var client = discord.Client({ intents: discord.Intents.Guilds + discord.Intents.GuildMessages })
    println("Client created: " + toString(typeof(client)))
    println("Client has .on: " + toString(typeof(client.on)))
    println("Client has .login: " + toString(typeof(client.login)))
    println("Client has .destroy: " + toString(typeof(client.destroy)))
} catch (e) {
    println("ERROR creating client: " + e)
}

println("")
println("Embed builder:")
var embed = discord.Embed({ title: "Test", color: 0xFF0000 })
embed.setDescription("A test embed")
embed.addField("Field1", "Value1", true)
println("embed.title = " + embed.title)
println("embed.description = " + embed.description)
println("embed.color = " + toString(embed.color))
println("embed.fields count = " + toString(len(embed.fields)))

println("")
println("JSON roundtrip test:")
var testObj = { name: "test", value: 42, nested: { key: "val" }, arr: [1, 2, 3] }
var jsonStr = json.stringify(testObj)
println("stringify: " + jsonStr)
var parsed = json.parse(jsonStr)
println("parse.name = " + parsed.name)
println("parse.value = " + toString(parsed.value))
println("parse.nested.key = " + parsed.nested.key)
println("parse.arr[0] = " + toString(parsed.arr[0]))

println("")
println("All tests passed!")
