<settings: commentMode=javascript>
// Project 17: Log Analyzer
import file
import string as str
import json
import regex
import time

println("=== Log Analyzer ===")
var logFile = prompt("Log file path (or 'demo' for demo data): ")

var lines = []
if (logFile == "demo") {
    lines = [
        "2025-01-15 08:23:01 [INFO] Server started on port 3000",
        "2025-01-15 08:23:05 [INFO] Database connected",
        "2025-01-15 08:24:12 [WARN] Slow query: 2340ms on /api/users",
        "2025-01-15 08:25:33 [ERROR] Connection timeout: db-replica-2",
        "2025-01-15 08:25:34 [ERROR] Failed to fetch user profile: timeout",
        "2025-01-15 08:26:00 [INFO] Retry succeeded: db-replica-2",
        "2025-01-15 08:30:15 [INFO] GET /api/users 200 45ms",
        "2025-01-15 08:30:16 [INFO] GET /api/posts 200 12ms",
        "2025-01-15 08:31:22 [WARN] High memory usage: 85%",
        "2025-01-15 08:32:45 [ERROR] OutOfMemoryError in worker-3",
        "2025-01-15 08:33:00 [INFO] Worker-3 restarted",
        "2025-01-15 08:35:10 [INFO] GET /api/users 200 23ms",
        "2025-01-15 08:36:44 [WARN] Rate limit approaching for IP 192.168.1.100",
        "2025-01-15 08:40:00 [INFO] Scheduled backup started",
        "2025-01-15 08:45:00 [INFO] Backup completed successfully"
    ]
} else {
    var content = file.read(logFile)
    lines = str.split(content, "\n")
}

// Analyze
var stats = { INFO: 0, WARN: 0, ERROR: 0, DEBUG: 0, OTHER: 0 }
var errors = []
var warnings = []
var timeline = {}

foreach (line in lines) {
    if (str.trim(line) == "") { continue }

    if (str.contains(line, "[INFO]")) { stats.INFO = stats.INFO + 1 }
    else if (str.contains(line, "[WARN]")) {
        stats.WARN = stats.WARN + 1
        warnings = warnings.concat([line])
    }
    else if (str.contains(line, "[ERROR]")) {
        stats.ERROR = stats.ERROR + 1
        errors = errors.concat([line])
    }
    else if (str.contains(line, "[DEBUG]")) { stats.DEBUG = stats.DEBUG + 1 }
    else { stats.OTHER = stats.OTHER + 1 }

    // Extract hour for timeline
    if (length(line) >= 13) {
        var hour = str.slice(line, 11, 13)
        if (timeline[hour] == null) { timeline[hour] = 0 }
        timeline[hour] = timeline[hour] + 1
    }
}

var total = stats.INFO + stats.WARN + stats.ERROR + stats.DEBUG + stats.OTHER

// Report
println("")
println("=== Analysis Report ===")
println("")
println("Total entries: " + toString(total))
println("")
println("Level Breakdown:")
println("  INFO:  " + toString(stats.INFO) + "  (" + toString(math.round(stats.INFO / total * 100)) + "%)")
println("  WARN:  " + toString(stats.WARN) + "  (" + toString(math.round(stats.WARN / total * 100)) + "%)")
println("  ERROR: " + toString(stats.ERROR) + "  (" + toString(math.round(stats.ERROR / total * 100)) + "%)")
if (stats.DEBUG > 0) { println("  DEBUG: " + toString(stats.DEBUG)) }

if (length(errors) > 0) {
    println("")
    println("Errors:")
    foreach (e in errors) {
        println("  ❌ " + e)
    }
}

if (length(warnings) > 0) {
    println("")
    println("Warnings:")
    foreach (w in warnings) {
        println("  ⚠️  " + w)
    }
}

println("")
println("Activity Timeline:")
var hours = object.keys(timeline)
foreach (h in hours) {
    var bar = str.repeat("█", timeline[h])
    println("  " + h + ":00  " + bar + " (" + toString(timeline[h]) + ")")
}

// Save report
var reportPath = "report.json"
file.write(reportPath, json.stringify({
    total: total,
    stats: stats,
    errors: errors,
    warnings: warnings,
    timeline: timeline
}, 2))
println("")
println("Report saved to " + reportPath)
