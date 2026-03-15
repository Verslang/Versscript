// ================================================================
// Socket Module — Packet Parser
// Engine.IO and Socket.IO protocol encoding/decoding
// Supports binary, acknowledgements, namespaces, and batching
// ================================================================

<settings: commentMode=javascript>

var C = require("./constants")
var U = require("./utils")

// ============================================================
// Engine.IO Packet Encoding
// ============================================================

/// Encode an Engine.IO packet to a string
/// @param type number — Packet type (0-6)
/// @param data string? — Optional packet data
/// @returns string — Encoded packet string
func encodeEnginePacket(type, data) {
    if (data == null || data == "") {
        return toString(type)
    }
    return toString(type) + data
}

/// Decode an Engine.IO packet string
/// @param raw string — Raw packet string
/// @returns object — { type: number, data: string? }
func decodeEnginePacket(raw) {
    if (raw == null || len(raw) == 0) {
        return { type: C.PACKET_NOOP, data: null }
    }
    var type = toNumber(charAt(raw, 0))
    var data = null
    if (len(raw) > 1) {
        data = substring(raw, 1, len(raw))
    }
    return { type: type, data: data }
}

// ============================================================
// Socket.IO Packet Encoding
// ============================================================

/// Encode a Socket.IO event packet: 42["eventName", data]
/// With optional namespace prefix: 42/chat,["eventName", data]
/// With optional ack ID: 42/chat,123["eventName", data]
/// @param eventName string — Event name
/// @param data any — Event data
/// @param ackId number? — Acknowledgement ID
/// @param nsp string? — Namespace (default: "/")
/// @returns string — Encoded packet
func encodeEvent(eventName, data, ackId, nsp) {
    var payload = "[\"" + U.jsonEscape(eventName) + "\""
    if (data != null) {
        payload = payload + "," + json.stringify(data)
    }
    payload = payload + "]"

    var packet = toString(C.PACKET_MESSAGE) + toString(C.SIO_EVENT)

    // Add namespace if not default
    if (nsp != null && nsp != "/" && nsp != "") {
        packet = packet + nsp + ","
    }

    // Add ack ID
    if (ackId != null) {
        packet = packet + toString(ackId)
    }

    return packet + payload
}

/// Encode a Socket.IO acknowledgement response: 43[data]
/// @param ackId number — The ack ID being responded to
/// @param data any — Response data
/// @param nsp string? — Namespace
/// @returns string — Encoded ack packet
func encodeAck(ackId, data, nsp) {
    var packet = toString(C.PACKET_MESSAGE) + toString(C.SIO_ACK)

    if (nsp != null && nsp != "/" && nsp != "") {
        packet = packet + nsp + ","
    }

    packet = packet + toString(ackId)

    if (data != null) {
        if (typeof(data) == "array") {
            packet = packet + json.stringify(data)
        } else {
            packet = packet + "[" + json.stringify(data) + "]"
        }
    } else {
        packet = packet + "[]"
    }

    return packet
}

/// Encode a Socket.IO connect packet: 40 or 40/namespace,
/// @param nsp string? — Namespace
/// @param authData object? — Authentication data
/// @returns string — Encoded connect packet
func encodeConnect(nsp, authData) {
    var packet = toString(C.PACKET_MESSAGE) + toString(C.SIO_CONNECT)

    if (nsp != null && nsp != "/" && nsp != "") {
        packet = packet + nsp + ","
    }

    if (authData != null) {
        packet = packet + json.stringify(authData)
    }

    return packet
}

/// Encode a Socket.IO disconnect packet: 41 or 41/namespace,
/// @param nsp string? — Namespace
/// @returns string — Encoded disconnect packet
func encodeDisconnect(nsp) {
    var packet = toString(C.PACKET_MESSAGE) + toString(C.SIO_DISCONNECT)

    if (nsp != null && nsp != "/" && nsp != "") {
        packet = packet + nsp + ","
    }

    return packet
}

