<settings: commentMode=javascript>
// Project 44: Rate Limiter
import time
import math
import string as str
import json

// Multiple algorithms for rate limiting

// 1. Fixed Window
func createFixedWindow(maxRequests, windowMs) {
    return {
        type: "fixed",
        max: maxRequests,
        window: windowMs,
        buckets: {}
    }
}

func fixedWindowCheck(limiter, key) {
    var now = time.now()
    var windowStart = math.floor(now / limiter.window) * limiter.window

    if (limiter.buckets[key] == null || limiter.buckets[key].window != windowStart) {
        limiter.buckets[key] = { window: windowStart, count: 0 }
    }

    limiter.buckets[key].count = limiter.buckets[key].count + 1
    var allowed = limiter.buckets[key].count <= limiter.max
    var remaining = math.max(0, limiter.max - limiter.buckets[key].count)
    var resetAt = windowStart + limiter.window

    return { allowed: allowed, remaining: remaining, resetAt: resetAt, count: limiter.buckets[key].count }
}

// 2. Sliding Window Log
func createSlidingLog(maxRequests, windowMs) {
    return {
        type: "sliding-log",
        max: maxRequests,
        window: windowMs,
        logs: {}
    }
}

func slidingLogCheck(limiter, key) {
    var now = time.now()
    if (limiter.logs[key] == null) { limiter.logs[key] = [] }

    // Remove expired entries
    limiter.logs[key] = limiter.logs[key].filter(func(ts) { return now - ts < limiter.window })

    var allowed = length(limiter.logs[key]) < limiter.max
    if (allowed) {
        limiter.logs[key] = limiter.logs[key].concat([now])
    }

    return {
        allowed: allowed,
        remaining: math.max(0, limiter.max - length(limiter.logs[key])),
        count: length(limiter.logs[key])
    }
}

// 3. Token Bucket
func createTokenBucket(capacity, refillRate) {
    return {
        type: "token-bucket",
        capacity: capacity,
        refillRate: refillRate,  // tokens per second
        buckets: {}
    }
}

func tokenBucketCheck(limiter, key) {
    var now = time.now()
    if (limiter.buckets[key] == null) {
        limiter.buckets[key] = { tokens: limiter.capacity, lastRefill: now }
    }

    var bucket = limiter.buckets[key]
    var elapsed = (now - bucket.lastRefill) / 1000
    bucket.tokens = math.min(limiter.capacity, bucket.tokens + elapsed * limiter.refillRate)
    bucket.lastRefill = now

    var allowed = bucket.tokens >= 1
    if (allowed) {
        bucket.tokens = bucket.tokens - 1
    }

    return {
        allowed: allowed,
        remaining: math.floor(bucket.tokens),
        capacity: limiter.capacity
    }
}

// 4. Leaky Bucket
func createLeakyBucket(capacity, leakRate) {
    return {
        type: "leaky-bucket",
        capacity: capacity,
        leakRate: leakRate,  // requests per second
        buckets: {}
    }
}

func leakyBucketCheck(limiter, key) {
    var now = time.now()
    if (limiter.buckets[key] == null) {
        limiter.buckets[key] = { water: 0, lastLeak: now }
    }

    var bucket = limiter.buckets[key]
    var elapsed = (now - bucket.lastLeak) / 1000
    bucket.water = math.max(0, bucket.water - elapsed * limiter.leakRate)
    bucket.lastLeak = now

    var allowed = bucket.water < limiter.capacity
    if (allowed) {
        bucket.water = bucket.water + 1
    }

    return {
        allowed: allowed,
        remaining: math.floor(limiter.capacity - bucket.water),
        fill: math.round(bucket.water / limiter.capacity * 100)
    }
}

// Visualization
func drawMeter(value, max, width) {
    var filled = math.floor(value / max * width)
    return str.repeat("█", filled) + str.repeat("░", width - filled)
}

// Demo
println("╔═══════════════════════════════╗")
println("║        Rate Limiter           ║")
println("╚═══════════════════════════════╝")
println("")
println("Algorithms:")
println("  1. Fixed Window      (simple, fast)")
println("  2. Sliding Window    (accurate, more memory)")
println("  3. Token Bucket      (smooth, burst-friendly)")
println("  4. Leaky Bucket      (constant rate output)")
println("")

var fw = createFixedWindow(5, 10000)
var sl = createSlidingLog(5, 10000)
var tb = createTokenBucket(5, 1)
var lb = createLeakyBucket(5, 1)

forever {
    var input = prompt("limiter> ")
    if (input == "exit") { break }

    var parts = str.split(input, " ")
    var cmd = parts[0]
    var key = length(parts) > 1 ? parts[1] : "user1"

    if (cmd == "test") {
        var algo = prompt("Algorithm (1-4): ")
        var count = toNumber(prompt("Requests to simulate: "))

        println("\nSimulating " + toString(count) + " requests for '" + key + "':")
        for (var i = 0; i < count; i++) {
            var result = null
            if (algo == "1") { result = fixedWindowCheck(fw, key) }
            else if (algo == "2") { result = slidingLogCheck(sl, key) }
            else if (algo == "3") { result = tokenBucketCheck(tb, key) }
            else if (algo == "4") { result = leakyBucketCheck(lb, key) }

            var status = result.allowed ? "✔ ALLOWED" : "✖ BLOCKED"
            var remaining = result.remaining != null ? toString(result.remaining) : "?"
            println("  " + string.padEnd(toString(i + 1) + ".", 5) + status + "  remaining: " + remaining)
        }
    }
    else if (cmd == "burst") {
        println("\nBurst Test: 10 rapid requests across all algorithms:")
        println("  " + string.padEnd("Req", 5) + string.padEnd("Fixed", 10) + string.padEnd("Sliding", 10) + string.padEnd("Token", 10) + "Leaky")
        println("  " + str.repeat("─", 45))
        for (var i = 0; i < 10; i++) {
            var r1 = fixedWindowCheck(fw, "burst")
            var r2 = slidingLogCheck(sl, "burst")
            var r3 = tokenBucketCheck(tb, "burst")
            var r4 = leakyBucketCheck(lb, "burst")
            println("  " + string.padEnd(toString(i + 1), 5) + string.padEnd(r1.allowed ? "✔" : "✖", 10) + string.padEnd(r2.allowed ? "✔" : "✖", 10) + string.padEnd(r3.allowed ? "✔" : "✖", 10) + (r4.allowed ? "✔" : "✖"))
        }
    }
    else if (cmd == "status") {
        println("\nToken Bucket for '" + key + "':")
        var r = tokenBucketCheck(tb, key)
        println("  Tokens: " + drawMeter(r.remaining, tb.capacity, 20) + " " + toString(r.remaining) + "/" + toString(tb.capacity))
    }
    else if (cmd == "wait") {
        var ms = toNumber(parts[1] || "1000")
        println("Waiting " + toString(ms) + "ms...")
        time.sleep(ms)
        println("Done.")
    }
    else if (cmd == "reset") {
        fw = createFixedWindow(5, 10000)
        sl = createSlidingLog(5, 10000)
        tb = createTokenBucket(5, 1)
        lb = createLeakyBucket(5, 1)
        println("All limiters reset.")
    }
    else if (cmd == "help") {
        println("  test [key]    Test a specific algorithm")
        println("  burst         Compare all algorithms with burst")
        println("  status [key]  Show token bucket status")
        println("  wait <ms>     Wait (for token refill)")
        println("  reset         Reset all limiters")
    }
}
