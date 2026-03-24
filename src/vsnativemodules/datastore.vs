// ============================================================================
// Versscript Native Module — datastore
// Reactive Data Store & State Machine — observable state, computed values,
// actions, middleware, undo/redo, persistence, devtools
//
// Usage:
//   import datastore
//
//   var store = datastore.create({
//       count: 0,
//       name: "World",
//       items: []
//   })
//
//   store.subscribe("count", func(newVal, oldVal) {
//       print("Count changed: " + toString(oldVal) + " -> " + toString(newVal))
//   })
//
//   store.set("count", store.get("count") + 1)
//
//   var fsm = datastore.stateMachine("idle", {
//       idle: { start: "running" },
//       running: { pause: "paused", stop: "idle" },
//       paused: { resume: "running", stop: "idle" }
//   })
//   fsm.transition("start")
// ============================================================================

<settings: commentMode=javascript>

// ---- Observable Store ----
class Store {
    init(initialState) {
        this._state = {}
        this._listeners = {}
        this._globalListeners = []
        this._computed = {}
        this._middleware = []
        this._history = []
        this._historyIndex = -1
        this._maxHistory = 100
        this._frozen = false
        this._batching = false
        this._batchedChanges = []

        // Initialize state
        if (initialState != null) {
            foreach (key in keys(initialState)) {
                this._state[key] = initialState[key]
            }
            this._pushHistory()
        }
    }

    // Get a value
    get(key) {
        if (hasProperty(this._computed, key)) {
            return this._computed[key].fn(this._state)
        }
        return hasProperty(this._state, key) ? this._state[key] : null
    }

    // Get entire state snapshot
    getState() {
        var snapshot = {}
        foreach (key in keys(this._state)) {
            snapshot[key] = this._state[key]
        }
        return snapshot
    }

    // Set a value
    set(key, value) {
        if (this._frozen) { throw "Store is frozen" }
        var oldValue = this.get(key)

        // Run middleware
        var proceed = true
        for (var i = 0; i < length(this._middleware); i++) {
            var result = this._middleware[i]({ type: "set", key: key, value: value, oldValue: oldValue })
            if (result == false) { proceed = false }
        }
        if (!proceed) { return }

        this._state[key] = value

        if (this._batching) {
            this._batchedChanges.push({ key: key, oldValue: oldValue, newValue: value })
            return
        }

        this._notify(key, value, oldValue)
        this._pushHistory()
    }

    // Update multiple values at once
    update(updates) {
        this.batch(func() {
            foreach (key in keys(updates)) {
                this.set(key, updates[key])
            }
        })
    }

    // Merge into existing object/value
    merge(key, updates) {
        var current = this.get(key)
        if (current == null) { current = {} }
        foreach (k in keys(updates)) {
            current[k] = updates[k]
        }
        this.set(key, current)
    }

    // Delete a key
    remove(key) {
        if (hasProperty(this._state, key)) {
            var oldValue = this._state[key]
            delete this._state[key]
            this._notify(key, null, oldValue)
            this._pushHistory()
        }
    }

    // Check if key exists
    has(key) {
        return hasProperty(this._state, key)
    }

    // Subscribe to changes on a specific key
    subscribe(key, fn) {
        if (!hasProperty(this._listeners, key)) {
            this._listeners[key] = []
        }
        this._listeners[key].push(fn)

        // Return unsubscribe function
        var listeners = this._listeners
        return func() {
            var arr = listeners[key]
            var newArr = []
            for (var i = 0; i < length(arr); i++) {
                if (arr[i] != fn) { newArr.push(arr[i]) }
            }
            listeners[key] = newArr
        }
    }

    // Subscribe to all changes
    subscribeAll(fn) {
        this._globalListeners.push(fn)
        var gl = this._globalListeners
        return func() {
            var newArr = []
            for (var i = 0; i < length(gl); i++) {
                if (gl[i] != fn) { newArr.push(gl[i]) }
            }
            this._globalListeners = newArr
        }
    }

    // Computed values (derived from state)
    computed(name, fn) {
        this._computed[name] = { fn: fn }
        return this
    }

    // Middleware
    use(fn) {
        this._middleware.push(fn)
        return this
    }

    // Batch changes (notify only once at end)
    batch(fn) {
        this._batching = true
        this._batchedChanges = []
        fn()
        this._batching = false

        // Notify all changes
        for (var i = 0; i < length(this._batchedChanges); i++) {
            var change = this._batchedChanges[i]
            this._notify(change.key, change.newValue, change.oldValue)
        }
        this._pushHistory()
    }

