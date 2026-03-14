// ================================================================
// Discord Module â€” Pure Versscript Native Module
// Complete Discord bot framework written entirely in .vs
// Uses __httpRequest for REST API and __streamExec for gateway
// ================================================================

<settings: commentMode=javascript>

// ============================================================
// Constants
// ============================================================

var API_BASE = "https://discord.com/api/v10"

// ============================================================
// Intents â€” Gateway Intent bit flags
// ============================================================

module Intents {
    var Guilds = 1
    var GuildMembers = 2
    var GuildModeration = 4
    var GuildEmojisAndStickers = 8
    var GuildIntegrations = 16
    var GuildWebhooks = 32
    var GuildInvites = 64
    var GuildVoiceStates = 128
    var GuildPresences = 256
    var GuildMessages = 512
    var GuildMessageReactions = 1024
    var GuildMessageTyping = 2048
    var DirectMessages = 4096
    var DirectMessageReactions = 8192
    var DirectMessageTyping = 16384
    var MessageContent = 32768
    var GuildScheduledEvents = 65536
    var AutoModerationConfiguration = 1048576
    var AutoModerationExecution = 2097152
    var All = 4194303
}

// ============================================================
// ChannelType constants
// ============================================================

module ChannelType {
    var GuildText = 0
    var DM = 1
    var GuildVoice = 2
    var GroupDM = 3
    var GuildCategory = 4
    var GuildAnnouncement = 5
    var GuildStageVoice = 13
    var GuildForum = 15
}

// ============================================================
// Permissions constants
// ============================================================

var PermissionFlags = {}
PermissionFlags.CreateInstantInvite = 1
PermissionFlags.KickMembers = 2
PermissionFlags.BanMembers = 4
PermissionFlags.Administrator = 8
PermissionFlags.ManageChannels = 16
PermissionFlags.ManageGuild = 32
PermissionFlags.AddReactions = 64
PermissionFlags.ViewAuditLog = 128
PermissionFlags.SendMessages = 2048
PermissionFlags.SendTTSMessages = 4096
PermissionFlags.ManageMessages = 8192
PermissionFlags.EmbedLinks = 16384
PermissionFlags.AttachFiles = 32768
PermissionFlags.ReadMessageHistory = 65536
PermissionFlags.MentionEveryone = 131072
PermissionFlags.UseExternalEmojis = 262144
PermissionFlags.Connect = 1048576
PermissionFlags.Speak = 2097152
PermissionFlags.MuteMembers = 4194304
PermissionFlags.DeafenMembers = 8388608
PermissionFlags.MoveMembers = 16777216
PermissionFlags.ManageRoles = 268435456
PermissionFlags.ManageWebhooks = 536870912

// ============================================================
// ActivityType constants
// ============================================================

module ActivityType {
    var Playing = 0
    var Streaming = 1
    var Listening = 2
    var Watching = 3
    var Custom = 4
    var Competing = 5
}

// ============================================================
// InteractionType constants
// ============================================================

module InteractionType {
    var Ping = 1
    var ApplicationCommand = 2
    var MessageComponent = 3
    var ApplicationCommandAutocomplete = 4
    var ModalSubmit = 5
}

// ============================================================
// InteractionResponseType constants
// ============================================================

module InteractionResponseType {
    var Pong = 1
    var ChannelMessageWithSource = 4
    var DeferredChannelMessageWithSource = 5
    var DeferredUpdateMessage = 6
    var UpdateMessage = 7
    var ApplicationCommandAutocompleteResult = 8
    var Modal = 9
}

// ============================================================
// ApplicationCommandType constants
// ============================================================

module ApplicationCommandType {
    var ChatInput = 1
    var User = 2
    var Message = 3
}

// ============================================================
// ApplicationCommandOptionType constants
// ============================================================

module ApplicationCommandOptionType {
    var SubCommand = 1
    var SubCommandGroup = 2
    var String = 3
    var Integer = 4
    var Boolean = 5
    var User = 6
    var Channel = 7
    var Role = 8
    var Mentionable = 9
    var Number = 10
    var Attachment = 11
}

// ============================================================
// Internal helpers
// ============================================================

func _makeHeaders(token) {
    return {
        "Authorization": "Bot " + token,
        "Content-Type": "application/json"
    }
}

func _apiRequest(method, endpoint, token, body) {
    var url = API_BASE + endpoint
    var headers = _makeHeaders(token)
    var resp = ""
    if (body == null || body == "") {
        resp = __httpRequest(method, url, headers)
    } else {
        resp = __httpRequest(method, url, headers, body)
    }
    if (resp == "" || resp == null) {
        return null
    }
    return json.parse(resp)
}

func _apiRequestRaw(method, endpoint, token, body) {
    var url = API_BASE + endpoint
    var headers = _makeHeaders(token)
    if (body == null || body == "") {
        return __httpRequest(method, url, headers)
    }
    return __httpRequest(method, url, headers, body)
}

// JSON escape helper for building JSON strings manually
func _jsonEscape(s) {
    var result = ""
    var i = 0
    while (i < len(s)) {
        var ch = charAt(s, i)
        if (ch == "\\" ) {
            result = result + "\\\\"
        } else if (ch == "\"") {
            result = result + "\\\""
        } else if (ch == "\n") {
            result = result + "\\n"
        } else if (ch == "\r") {
            result = result + "\\r"
        } else if (ch == "\t") {
            result = result + "\\t"
        } else {
            result = result + ch
        }
        i = i + 1
    }
    return result
}

