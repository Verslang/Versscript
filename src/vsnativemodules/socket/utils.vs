// ================================================================
// Socket Module — Utility Functions
// Helpers for SID generation, string operations, validation, etc.
// ================================================================

<settings: commentMode=javascript>

var C = require("./constants")

// ============================================================
// SID Generation
// ============================================================

/// Generate a unique session ID (20-character alphanumeric string)
/// @returns string — Random session identifier
func generateSid() {
    var chars = "abcdefghijklmnopqrstuvwxyz0123456789"
    var sid = ""
    var i = 0
    while (i < C.SID_LENGTH) {
        var idx = math.floor(math.random() * 36)
        sid = sid + string.charAt(chars, idx)
        i = i + 1
    }
    return sid
}

// ============================================================
// Ack ID Counter
// ============================================================

var _ackCounter = 0

/// Generate a unique numeric acknowledgement ID
/// @returns number — Monotonically increasing ack identifier
func nextAckId() {
    _ackCounter = _ackCounter + 1
    return _ackCounter
}

/// Reset the ack counter (for testing)
func resetAckCounter() {
    _ackCounter = 0
}

// ============================================================
// String Helpers
// ============================================================

/// Escape a string for safe inclusion in JSON
/// @param s string — Input string to escape
/// @returns string — JSON-safe escaped string
func jsonEscape(s) {
    if (s == null) { return "" }
    var result = ""
    var i = 0
    var sLen = len(s)
    while (i < sLen) {
        var ch = charAt(s, i)
        if (ch == "\\")      { result = result + "\\\\" }
        else if (ch == "\"") { result = result + "\\\"" }
        else if (ch == "\n") { result = result + "\\n" }
        else if (ch == "\r") { result = result + "\\r" }
        else if (ch == "\t") { result = result + "\\t" }
        else if (ch == "/")  { result = result + "\\/" }
        else                 { result = result + ch }
        i = i + 1
    }
    return result
}

/// Sanitize text to prevent XSS (HTML entity encoding)
/// @param text string — Input text
/// @returns string — Sanitized text with HTML entities escaped
func sanitizeHtml(text) {
    if (text == null) { return "" }
    var result = string.replace(text, "&", "&amp;")
    result = string.replace(result, "<", "&lt;")
    result = string.replace(result, ">", "&gt;")
    result = string.replace(result, "\"", "&quot;")
    result = string.replace(result, "'", "&#39;")
    return result
}

/// Truncate a string to a maximum length with ellipsis
/// @param s string — Input string
/// @param maxLen number — Maximum length
/// @returns string — Truncated string
func truncate(s, maxLen) {
    if (s == null) { return "" }
    if (len(s) <= maxLen) { return s }
    return substring(s, 0, maxLen - 3) + "..."
}

// ============================================================
// Type Checking Helpers
// ============================================================

/// Check if a value is a non-null object
/// @param val any — Value to check
/// @returns bool — true if val is an object
func isObject(val) {
    return val != null && typeof(val) == "object"
}

/// Check if a value is a non-empty string
/// @param val any — Value to check
/// @returns bool — true if val is a non-empty string
func isNonEmptyString(val) {
    return val != null && typeof(val) == "string" && len(val) > 0
}

/// Check if a value is a function
/// @param val any — Value to check
/// @returns bool — true if val is a function
func isFunction(val) {
    return val != null && typeof(val) == "function"
}

/// Check if a value is a number
/// @param val any — Value to check
/// @returns bool — true if val is a number
func isNumber(val) {
    return val != null && typeof(val) == "number"
}

/// Check if a value is an array
/// @param val any — Value to check
/// @returns bool — true if val is an array
func isArray(val) {
    return val != null && typeof(val) == "array"
}

// ============================================================
// Array Helpers
// ============================================================

/// Find the index of an element in an array, -1 if not found
/// @param arr array — The array to search
/// @param item any — The item to find
/// @returns number — Index of the item, or -1
func indexOf(arr, item) {
    if (arr == null) { return -1 }
    var i = 0
    var arrLen = len(arr)
    while (i < arrLen) {
        if (arr[i] == item) { return i }
        i = i + 1
    }
    return -1
}

/// Check if an array contains an element
/// @param arr array — The array
/// @param item any — The item to find
/// @returns bool — true if found
func includes(arr, item) {
    return indexOf(arr, item) >= 0
}

