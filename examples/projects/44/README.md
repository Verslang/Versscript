# Project 44: Rate Limiter

Implements and compares 4 industry-standard rate limiting algorithms: Fixed Window, Sliding Window Log, Token Bucket, and Leaky Bucket.

## What You'll Learn

- Rate limiting algorithms and trade-offs
- Time-based windowing and token management
- Algorithm comparison methodology
- Burst handling strategies

## Algorithms

### Fixed Window
Divides time into fixed windows (e.g., 10s). Counts requests per window. Simple but allows burst at window boundaries.

### Sliding Window Log
Stores timestamps of all requests. Removes expired entries. Most accurate but uses more memory.

### Token Bucket
Tokens refill at a constant rate. Each request consumes a token. Allows controlled bursts up to bucket capacity.

### Leaky Bucket
Requests fill a bucket that "leaks" at a constant rate. Smooths out traffic to a constant output rate.

## Commands

| Command | Description |
|---------|-------------|
| `test [key]` | Test a specific algorithm step-by-step |
| `burst` | Compare all 4 algorithms with rapid requests |
| `status [key]` | View token bucket fill level |
| `wait <ms>` | Pause to allow token/bucket refill |
| `reset` | Reset all limiters |

## Modules Used

- **time** — Timestamps, sleep for refill testing
- **math** — Floor, max, min, rounding
- **string** — Visual meter, formatting
- **json** — Data serialization

## Challenge

- Add sliding window counter algorithm (hybrid of fixed + sliding)
- Add per-endpoint rate limits
- Build a web dashboard showing real-time rate limit status