/// Encode a Socket.IO connect error: 44{"message":"error"}
/// @param message string — Error message
/// @param data object? — Additional error data
/// @param nsp string? — Namespace
/// @returns string — Encoded connect error
func encodeConnectError(message, data, nsp) {
    var packet = toString(C.PACKET_MESSAGE) + toString(C.SIO_CONNECT_ERROR)

    if (nsp != null && nsp != "/" && nsp != "") {
        packet = packet + nsp + ","
    }

    var errorObj = { message: message }
    if (data != null) {
        errorObj.data = data
    }

    return packet + json.stringify(errorObj)
}

// ============================================================
// Socket.IO Packet Decoding
// ============================================================

/// Decode a full Socket.IO packet string (Engine.IO + Socket.IO)
/// @param raw string — Raw packet string
/// @returns object — { engineType, socketType, namespace, data, ackId, error }
func decodePacket(raw) {
    if (raw == null || len(raw) == 0) { return null }

    var result = {
        engineType: -1,
        socketType: -1,
        namespace: "/",
        data: null,
        ackId: null,
        error: null
    }

    // First character is Engine.IO packet type
    result.engineType = toNumber(charAt(raw, 0))

    // Handle non-message Engine.IO packets
    if (result.engineType == C.PACKET_PING) { return result }
    if (result.engineType == C.PACKET_PONG) { return result }
    if (result.engineType == C.PACKET_NOOP) { return result }
    if (result.engineType == C.PACKET_UPGRADE) { return result }

    if (result.engineType == C.PACKET_OPEN) {
        if (len(raw) > 1) {
            result.data = json.parse(substring(raw, 1, len(raw)))
        }
        return result
    }

    if (result.engineType == C.PACKET_CLOSE) { return result }

    // Message packets — has Socket.IO type at position 1
    if (result.engineType == C.PACKET_MESSAGE && len(raw) > 1) {
        result.socketType = toNumber(charAt(raw, 1))
        var rest = substring(raw, 2, len(raw))

        // Parse namespace (starts with / and ends with ,)
        if (len(rest) > 0 && charAt(rest, 0) == "/") {
            var commaPos = -1
            var ci = 0
            while (ci < len(rest)) {
                if (charAt(rest, ci) == ",") {
                    commaPos = ci
                    break
                }
                ci = ci + 1
            }
            if (commaPos > 0) {
                result.namespace = substring(rest, 0, commaPos)
                rest = substring(rest, commaPos + 1, len(rest))
            } else {
                result.namespace = rest
                rest = ""
            }
        }

        // Parse acknowledgement ID (digits before JSON data)
        var ackStr = ""
        var pos = 0
        while (pos < len(rest)) {
            var c = charAt(rest, pos)
            if (c >= "0" && c <= "9") {
                ackStr = ackStr + c
                pos = pos + 1
            } else {
                break
            }
        }
        if (ackStr != "") {
            result.ackId = toNumber(ackStr)
        }

        // Remaining is JSON data
        var jsonStr = substring(rest, pos, len(rest))

        // Parse data based on socket type
        if (result.socketType == C.SIO_EVENT || result.socketType == C.SIO_BINARY_EVENT) {
            // Event: data is ["eventName", arg1, arg2, ...]
            if (jsonStr != "" && len(jsonStr) > 0) {
                result.data = json.parse(jsonStr)
            }
        } else if (result.socketType == C.SIO_ACK || result.socketType == C.SIO_BINARY_ACK) {
            // Ack: data is [response]
            if (jsonStr != "" && len(jsonStr) > 0) {
                result.data = json.parse(jsonStr)
            }
        } else if (result.socketType == C.SIO_CONNECT) {
            // Connect: data may contain {sid: "xxx"} or auth data
            if (jsonStr != "" && len(jsonStr) > 0) {
                result.data = json.parse(jsonStr)
            }
        } else if (result.socketType == C.SIO_CONNECT_ERROR) {
            // Connect error: data is {message: "error", data: ...}
            if (jsonStr != "" && len(jsonStr) > 0) {
                result.error = json.parse(jsonStr)
            }
        } else if (result.socketType == C.SIO_DISCONNECT) {
            // Disconnect: no data expected
        }

        return result
    }

    return result
}

// ============================================================
// Payload Encoding/Decoding (multiple packets)
// ============================================================

