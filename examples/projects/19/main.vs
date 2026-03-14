<settings: commentMode=javascript>
// Project 19: Countdown Timer
import time
import string as str
import math

func formatTime(totalSeconds) {
    var hours = math.floor(totalSeconds / 3600)
    var mins = math.floor((totalSeconds % 3600) / 60)
    var secs = totalSeconds % 60
    return string.padStart(toString(hours), 2, "0") + ":" + string.padStart(toString(mins), 2, "0") + ":" + string.padStart(toString(secs), 2, "0")
}

func progressBar(current, total, width) {
    var filled = math.floor((current / total) * width)
    var empty = width - filled
    return "[" + str.repeat("█", filled) + str.repeat("░", empty) + "]"
}

println("=== Countdown Timer ===")
println("")
println("Modes:")
println("  1. Quick timer (seconds)")
println("  2. Custom timer (HH:MM:SS)")
println("  3. Pomodoro (25min work, 5min break)")
println("  4. Stopwatch")
println("")

var mode = prompt("Choose [1-4]: ")

if (mode == "1") {
    var seconds = toNumber(prompt("Seconds: "))
    var total = seconds
    println("Timer started: " + formatTime(seconds))
    while (seconds > 0) {
        print("\r  " + progressBar(total - seconds, total, 30) + "  " + formatTime(seconds) + "  ")
        time.sleep(1000)
        seconds = seconds - 1
    }
    println("\r  " + progressBar(total, total, 30) + "  00:00:00  ")
    println("\n⏰ Time's up!")
}
else if (mode == "2") {
    var input = prompt("Duration (HH:MM:SS): ")
    var parts = str.split(input, ":")
    var seconds = toNumber(parts[0]) * 3600 + toNumber(parts[1]) * 60 + toNumber(parts[2])
    var total = seconds
    println("Timer started: " + formatTime(seconds))
    while (seconds > 0) {
        print("\r  " + progressBar(total - seconds, total, 30) + "  " + formatTime(seconds) + "  ")
        time.sleep(1000)
        seconds = seconds - 1
    }
    println("\n⏰ Time's up!")
}
else if (mode == "3") {
    var sessions = toNumber(prompt("Number of pomodoro sessions (default 4): ") || "4")
    for (var s = 1; s <= sessions; s++) {
        println("\n🍅 Pomodoro " + toString(s) + "/" + toString(sessions) + " — WORK (25:00)")
        var seconds = 25 * 60
        var total = seconds
        while (seconds > 0) {
            print("\r  " + progressBar(total - seconds, total, 30) + "  " + formatTime(seconds) + "  ")
            time.sleep(1000)
            seconds = seconds - 1
        }
        println("\n✅ Work session complete!")

        if (s < sessions) {
            println("☕ Break (5:00)")
            seconds = 5 * 60
            total = seconds
            while (seconds > 0) {
                print("\r  " + progressBar(total - seconds, total, 30) + "  " + formatTime(seconds) + "  ")
                time.sleep(1000)
                seconds = seconds - 1
            }
            println("\n🔔 Break over!")
        }
    }
    println("\n🎉 All " + toString(sessions) + " pomodoro sessions complete!")
}
else if (mode == "4") {
    println("Stopwatch started. Press Ctrl+C to stop.")
    var elapsed = 0
    forever {
        print("\r  ⏱️  " + formatTime(elapsed) + "  ")
        time.sleep(1000)
        elapsed = elapsed + 1
    }
}
