// ================================================================
// Socket Module — Main Entry Point
// Socket.IO-compatible real-time bidirectional communication
// Supports namespaces, rooms, middleware, acknowledgements,
// volatile events, catch-all listeners, auto-reconnection,
// event buffering, and full Engine.IO/Socket.IO protocol
// ================================================================

<settings: commentMode=javascript>

/// @module socket
/// Socket.IO-compatible real-time communication module for Versscript.
/// Provides both Server and Client implementations using HTTP long-polling.

// ============================================================
// Module Metadata (for VS Code extension autocomplete)
// ============================================================

var __meta__ = {
    name: "socket",
    description: "Socket.IO-compatible real-time bidirectional event communication",
    version: "2.0.0",
    exports: {
        Server: { type: "function", params: "(httpApp, options)", returns: "object", desc: "Create a Socket.IO server attached to an HTTP application" },
        Client: { type: "function", params: "(url, options)", returns: "object", desc: "Create a Socket.IO client that connects to a server" },
        EventEmitter: { type: "function", params: "()", returns: "object", desc: "Create a standalone EventEmitter instance" },
        PACKET_OPEN: { type: "constant", desc: "Engine.IO OPEN packet type (0)" },
        PACKET_CLOSE: { type: "constant", desc: "Engine.IO CLOSE packet type (1)" },
        PACKET_PING: { type: "constant", desc: "Engine.IO PING packet type (2)" },
        PACKET_PONG: { type: "constant", desc: "Engine.IO PONG packet type (3)" },
        PACKET_MESSAGE: { type: "constant", desc: "Engine.IO MESSAGE packet type (4)" },
        PACKET_UPGRADE: { type: "constant", desc: "Engine.IO UPGRADE packet type (5)" },
        PACKET_NOOP: { type: "constant", desc: "Engine.IO NOOP packet type (6)" },
        SIO_CONNECT: { type: "constant", desc: "Socket.IO CONNECT type (0)" },
        SIO_DISCONNECT: { type: "constant", desc: "Socket.IO DISCONNECT type (1)" },
        SIO_EVENT: { type: "constant", desc: "Socket.IO EVENT type (2)" },
        SIO_ACK: { type: "constant", desc: "Socket.IO ACK type (3)" },
        SIO_CONNECT_ERROR: { type: "constant", desc: "Socket.IO CONNECT_ERROR type (4)" },
        SIO_BINARY_EVENT: { type: "constant", desc: "Socket.IO BINARY_EVENT type (5)" },
        SIO_BINARY_ACK: { type: "constant", desc: "Socket.IO BINARY_ACK type (6)" },
        DISCONNECT_SERVER: { type: "constant", desc: "Disconnect reason: server namespace disconnect" },
        DISCONNECT_CLIENT: { type: "constant", desc: "Disconnect reason: client namespace disconnect" },
        DISCONNECT_SHUTDOWN: { type: "constant", desc: "Disconnect reason: server shutting down" },
        DISCONNECT_PING_TIMEOUT: { type: "constant", desc: "Disconnect reason: ping timeout" },
        DISCONNECT_TRANSPORT_CLOSE: { type: "constant", desc: "Disconnect reason: transport closed" },
        DISCONNECT_TRANSPORT_ERROR: { type: "constant", desc: "Disconnect reason: transport error" },
        DISCONNECT_MIDDLEWARE: { type: "constant", desc: "Disconnect reason: middleware rejected connection" },
        DISCONNECT_PARSE_ERROR: { type: "constant", desc: "Disconnect reason: invalid packet received" },
        encodeEvent: { type: "function", params: "(eventName, data, ackId, nsp)", returns: "string", desc: "Encode a Socket.IO event packet" },
        decodePacket: { type: "function", params: "(raw)", returns: "object", desc: "Decode a raw packet string into structured data" },
        encodePayload: { type: "function", params: "(packets)", returns: "string", desc: "Encode multiple packets into a payload string" },
        decodePayload: { type: "function", params: "(payload)", returns: "array", desc: "Decode a payload string into individual packets" },
        generateSid: { type: "function", params: "()", returns: "string", desc: "Generate a unique 20-character session ID" }
    }
}