// Build a JSON message body with content and optional embed/reply
func _buildMessageBody(content, embedObj, replyToId) {
    var body = "{"
    if (content != null && content != "") {
        body = body + "\"content\":\"" + _jsonEscape(content) + "\""
    } else {
        body = body + "\"content\":null"
    }
    if (replyToId != null && replyToId != "") {
        body = body + ",\"message_reference\":{\"message_id\":\"" + replyToId + "\"}"
    }
    if (embedObj != null) {
        body = body + ",\"embeds\":[" + json.stringify(embedObj) + "]"
    }
    body = body + "}"
    return body
}

// ============================================================
// Message object factory
// ============================================================

func _createMessageObject(data, token) {
    var msg = {}

    // Basic properties
    if (hasKey(data, "id")) { msg.id = data.id } else { msg.id = "" }
    if (hasKey(data, "content")) { msg.content = data.content } else { msg.content = "" }
    if (hasKey(data, "channel_id")) { msg.channel_id = data.channel_id } else { msg.channel_id = "" }
    if (hasKey(data, "guild_id")) { msg.guild_id = data.guild_id } else { msg.guild_id = "" }
    if (hasKey(data, "timestamp")) { msg.timestamp = data.timestamp } else { msg.timestamp = "" }

    // Author
    if (hasKey(data, "author")) {
        var a = data.author
        msg.author = {}
        if (hasKey(a, "id")) { msg.author.id = a.id } else { msg.author.id = "" }
        if (hasKey(a, "username")) { msg.author.username = a.username } else { msg.author.username = "" }
        if (hasKey(a, "discriminator")) { msg.author.discriminator = a.discriminator } else { msg.author.discriminator = "" }
        if (hasKey(a, "bot")) { msg.author.bot = a.bot } else { msg.author.bot = false }
        if (hasKey(a, "avatar")) { msg.author.avatar = a.avatar } else { msg.author.avatar = "" }
    } else {
        msg.author = { id: "", username: "Unknown", discriminator: "0", bot: false, avatar: "" }
    }

    // Token ref for API methods
    var _token = token
    var _channelId = msg.channel_id
    var _messageId = msg.id

    // reply(text) â€” reply to this message
    msg.reply = func(text) {
        var body = _buildMessageBody(text, null, _messageId)
        return _apiRequest("POST", "/channels/" + _channelId + "/messages", _token, body)
    }

    // react(emoji) â€” add reaction
    msg.react = func(emoji) {
        // URL-encode the emoji
        var encoded = emoji
        _apiRequestRaw("PUT", "/channels/" + _channelId + "/messages/" + _messageId + "/reactions/" + encoded + "/@me", _token, null)
        return null
    }

    // delete() â€” delete the message
    msg.delete = func() {
        _apiRequestRaw("DELETE", "/channels/" + _channelId + "/messages/" + _messageId, _token, null)
        return null
    }

    // edit(text) â€” edit the message
    msg.edit = func(newText) {
        var body = "{\"content\":\"" + _jsonEscape(newText) + "\"}"
        return _apiRequest("PATCH", "/channels/" + _channelId + "/messages/" + _messageId, _token, body)
    }

    // channel.send(text) â€” send to the same channel
    msg.channel = {}
    msg.channel.id = _channelId
    msg.channel.send = func(text) {
        var body = _buildMessageBody(text, null, null)
        return _apiRequest("POST", "/channels/" + _channelId + "/messages", _token, body)
    }

    return msg
}

// ============================================================
// Interaction object factory
// ============================================================

