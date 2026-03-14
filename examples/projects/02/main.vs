<settings: commentMode=javascript>

// Project 02: Number Guessing Game
// Learn loops, conditionals, and random numbers

import random
import math

var secret = math.floor(random.int(1, 100))
var attempts = 0
var maxAttempts = 7

println("=== Number Guessing Game ===")
println("I'm thinking of a number between 1 and 100.")
println("You have " + toString(maxAttempts) + " attempts.")
println("")

var won = false
while (attempts < maxAttempts) {
    attempts = attempts + 1
    var remaining = maxAttempts - attempts
    var guess = toInt(input("Attempt " + toString(attempts) + "/" + toString(maxAttempts) + ": "))

    if (guess == secret) {
        println("Correct! You guessed it in " + toString(attempts) + " attempts!")
        won = true
        break
    } elseif (guess < secret) {
        println("Too low! " + toString(remaining) + " attempts remaining.")
    } else {
        println("Too high! " + toString(remaining) + " attempts remaining.")
    }
}

if (!won) {
    println("Game over! The number was " + toString(secret))
}
