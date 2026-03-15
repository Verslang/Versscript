// ================================================================
// Socket Module — Pure Versscript Native Module
// Real-time bidirectional event-based communication (Socket.IO-like)
// Uses __httpRequest for REST and __streamExec for WebSocket
// ================================================================

<settings: commentMode=javascript>

// ============================================================
// Constants — Packet types (Engine.IO protocol)
// ============================================================

var PACKET_OPEN    = 0
var PACKET_CLOSE   = 1
var PACKET_PING    = 2
var PACKET_PONG    = 3
var PACKET_MESSAGE = 4
var PACKET_UPGRADE = 5
var PACKET_NOOP    = 6

// ============================================================
// Internal helpers
// ============================================================

// Generate a unique session ID
func _generateSid() {
    var chars = "abcdefghijklmnopqrstuvwxyz0123456789"
    var sid = ""
    var i = 0
    while (i < 20) {
        var idx = math.floor(math.random() * 36)
        sid = sid + string.charAt(chars, idx)
        i = i + 1
    }
    return sid
}

// Generate a unique numeric ID for ack tracking
var _ackCounter = 0
func _nextAckId() {
    _ackCounter = _ackCounter + 1
    return _ackCounter
}

// JSON escape helper
func _jsonEscape(s) {
    var result = ""
    var i = 0
    while (i < len(s)) {
        var ch = charAt(s, i)
        if (ch == "\\") { result = result + "\\\\" }
        else if (ch == "\"") { result = result + "\\\"" }
        else if (ch == "\n") { result = result + "\\n" }
        else if (ch == "\r") { result = result + "\\r" }
        else if (ch == "\t") { result = result + "\\t" }
        else { result = result + ch }
        i = i + 1
    }
    return result
}

// Encode a Socket.IO message packet: 42["event", data]
func _encodeEvent(eventName, data, ackId) {
    var payload = "[\"" + _jsonEscape(eventName) + "\""
    if (data != null) {
        payload = payload + "," + json.stringify(data)
    }
    if (ackId != null) {
        payload = payload + "]"
        return toString(PACKET_MESSAGE) + toString(2) + toString(ackId) + payload
    }
    payload = payload + "]"
    return toString(PACKET_MESSAGE) + toString(2) + payload
}

// Decode a Socket.IO packet string
func _decodePacket(raw) {
    if (raw == null || len(raw) == 0) { return null }

    var engineType = toNumber(charAt(raw, 0))
    var result = { engineType: engineType, socketType: -1, data: null, ackId: null }

    if (engineType == PACKET_PING) { return result }
    if (engineType == PACKET_PONG) { return result }
    if (engineType == PACKET_OPEN) {
        if (len(raw) > 1) {
            result.data = json.parse(substring(raw, 1, len(raw)))
        }
        return result
    }
    if (engineType == PACKET_CLOSE) { return result }

    // Message packet — has socket type at position 1
    if (engineType == PACKET_MESSAGE && len(raw) > 1) {
        result.socketType = toNumber(charAt(raw, 1))
        var rest = substring(raw, 2, len(raw))

        // Check for ack id (digits before the JSON)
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

        var jsonStr = substring(rest, pos, len(rest))
        if (jsonStr != "" && len(jsonStr) > 0) {
            result.data = json.parse(jsonStr)
        }
        return result
    }

    return result
}

// ============================================================
// Server — WebSocket server factory (Socket.IO-compatible)
// ============================================================