func _createInteractionObject(d, token) {
    var interaction = {}

    if (hasKey(d, "id")) { interaction.id = d.id } else { interaction.id = "" }
    if (hasKey(d, "type")) { interaction.type = d.type } else { interaction.type = 0 }
    if (hasKey(d, "token")) { interaction.token = d.token } else { interaction.token = "" }
    if (hasKey(d, "guild_id")) { interaction.guildId = d.guild_id } else { interaction.guildId = "" }
    if (hasKey(d, "channel_id")) { interaction.channelId = d.channel_id } else { interaction.channelId = "" }
    if (hasKey(d, "application_id")) { interaction.applicationId = d.application_id } else { interaction.applicationId = "" }

    // Command name and options
    interaction.commandName = ""
    interaction.commandId = ""
    interaction.options = []
    if (hasKey(d, "data")) {
        var data = d.data
        if (hasKey(data, "name")) { interaction.commandName = data.name }
        if (hasKey(data, "id")) { interaction.commandId = data.id }
        if (hasKey(data, "options")) {
            interaction.options = data.options
        }
    }

    // User who triggered the interaction
    interaction.user = { id: "", username: "", discriminator: "0", bot: false, avatar: "" }
    if (hasKey(d, "member")) {
        var member = d.member
        if (hasKey(member, "user")) {
            var u = member.user
            if (hasKey(u, "id")) { interaction.user.id = u.id }
            if (hasKey(u, "username")) { interaction.user.username = u.username }
            if (hasKey(u, "discriminator")) { interaction.user.discriminator = u.discriminator }
            if (hasKey(u, "bot")) { interaction.user.bot = u.bot }
            if (hasKey(u, "avatar")) { interaction.user.avatar = u.avatar }
        }
        interaction.member = member
    } else if (hasKey(d, "user")) {
        var u = d.user
        if (hasKey(u, "id")) { interaction.user.id = u.id }
        if (hasKey(u, "username")) { interaction.user.username = u.username }
        if (hasKey(u, "discriminator")) { interaction.user.discriminator = u.discriminator }
        if (hasKey(u, "bot")) { interaction.user.bot = u.bot }
        if (hasKey(u, "avatar")) { interaction.user.avatar = u.avatar }
    }

    // Closure vars for response methods
    var _interactionId = interaction.id
    var _interactionToken = interaction.token
    var _appId = interaction.applicationId
    var _token = token
    var _replied = false

    // reply(content, options) — respond to the interaction
    interaction.reply = func(content, options) {
        var bodyObj = { type: 4, data: { content: content } }
        if (options != null && typeof(options) == "object") {
            if (hasKey(options, "ephemeral") && options.ephemeral == true) {
                bodyObj.data.flags = 64
            }
            if (hasKey(options, "embeds")) {
                bodyObj.data.embeds = options.embeds
            }
        }
        var body = json.stringify(bodyObj)
        var resp = _apiRequestRaw("POST", "/interactions/" + _interactionId + "/" + _interactionToken + "/callback", _token, body)
        _replied = true
        return resp
    }

    // deferReply(options) — acknowledge and reply later
    interaction.deferReply = func(options) {
        var bodyObj = { type: 5 }
        if (options != null && typeof(options) == "object") {
            if (hasKey(options, "ephemeral") && options.ephemeral == true) {
                bodyObj.data = { flags: 64 }
            }
        }
        var body = json.stringify(bodyObj)
        _apiRequestRaw("POST", "/interactions/" + _interactionId + "/" + _interactionToken + "/callback", _token, body)
        _replied = true
        return null
    }

    // editReply(content, options) — edit the original response
    interaction.editReply = func(content, options) {
        var bodyObj = { content: content }
        if (options != null && typeof(options) == "object") {
            if (hasKey(options, "embeds")) { bodyObj.embeds = options.embeds }
        }
        var body = json.stringify(bodyObj)
        return _apiRequest("PATCH", "/webhooks/" + _appId + "/" + _interactionToken + "/messages/@original", _token, body)
    }

    // followUp(content, options) — send a follow-up message
    interaction.followUp = func(content, options) {
        var bodyObj = { content: content }
        if (options != null && typeof(options) == "object") {
            if (hasKey(options, "ephemeral") && options.ephemeral == true) {
                bodyObj.flags = 64
            }
            if (hasKey(options, "embeds")) { bodyObj.embeds = options.embeds }
        }
        var body = json.stringify(bodyObj)
        return _apiRequest("POST", "/webhooks/" + _appId + "/" + _interactionToken, _token, body)
    }

    // isCommand() / isChatInputCommand()
    interaction.isCommand = func() { return interaction.type == 2 }
    interaction.isChatInputCommand = func() { return interaction.type == 2 }

    // getOption(name) — get a command option value by name
    interaction.getOption = func(name) {
        var i = 0
        while (i < len(interaction.options)) {
            var opt = interaction.options[i]
            if (hasKey(opt, "name") && opt.name == name) {
                if (hasKey(opt, "value")) { return opt.value }
                return opt
            }
            i = i + 1
        }
        return null
    }

    // channel.send(text) — send to the interaction channel
    interaction.channel = {}
    interaction.channel.id = interaction.channelId
    interaction.channel.send = func(text) {
        var body = _buildMessageBody(text, null, null)
        return _apiRequest("POST", "/channels/" + interaction.channelId + "/messages", _token, body)
    }

    return interaction
}

// ============================================================
// Gateway — PowerShell WebSocket script
// ============================================================

