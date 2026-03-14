# Project 14 — URL Shortener

**Difficulty:** Intermediate  
**Skills:** HTTP server, JSON persistence, redirects, web UI

## What You'll Build
A web-based URL shortener with a dark UI, click tracking, and persistent storage.

## Features
- Generates 6-character short codes
- Tracks click counts per URL
- Persists to `urls.json`
- Stats API endpoint
- Clean dark-themed UI

## How It Works

### Step 1: Generate Short Codes
```vs
func genCode() {
    var chars = "abcdefghijklmnopqrstuvwxyz0123456789"
    for (var i = 0; i < 6; i++) {
        code = code + chars[random.int(0, length(chars) - 1)]
    }
}
```

### Step 2: Store URLs
URLs are stored in a JSON file keyed by short code:
```json
{ "abc123": { "url": "https://example.com", "clicks": 5, "created": "2025-01-01" } }
```

### Step 3: Redirect
The catch-all route `/:code` looks up the short code, increments click count, and issues a redirect.

## Running
```bash
verss run main.vs
```
Open http://localhost:3003

## Challenge
- Add URL validation
- Add expiration dates for short URLs
- Add a dashboard page showing all URLs and click stats
