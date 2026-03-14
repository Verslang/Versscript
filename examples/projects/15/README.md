# Project 15 — Port Scanner

**Difficulty:** Intermediate  
**Skills:** Networking, loops, timing, service identification

## What You'll Build
A TCP port scanner that probes a host for open ports and identifies common services.

## Features
- Configurable host, start port, end port
- Service name lookup for 19 common ports
- Scan timing statistics
- Summary table of open ports

## How It Works

### Step 1: Configure Target
```vs
var target = prompt("Target host: ")
var startPort = toNumber(prompt("Start port: "))
var endPort = toNumber(prompt("End port: "))
```

### Step 2: TCP Connection Test
```vs
var result = os.tcpCheck(target, port, 200)
```
Tries a TCP connection with a 200ms timeout. Returns `true` if the port is open.

### Step 3: Service Identification
```vs
var services = { "22": "SSH", "80": "HTTP", "443": "HTTPS", ... }
```
Maps well-known port numbers to service names.

## Running
```bash
verss run main.vs
```
**Note:** Only scan hosts you own or have permission to scan.

## Challenge
- Add multi-threaded scanning for speed
- Add banner grabbing (read server response)
- Export results to CSV or JSON