    // Undo
    undo() {
        if (this._historyIndex <= 0) { return false }
        this._historyIndex = this._historyIndex - 1
        this._restoreHistory()
        return true
    }

    // Redo
    redo() {
        if (this._historyIndex >= length(this._history) - 1) { return false }
        this._historyIndex = this._historyIndex + 1
        this._restoreHistory()
        return true
    }

    // Freeze/unfreeze
    freeze() { this._frozen = true }
    unfreeze() { this._frozen = false }
    get isFrozen() { return this._frozen }

    // Persistence
    save(path) {
        file.write(path, json.stringify(this._state))
    }

    load(path) {
        if (file.exists(path)) {
            var data = json.parse(file.read(path))
            foreach (key in keys(data)) {
                this._state[key] = data[key]
            }
        }
    }

    // Reset to initial state
    reset(initialState) {
        foreach (key in keys(this._state)) {
            delete this._state[key]
        }
        if (initialState != null) {
            foreach (key in keys(initialState)) {
                this._state[key] = initialState[key]
            }
        }
        this._history = []
        this._historyIndex = -1
        this._pushHistory()
    }

    // Keys & values
    keys() { return keys(this._state) }
    values() {
        var result = []
        foreach (key in keys(this._state)) { result.push(this._state[key]) }
        return result
    }

    // Debug info
    debug() {
        print("=== Store Debug ===")
        print("State: " + json.stringify(this._state))
        print("Computed: " + toString(keys(this._computed)))
        print("Listeners: " + toString(keys(this._listeners)))
        print("History depth: " + toString(length(this._history)) + " (at " + toString(this._historyIndex) + ")")
        print("Frozen: " + toString(this._frozen))
    }

    // Internal
    _notify(key, newValue, oldValue) {
        if (hasProperty(this._listeners, key)) {
            var fns = this._listeners[key]
            for (var i = 0; i < length(fns); i++) {
                fns[i](newValue, oldValue)
            }
        }
        for (var i = 0; i < length(this._globalListeners); i++) {
            this._globalListeners[i](key, newValue, oldValue)
        }
    }

    _pushHistory() {
        // Truncate future history if we're not at the end
        if (this._historyIndex < length(this._history) - 1) {
            this._history = this._history.slice(0, this._historyIndex + 1)
        }
        // Clone state
        var snapshot = json.stringify(this._state)
        this._history.push(snapshot)
        this._historyIndex = length(this._history) - 1

        // Limit history size
        if (length(this._history) > this._maxHistory) {
            this._history = this._history.slice(1)
            this._historyIndex = this._historyIndex - 1
        }
    }

    _restoreHistory() {
        var snapshot = json.parse(this._history[this._historyIndex])
        foreach (key in keys(this._state)) { delete this._state[key] }
        foreach (key in keys(snapshot)) { this._state[key] = snapshot[key] }
    }
}

// ---- State Machine ----
class StateMachine {
    init(initialState, transitions) {
        this.currentState = initialState
        this.transitions = transitions
        this._listeners = []
        this._enterHooks = {}
        this._exitHooks = {}
        this._history = [initialState]
    }

    // Get current state
    get state() { return this.currentState }

    // Attempt transition
    transition(action) {
        if (!hasProperty(this.transitions, this.currentState)) {
            throw "No transitions defined for state: " + this.currentState
        }
        var stateTransitions = this.transitions[this.currentState]
        if (!hasProperty(stateTransitions, action)) {
            throw "Invalid action '" + action + "' for state '" + this.currentState + "'"
        }

        var oldState = this.currentState
        var newState = stateTransitions[action]

        // Exit hooks
        if (hasProperty(this._exitHooks, oldState)) {
            for (var i = 0; i < length(this._exitHooks[oldState]); i++) {
                this._exitHooks[oldState][i](action, newState)
            }
        }

        this.currentState = newState
        this._history.push(newState)

        // Enter hooks
        if (hasProperty(this._enterHooks, newState)) {
            for (var i = 0; i < length(this._enterHooks[newState]); i++) {
                this._enterHooks[newState][i](action, oldState)
            }
        }

        // Notify listeners
        for (var i = 0; i < length(this._listeners); i++) {
            this._listeners[i](oldState, newState, action)
        }

        return newState
    }

    // Check if action is valid
    can(action) {
        if (!hasProperty(this.transitions, this.currentState)) { return false }
        return hasProperty(this.transitions[this.currentState], action)
    }

    // Get available actions
    availableActions() {
        if (!hasProperty(this.transitions, this.currentState)) { return [] }
        return keys(this.transitions[this.currentState])
    }

    // Check if in a specific state
    is(state) { return this.currentState == state }

