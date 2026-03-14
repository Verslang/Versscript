# Project 11 — Markdown Parser

**Difficulty:** Intermediate  
**Skills:** String parsing, recursion, HTML generation, file I/O

## What You'll Build
A Markdown-to-HTML converter supporting headers, bold, italic, code, lists, blockquotes, and horizontal rules.

## Supported Syntax
| Markdown | HTML |
|----------|------|
| `# Heading` | `<h1>` |
| `**bold**` | `<strong>` |
| `*italic*` | `<em>` |
| `` `code` `` | `<code>` |
| `- item` | `<li>` in `<ul>` |
| `> quote` | `<blockquote>` |
| `---` | `<hr>` |

## How It Works

### Step 1: Line-Level Parsing
`parseLine()` converts each line based on its prefix (headers, lists, blockquotes).

### Step 2: Inline Parsing
`parseInline()` handles bold, italic, and code by finding matching delimiters.

### Step 3: List Grouping
Consecutive `<li>` elements are automatically wrapped in `<ul>` tags.

## Running
```bash
verss run main.vs
```

## Challenge
- Add ordered list support (`1.`, `2.`)
- Add link parsing `[text](url)`
- Add image support `![alt](src)`