func _getGatewayScript() {
    var ps = "$ErrorActionPreference = 'Stop'\n"
    ps = ps + "$token = $args[0]\n"
    ps = ps + "$intents = [int]$args[1]\n"
    ps = ps + "try {\n"
    ps = ps + "  $ws = New-Object System.Net.WebSockets.ClientWebSocket\n"
    ps = ps + "  $ct = [System.Threading.CancellationToken]::None\n"
    ps = ps + "  $uri = [System.Uri]::new('wss://gateway.discord.gg/?v=10&encoding=json')\n"
    ps = ps + "  $ws.ConnectAsync($uri, $ct).GetAwaiter().GetResult()\n"
    ps = ps + "  $buf = New-Object byte[] 65536\n"
    ps = ps + "  function Send-WS($msg) {\n"
    ps = ps + "    $bytes = [System.Text.Encoding]::UTF8.GetBytes($msg)\n"
    ps = ps + "    $seg = [System.ArraySegment[byte]]::new($bytes)\n"
    ps = ps + "    $ws.SendAsync($seg, [System.Net.WebSockets.WebSocketMessageType]::Text, $true, $ct).GetAwaiter().GetResult()\n"
    ps = ps + "  }\n"
    ps = ps + "  function Recv-WS {\n"
    ps = ps + "    $all = ''\n"
    ps = ps + "    do {\n"
    ps = ps + "      $seg = [System.ArraySegment[byte]]::new($buf)\n"
    ps = ps + "      $result = $ws.ReceiveAsync($seg, $ct).GetAwaiter().GetResult()\n"
    ps = ps + "      $all += [System.Text.Encoding]::UTF8.GetString($buf, 0, $result.Count)\n"
    ps = ps + "    } while (-not $result.EndOfMessage)\n"
    ps = ps + "    return $all\n"
    ps = ps + "  }\n"
    ps = ps + "  $heartbeat_interval = 41250\n"
    ps = ps + "  $seq = $null\n"
    ps = ps + "  $identified = $false\n"
    ps = ps + "  $lastHeartbeat = [DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()\n"
    ps = ps + "  while ($ws.State -eq [System.Net.WebSockets.WebSocketState]::Open) {\n"
    ps = ps + "    $now = [DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()\n"
    ps = ps + "    if ($now - $lastHeartbeat -ge $heartbeat_interval) {\n"
    ps = ps + "      if ($seq) { Send-WS ('{\"op\":1,\"d\":' + $seq + '}') }\n"
    ps = ps + "      else { Send-WS '{\"op\":1,\"d\":null}' }\n"
    ps = ps + "      $lastHeartbeat = $now\n"
    ps = ps + "    }\n"
    ps = ps + "    if ($ws.State -ne [System.Net.WebSockets.WebSocketState]::Open) { break }\n"
    ps = ps + "    try {\n"
    ps = ps + "      $raw = Recv-WS\n"
    ps = ps + "      $json = $raw | ConvertFrom-Json\n"
    ps = ps + "      if ($json.s) { $seq = $json.s }\n"
    ps = ps + "      switch ($json.op) {\n"
    ps = ps + "        10 {\n"
    ps = ps + "          $heartbeat_interval = $json.d.heartbeat_interval\n"
    ps = ps + "          if ($seq) { Send-WS ('{\"op\":1,\"d\":' + $seq + '}') }\n"
    ps = ps + "          else { Send-WS '{\"op\":1,\"d\":null}' }\n"
    ps = ps + "          $lastHeartbeat = [DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds()\n"
    ps = ps + "          if (-not $identified) {\n"
    ps = ps + "            $identify = @{op=2;d=@{token=$token;intents=$intents;properties=@{'$os'='windows';'$browser'='versscript';'$device'='versscript'}}} | ConvertTo-Json -Depth 5 -Compress\n"
    ps = ps + "            Send-WS $identify\n"
    ps = ps + "            $identified = $true\n"
    ps = ps + "          }\n"
    ps = ps + "        }\n"
    ps = ps + "        0 {\n"
    ps = ps + "          $eventData = $raw -replace \"`r\", '' -replace \"`n\", '\\n'\n"
    ps = ps + "          Write-Output (\"DISCORD_EVENT:\" + $json.t + \":\" + $eventData)\n"
    ps = ps + "          [Console]::Out.Flush()\n"
    ps = ps + "        }\n"
    ps = ps + "        11 { }\n"
    ps = ps + "        7 {\n"
    ps = ps + "          Write-Output 'DISCORD_EVENT:RECONNECT:{}'\n"
    ps = ps + "          [Console]::Out.Flush()\n"
    ps = ps + "          break\n"
    ps = ps + "        }\n"
    ps = ps + "        9 {\n"
    ps = ps + "          Write-Output 'DISCORD_EVENT:INVALID_SESSION:{}'\n"
    ps = ps + "          [Console]::Out.Flush()\n"
    ps = ps + "          break\n"
    ps = ps + "        }\n"
    ps = ps + "      }\n"
    ps = ps + "    } catch {\n"
    ps = ps + "      if ($ws.State -ne [System.Net.WebSockets.WebSocketState]::Open) { break }\n"
    ps = ps + "    }\n"
    ps = ps + "  }\n"
    ps = ps + "} catch {\n"
    ps = ps + "  Write-Output ('DISCORD_EVENT:ERROR:' + $_.Exception.Message)\n"
    ps = ps + "} finally {\n"
    ps = ps + "  if ($ws -and $ws.State -eq [System.Net.WebSockets.WebSocketState]::Open) {\n"
    ps = ps + "    try { $ws.CloseAsync([System.Net.WebSockets.WebSocketCloseStatus]::NormalClosure, 'bye', $ct).GetAwaiter().GetResult() } catch {}\n"
    ps = ps + "  }\n"
    ps = ps + "}\n"
    return ps
}

// ============================================================
// Event name mapping (user-friendly â†’ Discord gateway)
// ============================================================

func _mapEventName(name) {
    if (name == "message" || name == "messageCreate") { return "MESSAGE_CREATE" }
    if (name == "ready") { return "READY" }
    if (name == "guildCreate") { return "GUILD_CREATE" }
    if (name == "guildDelete") { return "GUILD_DELETE" }
    if (name == "guildMemberAdd") { return "GUILD_MEMBER_ADD" }
    if (name == "guildMemberRemove") { return "GUILD_MEMBER_REMOVE" }
    if (name == "channelCreate") { return "CHANNEL_CREATE" }
    if (name == "channelDelete") { return "CHANNEL_DELETE" }
    if (name == "messageUpdate") { return "MESSAGE_UPDATE" }
    if (name == "messageDelete") { return "MESSAGE_DELETE" }
    if (name == "messageReactionAdd") { return "MESSAGE_REACTION_ADD" }
    if (name == "messageReactionRemove") { return "MESSAGE_REACTION_REMOVE" }
    if (name == "typingStart") { return "TYPING_START" }
    if (name == "presenceUpdate") { return "PRESENCE_UPDATE" }
    if (name == "voiceStateUpdate") { return "VOICE_STATE_UPDATE" }
    if (name == "interactionCreate") { return "INTERACTION_CREATE" }
    if (name == "error") { return "__ERROR__" }
    return toUpper(name)
}

// ============================================================
// Client â€” Discord bot client factory
// ============================================================

