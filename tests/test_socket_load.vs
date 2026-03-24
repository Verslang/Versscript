<settings: commentMode=javascript>

println("=== TEST: Socket Module Loading ===")

import socket

println("Socket module imported successfully")
println("Has Server: " + (socket.Server != null))
println("Has Client: " + (socket.Client != null))
println("Has EventEmitter: " + (socket.EventEmitter != null))
println("PACKET_OPEN: " + socket.PACKET_OPEN)
println("SIO_EVENT: " + socket.SIO_EVENT)

// Test that spreading works — functions should be available directly
println("Direct Server access: " + (Server != null))
println("Direct Client access: " + (Client != null))

println("TEST PASSED: Socket module loads correctly!")