/// Encode multiple packets into a single payload string
/// Uses record separator (\x1e) between packets
/// @param packets array — Array of encoded packet strings
/// @returns string — Combined payload
func encodePayload(packets) {
    if (packets == null || len(packets) == 0) { return "" }

    var result = ""
    var i = 0
    while (i < len(packets)) {
        if (i > 0) {
            result = result + C.RECORD_SEPARATOR
        }
        result = result + packets[i]
        i = i + 1
    }
    return result
}

/// Decode a payload string into individual packet strings
/// @param payload string — Combined payload
/// @returns array — Array of individual packet strings
func decodePayload(payload) {
    if (payload == null || len(payload) == 0) { return [] }
    return string.split(payload, C.RECORD_SEPARATOR)
}

/// Decode a payload into parsed packet objects
/// @param payload string — Combined payload
/// @returns array — Array of decoded packet objects
func decodePayloadFull(payload) {
    var raw = decodePayload(payload)
    var result = []
    var i = 0
    while (i < len(raw)) {
        var pkt = decodePacket(raw[i])
        if (pkt != null) {
            result.push(pkt)
        }
        i = i + 1
    }
    return result
}

// ============================================================
// Binary Support (Base64)
// ============================================================

// Base64 character table
var _b64chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"

/// Encode a string to Base64
/// @param input string — Input string
/// @returns string — Base64 encoded string
func base64Encode(input) {
    if (input == null || len(input) == 0) { return "" }
    var result = ""
    var i = 0
    var inputLen = len(input)

    while (i < inputLen) {
        var a = toNumber(charAt(input, i))
        var b = 0
        var c = 0
        if (i + 1 < inputLen) { b = toNumber(charAt(input, i + 1)) }
        if (i + 2 < inputLen) { c = toNumber(charAt(input, i + 2)) }

        var n = (a * 65536) + (b * 256) + c

        result = result + charAt(_b64chars, math.floor(n / 262144) % 64)
        result = result + charAt(_b64chars, math.floor(n / 4096) % 64)

        if (i + 1 < inputLen) {
            result = result + charAt(_b64chars, math.floor(n / 64) % 64)
        } else {
            result = result + "="
        }

        if (i + 2 < inputLen) {
            result = result + charAt(_b64chars, n % 64)
        } else {
            result = result + "="
        }

        i = i + 3
    }
    return result
}

/// Decode a Base64 string
/// @param input string — Base64 string
/// @returns string — Decoded string
func base64Decode(input) {
    if (input == null || len(input) == 0) { return "" }

    // Build reverse lookup
    var result = ""
    var i = 0
    var inputLen = len(input)

    while (i < inputLen) {
        var a = _b64Lookup(charAt(input, i))
        var b = _b64Lookup(charAt(input, i + 1))
        var c = 0
        var d = 0
        var validC = false
        var validD = false

        if (i + 2 < inputLen && charAt(input, i + 2) != "=") {
            c = _b64Lookup(charAt(input, i + 2))
            validC = true
        }
        if (i + 3 < inputLen && charAt(input, i + 3) != "=") {
            d = _b64Lookup(charAt(input, i + 3))
            validD = true
        }

        var n = (a * 262144) + (b * 4096) + (c * 64) + d

        result = result + toString(math.floor(n / 65536) % 256)

        if (validC) {
            result = result + toString(math.floor(n / 256) % 256)
        }
        if (validD) {
            result = result + toString(n % 256)
        }

        i = i + 4
    }
    return result
}

// Internal: lookup Base64 character index
func _b64Lookup(ch) {
    var i = 0
    while (i < 64) {
        if (charAt(_b64chars, i) == ch) { return i }
        i = i + 1
    }
    return 0
}

// ============================================================
// Binary Packet Encoding (Socket.IO binary support)
// ============================================================

