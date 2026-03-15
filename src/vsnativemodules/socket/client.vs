// ================================================================
// Socket Module — Client
// Full Socket.IO-compatible client implementation
// Auto-reconnection, event buffering, ack callbacks with timeout,
// catch-all listeners, transport management, volatile events
// ================================================================

<settings: commentMode=javascript>

var C = require("./constants")
var U = require("./utils")
var P = require("./parser")
var E = require("./events")

// ============================================================
// Client Factory
// ============================================================

/// Create a Socket.IO client that connects to a server
/// @param url string — Server URL (e.g. "http://localhost:3000")
/// @param options object — Configuration: {reconnect, maxReconnectAttempts, reconnectDelay, reconnectDelayMax, randomizationFactor, pollInterval, timeout, auth, path, autoConnect, forceNew}
/// @returns object — Client instance with connect/disconnect/emit/on etc.
func Client(url, options) {
    var client = E.EventEmitter()
    var _url = url
    var _opts = U.validateClientOptions(options)
    var _sid = ""
    var _connected = false
    var _disconnected = true
    var _reconnecting = false
    var _reconnectAttempts = 0
    var _manualDisconnect = false
    var _ackCallbacks = {}
    var _sendBuffer = []         // events queued while disconnected
    var _anyIncoming = []        // catch-all incoming event handlers
    var _anyOutgoing = []        // catch-all outgoing event handlers
    var _volatile = false        // volatile flag for next emit
    var _auth = {}               // authentication data
    var _path = "/socket.io/"
    var _autoConnect = true
    var _lastPingTime = 0
    var _pingInterval = 25000
    var _pingTimeout = 20000
    var _transportState = C.STATE_DISCONNECTED

    if (options != null && typeof(options) == "object") {
        if (hasKey(options, "auth")) { _auth = options.auth }
        if (hasKey(options, "path")) { _path = options.path }
        if (hasKey(options, "autoConnect")) { _autoConnect = options.autoConnect }
    }

    client.id = ""
    client.connected = false
    client.disconnected = true
    client.recovered = false
    client.auth = _auth

    // ---- Internal helpers ----

    /// Fire incoming event handlers
    func _dispatchIncoming(event, data) {
        // Fire catch-all incoming handlers
        var aIdx = 0
        while (aIdx < len(_anyIncoming)) {
            _anyIncoming[aIdx](event, data)
            aIdx = aIdx + 1
        }
        // Fire specific handlers via EventEmitter
        client.emit(event, data)
    }

    /// Fire outgoing event handlers (for catch-all outgoing listeners)
    func _notifyOutgoing(event, data) {
        var oIdx = 0
        while (oIdx < len(_anyOutgoing)) {
            _anyOutgoing[oIdx](event, data)
            oIdx = oIdx + 1
        }
    }

    /// Flush the send buffer (send all queued events)
    func _flushSendBuffer() {
        if (!_connected || _sid == "") { return null }
        var bi = 0
        while (bi < len(_sendBuffer)) {
            var entry = _sendBuffer[bi]
            var postUrl = _url + _path + "?EIO=4&transport=polling&sid=" + _sid
            __httpRequest("POST", postUrl, { "Content-Type": "text/plain" }, entry.packet)
            bi = bi + 1
        }
        _sendBuffer = []
    }

    /// Check ack timeouts
    func _checkAckTimeouts() {
        var ackKeys = keys(_ackCallbacks)
        var ci = 0
        while (ci < len(ackKeys)) {
            var entry = _ackCallbacks[ackKeys[ci]]
            if (entry.timeout > 0) {
                var elapsed = U.nowMs() - entry.created
                if (elapsed > entry.timeout) {
                    entry.fn({ error: "ack timeout", timeout: entry.timeout })
                    deleteProperty(_ackCallbacks, ackKeys[ci])
                }
            }
            ci = ci + 1
        }
    }

    // ---- Connection Management ----

    // Override emit so that non-reserved events are sent to server
    var _superEmit = client.emit
    /// Emit an event — reserved events fire locally, other events are sent to server
    /// @param event string — Event name
    /// @param data any — Data to send
    /// @param ackCallback function — Optional ack callback
    /// @returns object — This client
    client.emit = func(event, data, ackCallback) {
        // Reserved events go through local EventEmitter
        if (event == "connect" || event == "disconnect" ||
            event == "connect_error" || event == "reconnect" ||
            event == "reconnect_attempt" || event == "reconnect_failed" ||
            event == "reconnect_error" || event == "ping" || event == "pong") {
            _superEmit(event, data)
            return client
        }

        // Notify outgoing catch-all handlers
        _notifyOutgoing(event, data)

        var ackId = null
        if (ackCallback != null) {
            ackId = U.nextAckId()
            _ackCallbacks[toString(ackId)] = {
                fn: ackCallback,
                timeout: client._timeout || 0,
                created: U.nowMs()
            }
        }

        var packet = P.encodeEvent(event, data, ackId, "/")

        // Volatile: skip if not connected
        if (_volatile) {
            _volatile = false
            if (_connected && _sid != "") {
                var postUrl = _url + _path + "?EIO=4&transport=polling&sid=" + _sid
                __httpRequest("POST", postUrl, { "Content-Type": "text/plain" }, packet)
            }
            return client
        }

        // If connected, send immediately. Otherwise, buffer.
        if (_connected && _sid != "") {
            var postUrl = _url + _path + "?EIO=4&transport=polling&sid=" + _sid
            __httpRequest("POST", postUrl, { "Content-Type": "text/plain" }, packet)
        } else {
            _sendBuffer.push({ event: event, data: data, packet: packet })
        }

        return client
    }

    /// Emit with timeout for ack callback
    /// @param ms number — Timeout in milliseconds
    /// @returns object — This client (chain with .emit)
    client.timeout = func(ms) {
        client._timeout = ms
        return client
    }

    /// Set volatile flag — next emit can be dropped if not connected
    /// @returns object — This client
    client.setVolatile = func() {
        _volatile = true
        return client
    }

    // ---- Catch-all listeners ----

    /// Register a handler for any incoming event
    /// @param handler function — Handler(event, data)
    /// @returns object — This client
    client.onAny = func(handler) {
        _anyIncoming.push(handler)
        return client
    }

    /// Remove an any-incoming handler
    /// @param handler function — Handler to remove (null = remove all)
    /// @returns object — This client
    client.offAny = func(handler) {
        if (handler == null) {
            _anyIncoming = []
            return client
        }
        var newHandlers = []
        var oi = 0
        while (oi < len(_anyIncoming)) {
            if (_anyIncoming[oi] != handler) {
                newHandlers.push(_anyIncoming[oi])
            }
            oi = oi + 1
        }
        _anyIncoming = newHandlers
        return client
    }

    /// Prepend an any-incoming handler
    /// @param handler function — Handler to prepend
    /// @returns object — This client
    client.prependAny = func(handler) {
        var newHandlers = [handler]
        var pi = 0
        while (pi < len(_anyIncoming)) {
            newHandlers.push(_anyIncoming[pi])
            pi = pi + 1
        }
        _anyIncoming = newHandlers
        return client
    }

    /// Register a handler for any outgoing event
    /// @param handler function — Handler(event, data)
    /// @returns object — This client
    client.onAnyOutgoing = func(handler) {
        _anyOutgoing.push(handler)
        return client
    }

    /// Remove an outgoing catch-all handler
    /// @param handler function — Handler to remove (null = remove all)
    /// @returns object — This client
    client.offAnyOutgoing = func(handler) {
        if (handler == null) {
            _anyOutgoing = []
            return client
        }
        var newHandlers = []
        var oi = 0
        while (oi < len(_anyOutgoing)) {
            if (_anyOutgoing[oi] != handler) {
                newHandlers.push(_anyOutgoing[oi])
            }
            oi = oi + 1
        }
        _anyOutgoing = newHandlers
        return client
    }

    // ---- Connection ----

    /// Connect to the server (initiate handshake)
    /// @returns object — This client
    client.connect = func() {
        if (_connected) { return client }

        _manualDisconnect = false
        _transportState = C.STATE_CONNECTING

        // Step 1: Engine.IO handshake
        var handshakeUrl = _url + _path + "?EIO=" + toString(C.EIO_VERSION) + "&transport=polling"

        // Add auth data if present
        if (_auth != null && typeof(_auth) == "object" && len(keys(_auth)) > 0) {
            handshakeUrl = handshakeUrl + "&auth=" + json.stringify(_auth)
        }

        var resp = __httpRequest("GET", handshakeUrl, {})

        if (resp == null || resp == "") {
            _transportState = C.STATE_DISCONNECTED
            _superEmit("connect_error", { message: "Handshake failed: no response" })
            if (_opts.reconnect && !_manualDisconnect) {
                _attemptReconnect()
            }
            return client
        }

        // Parse response (may have multiple packets separated by \x1e)
        var parts = string.split(resp, "\x1e")
        var openPart = parts[0]

        // Parse OPEN packet: 0{...json...}
        if (len(openPart) < 2 || charAt(openPart, 0) != "0") {
            _transportState = C.STATE_DISCONNECTED
            _superEmit("connect_error", { message: "Invalid handshake response" })
            if (_opts.reconnect && !_manualDisconnect) {
                _attemptReconnect()
            }
            return client
        }

        var openData = json.parse(substring(openPart, 1, len(openPart)))
        if (openData == null || !hasKey(openData, "sid")) {
            _transportState = C.STATE_DISCONNECTED
            _superEmit("connect_error", { message: "Missing SID in handshake" })
            if (_opts.reconnect && !_manualDisconnect) {
                _attemptReconnect()
            }
            return client
        }

        _sid = openData.sid
        client.id = _sid
        _connected = true
        _disconnected = false
        client.connected = true
        client.disconnected = false
        _reconnectAttempts = 0
        _reconnecting = false
        _transportState = C.STATE_CONNECTED

        // Extract server settings
        if (hasKey(openData, "pingInterval")) { _pingInterval = openData.pingInterval }
        if (hasKey(openData, "pingTimeout")) { _pingTimeout = openData.pingTimeout }

        // Check for connect confirmation in response
        if (len(parts) > 1) {
            var connectPart = parts[1]
            var connectPkt = P.decodePacket(connectPart)
            if (connectPkt != null && connectPkt.engineType == C.PACKET_MESSAGE &&
                connectPkt.socketType == C.SIO_CONNECT) {
                // Connected to namespace successfully
                if (connectPkt.data != null && hasKey(connectPkt.data, "sid")) {
                    // Server may assign a different SID for the namespace
                    client.id = connectPkt.data.sid
                }
            }
        }

        // Fire connect event
        _superEmit("connect", null)

        // Flush send buffer
        _flushSendBuffer()

        // Start polling loop
        _pollLoop()

        return client
    }

    /// Alias for connect()
    client.open = client.connect

    /// Reconnect with exponential backoff
    func _attemptReconnect() {
        if (_manualDisconnect) { return null }
        if (_reconnectAttempts >= _opts.maxReconnectAttempts) {
            _reconnecting = false
            _superEmit("reconnect_failed", null)
            return null
        }

        _reconnecting = true
        _reconnectAttempts = _reconnectAttempts + 1

        // Exponential backoff with jitter
        var delay = _opts.reconnectDelay * math.pow(2, _reconnectAttempts - 1)
        if (delay > _opts.reconnectDelayMax) { delay = _opts.reconnectDelayMax }

        // Add randomization factor
        var jitter = delay * _opts.randomizationFactor
        delay = delay + (math.random() * jitter * 2 - jitter)
        delay = math.floor(delay)

        _superEmit("reconnect_attempt", _reconnectAttempts)
        U.debug("client", "Reconnect attempt " + toString(_reconnectAttempts) + " in " + toString(delay) + "ms")

        time.sleep(delay)

        // Try to connect
        _connected = false
        _disconnected = true
        client.connected = false
        client.disconnected = true
        _sid = ""

        client.connect()

        if (_connected) {
            _superEmit("reconnect", _reconnectAttempts)
        } else {
            _superEmit("reconnect_error", { attempt: _reconnectAttempts })
        }
    }

    /// Long-polling loop
    func _pollLoop() {
        while (_connected) {
            var pollUrl = _url + _path + "?EIO=" + toString(C.EIO_VERSION) + "&transport=polling&sid=" + _sid
            var resp = __httpRequest("GET", pollUrl, {})

            if (resp == null || resp == "") {
                _connected = false
                _disconnected = true
                client.connected = false
                client.disconnected = true
                _transportState = C.STATE_DISCONNECTED
                _superEmit("disconnect", C.DISCONNECT_TRANSPORT_ERROR)

                if (_opts.reconnect && !_manualDisconnect) {
                    _attemptReconnect()
                }
                return null
            }

            // Check ack timeouts
            _checkAckTimeouts()

            // Parse response (may contain multiple packets)
            var packets = string.split(resp, "\x1e")
            if (len(packets) == 0) { packets = [resp] }

            var pi = 0
            while (pi < len(packets)) {
                var raw = packets[pi]
                if (len(raw) > 0) {
                    _handleIncomingPacket(raw)
                }
                pi = pi + 1
            }

            time.sleep(_opts.pollInterval)
        }
    }

    /// Handle a single incoming packet
    func _handleIncomingPacket(raw) {
        var pkt = P.decodePacket(raw)
        if (pkt == null) { return null }

        // Engine.IO level
        if (pkt.engineType == C.PACKET_OPEN) {
            // Re-handshake (shouldn't happen in normal flow)
            return null
        }
        if (pkt.engineType == C.PACKET_PING) {
            // Send pong
            _superEmit("ping", null)
            var pongUrl = _url + _path + "?EIO=" + toString(C.EIO_VERSION) + "&transport=polling&sid=" + _sid
            __httpRequest("POST", pongUrl, { "Content-Type": "text/plain" }, toString(C.PACKET_PONG))
            _superEmit("pong", null)
            return null
        }
        if (pkt.engineType == C.PACKET_PONG) {
            _superEmit("pong", null)
            return null
        }
        if (pkt.engineType == C.PACKET_CLOSE) {
            _connected = false
            _disconnected = true
            client.connected = false
            client.disconnected = true
            _transportState = C.STATE_DISCONNECTED
            _superEmit("disconnect", C.DISCONNECT_SERVER_CLOSE)
            return null
        }
        if (pkt.engineType == C.PACKET_NOOP) {
            // Keep alive, ignore
            return null
        }

        // Socket.IO level
        if (pkt.engineType == C.PACKET_MESSAGE) {
            // SIO_CONNECT — connected to namespace
            if (pkt.socketType == C.SIO_CONNECT) {
                if (pkt.data != null && hasKey(pkt.data, "sid")) {
                    client.id = pkt.data.sid
                }
                _superEmit("connect", pkt.data)
                return null
            }
            // SIO_DISCONNECT — server disconnected us
            if (pkt.socketType == C.SIO_DISCONNECT) {
                _connected = false
                _disconnected = true
                client.connected = false
                client.disconnected = true
                _transportState = C.STATE_DISCONNECTED
                _superEmit("disconnect", C.DISCONNECT_SERVER_CLOSE)
                return null
            }
            // SIO_EVENT — incoming event
            if (pkt.socketType == C.SIO_EVENT) {
                if (pkt.data != null && typeof(pkt.data) == "array" && len(pkt.data) > 0) {
                    var eventName = pkt.data[0]
                    var eventData = null
                    if (len(pkt.data) > 1) { eventData = pkt.data[1] }

                    // Handle ack if present
                    if (pkt.ackId != null) {
                        var _ackIdLocal = pkt.ackId
                        var ackFn = func(response) {
                            if (_connected && _sid != "") {
                                var ackPacket = P.encodeAck(_ackIdLocal, response, "/")
                                var ackUrl = _url + _path + "?EIO=" + toString(C.EIO_VERSION) + "&transport=polling&sid=" + _sid
                                __httpRequest("POST", ackUrl, { "Content-Type": "text/plain" }, ackPacket)
                            }
                        }
                        // Fire with ack function as second arg
                        _dispatchIncoming(eventName, eventData)
                    } else {
                        _dispatchIncoming(eventName, eventData)
                    }
                }
                return null
            }
            // SIO_ACK — ack response from server
            if (pkt.socketType == C.SIO_ACK) {
                if (pkt.ackId != null) {
                    var ackKey = toString(pkt.ackId)
                    if (hasKey(_ackCallbacks, ackKey)) {
                        _ackCallbacks[ackKey].fn(pkt.data)
                        deleteProperty(_ackCallbacks, ackKey)
                    }
                }
                return null
            }
            // SIO_CONNECT_ERROR — connection error from server
            if (pkt.socketType == C.SIO_CONNECT_ERROR) {
                _connected = false
                _disconnected = true
                client.connected = false
                client.disconnected = true
                _transportState = C.STATE_DISCONNECTED
                _superEmit("connect_error", pkt.data)
                return null
            }
            // SIO_BINARY_EVENT
            if (pkt.socketType == C.SIO_BINARY_EVENT) {
                if (pkt.data != null && typeof(pkt.data) == "array" && len(pkt.data) > 0) {
                    var binEvent = pkt.data[0]
                    var binData = null
                    if (len(pkt.data) > 1) { binData = pkt.data[1] }
                    _dispatchIncoming(binEvent, binData)
                }
                return null
            }
            // SIO_BINARY_ACK
            if (pkt.socketType == C.SIO_BINARY_ACK) {
                if (pkt.ackId != null) {
                    var bAckKey = toString(pkt.ackId)
                    if (hasKey(_ackCallbacks, bAckKey)) {
                        _ackCallbacks[bAckKey].fn(pkt.data)
                        deleteProperty(_ackCallbacks, bAckKey)
                    }
                }
                return null
            }
        }
    }

    // ---- Disconnect ----

    /// Disconnect from the server
    /// @returns object — This client
    client.disconnect = func() {
        if (!_connected && !_reconnecting) { return client }

        _manualDisconnect = true
        _reconnecting = false
        _transportState = C.STATE_DISCONNECTING

        if (_connected && _sid != "") {
            // Send Socket.IO disconnect packet
            var disconnectPacket = P.encodeDisconnect("/")
            var disconnectUrl = _url + _path + "?EIO=" + toString(C.EIO_VERSION) + "&transport=polling&sid=" + _sid
            __httpRequest("POST", disconnectUrl, { "Content-Type": "text/plain" }, disconnectPacket)

            // Send Engine.IO close
            var closeUrl = _url + _path + "?EIO=" + toString(C.EIO_VERSION) + "&transport=polling&sid=" + _sid
            __httpRequest("POST", closeUrl, { "Content-Type": "text/plain" }, toString(C.PACKET_CLOSE))
        }

        _connected = false
        _disconnected = true
        client.connected = false
        client.disconnected = true
        _sid = ""
        _transportState = C.STATE_DISCONNECTED

        // Clear send buffer
        _sendBuffer = []

        _superEmit("disconnect", C.DISCONNECT_CLIENT)

        return client
    }

    /// Alias for disconnect()
    client.close = client.disconnect

    // ---- Utility ----

    /// Get the current transport state
    /// @returns string — "connecting", "connected", "disconnecting", or "disconnected"
    client.getState = func() {
        return _transportState
    }

    /// Get the send buffer length
    /// @returns number — Number of buffered events
    client.getBufferSize = func() {
        return len(_sendBuffer)
    }

    /// Check if the client is currently reconnecting
    /// @returns bool — true if reconnecting
    client.isReconnecting = func() {
        return _reconnecting
    }

    /// Get the number of reconnect attempts so far
    /// @returns number — Reconnect attempt count
    client.getReconnectAttempts = func() {
        return _reconnectAttempts
    }

    /// Manually trigger a reconnection
    /// @returns object — This client
    client.reconnect = func() {
        _manualDisconnect = false
        _connected = false
        client.connected = false
        _sid = ""
        _reconnectAttempts = 0
        client.connect()
        return client
    }

    /// Send a raw packet (for advanced usage)
    /// @param packet string — Raw packet string
    client.sendRawPacket = func(packet) {
        if (_connected && _sid != "") {
            var postUrl = _url + _path + "?EIO=" + toString(C.EIO_VERSION) + "&transport=polling&sid=" + _sid
            __httpRequest("POST", postUrl, { "Content-Type": "text/plain" }, packet)
        }
    }

    /// Send a ping to the server
    client.sendPing = func() {
        if (_connected && _sid != "") {
            _lastPingTime = U.nowMs()
            _superEmit("ping", null)
            var pingUrl = _url + _path + "?EIO=" + toString(C.EIO_VERSION) + "&transport=polling&sid=" + _sid
            __httpRequest("POST", pingUrl, { "Content-Type": "text/plain" }, toString(C.PACKET_PING))
        }
    }

    // Auto-connect if not disabled
    if (_autoConnect) {
        client.connect()
    }

    return client
}

// ============================================================
// Exports
// ============================================================

exports.Client = Client