func Server(httpApp, options) {
    var io = {}
    var _sockets = {}       // sid -> socket object
    var _handlers = {}       // event -> [handler]
    var _rooms = {}          // roomName -> [sid]
    var _socketRooms = {}    // sid -> [roomName]
    var _namespaces = {}     // namespace -> { handlers, middleware }
    var _middleware = []     // global middleware
    var _pingInterval = 25000
    var _pingTimeout = 20000
    var _maxPayload = 1048576  // 1MB

    if (options != null && typeof(options) == "object") {
        if (hasKey(options, "pingInterval")) { _pingInterval = options.pingInterval }
        if (hasKey(options, "pingTimeout"))  { _pingTimeout = options.pingTimeout }
        if (hasKey(options, "maxPayload"))   { _maxPayload = options.maxPayload }
    }

    // Default namespace
    _namespaces["/"] = { handlers: {}, middleware: [] }

    // --------------------------------------------------------
    // Internal: create a socket object for a connected client
    // --------------------------------------------------------
    func _createSocket(sid, nsp) {
        var socket = {}
        socket.id = sid
        socket.connected = true
        socket.namespace = nsp
        socket._handlers = {}
        socket._ackCallbacks = {}
        socket._sendQueue = []
        socket.data = {}  // user-attached data
        socket.handshake = { time: time.now() }

        // on(event, handler) — register event handler
        socket.on = func(event, handler) {
            if (!hasKey(socket._handlers, event)) {
                socket._handlers[event] = []
            }
            socket._handlers[event].push(handler)
        }

        // emit(event, data, ackCallback) — send event to this client
        socket.emit = func(event, data, ackCallback) {
            var ackId = null
            if (ackCallback != null) {
                ackId = _nextAckId()
                socket._ackCallbacks[toString(ackId)] = ackCallback
            }
            var packet = _encodeEvent(event, data, ackId)
            socket._sendQueue.push(packet)
        }

        // join(room) — join a room
        socket.join = func(room) {
            if (!hasKey(_rooms, room)) {
                _rooms[room] = []
            }
            // Avoid duplicates
            var found = false
            var ri = 0
            while (ri < len(_rooms[room])) {
                if (_rooms[room][ri] == sid) { found = true }
                ri = ri + 1
            }
            if (!found) { _rooms[room].push(sid) }

            if (!hasKey(_socketRooms, sid)) {
                _socketRooms[sid] = []
            }
            var found2 = false
            var ri2 = 0
            while (ri2 < len(_socketRooms[sid])) {
                if (_socketRooms[sid][ri2] == room) { found2 = true }
                ri2 = ri2 + 1
            }
            if (!found2) { _socketRooms[sid].push(room) }
        }

        // leave(room) — leave a room
        socket.leave = func(room) {
            if (hasKey(_rooms, room)) {
                var newList = []
                var li = 0
                while (li < len(_rooms[room])) {
                    if (_rooms[room][li] != sid) {
                        newList.push(_rooms[room][li])
                    }
                    li = li + 1
                }
                _rooms[room] = newList
            }
            if (hasKey(_socketRooms, sid)) {
                var newRooms = []
                var lr = 0
                while (lr < len(_socketRooms[sid])) {
                    if (_socketRooms[sid][lr] != room) {
                        newRooms.push(_socketRooms[sid][lr])
                    }
                    lr = lr + 1
                }
                _socketRooms[sid] = newRooms
            }
        }

        // rooms — get rooms this socket is in
        socket.getRooms = func() {
            if (hasKey(_socketRooms, sid)) {
                return _socketRooms[sid]
            }
            return []
        }

        // disconnect() — disconnect this socket
        socket.disconnect = func() {
            socket.connected = false
            _cleanupSocket(sid)
        }

        // to(room) — return a broadcaster scoped to a room
        socket.to = func(room) {
            return {
                emit: func(event, data) {
                    _broadcastToRoom(room, event, data, sid)
                }
            }
        }

        // broadcast — emit to everyone except this socket
        socket.broadcast = {
            emit: func(event, data) {
                var allSids = keys(_sockets)
                var bi = 0
                while (bi < len(allSids)) {
                    if (allSids[bi] != sid) {
                        var targetSocket = _sockets[allSids[bi]]
                        if (targetSocket.connected) {
                            var packet = _encodeEvent(event, data, null)
                            targetSocket._sendQueue.push(packet)
                        }
                    }
                    bi = bi + 1
                }
            }
        }

        return socket
    }

    // --------------------------------------------------------
    // Internal: cleanup disconnected socket
    // --------------------------------------------------------
    func _cleanupSocket(sid) {
        // Remove from all rooms
        if (hasKey(_socketRooms, sid)) {
            var rooms = _socketRooms[sid]
            var ci = 0
            while (ci < len(rooms)) {
                var roomName = rooms[ci]
                if (hasKey(_rooms, roomName)) {
                    var updated = []
                    var ui = 0
                    while (ui < len(_rooms[roomName])) {
                        if (_rooms[roomName][ui] != sid) {
                            updated.push(_rooms[roomName][ui])
                        }
                        ui = ui + 1
                    }
                    _rooms[roomName] = updated
                }
                ci = ci + 1
            }
        }
        // Fire disconnect handlers on the socket
        if (hasKey(_sockets, sid)) {
            var sock = _sockets[sid]
            if (hasKey(sock._handlers, "disconnect")) {
                var dh = sock._handlers["disconnect"]
                var di = 0
                while (di < len(dh)) {
                    dh[di]("transport close")
                    di = di + 1
                }
            }
        }
    }

    // --------------------------------------------------------
    // Internal: broadcast to a room, excluding a socket
    // --------------------------------------------------------
    func _broadcastToRoom(room, event, data, excludeSid) {
        if (!hasKey(_rooms, room)) { return null }
        var members = _rooms[room]
        var mi = 0
        while (mi < len(members)) {
            var memberSid = members[mi]
            if (memberSid != excludeSid && hasKey(_sockets, memberSid)) {
                var sock = _sockets[memberSid]
                if (sock.connected) {
                    var packet = _encodeEvent(event, data, null)
                    sock._sendQueue.push(packet)
                }
            }
            mi = mi + 1
        }
    }

    // --------------------------------------------------------
    // Internal: dispatch incoming event to socket handlers
    // --------------------------------------------------------
    func _dispatchEvent(socket, eventName, data, ackId) {
        // Socket-level handlers
        if (hasKey(socket._handlers, eventName)) {
            var handlers = socket._handlers[eventName]
            var hi = 0
            while (hi < len(handlers)) {
                if (ackId != null) {
                    // Create acknowledge callback
                    var _sid = socket.id
                    var _ackId = ackId
                    var ackFn = func(response) {
                        if (hasKey(_sockets, _sid)) {
                            var ackPacket = toString(PACKET_MESSAGE) + "3" + toString(_ackId) + json.stringify(response)
                            _sockets[_sid]._sendQueue.push(ackPacket)
                        }
                    }
                    handlers[hi](data, ackFn)
                } else {
                    handlers[hi](data)
                }
                hi = hi + 1
            }
        }
    }

    // --------------------------------------------------------
    // Internal: handle incoming packet from a socket 
    // --------------------------------------------------------
    func _handlePacket(sid, raw) {
        var pkt = _decodePacket(raw)
        if (pkt == null) { return null }

        // Engine.IO level
        if (pkt.engineType == PACKET_PING) {
            // Respond with pong
            if (hasKey(_sockets, sid)) {
                _sockets[sid]._sendQueue.push(toString(PACKET_PONG))
            }
            return null
        }
        if (pkt.engineType == PACKET_CLOSE) {
            if (hasKey(_sockets, sid)) {
                _sockets[sid].connected = false
                _cleanupSocket(sid)
            }
            return null
        }

        // Socket.IO level — message packets
        if (pkt.engineType == PACKET_MESSAGE) {
            // type 0 = connect to namespace
            if (pkt.socketType == 0) {
                // Client connecting to namespace (already handled at HTTP level)
                return null
            }
            // type 1 = disconnect from namespace
            if (pkt.socketType == 1) {
                if (hasKey(_sockets, sid)) {
                    _sockets[sid].connected = false
                    _cleanupSocket(sid)
                }
                return null
            }
            // type 2 = event
            if (pkt.socketType == 2) {
                if (pkt.data != null && typeof(pkt.data) == "array") {
                    var eventName = pkt.data[0]
                    var eventData = null
                    if (len(pkt.data) > 1) { eventData = pkt.data[1] }
                    if (hasKey(_sockets, sid)) {
                        _dispatchEvent(_sockets[sid], eventName, eventData, pkt.ackId)
                    }
                }
                return null
            }
            // type 3 = ack response
            if (pkt.socketType == 3) {
                if (pkt.ackId != null && hasKey(_sockets, sid)) {
                    var ackKey = toString(pkt.ackId)
                    if (hasKey(_sockets[sid]._ackCallbacks, ackKey)) {
                        _sockets[sid]._ackCallbacks[ackKey](pkt.data)
                    }
                }
                return null
            }
        }
    }

    // ============================================================
    // Public API — io.on("connection", handler)
    // ============================================================

    io.on = func(event, handler) {
        if (!hasKey(_handlers, event)) {
            _handlers[event] = []
        }
        _handlers[event].push(handler)
    }

    // ============================================================
    // io.of(namespace) — get or create namespace
    // ============================================================

    io.of = func(nsp) {
        if (!hasKey(_namespaces, nsp)) {
            _namespaces[nsp] = { handlers: {}, middleware: [] }
        }
        return {
            on: func(event, handler) {
                if (!hasKey(_namespaces[nsp].handlers, event)) {
                    _namespaces[nsp].handlers[event] = []
                }
                _namespaces[nsp].handlers[event].push(handler)
            },
            emit: func(event, data) {
                // Emit to all sockets in namespace
                var allSids = keys(_sockets)
                var ni = 0
                while (ni < len(allSids)) {
                    var sock = _sockets[allSids[ni]]
                    if (sock.connected && sock.namespace == nsp) {
                        var packet = _encodeEvent(event, data, null)
                        sock._sendQueue.push(packet)
                    }
                    ni = ni + 1
                }
            },
            to: func(room) {
                return {
                    emit: func(event, data) {
                        _broadcastToRoom(room, event, data, null)
                    }
                }
            },
            use: func(fn) {
                _namespaces[nsp].middleware.push(fn)
            }
        }
    }

    // ============================================================
    // io.to(room) — broadcast to a room
    // ============================================================

    io.to = func(room) {
        return {
            emit: func(event, data) {
                _broadcastToRoom(room, event, data, null)
            }
        }
    }

    // ============================================================
    // io.emit(event, data) — broadcast to ALL connected sockets
    // ============================================================

    io.emit = func(event, data) {
        var allSids = keys(_sockets)
        var ei = 0
        while (ei < len(allSids)) {
            var sock = _sockets[allSids[ei]]
            if (sock.connected) {
                var packet = _encodeEvent(event, data, null)
                sock._sendQueue.push(packet)
            }
            ei = ei + 1
        }
    }

    // ============================================================
    // io.use(fn) — add global middleware
    // ============================================================

    io.use = func(fn) {
        _middleware.push(fn)
    }

    // ============================================================
    // io.getConnectedSockets() — get count of connected sockets
    // ============================================================

    io.getConnectedSockets = func() {
        var count = 0
        var allSids = keys(_sockets)
        var si = 0
        while (si < len(allSids)) {
            if (_sockets[allSids[si]].connected) { count = count + 1 }
            si = si + 1
        }
        return count
    }

    // ============================================================
    // io.in(room) / io.to(room) — alias
    // ============================================================

    io.in = io.to

    // ============================================================
    // io.fetchSockets() — get all connected socket objects
    // ============================================================

    io.fetchSockets = func() {
        var result = []
        var allSids = keys(_sockets)
        var fi = 0
        while (fi < len(allSids)) {
            if (_sockets[allSids[fi]].connected) {
                result.push(_sockets[allSids[fi]])
            }
            fi = fi + 1
        }
        return result
    }

    // ============================================================
    // HTTP route handlers (polling transport)
    // These get registered on the httpApp
    // ============================================================

    if (httpApp != null) {
        // Handshake endpoint
        server.route(httpApp, "GET", "/socket.io/", func(req) {
            var transport = ""
            if (hasKey(req, "query") && hasKey(req.query, "transport")) {
                transport = req.query.transport
            }

            var sid = ""
            if (hasKey(req, "query") && hasKey(req.query, "sid")) {
                sid = req.query.sid
            }

            // New connection handshake
            if (sid == "") {
                sid = _generateSid()
                var nsp = "/"

                // Create socket
                var socket = _createSocket(sid, nsp)
                _sockets[sid] = socket

                // Auto-join the socket's own room
                socket.join(sid)

                // Run global middleware
                var mi = 0
                var allowed = true
                while (mi < len(_middleware)) {
                    var nextCalled = false
                    _middleware[mi](socket, func(err) {
                        if (err != null) { allowed = false }
                        nextCalled = true
                    })
                    if (!allowed) { break }
                    mi = mi + 1
                }

                if (!allowed) {
                    return {
                        status: 403,
                        body: json.stringify({ error: "Connection rejected by middleware" }),
                        headers: { "Content-Type": "application/json", "Access-Control-Allow-Origin": "*" }
                    }
                }

                // Fire connection handlers
                if (hasKey(_handlers, "connection")) {
                    var ch = _handlers["connection"]
                    var ci = 0
                    while (ci < len(ch)) {
                        ch[ci](socket)
                        ci = ci + 1
                    }
                }

                // Build handshake response (Engine.IO OPEN packet)
                var openData = {
                    sid: sid,
                    upgrades: [],
                    pingInterval: _pingInterval,
                    pingTimeout: _pingTimeout,
                    maxPayload: _maxPayload
                }

                return {
                    status: 200,
                    body: toString(PACKET_OPEN) + json.stringify(openData),
                    headers: {
                        "Content-Type": "text/plain; charset=UTF-8",
                        "Access-Control-Allow-Origin": "*",
                        "Access-Control-Allow-Credentials": "true"
                    }
                }
            }

            // Existing connection — poll for messages
            if (hasKey(_sockets, sid) && _sockets[sid].connected) {
                var socket = _sockets[sid]
                var messages = []

                // Drain the send queue
                while (len(socket._sendQueue) > 0) {
                    var msg = socket._sendQueue[0]
                    // Remove first element
                    var newQueue = []
                    var qi = 1
                    while (qi < len(socket._sendQueue)) {
                        newQueue.push(socket._sendQueue[qi])
                        qi = qi + 1
                    }
                    socket._sendQueue = newQueue
                    messages.push(msg)
                }

                if (len(messages) == 0) {
                    // No messages — send a noop to keep connection alive
                    return {
                        status: 200,
                        body: toString(PACKET_NOOP),
                        headers: {
                            "Content-Type": "text/plain; charset=UTF-8",
                            "Access-Control-Allow-Origin": "*"
                        }
                    }
                }

                // Return queued messages
                var responseBody = ""
                var mi = 0
                while (mi < len(messages)) {
                    if (mi > 0) { responseBody = responseBody + "\x1e" }  // record separator
                    responseBody = responseBody + messages[mi]
                    mi = mi + 1
                }

                return {
                    status: 200,
                    body: responseBody,
                    headers: {
                        "Content-Type": "text/plain; charset=UTF-8",
                        "Access-Control-Allow-Origin": "*"
                    }
                }
            }

            return {
                status: 400,
                body: json.stringify({ error: "Invalid session" }),
                headers: { "Content-Type": "application/json", "Access-Control-Allow-Origin": "*" }
            }
        })

        // POST — client sends messages to server
        server.route(httpApp, "POST", "/socket.io/", func(req) {
            var sid = ""
            if (hasKey(req, "query") && hasKey(req.query, "sid")) {
                sid = req.query.sid
            }

            if (sid == "" || !hasKey(_sockets, sid) || !_sockets[sid].connected) {
                return {
                    status: 400,
                    body: json.stringify({ error: "Invalid session" }),
                    headers: { "Content-Type": "application/json", "Access-Control-Allow-Origin": "*" }
                }
            }

            // Parse incoming packets
            var body = ""
            if (hasKey(req, "body")) { body = req.body }

            // Split by record separator if multiple packets
            var packets = string.split(body, "\x1e")
            if (len(packets) == 0) { packets = [body] }

            var pi = 0
            while (pi < len(packets)) {
                _handlePacket(sid, packets[pi])
                pi = pi + 1
            }

            return {
                status: 200,
                body: "ok",
                headers: {
                    "Content-Type": "text/plain",
                    "Access-Control-Allow-Origin": "*"
                }
            }
        })

        // CORS preflight
        server.route(httpApp, "OPTIONS", "/socket.io/", func(req) {
            return {
                status: 204,
                body: "",
                headers: {
                    "Access-Control-Allow-Origin": "*",
                    "Access-Control-Allow-Methods": "GET, POST, OPTIONS",
                    "Access-Control-Allow-Headers": "Content-Type",
                    "Access-Control-Max-Age": "86400"
                }
            }
        })
    }

    return io
}

