# Project 47: GUI Notepad

A native GUI text editor built with Versscript's window module, featuring menus, toolbar, find, and word count.

## What You'll Learn

- Native GUI application development
- Menu bar and toolbar creation
- File open/save dialogs
- Text editor widget with line numbers
- Event-driven UI updates

## How It Works

### Step 1: Window Creation
`window.create()` makes a native window with title and dimensions. Layout managers organize UI elements vertically and horizontally.

### Step 2: Menu System
A menu bar with File (New, Open, Save, Save As, Exit), Edit (Find, Word Count), and View (Zoom In/Out) menus, each with callback handlers.

### Step 3: Text Editor
A multi-line text area with monospace font, line numbers, and word wrapping. Change events track modification state.

### Step 4: File Operations
Native file dialogs for opening and saving files. The title bar shows the filename and modification indicator (*).

## Features

| Feature | Description |
|---------|-------------|
| New/Open/Save | Full file management with dialogs |
| Find | Search text with selection highlight |
| Word Count | Lines, words, and character count |
| Zoom In/Out | Adjustable font size |
| Status Bar | Current file and cursor position |
| Modified Indicator | Asterisk (*) in title when unsaved |

## Modules Used

- **window** — Native GUI: window, menus, buttons, text area, dialogs
- **file** — Read and write files
- **json** — Configuration storage
- **string** — Text searching, splitting, trimming

## Challenge

- Add syntax highlighting for .vs files
- Add multiple tabs for editing several files
- Add undo/redo functionality
