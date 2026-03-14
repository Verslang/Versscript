# Project 42: API Gateway

A microservices API gateway with authentication, rate limiting, caching, and request logging.

## What You'll Learn

- API gateway architecture patterns
- Token-based authentication (Bearer tokens)
- Rate limiting algorithms (fixed window)
- Response caching strategies
- Request metrics and monitoring

## How It Works

### Step 1: Authentication
Login endpoint issues tokens with `crypto.randomHex`. All protected routes validate the Bearer token and check expiration.

### Step 2: Rate Limiting
Fixed-window rate limiting: Each IP gets 30 requests per 60-second window. Exceeding returns HTTP 429.

### Step 3: Response Caching
GET responses are cached for 30 seconds. Cache key = method + path. Subsequent identical requests return cached data.

### Step 4: Request Logging
Every request is logged with method, path, status code, and duration. The `/metrics` endpoint exposes analytics.

## API Endpoints

| Method | Path | Auth | Description |
|--------|------|------|-------------|
| POST | `/api/auth/login` | No | Get authentication token |
| GET | `/api/users` | Yes | List all users |
| GET | `/api/users/:id` | Yes | Get user by ID |
| GET | `/api/posts` | Yes | List all posts |
| GET | `/api/posts/:id` | Yes | Get post by ID |
| GET | `/health` | No | Service health check |
| GET | `/metrics` | No | Request analytics |

## Running

```bash
verss examples/projects/42/main.vs
# Login:  curl -X POST http://localhost:3008/api/auth/login -d '{"username":"admin","password":"secret"}'
# Use:    curl http://localhost:3008/api/users -H "Authorization: Bearer <token>"
```

## Modules Used

- **server** — HTTP server and routing
- **json** — Request/response serialization
- **crypto** — Token generation
- **time** — Rate limit windows, cache TTL, logging
- **string** — Header parsing

## Challenge

- Add request transformation (modify headers/body between gateway and service)
- Add circuit breaker pattern for failing services
- Add WebSocket proxying
