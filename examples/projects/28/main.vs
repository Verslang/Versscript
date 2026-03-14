<settings: commentMode=javascript>
// Project 28: Matrix Rain Effect
import string as str
import random
import time
import math
import os

var width = 80
var height = 24
var chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789@#$%&*+=-~"

// Initialize columns
var columns = []
for (var i = 0; i < width; i++) {
    columns = columns.concat([{
        y: random.int(-height, 0),
        speed: random.int(1, 3),
        length: random.int(5, 15)
    }])
}

func getChar() {
    return chars[random.int(0, length(chars) - 1)]
}

println("=== Matrix Rain ===")
println("Press Ctrl+C to stop")
println("")
time.sleep(1000)

var frames = 0
var maxFrames = 200

while (frames < maxFrames) {
    var screen = ""

    for (var row = 0; row < height; row++) {
        var line = ""
        for (var col = 0; col < width; col++) {
            var column = columns[col]
            var relPos = row - column.y

            if (relPos >= 0 && relPos < column.length) {
                if (relPos == 0) {
                    // Head of the trail — bright
                    line = line + getChar()
                } else if (relPos < 3) {
                    // Near head — medium
                    line = line + getChar()
                } else {
                    // Tail — dim
                    line = line + getChar()
                }
            } else {
                line = line + " "
            }
        }
        screen = screen + line + "\n"
    }

    print("\x1b[H" + screen)

    // Update column positions
    for (var i = 0; i < width; i++) {
        columns[i].y = columns[i].y + columns[i].speed
        if (columns[i].y - columns[i].length > height) {
            columns[i].y = random.int(-height, -5)
            columns[i].speed = random.int(1, 3)
            columns[i].length = random.int(5, 15)
        }
    }

    time.sleep(80)
    frames = frames + 1
}

print("\x1b[0m")
println("\nMatrix rain finished after " + toString(maxFrames) + " frames.")