func Client(options) {
    var client = {}
    var _handlers = {}
    var _token = ""
    var _intents = 0

    // Parse options: can be { intents: ... } or just a number
    if (typeof(options) == "object") {
        if (hasKey(options, "intents")) {
            _intents = options.intents
        }
    } else {
        _intents = options
    }

    // user object (populated on READY)
    client.user = { id: "", username: "", discriminator: "", bot: true }

    // on(event, handler) â€” register event handler
    client.on = func(eventName, handler) {
        var mapped = _mapEventName(eventName)
        _handlers[mapped] = handler
    }

    // destroy() â€” signal disconnect (next iteration will exit)
    client.destroy = func() {
        // Gateway runs in a subprocess; we can't directly close it
        // but the script will exit when the main process ends
        println("[discord] Client destroyed")
    }

    // login(token) â€” connect to Discord gateway and process events
    client.login = func(token) {
        _token = token

        // Write the PowerShell gateway script to a temp file
        var psScript = _getGatewayScript()
        var tempDir = exec("powershell -NoProfile -Command \"Write-Output $env:TEMP\"")
        tempDir = trim(tempDir)
        var scriptPath = tempDir + "\\versscript_discord_gateway.ps1"
        file.write(scriptPath, psScript)

        // Build the command
        var cmd = "powershell -NoProfile -ExecutionPolicy Bypass -File \"" + scriptPath + "\" \"" + token + "\" " + toString(_intents)

        // Stream gateway events
        __streamExec(cmd, func(line) {
            // Lines are: DISCORD_EVENT:<TYPE>:<JSON>
            if (!startsWith(line, "DISCORD_EVENT:")) {
                return null
            }

            var rest = substring(line, 14, len(line))
            // Find the first colon to split event type from data
            var colonIdx = indexOf(rest, ":")
            if (colonIdx < 0) { return null }

            var eventType = substring(rest, 0, colonIdx)
            var eventData = substring(rest, colonIdx + 1, len(rest))

            // Handle ERROR
            if (eventType == "ERROR") {
                if (hasKey(_handlers, "__ERROR__")) {
                    _handlers["__ERROR__"](eventData)
                } else {
                    println("[discord] Gateway error: " + eventData)
                }
                return null
            }

            // Handle RECONNECT / INVALID_SESSION
            if (eventType == "RECONNECT" || eventType == "INVALID_SESSION") {
                if (hasKey(_handlers, "__ERROR__")) {
                    _handlers["__ERROR__"](eventType)
                }
                return null
            }

            // Parse event JSON
            var data = json.parse(eventData)
            if (data == null) { return null }

            // Extract the 'd' field (event payload)
            var d = null
            if (hasKey(data, "d")) {
                d = data.d
            }
            if (d == null) { return null }

            // READY event â€” populate client.user
            if (eventType == "READY") {
                if (hasKey(d, "user")) {
                    var u = d.user
                    if (hasKey(u, "id")) { client.user.id = u.id }
                    if (hasKey(u, "username")) { client.user.username = u.username }
                    if (hasKey(u, "discriminator")) { client.user.discriminator = u.discriminator }
                    client.user.bot = true
                }
                if (hasKey(_handlers, "READY")) {
                    _handlers["READY"](client)
                }
                return null
            }

            // MESSAGE_CREATE — build message object
            if (eventType == "MESSAGE_CREATE" || eventType == "MESSAGE_UPDATE") {
                var msg = _createMessageObject(d, _token)
                if (hasKey(_handlers, eventType)) {
                    _handlers[eventType](msg)
                }
                return null
            }

            // INTERACTION_CREATE — build interaction object
            if (eventType == "INTERACTION_CREATE") {
                var interaction = _createInteractionObject(d, _token)
                if (hasKey(_handlers, "INTERACTION_CREATE")) {
                    _handlers["INTERACTION_CREATE"](interaction)
                }
                return null
            }

            // All other events — pass raw data
            if (hasKey(_handlers, eventType)) {
                _handlers[eventType](d)
            }
        })
    }

    return client
}

// ============================================================
// REST API â€” Channel operations
// ============================================================

func send(token, channelId, content) {
    var body = _buildMessageBody(content, null, null)
    return _apiRequest("POST", "/channels/" + channelId + "/messages", token, body)
}

func reply(token, channelId, messageId, content) {
    var body = _buildMessageBody(content, null, messageId)
    return _apiRequest("POST", "/channels/" + channelId + "/messages", token, body)
}

func editMessage(token, channelId, messageId, newContent) {
    var body = "{\"content\":\"" + _jsonEscape(newContent) + "\"}"
    return _apiRequest("PATCH", "/channels/" + channelId + "/messages/" + messageId, token, body)
}

func deleteMessage(token, channelId, messageId) {
    _apiRequestRaw("DELETE", "/channels/" + channelId + "/messages/" + messageId, token, null)
    return null
}

func getMessages(token, channelId, limit) {
    if (limit == null) { limit = 50 }
    return _apiRequest("GET", "/channels/" + channelId + "/messages?limit=" + toString(limit), token, null)
}

func getMessage(token, channelId, messageId) {
    return _apiRequest("GET", "/channels/" + channelId + "/messages/" + messageId, token, null)
}

// ============================================================
// REST API â€” Guild operations
// ============================================================

func getGuild(token, guildId) {
    return _apiRequest("GET", "/guilds/" + guildId, token, null)
}

func getGuilds(token) {
    return _apiRequest("GET", "/users/@me/guilds", token, null)
}

func getChannels(token, guildId) {
    return _apiRequest("GET", "/guilds/" + guildId + "/channels", token, null)
}

func getChannel(token, channelId) {
    return _apiRequest("GET", "/channels/" + channelId, token, null)
}

func createChannel(token, guildId, options) {
    var body = json.stringify(options)
    return _apiRequest("POST", "/guilds/" + guildId + "/channels", token, body)
}