    // Subscribe to transitions
    onChange(fn) {
        this._listeners.push(fn)
    }

    // Enter/Exit hooks for states
    onEnter(state, fn) {
        if (!hasProperty(this._enterHooks, state)) { this._enterHooks[state] = [] }
        this._enterHooks[state].push(fn)
    }

    onExit(state, fn) {
        if (!hasProperty(this._exitHooks, state)) { this._exitHooks[state] = [] }
        this._exitHooks[state].push(fn)
    }

    // History
    getHistory() { return this._history.slice(0) }

    // Reset
    reset(state) {
        if (state == null) { state = this._history[0] }
        this.currentState = state
        this._history = [state]
    }

    // Debug
    debug() {
        print("=== State Machine Debug ===")
        print("Current: " + this.currentState)
        print("Available: " + toString(this.availableActions()))
        print("History: " + toString(this._history))
    }
}

// ---- Event Bus ----
class EventBus {
    init() {
        this._handlers = {}
        this._onceHandlers = {}
    }

    on(event, handler) {
        if (!hasProperty(this._handlers, event)) { this._handlers[event] = [] }
        this._handlers[event].push(handler)
        return this
    }

    once(event, handler) {
        if (!hasProperty(this._onceHandlers, event)) { this._onceHandlers[event] = [] }
        this._onceHandlers[event].push(handler)
        return this
    }

    off(event, handler) {
        if (hasProperty(this._handlers, event)) {
            var newArr = []
            for (var i = 0; i < length(this._handlers[event]); i++) {
                if (this._handlers[event][i] != handler) { newArr.push(this._handlers[event][i]) }
            }
            this._handlers[event] = newArr
        }
    }

    emit(event, data) {
        // Regular handlers
        if (hasProperty(this._handlers, event)) {
            for (var i = 0; i < length(this._handlers[event]); i++) {
                this._handlers[event][i](data)
            }
        }
        // Once handlers
        if (hasProperty(this._onceHandlers, event)) {
            for (var i = 0; i < length(this._onceHandlers[event]); i++) {
                this._onceHandlers[event][i](data)
            }
            this._onceHandlers[event] = []
        }
    }

    listEvents() {
        var events = keys(this._handlers)
        var once = keys(this._onceHandlers)
        for (var i = 0; i < length(once); i++) {
            var found = false
            for (var j = 0; j < length(events); j++) {
                if (events[j] == once[i]) { found = true; break }
            }
            if (!found) { events.push(once[i]) }
        }
        return events
    }

    removeAll(event) {
        if (event != null) {
            if (hasProperty(this._handlers, event)) { this._handlers[event] = [] }
            if (hasProperty(this._onceHandlers, event)) { this._onceHandlers[event] = [] }
        } else {
            this._handlers = {}
            this._onceHandlers = {}
        }
    }
}

// ---- Queue (FIFO) ----
class Queue {
    init() {
        this._items = []
        this._listeners = []
    }

    enqueue(item) {
        this._items.push(item)
        for (var i = 0; i < length(this._listeners); i++) {
            this._listeners[i]("enqueue", item)
        }
    }

    dequeue() {
        if (length(this._items) == 0) { return null }
        var item = this._items[0]
        this._items = this._items.slice(1)
        for (var i = 0; i < length(this._listeners); i++) {
            this._listeners[i]("dequeue", item)
        }
        return item
    }

    peek() {
        return length(this._items) > 0 ? this._items[0] : null
    }

    get size() { return length(this._items) }
    get empty() { return length(this._items) == 0 }

    onChange(fn) { this._listeners.push(fn) }

    toArray() { return this._items.slice(0) }
    clear() { this._items = [] }
}

// ---- Stack (LIFO) ----
class Stack {
    init() {
        this._items = []
    }

    push(item) { this._items.push(item) }

    pop() {
        if (length(this._items) == 0) { return null }
        var item = this._items[length(this._items) - 1]
        this._items = this._items.slice(0, length(this._items) - 1)
        return item
    }

    peek() {
        return length(this._items) > 0 ? this._items[length(this._items) - 1] : null
    }

    get size() { return length(this._items) }
    get empty() { return length(this._items) == 0 }

    toArray() { return this._items.slice(0) }
    clear() { this._items = [] }
}

// ---- Factories ----
var create = func(initialState) {
    return new Store(initialState)
}

var stateMachine = func(initialState, transitions) {
    return new StateMachine(initialState, transitions)
}

var eventBus = func() {
    return new EventBus()
}

var queue = func() {
    return new Queue()
}

var stack = func() {
    return new Stack()
}
