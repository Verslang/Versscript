# Project 39: Regex Tester (Web)

A web-based regular expression tester with real-time highlighting, group capture display, and a cheatsheet.

## What You'll Learn

- Web application development with server/html/css modules
- Client-side JavaScript for real-time interaction
- Regular expression matching and visualization
- CSS styling for developer tools

## How It Works

### Step 1: Web UI Layout
The page has three main sections: a pattern input, a test string textarea, and a results panel. Flags (global, case-insensitive, multiline) are toggled with checkboxes.

### Step 2: Real-Time Testing
Client-side JavaScript listens for input events and runs the regex on every keystroke. Matches are highlighted with colored spans.

### Step 3: Match Details
Each match is displayed with its index position and any captured groups, making it easy to debug complex patterns.

### Step 4: Cheatsheet
A built-in reference table covers the most common regex syntax elements.

## Running

```bash
verss examples/projects/39/main.vs
# Open http://localhost:3007
```

## Modules Used

- **server** — Web server on port 3007
- **html** — Page structure generation
- **css** — Styled dark-theme interface
- **json** — Data serialization

## Challenge

- Add a regex replacement mode (find & replace)
- Add common regex presets (email, URL, phone)
- Add regex explanation/breakdown feature