func deleteChannel(token, channelId) {
    _apiRequestRaw("DELETE", "/channels/" + channelId, token, null)
    return null
}

// ============================================================
// REST API â€” Member operations
// ============================================================

func getMembers(token, guildId, limit) {
    if (limit == null) { limit = 100 }
    return _apiRequest("GET", "/guilds/" + guildId + "/members?limit=" + toString(limit), token, null)
}

func getMember(token, guildId, userId) {
    return _apiRequest("GET", "/guilds/" + guildId + "/members/" + userId, token, null)
}

func kickMember(token, guildId, userId) {
    _apiRequestRaw("DELETE", "/guilds/" + guildId + "/members/" + userId, token, null)
    return null
}

func banMember(token, guildId, userId, deleteMessageSeconds) {
    var body = "{}"
    if (deleteMessageSeconds != null) {
        body = "{\"delete_message_seconds\":" + toString(deleteMessageSeconds) + "}"
    }
    return _apiRequest("PUT", "/guilds/" + guildId + "/bans/" + userId, token, body)
}

func unbanMember(token, guildId, userId) {
    _apiRequestRaw("DELETE", "/guilds/" + guildId + "/bans/" + userId, token, null)
    return null
}

// ============================================================
// REST API â€” Role operations
// ============================================================

func getRoles(token, guildId) {
    return _apiRequest("GET", "/guilds/" + guildId + "/roles", token, null)
}

func createRole(token, guildId, options) {
    var body = json.stringify(options)
    return _apiRequest("POST", "/guilds/" + guildId + "/roles", token, body)
}

func addRole(token, guildId, userId, roleId) {
    _apiRequestRaw("PUT", "/guilds/" + guildId + "/members/" + userId + "/roles/" + roleId, token, null)
    return null
}

func removeRole(token, guildId, userId, roleId) {
    _apiRequestRaw("DELETE", "/guilds/" + guildId + "/members/" + userId + "/roles/" + roleId, token, null)
    return null
}

// ============================================================
// REST API â€” Reaction operations
// ============================================================

func addReaction(token, channelId, messageId, emoji) {
    _apiRequestRaw("PUT", "/channels/" + channelId + "/messages/" + messageId + "/reactions/" + emoji + "/@me", token, null)
    return null
}

func removeReaction(token, channelId, messageId, emoji) {
    _apiRequestRaw("DELETE", "/channels/" + channelId + "/messages/" + messageId + "/reactions/" + emoji + "/@me", token, null)
    return null
}

// ============================================================
// REST API â€” User operations
// ============================================================

func getUser(token, userId) {
    return _apiRequest("GET", "/users/" + userId, token, null)
}

func getBotUser(token) {
    return _apiRequest("GET", "/users/@me", token, null)
}

// ============================================================
// Embed builder
// ============================================================

func Embed(options) {
    var embed = {}
    if (options != null && typeof(options) == "object") {
        if (hasKey(options, "title")) { embed.title = options.title }
        if (hasKey(options, "description")) { embed.description = options.description }
        if (hasKey(options, "color")) { embed.color = options.color }
        if (hasKey(options, "url")) { embed.url = options.url }
        if (hasKey(options, "timestamp")) { embed.timestamp = options.timestamp }
        if (hasKey(options, "footer")) { embed.footer = options.footer }
        if (hasKey(options, "image")) { embed.image = options.image }
        if (hasKey(options, "thumbnail")) { embed.thumbnail = options.thumbnail }
        if (hasKey(options, "author")) { embed.author = options.author }
        if (hasKey(options, "fields")) { embed.fields = options.fields }
    }

    // Chainable setters
    embed.setTitle = func(t) { embed.title = t; return embed }
    embed.setDescription = func(d) { embed.description = d; return embed }
    embed.setColor = func(c) { embed.color = c; return embed }
    embed.setURL = func(u) { embed.url = u; return embed }
    embed.setTimestamp = func(ts) { embed.timestamp = ts; return embed }
    embed.setFooter = func(text, iconUrl) {
        embed.footer = { text: text }
        if (iconUrl != null) { embed.footer.icon_url = iconUrl }
        return embed
    }
    embed.setImage = func(url) { embed.image = { url: url }; return embed }
    embed.setThumbnail = func(url) { embed.thumbnail = { url: url }; return embed }
    embed.setAuthor = func(name, iconUrl, url) {
        embed.author = { name: name }
        if (iconUrl != null) { embed.author.icon_url = iconUrl }
        if (url != null) { embed.author.url = url }
        return embed
    }
    embed.addField = func(name, value, inlineFlag) {
        if (!hasKey(embed, "fields")) { embed.fields = [] }
        var field = { name: name, value: value }
        if (inlineFlag != null) { field.inline = inlineFlag }
        embed.fields.push(field)
        return embed
    }

    return embed
}

// ============================================================
// Webhook support
// ============================================================

func executeWebhook(webhookUrl, content, options) {
    var body = "{\"content\":\"" + _jsonEscape(content) + "\"}"
    if (options != null && typeof(options) == "object") {
        body = json.stringify(options)
        // Ensure content is set
        var opts = options
        opts.content = content
        body = json.stringify(opts)
    }
    var headers = { "Content-Type": "application/json" }
    return __httpRequest("POST", webhookUrl, headers, body)
}

// ============================================================
// Slash command registration
// ============================================================

func registerCommand(token, applicationId, command) {
    var body = json.stringify(command)
    return _apiRequest("POST", "/applications/" + applicationId + "/commands", token, body)
}