/// Remove the first occurrence of an element from an array (returns new array)
/// @param arr array — Input array
/// @param item any — Item to remove
/// @returns array — New array without the item
func removeItem(arr, item) {
    if (arr == null) { return [] }
    var result = []
    var i = 0
    var arrLen = len(arr)
    while (i < arrLen) {
        if (arr[i] != item) {
            result.push(arr[i])
        }
        i = i + 1
    }
    return result
}

/// Filter an array with a predicate function
/// @param arr array — Input array
/// @param predicate function — Filter function (item) => bool
/// @returns array — New filtered array
func filter(arr, predicate) {
    if (arr == null) { return [] }
    var result = []
    var i = 0
    var arrLen = len(arr)
    while (i < arrLen) {
        if (predicate(arr[i])) {
            result.push(arr[i])
        }
        i = i + 1
    }
    return result
}

/// Map an array with a transform function
/// @param arr array — Input array
/// @param transform function — Map function (item) => newItem
/// @returns array — New transformed array
func map(arr, transform) {
    if (arr == null) { return [] }
    var result = []
    var i = 0
    var arrLen = len(arr)
    while (i < arrLen) {
        result.push(transform(arr[i]))
        i = i + 1
    }
    return result
}

/// Shift the first element from an array (mutates in place via reconstruction)
/// @param arr array — The array
/// @returns object — { value: firstElement, rest: remainingArray }
func shift(arr) {
    if (arr == null || len(arr) == 0) { return { value: null, rest: [] } }
    var value = arr[0]
    var rest = []
    var i = 1
    var arrLen = len(arr)
    while (i < arrLen) {
        rest.push(arr[i])
        i = i + 1
    }
    return { value: value, rest: rest }
}

/// Get unique elements from an array
/// @param arr array — Input array
/// @returns array — Array with duplicates removed
func unique(arr) {
    if (arr == null) { return [] }
    var result = []
    var i = 0
    var arrLen = len(arr)
    while (i < arrLen) {
        if (!includes(result, arr[i])) {
            result.push(arr[i])
        }
        i = i + 1
    }
    return result
}

// ============================================================
// Object Helpers
// ============================================================

/// Merge properties from source into target (shallow merge)
/// @param target object — Target object
/// @param source object — Source object
/// @returns object — Target with merged properties
func merge(target, source) {
    if (source == null || typeof(source) != "object") { return target }
    if (target == null || typeof(target) != "object") { return source }
    var sourceKeys = keys(source)
    var i = 0
    while (i < len(sourceKeys)) {
        var key = sourceKeys[i]
        target[key] = source[key]
        i = i + 1
    }
    return target
}

/// Get a value from a nested object path with a default fallback
/// @param obj object — The object
/// @param key string — Property name
/// @param defaultVal any — Default value if key doesn't exist
/// @returns any — The value or default
func getOr(obj, key, defaultVal) {
    if (obj == null || typeof(obj) != "object") { return defaultVal }
    if (!hasKey(obj, key)) { return defaultVal }
    return obj[key]
}

// ============================================================
// Timestamp
// ============================================================

/// Get current timestamp string
/// @returns string — Current date/time
func timestamp() {
    return time.now()
}

/// Get current time in milliseconds
/// @returns number — Milliseconds since epoch
func nowMs() {
    return time.ms()
}

// ============================================================
// Debug Logger
// ============================================================

var _debugEnabled = false

/// Enable or disable debug logging
/// @param enabled bool — Whether debug logging is active
func setDebug(enabled) {
    _debugEnabled = enabled
}

/// Log a debug message (only when debug mode is enabled)
/// @param prefix string — Log prefix/category
/// @param message string — The message to log
func debug(prefix, message) {
    if (_debugEnabled) {
        println("[socket:" + prefix + "] " + message)
    }
}

// ============================================================
// Validation
// ============================================================

/// Validate that a namespace string is valid (starts with /)
/// @param nsp string — Namespace to validate
/// @returns bool — true if valid
func isValidNamespace(nsp) {
    if (nsp == null || typeof(nsp) != "string") { return false }
    if (len(nsp) == 0) { return false }
    return charAt(nsp, 0) == "/"
}

/// Validate that an event name is valid (non-empty, no reserved prefixes)
/// @param eventName string — Event name to validate
/// @returns bool — true if valid
func isValidEventName(eventName) {
    if (eventName == null || typeof(eventName) != "string") { return false }
    if (len(eventName) == 0) { return false }
    // Reserved event names that can't be emitted
    if (eventName == "connect" || eventName == "connect_error" || eventName == "disconnect" ||
        eventName == "disconnecting" || eventName == "newListener" || eventName == "removeListener") {
        return false
    }
    return true
}

