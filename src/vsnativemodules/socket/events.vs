// ================================================================
// Socket Module — EventEmitter
// Full-featured event emitter implementation with wildcards,
// once listeners, any-event handlers, and prepend support
// ================================================================

<settings: commentMode=javascript>

var U = require("./utils")

// ============================================================
// EventEmitter Factory
// ============================================================

/// Create a new EventEmitter instance
/// EventEmitter provides a pub/sub pattern for event-driven programming
/// @returns object — EventEmitter instance
func EventEmitter() {
    var emitter = {}
    var _handlers = {}      // event -> [{ fn, once }]
    var _anyHandlers = []   // [{ fn, prepend }] — catch-all handlers
    var _maxListeners = 10  // warning threshold

    /// Register an event handler
    /// @param event string — Event name
    /// @param handler function — Handler function
    /// @returns object — This emitter (for chaining)
    emitter.on = func(event, handler) {
        if (!U.isFunction(handler)) { return emitter }
        if (!hasKey(_handlers, event)) {
            _handlers[event] = []
        }
        _handlers[event].push({ fn: handler, once: false })
        // Warn if listener count exceeds threshold
        if (len(_handlers[event]) > _maxListeners && _maxListeners > 0) {
            U.debug("events", "Warning: " + toString(len(_handlers[event])) + " listeners for '" + event + "' (max: " + toString(_maxListeners) + ")")
        }
        return emitter
    }

    /// Register a one-time event handler (auto-removed after first call)
    /// @param event string — Event name
    /// @param handler function — Handler function
    /// @returns object — This emitter (for chaining)
    emitter.once = func(event, handler) {
        if (!U.isFunction(handler)) { return emitter }
        if (!hasKey(_handlers, event)) {
            _handlers[event] = []
        }
        _handlers[event].push({ fn: handler, once: true })
        return emitter
    }

    /// Remove a specific handler for an event
    /// @param event string — Event name
    /// @param handler function — The specific handler to remove
    /// @returns object — This emitter (for chaining)
    emitter.off = func(event, handler) {
        if (!hasKey(_handlers, event)) { return emitter }
        var newHandlers = []
        var i = 0
        while (i < len(_handlers[event])) {
            if (_handlers[event][i].fn != handler) {
                newHandlers.push(_handlers[event][i])
            }
            i = i + 1
        }
        _handlers[event] = newHandlers
        return emitter
    }

    /// Remove all handlers for a specific event, or all events
    /// @param event string? — Event name (omit to remove all)
    /// @returns object — This emitter (for chaining)
    emitter.removeAllListeners = func(event) {
        if (event == null) {
            _handlers = {}
            _anyHandlers = []
        } else {
            if (hasKey(_handlers, event)) {
                _handlers[event] = []
            }
        }
        return emitter
    }

    /// Emit an event to all registered handlers
    /// @param event string — Event name
    /// @param args any — Arguments to pass to handlers
    /// @returns bool — true if any handlers were called
    emitter.emit = func(event, args) {
        var handled = false

        // Fire any-event handlers first
        var ai = 0
        while (ai < len(_anyHandlers)) {
            _anyHandlers[ai].fn(event, args)
            handled = true
            ai = ai + 1
        }

        // Fire specific event handlers
        if (hasKey(_handlers, event)) {
            var handlers = _handlers[event]
            var remaining = []
            var hi = 0
            while (hi < len(handlers)) {
                var entry = handlers[hi]
                entry.fn(args)
                handled = true
                // Keep non-once handlers
                if (!entry.once) {
                    remaining.push(entry)
                }
                hi = hi + 1
            }
            _handlers[event] = remaining
        }

        return handled
    }

    /// Emit with multiple arguments (up to 5)
    /// @param event string — Event name
    /// @param a1 any — First arg
    /// @param a2 any — Second arg (optional)
    /// @param a3 any — Third arg (optional)
    /// @param a4 any — Fourth arg (optional)
    /// @param a5 any — Fifth arg (optional)
    /// @returns bool — true if any handlers were called
    emitter.emitMulti = func(event, a1, a2, a3, a4, a5) {
        var handled = false

        // Fire any-event handlers first
        var ai = 0
        while (ai < len(_anyHandlers)) {
            _anyHandlers[ai].fn(event, a1, a2, a3, a4, a5)
            handled = true
            ai = ai + 1
        }

        // Fire specific event handlers
        if (hasKey(_handlers, event)) {
            var handlers = _handlers[event]
            var remaining = []
            var hi = 0
            while (hi < len(handlers)) {
                var entry = handlers[hi]
                entry.fn(a1, a2, a3, a4, a5)
                handled = true
                if (!entry.once) {
                    remaining.push(entry)
                }
                hi = hi + 1
            }
            _handlers[event] = remaining
        }

        return handled
    }

    /// Register a handler that fires for ANY event
    /// @param handler function — Handler function (event, ...args)
    /// @returns object — This emitter (for chaining)
    emitter.onAny = func(handler) {
        if (!U.isFunction(handler)) { return emitter }
        _anyHandlers.push({ fn: handler, prepend: false })
        return emitter
    }

    /// Register a handler that fires for ANY event (prepended to handler list)
    /// @param handler function — Handler function (event, ...args)
    /// @returns object — This emitter (for chaining)
    emitter.prependAny = func(handler) {
        if (!U.isFunction(handler)) { return emitter }
        // Prepend: insert at beginning
        var newHandlers = [{ fn: handler, prepend: true }]
        var i = 0
        while (i < len(_anyHandlers)) {
            newHandlers.push(_anyHandlers[i])
            i = i + 1
        }
        _anyHandlers = newHandlers
        return emitter
    }

    /// Remove an any-event handler
    /// @param handler function — The handler to remove
    /// @returns object — This emitter (for chaining)
    emitter.offAny = func(handler) {
        if (handler == null) {
            _anyHandlers = []
            return emitter
        }
        var newHandlers = []
        var i = 0
        while (i < len(_anyHandlers)) {
            if (_anyHandlers[i].fn != handler) {
                newHandlers.push(_anyHandlers[i])
            }
            i = i + 1
        }
        _anyHandlers = newHandlers
        return emitter
    }

    /// Get the list of event names with registered handlers
    /// @returns array — Array of event name strings
    emitter.eventNames = func() {
        var names = []
        var allKeys = keys(_handlers)
        var i = 0
        while (i < len(allKeys)) {
            if (len(_handlers[allKeys[i]]) > 0) {
                names.push(allKeys[i])
            }
            i = i + 1
        }
        return names
    }

    /// Get the count of listeners for a specific event
    /// @param event string — Event name
    /// @returns number — Number of registered listeners
    emitter.listenerCount = func(event) {
        if (!hasKey(_handlers, event)) { return 0 }
        return len(_handlers[event])
    }

    /// Get all listeners for a specific event
    /// @param event string — Event name
    /// @returns array — Array of handler functions
    emitter.listeners = func(event) {
        if (!hasKey(_handlers, event)) { return [] }
        var fns = []
        var i = 0
        while (i < len(_handlers[event])) {
            fns.push(_handlers[event][i].fn)
            i = i + 1
        }
        return fns
    }

    /// Set the maximum listener warning threshold
    /// @param count number — Maximum listeners (0 = unlimited)
    emitter.setMaxListeners = func(count) {
        _maxListeners = count
        return emitter
    }

    /// Get the maximum listener threshold
    /// @returns number — Current max listener count
    emitter.getMaxListeners = func() {
        return _maxListeners
    }

    /// Prepend a handler to the beginning of the listener list
    /// @param event string — Event name
    /// @param handler function — Handler function
    /// @returns object — This emitter (for chaining)
    emitter.prependListener = func(event, handler) {
        if (!U.isFunction(handler)) { return emitter }
        if (!hasKey(_handlers, event)) {
            _handlers[event] = []
        }
        var newHandlers = [{ fn: handler, once: false }]
        var i = 0
        while (i < len(_handlers[event])) {
            newHandlers.push(_handlers[event][i])
            i = i + 1
        }
        _handlers[event] = newHandlers
        return emitter
    }

    /// Prepend a one-time handler to the beginning of the listener list
    /// @param event string — Event name
    /// @param handler function — Handler function
    /// @returns object — This emitter (for chaining)
    emitter.prependOnceListener = func(event, handler) {
        if (!U.isFunction(handler)) { return emitter }
        if (!hasKey(_handlers, event)) {
            _handlers[event] = []
        }
        var newHandlers = [{ fn: handler, once: true }]
        var i = 0
        while (i < len(_handlers[event])) {
            newHandlers.push(_handlers[event][i])
            i = i + 1
        }
        _handlers[event] = newHandlers
        return emitter
    }

    return emitter
}

// ============================================================
// Exports
// ============================================================

exports.EventEmitter = EventEmitter
