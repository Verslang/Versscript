# Project 05: Web Server

## What You'll Learn
- Creating an HTTP server with `server.create()`
- Defining routes with `server.route()`
- Generating HTML with the `html` module
- Creating CSS with the `css` module
- Building reusable page templates

## How to Run
```bash
verss main.vs
```
Then open `http://localhost:3000` in your browser.

## Step-by-Step
1. **Create server**: `server.create(3000)` starts on port 3000
2. **Define styles**: Use `css.build()` with `css.rule()` for styling
3. **Create template**: A `page()` function wraps content in a layout
4. **Add routes**: Each `server.route()` handles a URL path
5. **Start listening**: `server.listen(app)` begins accepting requests

## Key Concepts
- Route handlers receive a `req` object and return `{status, body}`
- `html.document(title, head, body)` creates a full HTML5 page
- `html.element(tag, attrs, content)` creates any HTML element
- `css.rule(selector, props)` creates CSS rules

## Challenge
- Add a `/api/data` route returning JSON
- Add a 404 handler for unknown routes
- Serve static files from a `public/` directory