// ============================================================
// Client — Socket.IO client (for connecting to a server)
// ============================================================

func Client(url, options) {
    var client = {}
    var _url = url
    var _handlers = {}
    var _sid = ""
    var _connected = false
    var _reconnect = true
    var _reconnectAttempts = 0
    var _maxReconnectAttempts = 10
    var _reconnectDelay = 1000
    var _pollInterval = 250
    var _ackCallbacks = {}

    if (options != null && typeof(options) == "object") {
        if (hasKey(options, "reconnect")) { _reconnect = options.reconnect }
        if (hasKey(options, "maxReconnectAttempts")) { _maxReconnectAttempts = options.maxReconnectAttempts }
        if (hasKey(options, "reconnectDelay")) { _reconnectDelay = options.reconnectDelay }
        if (hasKey(options, "pollInterval")) { _pollInterval = options.pollInterval }
    }

    client.id = ""
    client.connected = false

    // on(event, handler) — register event handler
    client.on = func(event, handler) {
        if (!hasKey(_handlers, event)) {
            _handlers[event] = []
        }
        _handlers[event].push(handler)
    }

    // off(event) — remove all handlers for event
    client.off = func(event) {
        if (hasKey(_handlers, event)) {
            _handlers[event] = []
        }
    }

    // Internal: fire event handlers
    func _fireEvent(event, data) {
        if (hasKey(_handlers, event)) {
            var handlers = _handlers[event]
            var hi = 0
            while (hi < len(handlers)) {
                handlers[hi](data)
                hi = hi + 1
            }
        }
    }

    // emit(event, data, ackCallback) — send event to server
    client.emit = func(event, data, ackCallback) {
        if (!_connected || _sid == "") { return null }

        var ackId = null
        if (ackCallback != null) {
            ackId = _nextAckId()
            _ackCallbacks[toString(ackId)] = ackCallback
        }

        var packet = _encodeEvent(event, data, ackId)

        // POST to server
        var postUrl = _url + "/socket.io/?EIO=4&transport=polling&sid=" + _sid
        __httpRequest("POST", postUrl, { "Content-Type": "text/plain" }, packet)
    }

    // connect() — initiate connection with handshake
    client.connect = func() {
        // Step 1: Handshake
        var handshakeUrl = _url + "/socket.io/?EIO=4&transport=polling"
        var resp = __httpRequest("GET", handshakeUrl, {})

        if (resp == null || resp == "") {
            _fireEvent("connect_error", "Handshake failed")
            if (_reconnect) { _attemptReconnect() }
            return null
        }

        // Parse OPEN packet: 0{...json...}
        if (charAt(resp, 0) != "0") {
            _fireEvent("connect_error", "Invalid handshake response")
            return null
        }

        var openData = json.parse(substring(resp, 1, len(resp)))
        if (openData == null || !hasKey(openData, "sid")) {
            _fireEvent("connect_error", "Missing SID in handshake")
            return null
        }

        _sid = openData.sid
        client.id = _sid
        _connected = true
        client.connected = true
        _reconnectAttempts = 0

        _fireEvent("connect", null)

        // Start polling loop
        _pollLoop()
    }

    // Internal: reconnect with exponential backoff
    func _attemptReconnect() {
        if (_reconnectAttempts >= _maxReconnectAttempts) {
            _fireEvent("reconnect_failed", null)
            return null
        }
        _reconnectAttempts = _reconnectAttempts + 1
        // Exponential backoff: delay * 2^(attempts-1), capped at 30s
        var delay = _reconnectDelay * math.pow(2, _reconnectAttempts - 1)
        if (delay > 30000) { delay = 30000 }

        _fireEvent("reconnect_attempt", _reconnectAttempts)
        time.sleep(delay)
        client.connect()
    }

    // Internal: long-polling loop
    func _pollLoop() {
        while (_connected) {
            var pollUrl = _url + "/socket.io/?EIO=4&transport=polling&sid=" + _sid
            var resp = __httpRequest("GET", pollUrl, {})

            if (resp == null || resp == "") {
                _connected = false
                client.connected = false
                _fireEvent("disconnect", "transport error")
                if (_reconnect) { _attemptReconnect() }
                return null
            }

            // Parse response (may contain multiple packets separated by \x1e)
            var packets = string.split(resp, "\x1e")
            if (len(packets) == 0) { packets = [resp] }

            var pi = 0
            while (pi < len(packets)) {
                var raw = packets[pi]
                if (len(raw) > 0) {
                    var pkt = _decodePacket(raw)
                    if (pkt != null) {
                        // Engine.IO ping
                        if (pkt.engineType == PACKET_PING) {
                            // Send pong
                            var pongUrl = _url + "/socket.io/?EIO=4&transport=polling&sid=" + _sid
                            __httpRequest("POST", pongUrl, { "Content-Type": "text/plain" }, toString(PACKET_PONG))
                        }
                        // Engine.IO close
                        if (pkt.engineType == PACKET_CLOSE) {
                            _connected = false
                            client.connected = false
                            _fireEvent("disconnect", "server close")
                            return null
                        }
                        // Socket.IO event
                        if (pkt.engineType == PACKET_MESSAGE && pkt.socketType == 2) {
                            if (pkt.data != null && typeof(pkt.data) == "array" && len(pkt.data) > 0) {
                                var eventName = pkt.data[0]
                                var eventData = null
                                if (len(pkt.data) > 1) { eventData = pkt.data[1] }
                                _fireEvent(eventName, eventData)
                            }
                        }
                        // Socket.IO ack
                        if (pkt.engineType == PACKET_MESSAGE && pkt.socketType == 3) {
                            if (pkt.ackId != null) {
                                var ackKey = toString(pkt.ackId)
                                if (hasKey(_ackCallbacks, ackKey)) {
                                    _ackCallbacks[ackKey](pkt.data)
                                }
                            }
                        }
                        // Noop — just continue
                    }
                }
                pi = pi + 1
            }

            time.sleep(_pollInterval)
        }
    }

    // disconnect() — close the connection
    client.disconnect = func() {
        if (_connected && _sid != "") {
            // Send close packet
            var closeUrl = _url + "/socket.io/?EIO=4&transport=polling&sid=" + _sid
            __httpRequest("POST", closeUrl, { "Content-Type": "text/plain" }, toString(PACKET_CLOSE))
        }
        _connected = false
        client.connected = false
        _reconnect = false
        _fireEvent("disconnect", "client disconnect")
    }

    return client
}

// ============================================================
// Exports
// ============================================================

exports.Server = Server
exports.Client = Client
exports.PACKET_OPEN = PACKET_OPEN
exports.PACKET_CLOSE = PACKET_CLOSE
exports.PACKET_PING = PACKET_PING
exports.PACKET_PONG = PACKET_PONG
exports.PACKET_MESSAGE = PACKET_MESSAGE
exports.PACKET_UPGRADE = PACKET_UPGRADE
exports.PACKET_NOOP = PACKET_NOOP
