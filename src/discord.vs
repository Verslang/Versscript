§ Discord Module — Native Versscript Module
§ Wraps the internal C++ discord engine with a clean, high-level API
§ Usage: import discord

<settings: commentMode=javascript>

import _discord

// ============================================================
// Intents — Gateway Intent flags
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
// Client — Discord bot client
// ============================================================

func Client(options) {
    return _discord.Client(options)
}

// ============================================================
// Channel Operations
// ============================================================

func send(token, channelId, content) {
    return _discord.send(token, channelId, content)
}

func reply(token, channelId, messageId, content) {
    return _discord.reply(token, channelId, messageId, content)
}

func editMessage(token, channelId, messageId, newContent) {
    return _discord.editMessage(token, channelId, messageId, newContent)
}

func deleteMessage(token, channelId, messageId) {
    return _discord.deleteMessage(token, channelId, messageId)
}

func getMessages(token, channelId, limit) {
    return _discord.getMessages(token, channelId, limit)
}

func getMessage(token, channelId, messageId) {
    return _discord.getMessage(token, channelId, messageId)
}

// ============================================================
// Guild Operations
// ============================================================

func getGuild(token, guildId) {
    return _discord.getGuild(token, guildId)
}

func getGuilds(token) {
    return _discord.getGuilds(token)
}

func getChannels(token, guildId) {
    return _discord.getChannels(token, guildId)
}

func getChannel(token, channelId) {
    return _discord.getChannel(token, channelId)
}

func createChannel(token, guildId, options) {
    return _discord.createChannel(token, guildId, options)
}

func deleteChannel(token, channelId) {
    return _discord.deleteChannel(token, channelId)
}

// ============================================================
// Member Operations
// ============================================================

func getMembers(token, guildId, limit) {
    return _discord.getMembers(token, guildId, limit)
}

func getMember(token, guildId, userId) {
    return _discord.getMember(token, guildId, userId)
}

func kickMember(token, guildId, userId) {
    return _discord.kickMember(token, guildId, userId)
}

func banMember(token, guildId, userId, deleteMessageSeconds) {
    return _discord.banMember(token, guildId, userId, deleteMessageSeconds)
}

func unbanMember(token, guildId, userId) {
    return _discord.unbanMember(token, guildId, userId)
}

// ============================================================
// Role Operations
// ============================================================

func getRoles(token, guildId) {
    return _discord.getRoles(token, guildId)
}

func createRole(token, guildId, options) {
    return _discord.createRole(token, guildId, options)
}

func addRole(token, guildId, userId, roleId) {
    return _discord.addRole(token, guildId, userId, roleId)
}

func removeRole(token, guildId, userId, roleId) {
    return _discord.removeRole(token, guildId, userId, roleId)
}

// ============================================================
// Reaction Operations
// ============================================================

func addReaction(token, channelId, messageId, emoji) {
    return _discord.addReaction(token, channelId, messageId, emoji)
}

func removeReaction(token, channelId, messageId, emoji) {
    return _discord.removeReaction(token, channelId, messageId, emoji)
}

// ============================================================
// User Operations
// ============================================================

func getUser(token, userId) {
    return _discord.getUser(token, userId)
}

func getBotUser(token) {
    return _discord.getBotUser(token)
}

// ============================================================
// Embed Builder
// ============================================================

func Embed(options) {
    return _discord.Embed(options)
}

// ============================================================
// Presence / Status
// ============================================================

func setStatus(token, status, activity) {
    return _discord.setStatus(token, status, activity)
}
