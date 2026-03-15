// ================================================================
// Socket Module — Constants
// Protocol constants, disconnect reasons, and default configuration
// ================================================================

<settings: commentMode=javascript>

// ============================================================
// Engine.IO Packet Types
// ============================================================

/// Engine.IO OPEN packet — sent on initial handshake
var PACKET_OPEN    = 0

/// Engine.IO CLOSE packet — connection close
var PACKET_CLOSE   = 1

/// Engine.IO PING packet — heartbeat request
var PACKET_PING    = 2

/// Engine.IO PONG packet — heartbeat response
var PACKET_PONG    = 3

/// Engine.IO MESSAGE packet — contains Socket.IO data
var PACKET_MESSAGE = 4

/// Engine.IO UPGRADE packet — transport upgrade
var PACKET_UPGRADE = 5

/// Engine.IO NOOP packet — no operation (keep-alive)
var PACKET_NOOP    = 6

// ============================================================
// Socket.IO Packet Types (within MESSAGE packets)
// ============================================================

/// Socket.IO CONNECT — namespace connection
var SIO_CONNECT      = 0

/// Socket.IO DISCONNECT — namespace disconnection
var SIO_DISCONNECT   = 1

/// Socket.IO EVENT — custom event
var SIO_EVENT        = 2

/// Socket.IO ACK — acknowledgement response
var SIO_ACK          = 3

/// Socket.IO CONNECT_ERROR — connection error
var SIO_CONNECT_ERROR = 4

/// Socket.IO BINARY_EVENT — event with binary data
var SIO_BINARY_EVENT  = 5

/// Socket.IO BINARY_ACK — acknowledgement with binary data
var SIO_BINARY_ACK    = 6

// ============================================================
// Disconnect Reasons
// ============================================================

/// Server intentionally disconnected the socket
var DISCONNECT_SERVER = "server namespace disconnect"

/// Client intentionally disconnected
var DISCONNECT_CLIENT = "client namespace disconnect"

/// Server shut down
var DISCONNECT_SHUTDOWN = "server shutting down"

/// Ping timeout — client didn't respond in time
var DISCONNECT_PING_TIMEOUT = "ping timeout"

/// Transport closed unexpectedly
var DISCONNECT_TRANSPORT_CLOSE = "transport close"

/// Transport error
var DISCONNECT_TRANSPORT_ERROR = "transport error"

/// Middleware rejected the connection
var DISCONNECT_MIDDLEWARE = "middleware error"

/// Parse error — invalid packet received
var DISCONNECT_PARSE_ERROR = "parse error"

// ============================================================
// Connection States
// ============================================================

/// Socket is connecting (handshake in progress)
var STATE_CONNECTING  = "connecting"

/// Socket is connected and operational
var STATE_CONNECTED   = "connected"

/// Socket is disconnecting (graceful close in progress)
var STATE_DISCONNECTING = "disconnecting"

/// Socket is disconnected
var STATE_DISCONNECTED = "disconnected"

// ============================================================
// Transport Types
// ============================================================

/// HTTP long-polling transport
var TRANSPORT_POLLING   = "polling"

/// WebSocket transport
var TRANSPORT_WEBSOCKET = "websocket"

// ============================================================
// Default Configuration
// ============================================================

/// Default ping interval in milliseconds
var DEFAULT_PING_INTERVAL   = 25000

/// Default ping timeout in milliseconds
var DEFAULT_PING_TIMEOUT    = 20000

/// Default maximum payload size in bytes (1MB)
var DEFAULT_MAX_PAYLOAD     = 1048576

/// Default polling interval for client in milliseconds
var DEFAULT_POLL_INTERVAL   = 250

/// Default maximum reconnection attempts
var DEFAULT_MAX_RECONNECT_ATTEMPTS = 10

/// Default reconnection delay in milliseconds
var DEFAULT_RECONNECT_DELAY = 1000

/// Maximum reconnection delay cap in milliseconds (30s)
var MAX_RECONNECT_DELAY_CAP = 30000

/// Default request timeout in milliseconds
var DEFAULT_REQUEST_TIMEOUT = 5000

/// Default client-side event buffer max size
var DEFAULT_BUFFER_SIZE = 100

/// Maximum SID length
var SID_LENGTH = 20

/// Default namespace
var DEFAULT_NAMESPACE = "/"

