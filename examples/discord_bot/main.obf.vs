
var _dnGs = [652, 37, 949]
var _dOK2 = _dnGs[0] + _dnGs[1]
var _dafR = [174, 222, 780]
var _dj0K = _dafR[0] + _dafR[1]
var _domn = "r5rjV"
var _dZMz = len(_domn)
func _dLkr(_dSU6) { return _dSU6 + 653 }
<settings: commentMode=javascript>
Permissions: allow net
import discord
import math
import time
import env
env.load()
var _tm = env.get(("DISCOR" + "D_TOKEN"))
var _W3 = env.get(("APPLICA" + "TION_ID"))
if (_tm == "" || _tm == null) {
 println(("ERROR: No DISCO" + "RD_TOKEN found!"))
 println(("Create a .env file with: DISC" + "ORD_TOKEN=your_bot_token_here"))
 println("")
 println(("Get a token from: https://disc" + "ord.com/developers/applications"))
}
if (_W3 == "" || _W3 == null) {
 println(("WARNING: No APPLICATION_ID found in .env " + "— slash commands will not be registered."))
 println(("Add APPLICATION_ID=your_" + "app_id to your .env file"))
}
func _dT5F(_drxN) { return _drxN + 782 }
var _kw = "!"
var _aF = time.now()
var _SA = 0
var client = discord.Client({
 _P7: discord.Intents.Guilds + discord.Intents.GuildMessages + discord.Intents.MessageContent
})
client.on(("re" + "ady"), func(_kZ) {
 println(("━━━━━━━━━━━━━━━━━━" + "━━━━━━━━━━━━━━━━━━"))
 println(("  Bot is" + " online!"))
 println(("  Logged" + " in as: ") + _kZ.user.username)
 println(("  Pre" + "fix: ") + _kw)
 println(("━━━━━━━━━━━━━━━━━━" + "━━━━━━━━━━━━━━━━━━"))
 println("")
 
 if (_W3 != "" && _W3 != null) {
 println(("Registering sl" + "ash commands..."))
 var _nV = discord.SlashCommandBuilder()
 .setName(("pi" + "ng"))
 .setDescription(("Check if the" + " bot is alive"))
 var _B2 = discord.SlashCommandBuilder()
 .setName(("s" + "ay"))
 .setDescription(("Make the bot " + "say something"))
 .addStringOption(("te" + "xt"), ("The messag" + "e to repeat"), true, null)
 var _GF = discord.SlashCommandBuilder()
 .setName(("ro" + "ll"))
 .setDescription(("Roll a ran" + "dom number"))
 .addIntegerOption(("si" + "des"), ("Max number (" + "default 100)"), false, {
 min_value: 2,
 max_value: 1000
 })
 discord.registerCommands(_tm, _W3, [_nV, _B2, _GF])
 println(("Slash command" + "s registered!"))
 }
 println(("Waiting for" + " commands..."))
})
client.on(("messag" + "eCreate"), func(msg) {
 
 var author = msg.author
 if (author != null) {
 if (author.bot == true) {
 return null
 }
 }
 var content = msg.content
 
 if (len(content) < 1) {
 return null
 }
 
 var firstChar = substring(content, 0, 1)
 if (firstChar != _kw) {
 return null
 }
 
 var withoutPrefix = substring(content, 1, len(content))
 var parts = split(withoutPrefix, " ")
 var command = toLower(parts[0])
 
 _SA = _SA + 1
 println(("[CM" + "D] ") + command + (" fr" + "om ") + msg.author.username)
 
 if (command == ("pi" + "ng")) {
 var now = time.now()
 msg.reply(("Pong! Bot is aliv" + "e and responding."))
 return null
 }
 
 if (command == ("he" + "llo")) {
 var _YS = msg.author.username
 msg.reply(("Hey th" + "ere, **") + _YS + ("**! Welc" + "ome! 👋"))
 return null
 }
 
 if (command == ("in" + "fo")) {
 var upSeconds = (time.now() - _aF) / 1000
 var upMinutes = math.floor(upSeconds / 60)
 var info = ("**Versscript D" + "iscord Bot**\n")
 info = info + ("• Language:" + " Versscript\n")
 info = info + ("• Command" + "s handled: ") + toString(_SA) + "\n"
 info = info + ("• Up" + "time: ") + toString(upMinutes) + (" minu" + "tes\n")
 info = info + ("• Pr" + "efix: `") + _kw + "`"
 msg.reply(info)
 return null
 }
 
 if (command == ("s" + "ay")) {
 if (len(parts) < 2) {
 msg.reply(("Usage: `!sa" + "y <message>`"))
 return null
 }
 
 var _CB = ""
 for (var i = 1; i < len(parts); i = i + 1) {
 if (i > 1) {
 _CB = _CB + " "
 }
 _CB = _CB + parts[i]
 }
 msg.channel.send(_CB)
 return null
 }
 
 if (command == ("ro" + "ll")) {
 var _Yn = math.floor(math.random() * 100) + 1
 msg.reply(("🎲 You r" + "olled a **") + toString(_Yn) + ("*" + "*!"))
 return null
 }
 
 if (command == ("coin" + "flip")) {
 var flip = math.random()
 if (flip > 0.5) {
 msg.reply(("🪙 **" + "Heads!**"))
 } else {
 msg.reply(("🪙 **" + "Tails!**"))
 }
 return null
 }
 
 if (command == ("upt" + "ime")) {
 var totalSec = (time.now() - _aF) / 1000
 var hours = math.floor(totalSec / 3600)
 var mins = math.floor((totalSec - hours * 3600) / 60)
 var secs = math.floor(totalSec - hours * 3600 - mins * 60)
 msg.reply(("⏱ Upt" + "ime: **") + toString(hours) + "h " + toString(mins) + "m " + toString(secs) + ("s" + "**"))
 return null
 }
 
 if (command == ("he" + "lp")) {
 var help = ("**📋 Bot C" + "ommands:**\n")
 help = help + ("`!ping` — Check" + " if bot is alive\n")
 help = help + ("`!hello` — G" + "et a greeting\n")
 help = help + ("`!info` — Bo" + "t information\n")
 help = help + ("`!say <text>` — Make " + "the bot say something\n")
 help = help + ("`!roll` — Roll" + " a number 1-100\n")
 help = help + ("`!coinflip` �" + "� Flip a coin\n")
 help = help + ("`!uptime` —" + " Bot uptime\n")
 help = help + ("`!help` — " + "This message")
 msg.reply(help)
 return null
 }
 
 msg.reply(("Unknown c" + "ommand: `") + _kw + command + ("`. Try " + "`!help`"))
})
client.on(("interact" + "ionCreate"), func(interaction) {
 if (!interaction.isCommand()) {
 return null
 }
 var cmd = interaction.commandName
 println(("[SLA" + "SH] /") + cmd + (" fr" + "om ") + interaction.user.username)
 _SA = _SA + 1
 
 if (cmd == ("pi" + "ng")) {
 interaction.reply(("🏓 Pong! Bot is a" + "live and responding."), null)
 return null
 }
 
 if (cmd == ("s" + "ay")) {
 var _CB = interaction.getOption(("te" + "xt"))
 if (_CB == null || _CB == "") {
 interaction.reply(("You need to pro" + "vide some text!"), { ephemeral: true })
 return null
 }
 interaction.reply(_CB, null)
 return null
 }
 
 if (cmd == ("ro" + "ll")) {
 var _eQ = interaction.getOption(("si" + "des"))
 if (_eQ == null) { _eQ = 100 }
 var _Yn = math.floor(math.random() * _eQ) + 1
 interaction.reply(("🎲 You r" + "olled a **") + toString(_Yn) + ("** " + "(1-") + toString(_eQ) + ")!", null)
 return null
 }
})
client.on(("er" + "ror"), func(_Nt) {
 println(("[ERR" + "OR] ") + _Nt)
})
println(("Starting Di" + "scord bot..."))
println(("Connecting to Di" + "scord gateway..."))
println("")
client.login(_tm)
