# Project 24 — Blog Engine

**Difficulty:** Intermediate  
**Skills:** Full-stack web, CRUD, routing, templates, persistence

## What You'll Build
A full blog engine with post creation, individual post pages, and a JSON API.

## Routes
| Route | Method | Description |
|-------|--------|------------|
| `/` | GET | Homepage with all posts |
| `/post/:id` | GET | Individual post page |
| `/new` | GET | New post form |
| `/api/create` | POST | Create a post |
| `/api/posts` | GET | JSON API for all posts |

## Features
- Clean serif typography
- Newest-first post ordering
- Post excerpts on homepage
- Persistent storage in `posts.json`
- RESTful API

## Running
```bash
verss run main.vs
```
Open http://localhost:3005

## Challenge
- Add Markdown support for post content
- Add categories and tags
- Add edit/delete functionality
