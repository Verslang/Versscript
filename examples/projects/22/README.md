# Project 22 — Contact Book

**Difficulty:** Intermediate  
**Skills:** CRUD, JSON persistence, search, VCF export

## What You'll Build
A persistent contact manager with add, edit, search, delete, and VCF export.

## Commands
| Command | Description |
|---------|------------|
| `add` | Add a new contact |
| `list` | Display all contacts in table format |
| `search` | Search by name, email, or phone |
| `edit` | Edit phone/email for a contact |
| `delete` | Remove a contact |
| `export` | Export all contacts to VCF format |

## How It Works
- Contacts are stored as JSON array in `contacts.json`
- Search is case-insensitive across name, email, and phone
- VCF export creates valid vCard 3.0 format for import into phone/email apps

## Running
```bash
verss run main.vs
```

## Challenge
- Add groups/tags for contacts
- Add birthday tracking with reminders
- Import contacts from VCF files