func registerGuildCommand(token, applicationId, guildId, command) {
    var body = json.stringify(command)
    return _apiRequest("POST", "/applications/" + applicationId + "/guilds/" + guildId + "/commands", token, body)
}

// Register multiple global commands at once (bulk overwrite)
func registerCommands(token, applicationId, commands) {
    var body = json.stringify(commands)
    return _apiRequest("PUT", "/applications/" + applicationId + "/commands", token, body)
}

// Register multiple guild commands at once (bulk overwrite)
func registerGuildCommands(token, applicationId, guildId, commands) {
    var body = json.stringify(commands)
    return _apiRequest("PUT", "/applications/" + applicationId + "/guilds/" + guildId + "/commands", token, body)
}

// Get all global commands
func getCommands(token, applicationId) {
    return _apiRequest("GET", "/applications/" + applicationId + "/commands", token, null)
}

// Get all guild commands
func getGuildCommands(token, applicationId, guildId) {
    return _apiRequest("GET", "/applications/" + applicationId + "/guilds/" + guildId + "/commands", token, null)
}

// Delete a global command by ID
func deleteCommand(token, applicationId, commandId) {
    _apiRequestRaw("DELETE", "/applications/" + applicationId + "/commands/" + commandId, token, null)
    return null
}

// Delete a guild command by ID
func deleteGuildCommand(token, applicationId, guildId, commandId) {
    _apiRequestRaw("DELETE", "/applications/" + applicationId + "/guilds/" + guildId + "/commands/" + commandId, token, null)
    return null
}

// Delete all global commands (registers empty array)
func deleteAllCommands(token, applicationId) {
    return _apiRequest("PUT", "/applications/" + applicationId + "/commands", token, "[]")
}

// Delete all guild commands (registers empty array)
func deleteAllGuildCommands(token, applicationId, guildId) {
    return _apiRequest("PUT", "/applications/" + applicationId + "/guilds/" + guildId + "/commands", token, "[]")
}

// Edit a global command
func editCommand(token, applicationId, commandId, command) {
    var body = json.stringify(command)
    return _apiRequest("PATCH", "/applications/" + applicationId + "/commands/" + commandId, token, body)
}

// Edit a guild command
func editGuildCommand(token, applicationId, guildId, commandId, command) {
    var body = json.stringify(command)
    return _apiRequest("PATCH", "/applications/" + applicationId + "/guilds/" + guildId + "/commands/" + commandId, token, body)
}

// ============================================================
// SlashCommandBuilder — fluent builder for slash commands
// ============================================================

