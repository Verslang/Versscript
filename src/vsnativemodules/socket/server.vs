// ================================================================
// Socket Module — Server
// Full Socket.IO-compatible server implementation
// Handles namespaces, rooms, middleware, acknowledgements,
// volatile events, timeout-ack, broadcasting, CORS, polling
// ================================================================

<settings: commentMode=javascript>

var C = require("./constants")
var U = require("./utils")
var P = require("./parser")
var E = require("./events")

// ============================================================
// Server Factory
// ============================================================

/// Create a Socket.IO server attached to an HTTP application
/// @param httpApp server — HTTP server from server.create()
/// @param options object — Configuration: {pingInterval, pingTimeout, maxPayload, cors, connectTimeout, path, serveClient, allowUpgrades, cookie}
/// @returns object — Server instance with on/emit/to/of/use/close etc.
func Server(httpApp, options) {
    var io = E.EventEmitter()
    var _sockets = {}          // sid -> socket object
    var _rooms = {}            // roomName -> { sids: {sid: true} }
    var _socketRooms = {}      // sid -> { roomName: true }
    var _namespaces = {}       // nsp path -> namespace object
    var _middleware = []        // global middleware stack
    var _opts = U.validateServerOptions(options)
    var _path = "/socket.io/"
    var _connectTimeout = 45000
    var _closed = false
    var _serverSideHandlers = {} // event -> [handler] for server-side emit

    if (options != null && typeof(options) == "object") {
        if (hasKey(options, "path")) { _path = options.path }
        if (hasKey(options, "connectTimeout")) { _connectTimeout = options.connectTimeout }
    }

    // --------------------------------------------------------
    // Room Management
    // --------------------------------------------------------

    /// Add a socket to a room
    func _roomAdd(sid, room) {
        if (!hasKey(_rooms, room)) {
            _rooms[room] = { sids: {} }
        }
        _rooms[room].sids[sid] = true

        if (!hasKey(_socketRooms, sid)) {
            _socketRooms[sid] = {}
        }
        _socketRooms[sid][room] = true
    }

    /// Remove a socket from a room
    func _roomDel(sid, room) {
        if (hasKey(_rooms, room)) {
            if (hasKey(_rooms[room].sids, sid)) {
                deleteProperty(_rooms[room].sids, sid)
            }
            // Clean up empty rooms
            if (len(keys(_rooms[room].sids)) == 0) {
                deleteProperty(_rooms, room)
            }
        }
        if (hasKey(_socketRooms, sid)) {
            if (hasKey(_socketRooms[sid], room)) {
                deleteProperty(_socketRooms[sid], room)
            }
        }
    }

    /// Remove a socket from ALL rooms
    func _roomDelAll(sid) {
        if (hasKey(_socketRooms, sid)) {
            var roomNames = keys(_socketRooms[sid])
            var ri = 0
            while (ri < len(roomNames)) {
                _roomDel(sid, roomNames[ri])
                ri = ri + 1
            }
        }
    }

    /// Get all sids in a room
    func _roomMembers(room) {
        if (!hasKey(_rooms, room)) { return [] }
        return keys(_rooms[room].sids)
    }

    /// Get room count
    func _roomCount(room) {
        if (!hasKey(_rooms, room)) { return 0 }
        return len(keys(_rooms[room].sids))
    }

    // --------------------------------------------------------
    // Middleware Pipeline
    // --------------------------------------------------------

    /// Run middleware pipeline for a socket
    func _runMiddleware(middlewareList, socket, callback) {
        var idx = 0
        func _next(err) {
            if (err != null) {
                callback(err)
                return null
            }
            if (idx >= len(middlewareList)) {
                callback(null)
                return null
            }
            var fn = middlewareList[idx]
            idx = idx + 1
            fn(socket, _next)
        }
        _next(null)
    }

    // --------------------------------------------------------
    // Namespace Management
    // --------------------------------------------------------

    /// Get or create a namespace
    func _getNamespace(nsp) {
        if (!hasKey(_namespaces, nsp)) {
            var ns = E.EventEmitter()
            ns.name = nsp
            ns._middleware = []
            ns._sockets = {}

            /// Add namespace-level middleware
            ns.use = func(fn) {
                ns._middleware.push(fn)
                return ns
            }

            /// Emit to all sockets in this namespace
            ns.emit = func(event, data) {
                var sids = keys(ns._sockets)
                var si = 0
                while (si < len(sids)) {
                    var sid = sids[si]
                    if (hasKey(_sockets, sid) && _sockets[sid].connected) {
                        var packet = P.encodeEvent(event, data, null, nsp)
                        _sockets[sid]._sendQueue.push(packet)
                    }
                    si = si + 1
                }
            }

            /// Broadcast to a room in this namespace
            ns.to = func(room) {
                return _createBroadcaster([room], [], nsp)
            }

            /// Alias for to()
            ns.in = ns.to

            /// Broadcast excluding rooms
            ns.except = func(room) {
                return _createBroadcaster([], [room], nsp)
            }

            /// Fetch all connected sockets in this namespace
            ns.fetchSockets = func() {
                var result = []
                var sids = keys(ns._sockets)
                var fi = 0
                while (fi < len(sids)) {
                    if (hasKey(_sockets, sids[fi]) && _sockets[sids[fi]].connected) {
                        result.push(_sockets[sids[fi]])
                    }
                    fi = fi + 1
                }
                return result
            }

            /// Get all connected socket IDs
            ns.allSockets = func() {
                var result = []
                var sids = keys(ns._sockets)
                var ai = 0
                while (ai < len(sids)) {
                    if (hasKey(_sockets, sids[ai]) && _sockets[sids[ai]].connected) {
                        result.push(sids[ai])
                    }
                    ai = ai + 1
                }
                return result
            }

            /// Force all matching sockets to join a room
            ns.socketsJoin = func(room) {
                var sids = keys(ns._sockets)
                var ji = 0
                while (ji < len(sids)) {
                    if (hasKey(_sockets, sids[ji]) && _sockets[sids[ji]].connected) {
                        _sockets[sids[ji]].join(room)
                    }
                    ji = ji + 1
                }
            }

            /// Force all matching sockets to leave a room
            ns.socketsLeave = func(room) {
                var sids = keys(ns._sockets)
                var li = 0
                while (li < len(sids)) {
                    if (hasKey(_sockets, sids[li]) && _sockets[sids[li]].connected) {
                        _sockets[sids[li]].leave(room)
                    }
                    li = li + 1
                }
            }

            /// Disconnect all sockets in this namespace
            ns.disconnectSockets = func(close) {
                var sids = keys(ns._sockets)
                var di = 0
                while (di < len(sids)) {
                    if (hasKey(_sockets, sids[di])) {
                        _sockets[sids[di]].disconnect(close)
                    }
                    di = di + 1
                }
            }

            _namespaces[nsp] = ns
        }
        return _namespaces[nsp]
    }

    // Initialize default namespace
    _getNamespace("/")

    // --------------------------------------------------------
    // Broadcaster (for chaining .to().except().emit())
    // --------------------------------------------------------

    /// Create a broadcaster for room-scoped operations
    func _createBroadcaster(rooms, exceptRooms, nsp) {
        var broadcaster = {}
        var _bRooms = rooms
        var _bExcept = exceptRooms
        var _bNsp = nsp
        var _bFlags = { volatile: false, compress: true, local: false }

        /// Chain another room to broadcast to
        broadcaster.to = func(room) {
            _bRooms.push(room)
            return broadcaster
        }

        /// Alias for to()
        broadcaster.in = broadcaster.to

        /// Exclude a room from the broadcast
        broadcaster.except = func(room) {
            _bExcept.push(room)
            return broadcaster
        }

        /// Mark this broadcast as volatile (can be dropped)
        broadcaster.volatile = func() {
            _bFlags.volatile = true
            return broadcaster
        }

        /// Set compression flag
        broadcaster.compress = func(val) {
            _bFlags.compress = val
            return broadcaster
        }

        /// Mark as local-only (no cross-server broadcast)
        broadcaster.local = func() {
            _bFlags.local = true
            return broadcaster
        }

        /// Emit to all matching sockets
        broadcaster.emit = func(event, data) {
            var targetSids = {}

            // Collect sids from target rooms
            if (len(_bRooms) == 0) {
                // No specific rooms = all connected sockets in namespace
                var allSids = keys(_sockets)
                var ai = 0
                while (ai < len(allSids)) {
                    var sock = _sockets[allSids[ai]]
                    if (sock.connected && sock.namespace == _bNsp) {
                        targetSids[allSids[ai]] = true
                    }
                    ai = ai + 1
                }
            } else {
                // Intersection of all target rooms
                var ri = 0
                while (ri < len(_bRooms)) {
                    var members = _roomMembers(_bRooms[ri])
                    var mi = 0
                    while (mi < len(members)) {
                        // Check socket is in correct namespace
                        if (hasKey(_sockets, members[mi]) && _sockets[members[mi]].namespace == _bNsp) {
                            targetSids[members[mi]] = true
                        }
                        mi = mi + 1
                    }
                    ri = ri + 1
                }
            }

            // Remove excluded room members
            var ei = 0
            while (ei < len(_bExcept)) {
                var excludeMembers = _roomMembers(_bExcept[ei])
                var emi = 0
                while (emi < len(excludeMembers)) {
                    if (hasKey(targetSids, excludeMembers[emi])) {
                        deleteProperty(targetSids, excludeMembers[emi])
                    }
                    emi = emi + 1
                }
                ei = ei + 1
            }

            // Send to all target sockets
            var finalSids = keys(targetSids)
            var fi = 0
            while (fi < len(finalSids)) {
                var sid = finalSids[fi]
                if (hasKey(_sockets, sid) && _sockets[sid].connected) {
                    var packet = P.encodeEvent(event, data, null, _bNsp)
                    _sockets[sid]._sendQueue.push(packet)
                }
                fi = fi + 1
            }
        }

        /// Force matching sockets to join a room
        broadcaster.socketsJoin = func(room) {
            var targetSids = _collectBroadcastTargets(_bRooms, _bExcept, _bNsp)
            var ji = 0
            while (ji < len(targetSids)) {
                if (hasKey(_sockets, targetSids[ji])) {
                    _sockets[targetSids[ji]].join(room)
                }
                ji = ji + 1
            }
        }

        /// Force matching sockets to leave a room
        broadcaster.socketsLeave = func(room) {
            var targetSids = _collectBroadcastTargets(_bRooms, _bExcept, _bNsp)
            var li = 0
            while (li < len(targetSids)) {
                if (hasKey(_sockets, targetSids[li])) {
                    _sockets[targetSids[li]].leave(room)
                }
                li = li + 1
            }
        }

        /// Disconnect all matching sockets
        broadcaster.disconnectSockets = func(close) {
            var targetSids = _collectBroadcastTargets(_bRooms, _bExcept, _bNsp)
            var di = 0
            while (di < len(targetSids)) {
                if (hasKey(_sockets, targetSids[di])) {
                    _sockets[targetSids[di]].disconnect(close)
                }
                di = di + 1
            }
        }

        /// Fetch all matching socket objects
        broadcaster.fetchSockets = func() {
            var result = []
            var targetSids = _collectBroadcastTargets(_bRooms, _bExcept, _bNsp)
            var fi = 0
            while (fi < len(targetSids)) {
                if (hasKey(_sockets, targetSids[fi]) && _sockets[targetSids[fi]].connected) {
                    result.push(_sockets[targetSids[fi]])
                }
                fi = fi + 1
            }
            return result
        }

        return broadcaster
    }

    /// Helper: collect all broadcast target SIDs
    func _collectBroadcastTargets(rooms, exceptRooms, nsp) {
        var targetSids = {}
        if (len(rooms) == 0) {
            var allSids = keys(_sockets)
            var ai = 0
            while (ai < len(allSids)) {
                if (_sockets[allSids[ai]].connected && _sockets[allSids[ai]].namespace == nsp) {
                    targetSids[allSids[ai]] = true
                }
                ai = ai + 1
            }
        } else {
            var ri = 0
            while (ri < len(rooms)) {
                var members = _roomMembers(rooms[ri])
                var mi = 0
                while (mi < len(members)) {
                    if (hasKey(_sockets, members[mi]) && _sockets[members[mi]].namespace == nsp) {
                        targetSids[members[mi]] = true
                    }
                    mi = mi + 1
                }
                ri = ri + 1
            }
        }
        var ei = 0
        while (ei < len(exceptRooms)) {
            var excludeMembers = _roomMembers(exceptRooms[ei])
            var emi = 0
            while (emi < len(excludeMembers)) {
                if (hasKey(targetSids, excludeMembers[emi])) {
                    deleteProperty(targetSids, excludeMembers[emi])
                }
                emi = emi + 1
            }
            ei = ei + 1
        }
        return keys(targetSids)
    }

    // --------------------------------------------------------
    // Socket Creation
    // --------------------------------------------------------

    /// Create a full-featured socket object for a connected client
    func _createSocket(sid, nsp) {
        var socket = E.EventEmitter()
        socket.id = sid
        socket.connected = true
        socket.disconnected = false
        socket.namespace = nsp
        socket._ackCallbacks = {}
        socket._sendQueue = []
        socket._anyIncoming = []    // catch-all for incoming events
        socket._volatile = false    // volatile flag
        socket._timeout = 0         // ack timeout
        socket.data = {}            // user-attached data
        socket.recovered = false    // connection state recovery flag
        socket.handshake = {
            time: time.now(),
            address: "",
            secure: false,
            headers: {},
            query: {},
            auth: {},
            issued: U.timestamp()
        }

        // ---- Room management on the socket ----

        /// Join a room
        /// @param room string — Room name to join
        /// @returns object — This socket (for chaining)
        socket.join = func(room) {
            _roomAdd(sid, room)
            socket.emit("join", room)
            return socket
        }

        /// Join multiple rooms at once
        /// @param roomList array — Array of room names
        /// @returns object — This socket (for chaining)
        socket.joinAll = func(roomList) {
            var ji = 0
            while (ji < len(roomList)) {
                _roomAdd(sid, roomList[ji])
                ji = ji + 1
            }
            return socket
        }

        /// Leave a room
        /// @param room string — Room name to leave
        /// @returns object — This socket (for chaining)
        socket.leave = func(room) {
            _roomDel(sid, room)
            socket.emit("leave", room)
            return socket
        }

        /// Get all rooms this socket is in
        /// @returns array — Array of room name strings
        socket.getRooms = func() {
            if (hasKey(_socketRooms, sid)) {
                return keys(_socketRooms[sid])
            }
            return []
        }

        /// Check if socket is in a specific room
        /// @param room string — Room name
        /// @returns bool — true if in room
        socket.isInRoom = func(room) {
            if (hasKey(_socketRooms, sid)) {
                return hasKey(_socketRooms[sid], room)
            }
            return false
        }

        // ---- Sending / Emitting ----

        /// Send an event to this client with optional ack callback
        /// @param event string — Event name
        /// @param data any — Data to send
        /// @param ackCallback function — Optional acknowledgement callback
        socket.send = func(event, data, ackCallback) {
            if (!socket.connected) { return socket }
            var ackId = null
            if (ackCallback != null) {
                ackId = U.nextAckId()
                socket._ackCallbacks[toString(ackId)] = {
                    fn: ackCallback,
                    timeout: socket._timeout,
                    created: U.nowMs()
                }
            }
            var packet = P.encodeEvent(event, data, ackId, nsp)

            // Volatile: only queue if connected and ready
            if (socket._volatile) {
                socket._volatile = false
                if (socket.connected) {
                    socket._sendQueue.push(packet)
                }
            } else {
                socket._sendQueue.push(packet)
            }
            return socket
        }

        // Override emitter's emit for outgoing events
        var _superEmit = socket.emit
        /// Emit an event to this client (overrides EventEmitter.emit for sending)
        /// For internal/local events, use socket._localEmit()
        socket.emit = func(event, data, ackCallback) {
            // Reserved events go through the local EventEmitter
            if (event == "connect" || event == "disconnect" ||
                event == "disconnecting" || event == "error" ||
                event == "join" || event == "leave") {
                _superEmit(event, data)
                return socket
            }
            return socket.send(event, data, ackCallback)
        }

        /// Internal emit (for dispatching received events locally)
        socket._localEmit = func(event, data, ackFn) {
            // Fire any-incoming handlers
            var aIdx = 0
            while (aIdx < len(socket._anyIncoming)) {
                socket._anyIncoming[aIdx](event, data)
                aIdx = aIdx + 1
            }
            // Fire specific handlers via EventEmitter
            if (ackFn != null) {
                _superEmit(event, { data: data, ack: ackFn })
            } else {
                _superEmit(event, data)
            }
        }

        // ---- Broadcasting ----

        /// Create a broadcaster targeting a room (excluding this socket)
        /// @param room string — Target room
        /// @returns object — Broadcaster with .emit()
        socket.to = func(room) {
            var b = _createBroadcaster([room], [sid], nsp)
            return b
        }

        /// Alias for to()
        socket.in = socket.to

        /// Create a broadcaster excluding a room
        /// @param room string — Room to exclude
        /// @returns object — Broadcaster with .emit()
        socket.except = func(room) {
            return _createBroadcaster([], [room, sid], nsp)
        }

        /// Broadcast object — emit to everyone except this socket
        socket.broadcast = _createBroadcaster([], [sid], nsp)

        // ---- Flags ----

        /// Set volatile flag — next emit can be dropped if client is not ready
        /// @returns object — This socket
        socket.setVolatile = func() {
            socket._volatile = true
            return socket
        }

        /// Set ack timeout for the next emit
        /// @param ms number — Timeout in milliseconds
        /// @returns object — This socket
        socket.timeout = func(ms) {
            socket._timeout = ms
            return socket
        }

        // ---- Catch-all listeners ----

        /// Register a handler for any incoming event
        /// @param handler function — Handler(event, data)
        /// @returns object — This socket
        socket.onAnyIncoming = func(handler) {
            socket._anyIncoming.push(handler)
            return socket
        }

        /// Remove an any-incoming handler
        /// @param handler function — The handler to remove
        /// @returns object — This socket
        socket.offAnyIncoming = func(handler) {
            if (handler == null) {
                socket._anyIncoming = []
                return socket
            }
            var newHandlers = []
            var oi = 0
            while (oi < len(socket._anyIncoming)) {
                if (socket._anyIncoming[oi] != handler) {
                    newHandlers.push(socket._anyIncoming[oi])
                }
                oi = oi + 1
            }
            socket._anyIncoming = newHandlers
            return socket
        }

        /// Prepend an any-incoming handler
        /// @param handler function — Handler to prepend
        /// @returns object — This socket
        socket.prependAnyIncoming = func(handler) {
            var newHandlers = [handler]
            var pi = 0
            while (pi < len(socket._anyIncoming)) {
                newHandlers.push(socket._anyIncoming[pi])
                pi = pi + 1
            }
            socket._anyIncoming = newHandlers
            return socket
        }

        // ---- Disconnect ----

        /// Disconnect this socket
        /// @param close bool — If true, close the underlying connection
        socket.disconnect = func(close) {
            if (!socket.connected) { return null }
            socket.connected = false
            socket.disconnected = true

            // Fire disconnecting event (while still in rooms)
            _superEmit("disconnecting", C.DISCONNECT_SERVER)

            // Leave all rooms
            _roomDelAll(sid)

            // Send disconnect packet
            var disconnectPkt = P.encodeDisconnect(nsp)
            socket._sendQueue.push(disconnectPkt)

            // Fire disconnect event
            _superEmit("disconnect", C.DISCONNECT_SERVER)

            // Remove from namespace tracking
            if (hasKey(_namespaces, nsp)) {
                if (hasKey(_namespaces[nsp]._sockets, sid)) {
                    deleteProperty(_namespaces[nsp]._sockets, sid)
                }
            }
        }

        /// Graceful close
        socket.close = socket.disconnect

        // ---- Utility ----

        /// Get number of connected clients in a room
        /// @param room string — Room name
        /// @returns number — Count
        socket.roomSize = func(room) {
            return _roomCount(room)
        }

        /// Check if given ack callbacks have timed out
        socket._checkAckTimeouts = func() {
            var ackKeys = keys(socket._ackCallbacks)
            var ci = 0
            while (ci < len(ackKeys)) {
                var entry = socket._ackCallbacks[ackKeys[ci]]
                if (entry.timeout > 0) {
                    var elapsed = U.nowMs() - entry.created
                    if (elapsed > entry.timeout) {
                        // Timed out — call with error
                        entry.fn({ error: "ack timeout", timeout: entry.timeout })
                        deleteProperty(socket._ackCallbacks, ackKeys[ci])
                    }
                }
                ci = ci + 1
            }
        }

        return socket
    }

    // --------------------------------------------------------
    // Packet Handling
    // --------------------------------------------------------

    /// Handle an incoming raw packet from a client
    func _handlePacket(sid, raw) {
        var pkt = P.decodePacket(raw)
        if (pkt == null) { return null }

        // Engine.IO level
        if (pkt.engineType == C.PACKET_PING) {
            if (hasKey(_sockets, sid)) {
                _sockets[sid]._sendQueue.push(toString(C.PACKET_PONG))
            }
            return null
        }
        if (pkt.engineType == C.PACKET_PONG) {
            // Update last pong time
            if (hasKey(_sockets, sid)) {
                _sockets[sid]._lastPong = U.nowMs()
            }
            return null
        }
        if (pkt.engineType == C.PACKET_CLOSE) {
            if (hasKey(_sockets, sid)) {
                _sockets[sid].connected = false
                _sockets[sid].disconnected = true
                _cleanupSocket(sid, C.DISCONNECT_TRANSPORT_CLOSE)
            }
            return null
        }

        // Socket.IO level — message packets
        if (pkt.engineType == C.PACKET_MESSAGE) {
            // type 0 = connect to namespace
            if (pkt.socketType == C.SIO_CONNECT) {
                var nsp = pkt.namespace
                if (nsp == null) { nsp = "/" }
                // Client connecting to a namespace — create or validate
                _handleNamespaceConnect(sid, nsp, pkt.data)
                return null
            }
            // type 1 = disconnect from namespace
            if (pkt.socketType == C.SIO_DISCONNECT) {
                if (hasKey(_sockets, sid)) {
                    _sockets[sid].connected = false
                    _sockets[sid].disconnected = true
                    _cleanupSocket(sid, C.DISCONNECT_CLIENT)
                }
                return null
            }
            // type 2 = event
            if (pkt.socketType == C.SIO_EVENT) {
                if (pkt.data != null && typeof(pkt.data) == "array") {
                    var eventName = pkt.data[0]
                    var eventData = null
                    if (len(pkt.data) > 1) { eventData = pkt.data[1] }

                    if (hasKey(_sockets, sid)) {
                        var ackFn = null
                        if (pkt.ackId != null) {
                            var _ackSid = sid
                            var _ackId = pkt.ackId
                            var _ackNsp = _sockets[sid].namespace
                            ackFn = func(response) {
                                if (hasKey(_sockets, _ackSid)) {
                                    var ackPacket = P.encodeAck(_ackId, response, _ackNsp)
                                    _sockets[_ackSid]._sendQueue.push(ackPacket)
                                }
                            }
                        }
                        _sockets[sid]._localEmit(eventName, eventData, ackFn)
                    }
                }
                return null
            }
            // type 3 = ack response
            if (pkt.socketType == C.SIO_ACK) {
                if (pkt.ackId != null && hasKey(_sockets, sid)) {
                    var ackKey = toString(pkt.ackId)
                    if (hasKey(_sockets[sid]._ackCallbacks, ackKey)) {
                        _sockets[sid]._ackCallbacks[ackKey].fn(pkt.data)
                        deleteProperty(_sockets[sid]._ackCallbacks, ackKey)
                    }
                }
                return null
            }
            // type 4 = connect error (server doesn't normally receive this)
            if (pkt.socketType == C.SIO_CONNECT_ERROR) {
                return null
            }
            // type 5/6 = binary event/ack
            if (pkt.socketType == C.SIO_BINARY_EVENT) {
                // Handle like regular event (binary already decoded by parser)
                if (pkt.data != null && typeof(pkt.data) == "array") {
                    var binEvent = pkt.data[0]
                    var binData = null
                    if (len(pkt.data) > 1) { binData = pkt.data[1] }
                    if (hasKey(_sockets, sid)) {
                        _sockets[sid]._localEmit(binEvent, binData, null)
                    }
                }
                return null
            }
        }
    }

    /// Handle namespace connection request
    func _handleNamespaceConnect(sid, nsp, authData) {
        var ns = _getNamespace(nsp)

        // Run namespace middleware
        var socket = null
        if (hasKey(_sockets, sid)) {
            socket = _sockets[sid]
        }
        if (socket == null) { return null }

        if (len(ns._middleware) > 0) {
            _runMiddleware(ns._middleware, socket, func(err) {
                if (err != null) {
                    var errPkt = P.encodeConnectError(err, nsp)
                    socket._sendQueue.push(errPkt)
                    return null
                }
                _finalizeNamespaceConnect(sid, nsp, ns, socket, authData)
            })
        } else {
            _finalizeNamespaceConnect(sid, nsp, ns, socket, authData)
        }
    }

    /// Finalize namespace connection after middleware passes
    func _finalizeNamespaceConnect(sid, nsp, ns, socket, authData) {
        // Store auth data
        if (authData != null) {
            socket.handshake.auth = authData
        }

        // Track in namespace
        ns._sockets[sid] = true

        // Send connect confirmation: 40{"sid":"..."}
        var connectPkt = P.encodeConnect(sid, nsp)
        socket._sendQueue.push(connectPkt)

        // Fire namespace-level connection event
        ns.emit("connection", socket)
    }

    /// Cleanup a disconnected socket
    func _cleanupSocket(sid, reason) {
        if (hasKey(_sockets, sid)) {
            var sock = _sockets[sid]
            sock.connected = false
            sock.disconnected = true

            // Fire disconnecting (while still in rooms)
            sock._localEmit("disconnecting", reason, null)

            // Fire server-level "disconnection" event
            io.emit("disconnection", sock)

            // Leave all rooms
            _roomDelAll(sid)

            // Fire disconnect
            sock._localEmit("disconnect", reason, null)

            // Remove from namespace
            if (hasKey(_namespaces, sock.namespace)) {
                if (hasKey(_namespaces[sock.namespace]._sockets, sid)) {
                    deleteProperty(_namespaces[sock.namespace]._sockets, sid)
                }
            }
        }
    }

    // ============================================================
    // Server Public API
    // ============================================================

    /// Register a connection handler (io.on("connection", fn))
    // io.on is inherited from EventEmitter

    /// Get or create a namespace
    /// @param nsp string — Namespace path (e.g. "/chat", "/admin")
    /// @returns object — Namespace instance
    io.of = func(nsp) {
        return _getNamespace(nsp)
    }

    /// Broadcast to a room (from the default namespace)
    /// @param room string — Target room name
    /// @returns object — Broadcaster with emit/socketsJoin/socketsLeave/disconnectSockets/fetchSockets
    io.to = func(room) {
        return _createBroadcaster([room], [], "/")
    }

    /// Alias for to()
    io.in = io.to

    /// Broadcast excluding a room
    /// @param room string — Room to exclude
    /// @returns object — Broadcaster
    io.except = func(room) {
        return _createBroadcaster([], [room], "/")
    }

    /// Broadcast to ALL connected sockets in default namespace
    /// @param event string — Event name
    /// @param data any — Data to send
    io.emitAll = func(event, data) {
        var allSids = keys(_sockets)
        var ei = 0
        while (ei < len(allSids)) {
            var sock = _sockets[allSids[ei]]
            if (sock.connected && sock.namespace == "/") {
                var packet = P.encodeEvent(event, data, null, "/")
                sock._sendQueue.push(packet)
            }
            ei = ei + 1
        }
    }

    /// Add global middleware
    /// @param fn function — Middleware function(socket, next)
    io.use = func(fn) {
        _middleware.push(fn)
        return io
    }

    /// Get count of connected sockets
    /// @returns number — Connected socket count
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

    /// Fetch all connected socket objects in default namespace
    /// @returns array — Array of socket objects
    io.fetchSockets = func() {
        var result = []
        var allSids = keys(_sockets)
        var fi = 0
        while (fi < len(allSids)) {
            if (_sockets[allSids[fi]].connected && _sockets[allSids[fi]].namespace == "/") {
                result.push(_sockets[allSids[fi]])
            }
            fi = fi + 1
        }
        return result
    }

    /// Get all connected socket IDs
    /// @returns array — Array of SID strings
    io.allSockets = func() {
        var result = []
        var allSids = keys(_sockets)
        var ai = 0
        while (ai < len(allSids)) {
            if (_sockets[allSids[ai]].connected) {
                result.push(allSids[ai])
            }
            ai = ai + 1
        }
        return result
    }

    /// Force all sockets to join a room
    /// @param room string — Room to join
    io.socketsJoin = func(room) {
        var sids = keys(_sockets)
        var ji = 0
        while (ji < len(sids)) {
            if (_sockets[sids[ji]].connected && _sockets[sids[ji]].namespace == "/") {
                _sockets[sids[ji]].join(room)
            }
            ji = ji + 1
        }
    }

    /// Force all sockets to leave a room
    /// @param room string — Room to leave
    io.socketsLeave = func(room) {
        var sids = keys(_sockets)
        var li = 0
        while (li < len(sids)) {
            if (_sockets[sids[li]].connected && _sockets[sids[li]].namespace == "/") {
                _sockets[sids[li]].leave(room)
            }
            li = li + 1
        }
    }

    /// Disconnect all sockets
    /// @param close bool — If true, close underlying connections
    io.disconnectSockets = func(close) {
        var sids = keys(_sockets)
        var di = 0
        while (di < len(sids)) {
            if (_sockets[sids[di]].connected) {
                _sockets[sids[di]].disconnect(close)
            }
            di = di + 1
        }
    }

    /// Register server-side event handler (for multi-server setups)
    /// @param event string — Event name
    /// @param handler function — Handler function
    io.serverSideEmit = func(event, data) {
        if (hasKey(_serverSideHandlers, event)) {
            var handlers = _serverSideHandlers[event]
            var shi = 0
            while (shi < len(handlers)) {
                handlers[shi](data)
                shi = shi + 1
            }
        }
    }

    /// Listen for server-side events
    /// @param event string — Event name
    /// @param handler function — Handler function
    io.onServerSideEvent = func(event, handler) {
        if (!hasKey(_serverSideHandlers, event)) {
            _serverSideHandlers[event] = []
        }
        _serverSideHandlers[event].push(handler)
    }

    /// Close the server (stop accepting connections)
    io.close = func() {
        _closed = true
        // Disconnect all sockets
        var sids = keys(_sockets)
        var ci = 0
        while (ci < len(sids)) {
            if (_sockets[sids[ci]].connected) {
                _sockets[sids[ci]].disconnect(true)
            }
            ci = ci + 1
        }
        _sockets = {}
        _rooms = {}
        _socketRooms = {}
        io.emit("close")
    }

    /// Get the number of rooms
    /// @returns number — Room count
    io.getRoomCount = func() {
        return len(keys(_rooms))
    }

    /// Get all room names
    /// @returns array — Array of room name strings
    io.getRooms = func() {
        return keys(_rooms)
    }

    /// Get a socket by SID
    /// @param sid string — Socket ID
    /// @returns object — Socket object or null
    io.getSocket = func(sid) {
        if (hasKey(_sockets, sid)) {
            return _sockets[sid]
        }
        return null
    }

    // ============================================================
    // HTTP Route Handlers (polling transport)
    // ============================================================

    if (httpApp != null) {
        var _corsHeaders = {
            "Access-Control-Allow-Origin": C.DEFAULT_CORS_ORIGIN,
            "Access-Control-Allow-Credentials": "true"
        }

        // Apply custom CORS
        if (_opts.cors != null && typeof(_opts.cors) == "object") {
            if (hasKey(_opts.cors, "origin")) {
                _corsHeaders["Access-Control-Allow-Origin"] = _opts.cors.origin
            }
            if (hasKey(_opts.cors, "methods")) {
                _corsHeaders["Access-Control-Allow-Methods"] = _opts.cors.methods
            }
            if (hasKey(_opts.cors, "headers")) {
                _corsHeaders["Access-Control-Allow-Headers"] = _opts.cors.headers
            }
            if (hasKey(_opts.cors, "credentials")) {
                _corsHeaders["Access-Control-Allow-Credentials"] = toString(_opts.cors.credentials)
            }
        }

        // ---- GET — Handshake or poll ----
        server.route(httpApp, "GET", _path, func(req) {
            if (_closed) {
                return {
                    status: 503,
                    body: json.stringify({ code: 0, message: "Server shutting down" }),
                    headers: U.merge(_corsHeaders, { "Content-Type": "application/json" })
                }
            }

            var transport = ""
            if (hasKey(req, "query") && hasKey(req.query, "transport")) {
                transport = req.query.transport
            }

            var sid = ""
            if (hasKey(req, "query") && hasKey(req.query, "sid")) {
                sid = req.query.sid
            }

            // EIO version check
            var eio = ""
            if (hasKey(req, "query") && hasKey(req.query, "EIO")) {
                eio = req.query.EIO
            }

            // ---- New connection handshake ----
            if (sid == "") {
                sid = U.generateSid()
                var nsp = "/"

                // Create the socket
                var socket = _createSocket(sid, nsp)

                // Store handshake info from request
                if (hasKey(req, "headers")) {
                    socket.handshake.headers = req.headers
                }
                if (hasKey(req, "query")) {
                    socket.handshake.query = req.query
                }

                _sockets[sid] = socket

                // Auto-join the socket's own room
                socket.join(sid)

                // Run global middleware
                if (len(_middleware) > 0) {
                    var middlewareError = null
                    _runMiddleware(_middleware, socket, func(err) {
                        middlewareError = err
                    })

                    if (middlewareError != null) {
                        // Cleanup
                        _roomDelAll(sid)
                        deleteProperty(_sockets, sid)
                        return {
                            status: 403,
                            body: json.stringify({
                                code: 4,
                                message: "Connection rejected by middleware",
                                data: middlewareError
                            }),
                            headers: U.merge(_corsHeaders, { "Content-Type": "application/json" })
                        }
                    }
                }

                // Run namespace middleware
                var ns = _getNamespace(nsp)
                if (len(ns._middleware) > 0) {
                    var nsError = null
                    _runMiddleware(ns._middleware, socket, func(err) {
                        nsError = err
                    })
                    if (nsError != null) {
                        _roomDelAll(sid)
                        deleteProperty(_sockets, sid)
                        return {
                            status: 403,
                            body: json.stringify({
                                code: 4,
                                message: "Connection rejected by namespace middleware",
                                data: nsError
                            }),
                            headers: U.merge(_corsHeaders, { "Content-Type": "application/json" })
                        }
                    }
                }

                // Track in namespace
                ns._sockets[sid] = true

                // Fire namespace-level and io-level connection handlers
                ns.emit("connection", socket)
                io.emit("connection", socket)

                // Build handshake response
                var openData = P.buildHandshakeResponse(sid, _opts)
                var connectData = P.buildConnectResponse(sid, nsp)

                // Combine open + connect packets
                var responseBody = toString(C.PACKET_OPEN) + json.stringify(openData)
                responseBody = responseBody + "\x1e" + connectData

                return {
                    status: 200,
                    body: responseBody,
                    headers: U.merge(_corsHeaders, {
                        "Content-Type": "text/plain; charset=UTF-8",
                        "Cache-Control": "no-store"
                    })
                }
            }

            // ---- Existing connection: poll for messages ----
            if (hasKey(_sockets, sid) && _sockets[sid].connected) {
                var socket = _sockets[sid]

                // Check ack timeouts
                socket._checkAckTimeouts()

                // Drain the send queue
                var messages = []
                while (len(socket._sendQueue) > 0) {
                    var msg = socket._sendQueue[0]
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
                    return {
                        status: 200,
                        body: toString(C.PACKET_NOOP),
                        headers: U.merge(_corsHeaders, {
                            "Content-Type": "text/plain; charset=UTF-8"
                        })
                    }
                }

                // Build payload with record separator
                var responseBody = ""
                var mi = 0
                while (mi < len(messages)) {
                    if (mi > 0) { responseBody = responseBody + "\x1e" }
                    responseBody = responseBody + messages[mi]
                    mi = mi + 1
                }

                return {
                    status: 200,
                    body: responseBody,
                    headers: U.merge(_corsHeaders, {
                        "Content-Type": "text/plain; charset=UTF-8"
                    })
                }
            }

            // Invalid session
            return {
                status: 400,
                body: json.stringify({
                    code: 1,
                    message: "Session ID unknown"
                }),
                headers: U.merge(_corsHeaders, { "Content-Type": "application/json" })
            }
        })

        // ---- POST — Client sends messages to server ----
        server.route(httpApp, "POST", _path, func(req) {
            if (_closed) {
                return {
                    status: 503,
                    body: json.stringify({ code: 0, message: "Server shutting down" }),
                    headers: U.merge(_corsHeaders, { "Content-Type": "application/json" })
                }
            }

            var sid = ""
            if (hasKey(req, "query") && hasKey(req.query, "sid")) {
                sid = req.query.sid
            }

            if (sid == "" || !hasKey(_sockets, sid) || !_sockets[sid].connected) {
                return {
                    status: 400,
                    body: json.stringify({
                        code: 1,
                        message: "Session ID unknown"
                    }),
                    headers: U.merge(_corsHeaders, { "Content-Type": "application/json" })
                }
            }

            // Parse incoming packets
            var body = ""
            if (hasKey(req, "body")) { body = req.body }

            // Check max payload size
            if (len(body) > _opts.maxPayload) {
                return {
                    status: 413,
                    body: json.stringify({
                        code: 3,
                        message: "Payload too large"
                    }),
                    headers: U.merge(_corsHeaders, { "Content-Type": "application/json" })
                }
            }

            // Split by record separator if multiple packets
            var packets = string.split(body, "\x1e")
            if (len(packets) == 0) { packets = [body] }

            var pi = 0
            while (pi < len(packets)) {
                if (len(packets[pi]) > 0) {
                    _handlePacket(sid, packets[pi])
                }
                pi = pi + 1
            }

            return {
                status: 200,
                body: "ok",
                headers: U.merge(_corsHeaders, {
                    "Content-Type": "text/plain"
                })
            }
        })

        // ---- OPTIONS — CORS preflight ----
        server.route(httpApp, "OPTIONS", _path, func(req) {
            return {
                status: 204,
                body: "",
                headers: U.merge(_corsHeaders, {
                    "Access-Control-Allow-Methods": "GET, POST, OPTIONS",
                    "Access-Control-Allow-Headers": "Content-Type, Authorization",
                    "Access-Control-Max-Age": "86400"
                })
            }
        })

        // ---- DELETE — Force disconnect a socket ----
        server.route(httpApp, "DELETE", _path, func(req) {
            if (_closed) {
                return {
                    status: 503,
                    body: json.stringify({ code: 0, message: "Server shutting down" }),
                    headers: U.merge(_corsHeaders, { "Content-Type": "application/json" })
                }
            }

            var sid = ""
            if (hasKey(req, "query") && hasKey(req.query, "sid")) {
                sid = req.query.sid
            }

            if (sid != "" && hasKey(_sockets, sid)) {
                _sockets[sid].disconnect(true)
                return {
                    status: 200,
                    body: json.stringify({ message: "Socket disconnected" }),
                    headers: U.merge(_corsHeaders, { "Content-Type": "application/json" })
                }
            }

            return {
                status: 404,
                body: json.stringify({ code: 1, message: "Session ID unknown" }),
                headers: U.merge(_corsHeaders, { "Content-Type": "application/json" })
            }
        })
    }

    return io
}

// ============================================================
// Exports
// ============================================================

exports.Server = Server