/// Record separator for multi-packet payloads
var RECORD_SEPARATOR = "\x1e"

/// Engine.IO protocol version
var EIO_VERSION = 4

/// Socket.IO protocol version
var SIO_VERSION = 5

// ============================================================
// CORS Defaults
// ============================================================

/// Default allowed origins
var CORS_ALLOW_ORIGIN  = "*"

/// Default allowed methods
var CORS_ALLOW_METHODS = "GET, POST, OPTIONS"

/// Default allowed headers
var CORS_ALLOW_HEADERS = "Content-Type, Authorization"

/// Default CORS max age in seconds
var CORS_MAX_AGE = "86400"

// ============================================================
// Exports
// ============================================================

exports.PACKET_OPEN = PACKET_OPEN
exports.PACKET_CLOSE = PACKET_CLOSE
exports.PACKET_PING = PACKET_PING
exports.PACKET_PONG = PACKET_PONG
exports.PACKET_MESSAGE = PACKET_MESSAGE
exports.PACKET_UPGRADE = PACKET_UPGRADE
exports.PACKET_NOOP = PACKET_NOOP

exports.SIO_CONNECT = SIO_CONNECT
exports.SIO_DISCONNECT = SIO_DISCONNECT
exports.SIO_EVENT = SIO_EVENT
exports.SIO_ACK = SIO_ACK
exports.SIO_CONNECT_ERROR = SIO_CONNECT_ERROR
exports.SIO_BINARY_EVENT = SIO_BINARY_EVENT
exports.SIO_BINARY_ACK = SIO_BINARY_ACK

exports.DISCONNECT_SERVER = DISCONNECT_SERVER
exports.DISCONNECT_CLIENT = DISCONNECT_CLIENT
exports.DISCONNECT_SHUTDOWN = DISCONNECT_SHUTDOWN
exports.DISCONNECT_PING_TIMEOUT = DISCONNECT_PING_TIMEOUT
exports.DISCONNECT_TRANSPORT_CLOSE = DISCONNECT_TRANSPORT_CLOSE
exports.DISCONNECT_TRANSPORT_ERROR = DISCONNECT_TRANSPORT_ERROR
exports.DISCONNECT_MIDDLEWARE = DISCONNECT_MIDDLEWARE
exports.DISCONNECT_PARSE_ERROR = DISCONNECT_PARSE_ERROR

exports.STATE_CONNECTING = STATE_CONNECTING
exports.STATE_CONNECTED = STATE_CONNECTED
exports.STATE_DISCONNECTING = STATE_DISCONNECTING
exports.STATE_DISCONNECTED = STATE_DISCONNECTED

exports.TRANSPORT_POLLING = TRANSPORT_POLLING
exports.TRANSPORT_WEBSOCKET = TRANSPORT_WEBSOCKET

exports.DEFAULT_PING_INTERVAL = DEFAULT_PING_INTERVAL
exports.DEFAULT_PING_TIMEOUT = DEFAULT_PING_TIMEOUT
exports.DEFAULT_MAX_PAYLOAD = DEFAULT_MAX_PAYLOAD
exports.DEFAULT_POLL_INTERVAL = DEFAULT_POLL_INTERVAL
exports.DEFAULT_MAX_RECONNECT_ATTEMPTS = DEFAULT_MAX_RECONNECT_ATTEMPTS
exports.DEFAULT_RECONNECT_DELAY = DEFAULT_RECONNECT_DELAY
exports.MAX_RECONNECT_DELAY_CAP = MAX_RECONNECT_DELAY_CAP
exports.DEFAULT_REQUEST_TIMEOUT = DEFAULT_REQUEST_TIMEOUT
exports.DEFAULT_BUFFER_SIZE = DEFAULT_BUFFER_SIZE
exports.SID_LENGTH = SID_LENGTH
exports.DEFAULT_NAMESPACE = DEFAULT_NAMESPACE
exports.RECORD_SEPARATOR = RECORD_SEPARATOR
exports.EIO_VERSION = EIO_VERSION
exports.SIO_VERSION = SIO_VERSION

exports.CORS_ALLOW_ORIGIN = CORS_ALLOW_ORIGIN
exports.CORS_ALLOW_METHODS = CORS_ALLOW_METHODS
exports.CORS_ALLOW_HEADERS = CORS_ALLOW_HEADERS
exports.CORS_MAX_AGE = CORS_MAX_AGE
