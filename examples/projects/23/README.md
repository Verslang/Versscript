# Project 23 — Weather Dashboard

**Difficulty:** Intermediate  
**Skills:** Web server, CSS grid, API endpoints, data display

## What You'll Build
A beautiful weather dashboard with city cards showing temperature, humidity, wind, and conditions.

## Features
- Glassmorphism card design
- Responsive CSS grid layout
- Weather icons for each condition
- REST API for individual city data
- 6 pre-loaded cities

## How It Works

### Step 1: Weather Data
```vs
var cities = {
    "New York": { temp: 22, humidity: 65, wind: 15, condition: "Partly Cloudy", icon: "⛅" },
    ...
}
```

### Step 2: Card Builder
```vs
func buildCard(city, data) {
    return html.div({class: "card"}, icon + city + temp + details)
}
```

### Step 3: CSS Grid
```vs
css.rule(".grid", { display: "grid", gridTemplateColumns: "repeat(auto-fit, minmax(280px, 1fr))" })
```

## Running
```bash
verss run main.vs
```
Open http://localhost:3004

## Challenge
- Integrate with a real weather API
- Add search functionality
- Add 5-day forecast display