/// Encode a binary event packet with base64 data
/// @param eventName string — Event name
/// @param binaryData string — Binary/raw data to encode
/// @param ackId number? — Ack ID
/// @param nsp string? — Namespace
/// @returns string — Encoded binary event packet
func encodeBinaryEvent(eventName, binaryData, ackId, nsp) {
    var encoded = base64Encode(binaryData)
    var attachment = { _placeholder: true, num: 0 }

    var packet = toString(C.PACKET_MESSAGE) + toString(C.SIO_BINARY_EVENT)
    packet = packet + "1-" // 1 attachment

    if (nsp != null && nsp != "/" && nsp != "") {
        packet = packet + nsp + ","
    }
    if (ackId != null) {
        packet = packet + toString(ackId)
    }

    packet = packet + "[\"" + U.jsonEscape(eventName) + "\"," + json.stringify(attachment) + "]"
    // Binary payload follows as separate packet
    packet = packet + C.RECORD_SEPARATOR + "b" + encoded

    return packet
}

// ============================================================
// Packet Validation
// ============================================================

/// Validate that a decoded packet has the expected structure
/// @param packet object — Decoded packet object
/// @returns object — { valid: bool, error: string? }
func validatePacket(packet) {
    if (packet == null) {
        return { valid: false, error: "Null packet" }
    }

    if (packet.engineType < 0 || packet.engineType > 6) {
        return { valid: false, error: "Invalid engine packet type: " + toString(packet.engineType) }
    }

    if (packet.engineType == C.PACKET_MESSAGE) {
        if (packet.socketType < 0 || packet.socketType > 6) {
            return { valid: false, error: "Invalid socket packet type: " + toString(packet.socketType) }
        }

        // Events must have array data with event name as first element
        if (packet.socketType == C.SIO_EVENT || packet.socketType == C.SIO_BINARY_EVENT) {
            if (packet.data != null && typeof(packet.data) != "array") {
                return { valid: false, error: "Event data must be an array" }
            }
            if (packet.data != null && len(packet.data) == 0) {
                return { valid: false, error: "Event data must have at least one element (event name)" }
            }
            if (packet.data != null && typeof(packet.data[0]) != "string") {
                return { valid: false, error: "Event name must be a string" }
            }
        }
    }

    return { valid: true, error: null }
}

/// Check if a raw packet string exceeds the max payload size
/// @param raw string — Packet string
/// @param maxPayload number — Maximum allowed size in bytes
/// @returns bool — true if packet exceeds limit
func exceedsMaxPayload(raw, maxPayload) {
    if (raw == null) { return false }
    return len(raw) > maxPayload
}

// ============================================================
// Handshake Helpers
// ============================================================

/// Build an Engine.IO OPEN handshake response
/// @param sid string — Session ID
/// @param options object — Server options
/// @returns string — Encoded OPEN packet
func buildHandshakeResponse(sid, options) {
    var openData = {
        sid: sid,
        upgrades: [],
        pingInterval: options.pingInterval,
        pingTimeout: options.pingTimeout,
        maxPayload: options.maxPayload
    }
    return encodeEnginePacket(C.PACKET_OPEN, json.stringify(openData))
}

/// Build a Socket.IO CONNECT response with SID
/// @param sid string — Session ID
/// @param nsp string — Namespace
/// @returns string — Encoded CONNECT packet
func buildConnectResponse(sid, nsp) {
    var data = { sid: sid }
    return encodeConnect(nsp, data)
}

// ============================================================
// Exports
// ============================================================

exports.encodeEnginePacket = encodeEnginePacket
exports.decodeEnginePacket = decodeEnginePacket
exports.encodeEvent = encodeEvent
exports.encodeAck = encodeAck
exports.encodeConnect = encodeConnect
exports.encodeDisconnect = encodeDisconnect
exports.encodeConnectError = encodeConnectError
exports.decodePacket = decodePacket
exports.encodePayload = encodePayload
exports.decodePayload = decodePayload
exports.decodePayloadFull = decodePayloadFull
exports.base64Encode = base64Encode
exports.base64Decode = base64Decode
exports.encodeBinaryEvent = encodeBinaryEvent
exports.validatePacket = validatePacket
exports.exceedsMaxPayload = exceedsMaxPayload
exports.buildHandshakeResponse = buildHandshakeResponse
exports.buildConnectResponse = buildConnectResponse