func SlashCommandBuilder() {
    var cmd = { type: 1 }

    cmd.setName = func(name) { cmd.name = name; return cmd }
    cmd.setDescription = func(desc) { cmd.description = desc; return cmd }
    cmd.setDMPermission = func(allowed) { cmd.dm_permission = allowed; return cmd }
    cmd.setNSFW = func(nsfw) { cmd.nsfw = nsfw; return cmd }

    // Set default member permissions (Discord permission bitfield as string)
    cmd.setDefaultMemberPermissions = func(perms) {
        cmd.default_member_permissions = toString(perms)
        return cmd
    }

    // Internal: add an option to the options array
    func _addOption(optType, name, desc, required, extra) {
        if (!hasKey(cmd, "options")) { cmd.options = [] }
        var opt = { type: optType, name: name, description: desc }
        if (required != null) { opt.required = required }
        if (extra != null && typeof(extra) == "object") {
            if (hasKey(extra, "choices")) { opt.choices = extra.choices }
            if (hasKey(extra, "min_value")) { opt.min_value = extra.min_value }
            if (hasKey(extra, "max_value")) { opt.max_value = extra.max_value }
            if (hasKey(extra, "min_length")) { opt.min_length = extra.min_length }
            if (hasKey(extra, "max_length")) { opt.max_length = extra.max_length }
            if (hasKey(extra, "autocomplete")) { opt.autocomplete = extra.autocomplete }
            if (hasKey(extra, "channel_types")) { opt.channel_types = extra.channel_types }
        }
        cmd.options.push(opt)
        return cmd
    }

    cmd.addStringOption = func(name, desc, required, extra) {
        return _addOption(3, name, desc, required, extra)
    }
    cmd.addIntegerOption = func(name, desc, required, extra) {
        return _addOption(4, name, desc, required, extra)
    }
    cmd.addBooleanOption = func(name, desc, required, extra) {
        return _addOption(5, name, desc, required, extra)
    }
    cmd.addUserOption = func(name, desc, required, extra) {
        return _addOption(6, name, desc, required, extra)
    }
    cmd.addChannelOption = func(name, desc, required, extra) {
        return _addOption(7, name, desc, required, extra)
    }
    cmd.addRoleOption = func(name, desc, required, extra) {
        return _addOption(8, name, desc, required, extra)
    }
    cmd.addMentionableOption = func(name, desc, required, extra) {
        return _addOption(9, name, desc, required, extra)
    }
    cmd.addNumberOption = func(name, desc, required, extra) {
        return _addOption(10, name, desc, required, extra)
    }
    cmd.addAttachmentOption = func(name, desc, required, extra) {
        return _addOption(11, name, desc, required, extra)
    }

    // Add a subcommand
    cmd.addSubcommand = func(name, desc, optionsFn) {
        if (!hasKey(cmd, "options")) { cmd.options = [] }
        var sub = { type: 1, name: name, description: desc }
        if (optionsFn != null) {
            // Build sub-options using a temporary builder
            var subBuilder = { options: [] }
            func addSubOpt(optType, n, d, req, extra) {
                var opt = { type: optType, name: n, description: d }
                if (req != null) { opt.required = req }
                if (extra != null && typeof(extra) == "object") {
                    if (hasKey(extra, "choices")) { opt.choices = extra.choices }
                    if (hasKey(extra, "min_value")) { opt.min_value = extra.min_value }
                    if (hasKey(extra, "max_value")) { opt.max_value = extra.max_value }
                    if (hasKey(extra, "autocomplete")) { opt.autocomplete = extra.autocomplete }
                }
                subBuilder.options.push(opt)
                return subBuilder
            }
            subBuilder.addStringOption = func(n, d, req, extra) { return addSubOpt(3, n, d, req, extra) }
            subBuilder.addIntegerOption = func(n, d, req, extra) { return addSubOpt(4, n, d, req, extra) }
            subBuilder.addBooleanOption = func(n, d, req, extra) { return addSubOpt(5, n, d, req, extra) }
            subBuilder.addUserOption = func(n, d, req, extra) { return addSubOpt(6, n, d, req, extra) }
            subBuilder.addChannelOption = func(n, d, req, extra) { return addSubOpt(7, n, d, req, extra) }
            subBuilder.addRoleOption = func(n, d, req, extra) { return addSubOpt(8, n, d, req, extra) }
            subBuilder.addMentionableOption = func(n, d, req, extra) { return addSubOpt(9, n, d, req, extra) }
            subBuilder.addNumberOption = func(n, d, req, extra) { return addSubOpt(10, n, d, req, extra) }
            subBuilder.addAttachmentOption = func(n, d, req, extra) { return addSubOpt(11, n, d, req, extra) }
            optionsFn(subBuilder)
            if (len(subBuilder.options) > 0) {
                sub.options = subBuilder.options
            }
        }
        cmd.options.push(sub)
        return cmd
    }

    // Add a subcommand group
    cmd.addSubcommandGroup = func(name, desc, groupFn) {
        if (!hasKey(cmd, "options")) { cmd.options = [] }
        var group = { type: 2, name: name, description: desc, options: [] }
        if (groupFn != null) {
            // Build subcommands within this group using a temporary builder
            var groupBuilder = { subcommands: [] }
            groupBuilder.addSubcommand = func(subName, subDesc, optsFn) {
                var sub = { type: 1, name: subName, description: subDesc }
                if (optsFn != null) {
                    var subOpts = []
                    var sb = {}
                    func addGSO(optType, n, d, req, extra) {
                        var opt = { type: optType, name: n, description: d }
                        if (req != null) { opt.required = req }
                        if (extra != null && typeof(extra) == "object") {
                            if (hasKey(extra, "choices")) { opt.choices = extra.choices }
                        }
                        subOpts.push(opt)
                        return sb
                    }
                    sb.addStringOption = func(n, d, req, extra) { return addGSO(3, n, d, req, extra) }
                    sb.addIntegerOption = func(n, d, req, extra) { return addGSO(4, n, d, req, extra) }
                    sb.addBooleanOption = func(n, d, req, extra) { return addGSO(5, n, d, req, extra) }
                    sb.addUserOption = func(n, d, req, extra) { return addGSO(6, n, d, req, extra) }
                    sb.addChannelOption = func(n, d, req, extra) { return addGSO(7, n, d, req, extra) }
                    sb.addRoleOption = func(n, d, req, extra) { return addGSO(8, n, d, req, extra) }
                    sb.addNumberOption = func(n, d, req, extra) { return addGSO(10, n, d, req, extra) }
                    optsFn(sb)
                    if (len(subOpts) > 0) { sub.options = subOpts }
                }
                group.options.push(sub)
                return groupBuilder
            }
            groupFn(groupBuilder)
        }
        cmd.options.push(group)
        return cmd
    }

    // toJSON() — return the command object (strips builder methods)
    cmd.toJSON = func() {
        var result = {}
        if (hasKey(cmd, "name")) { result.name = cmd.name }
        if (hasKey(cmd, "description")) { result.description = cmd.description }
        if (hasKey(cmd, "type")) { result.type = cmd.type }
        if (hasKey(cmd, "options")) { result.options = cmd.options }
        if (hasKey(cmd, "dm_permission")) { result.dm_permission = cmd.dm_permission }
        if (hasKey(cmd, "default_member_permissions")) { result.default_member_permissions = cmd.default_member_permissions }
        if (hasKey(cmd, "nsfw")) { result.nsfw = cmd.nsfw }
        return result
    }

    return cmd
}

// ============================================================
// Utility functions
// ============================================================

func snowflakeToDate(snowflake) {
    // Discord epoch: 1420070400000 (Jan 1 2015)
    var id = toInt(snowflake)
    var timestamp = (id / 4194304) + 1420070400000
    return timestamp
}

func formatEmoji(name, id, animated) {
    if (animated == true) {
        return "<a:" + name + ":" + id + ">"
    }
    return "<:" + name + ":" + id + ">"
}

func mentionUser(userId) {
    return "<@" + userId + ">"
}

func mentionChannel(channelId) {
    return "<#" + channelId + ">"
}

func mentionRole(roleId) {
    return "<@&" + roleId + ">"
}

func timestamp(unixSeconds, style) {
    if (style == null) { style = "f" }
    return "<t:" + toString(toInt(unixSeconds)) + ":" + style + ">"
}

func codeBlock(text, language) {
    if (language == null) { language = "" }
    return "```" + language + "\n" + text + "\n```"
}

func inlineCode(text) {
    return "`" + text + "`"
}