/// Validate server options, applying defaults where missing
/// @param options object — User-provided options
/// @returns object — Validated options with defaults applied
func validateServerOptions(options) {
    var opts = {}
    if (options != null && typeof(options) == "object") {
        opts = options
    }
    
    if (!hasKey(opts, "pingInterval"))    { opts.pingInterval = C.DEFAULT_PING_INTERVAL }
    if (!hasKey(opts, "pingTimeout"))     { opts.pingTimeout = C.DEFAULT_PING_TIMEOUT }
    if (!hasKey(opts, "maxPayload"))      { opts.maxPayload = C.DEFAULT_MAX_PAYLOAD }
    if (!hasKey(opts, "path"))            { opts.path = "/socket.io/" }
    if (!hasKey(opts, "serveClient"))     { opts.serveClient = false }
    if (!hasKey(opts, "connectTimeout"))  { opts.connectTimeout = 45000 }
    if (!hasKey(opts, "maxDisconnectionDuration")) { opts.maxDisconnectionDuration = 0 }
    if (!hasKey(opts, "cleanupEmptyChildNamespaces")) { opts.cleanupEmptyChildNamespaces = false }
    
    // CORS options
    if (!hasKey(opts, "cors")) {
        opts.cors = {
            origin: C.CORS_ALLOW_ORIGIN,
            methods: C.CORS_ALLOW_METHODS,
            headers: C.CORS_ALLOW_HEADERS,
            maxAge: C.CORS_MAX_AGE,
            credentials: true
        }
    }
    
    return opts
}

/// Validate client options, applying defaults where missing
/// @param options object — User-provided options
/// @returns object — Validated options with defaults applied
func validateClientOptions(options) {
    var opts = {}
    if (options != null && typeof(options) == "object") {
        opts = options
    }
    
    if (!hasKey(opts, "reconnection"))           { opts.reconnection = true }
    if (!hasKey(opts, "reconnectionAttempts"))    { opts.reconnectionAttempts = C.DEFAULT_MAX_RECONNECT_ATTEMPTS }
    if (!hasKey(opts, "reconnectionDelay"))       { opts.reconnectionDelay = C.DEFAULT_RECONNECT_DELAY }
    if (!hasKey(opts, "reconnectionDelayMax"))    { opts.reconnectionDelayMax = C.MAX_RECONNECT_DELAY_CAP }
    if (!hasKey(opts, "randomizationFactor"))     { opts.randomizationFactor = 0.5 }
    if (!hasKey(opts, "timeout"))                 { opts.timeout = C.DEFAULT_REQUEST_TIMEOUT }
    if (!hasKey(opts, "autoConnect"))             { opts.autoConnect = true }
    if (!hasKey(opts, "path"))                    { opts.path = "/socket.io/" }
    if (!hasKey(opts, "pollInterval"))            { opts.pollInterval = C.DEFAULT_POLL_INTERVAL }
    if (!hasKey(opts, "bufferSize"))              { opts.bufferSize = C.DEFAULT_BUFFER_SIZE }
    if (!hasKey(opts, "namespace"))               { opts.namespace = "/" }
    if (!hasKey(opts, "auth"))                    { opts.auth = null }
    if (!hasKey(opts, "retries"))                 { opts.retries = 0 }
    if (!hasKey(opts, "ackTimeout"))              { opts.ackTimeout = 0 }
    if (!hasKey(opts, "forceNew"))                { opts.forceNew = false }
    if (!hasKey(opts, "multiplex"))               { opts.multiplex = true }
    
    return opts
}

// ============================================================
// Exports
// ============================================================

exports.generateSid = generateSid
exports.nextAckId = nextAckId
exports.resetAckCounter = resetAckCounter
exports.jsonEscape = jsonEscape
exports.sanitizeHtml = sanitizeHtml
exports.truncate = truncate
exports.isObject = isObject
exports.isNonEmptyString = isNonEmptyString
exports.isFunction = isFunction
exports.isNumber = isNumber
exports.isArray = isArray
exports.indexOf = indexOf
exports.includes = includes
exports.removeItem = removeItem
exports.filter = filter
exports.map = map
exports.shift = shift
exports.unique = unique
exports.merge = merge
exports.getOr = getOr
exports.timestamp = timestamp
exports.nowMs = nowMs
exports.setDebug = setDebug
exports.debug = debug
exports.isValidNamespace = isValidNamespace
exports.isValidEventName = isValidEventName
exports.validateServerOptions = validateServerOptions
exports.validateClientOptions = validateClientOptions