// ============================================================
// Sub-module imports
// ============================================================

var _constants = require("./constants")
var _utils = require("./utils")
var _parser = require("./parser")
var _events = require("./events")
var _server = require("./server")
var _client = require("./client")

// ============================================================
// Re-export: Server & Client factories
// ============================================================

/// Create a Socket.IO server attached to an HTTP application
/// @param httpApp server — HTTP server from server.create()
/// @param options object — {pingInterval, pingTimeout, maxPayload, cors, path, connectTimeout}
/// @returns object — Server instance
exports.Server = _server.Server

/// Create a Socket.IO client that connects to a server
/// @param url string — Server URL (e.g. "http://localhost:3000")
/// @param options object — {reconnect, maxReconnectAttempts, reconnectDelay, pollInterval, auth, path, autoConnect}
/// @returns object — Client instance
exports.Client = _client.Client

/// Create a standalone EventEmitter
/// @returns object — EventEmitter instance
exports.EventEmitter = _events.EventEmitter

// ============================================================
// Re-export: Protocol constants
// ============================================================

// Engine.IO packet types
exports.PACKET_OPEN    = _constants.PACKET_OPEN
exports.PACKET_CLOSE   = _constants.PACKET_CLOSE
exports.PACKET_PING    = _constants.PACKET_PING
exports.PACKET_PONG    = _constants.PACKET_PONG
exports.PACKET_MESSAGE = _constants.PACKET_MESSAGE
exports.PACKET_UPGRADE = _constants.PACKET_UPGRADE
exports.PACKET_NOOP    = _constants.PACKET_NOOP

// Socket.IO packet types
exports.SIO_CONNECT       = _constants.SIO_CONNECT
exports.SIO_DISCONNECT    = _constants.SIO_DISCONNECT
exports.SIO_EVENT         = _constants.SIO_EVENT
exports.SIO_ACK           = _constants.SIO_ACK
exports.SIO_CONNECT_ERROR = _constants.SIO_CONNECT_ERROR
exports.SIO_BINARY_EVENT  = _constants.SIO_BINARY_EVENT
exports.SIO_BINARY_ACK    = _constants.SIO_BINARY_ACK

// Disconnect reasons
exports.DISCONNECT_SERVER          = _constants.DISCONNECT_SERVER
exports.DISCONNECT_CLIENT          = _constants.DISCONNECT_CLIENT
exports.DISCONNECT_SHUTDOWN         = _constants.DISCONNECT_SHUTDOWN
exports.DISCONNECT_PING_TIMEOUT    = _constants.DISCONNECT_PING_TIMEOUT
exports.DISCONNECT_TRANSPORT_CLOSE = _constants.DISCONNECT_TRANSPORT_CLOSE
exports.DISCONNECT_TRANSPORT_ERROR = _constants.DISCONNECT_TRANSPORT_ERROR
exports.DISCONNECT_MIDDLEWARE      = _constants.DISCONNECT_MIDDLEWARE
exports.DISCONNECT_PARSE_ERROR     = _constants.DISCONNECT_PARSE_ERROR

// Connection states
exports.STATE_CONNECTING    = _constants.STATE_CONNECTING
exports.STATE_CONNECTED     = _constants.STATE_CONNECTED
exports.STATE_DISCONNECTING = _constants.STATE_DISCONNECTING
exports.STATE_DISCONNECTED  = _constants.STATE_DISCONNECTED

// Protocol versions
exports.EIO_VERSION = _constants.EIO_VERSION
exports.SIO_VERSION = _constants.SIO_VERSION

// ============================================================
// Re-export: Parser utilities
// ============================================================

/// Encode a Socket.IO event packet
exports.encodeEvent = _parser.encodeEvent

/// Decode a raw packet string
exports.decodePacket = _parser.decodePacket

/// Encode multiple packets into a payload
exports.encodePayload = _parser.encodePayload

/// Decode a payload string into packets
exports.decodePayload = _parser.decodePayload

/// Validate a packet structure
exports.validatePacket = _parser.validatePacket

// ============================================================
// Re-export: Utility functions
// ============================================================

/// Generate a unique session ID
exports.generateSid = _utils.generateSid
