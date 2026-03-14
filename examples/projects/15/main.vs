<settings: commentMode=javascript>
// Project 15: Port Scanner
<settings: SecurityMode=off>
import os
import string as str
import time

var target = prompt("Target host (default: 127.0.0.1): ")
if (target == "") { target = "127.0.0.1" }

var startPort = toNumber(prompt("Start port (default: 1): ") || "1")
var endPort = toNumber(prompt("End port (default: 1024): ") || "1024")

println("")
println("=== Port Scanner ===")
println("Scanning " + target + " ports " + toString(startPort) + "-" + toString(endPort))
println("")

var openPorts = []
var startTime = time.now()

// Well-known service names
var services = {
    "21": "FTP",
    "22": "SSH",
    "23": "Telnet",
    "25": "SMTP",
    "53": "DNS",
    "80": "HTTP",
    "110": "POP3",
    "143": "IMAP",
    "443": "HTTPS",
    "445": "SMB",
    "993": "IMAPS",
    "995": "POP3S",
    "3306": "MySQL",
    "3389": "RDP",
    "5432": "PostgreSQL",
    "6379": "Redis",
    "8080": "HTTP-Alt",
    "8443": "HTTPS-Alt",
    "27017": "MongoDB"
}

for (var port = startPort; port <= endPort; port++) {
    var result = os.tcpCheck(target, port, 200)
    if (result) {
        var service = services[toString(port)]
        if (service == null) { service = "unknown" }
        println("  [OPEN] Port " + toString(port) + " (" + service + ")")
        openPorts = openPorts.concat([{ port: port, service: service }])
    }
}

var elapsed = time.now() - startTime

println("")
println("Scan complete!")
println("  Host:       " + target)
println("  Scanned:    " + toString(endPort - startPort + 1) + " ports")
println("  Open:       " + toString(length(openPorts)))
println("  Time:       " + toString(math.round(elapsed / 1000)) + "s")
println("")

if (length(openPorts) > 0) {
    println("Open ports summary:")
    foreach (p in openPorts) {
        println("  " + string.padEnd(toString(p.port), 8) + p.service)
    }
}
