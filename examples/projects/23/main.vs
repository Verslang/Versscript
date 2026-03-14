<settings: commentMode=javascript>
// Project 23: Weather Dashboard (Web)
import server
import html
import css
import json
import time

// Simulated weather data (replace with real API calls)
var cities = {
    "New York": { temp: 22, humidity: 65, wind: 15, condition: "Partly Cloudy", icon: "⛅" },
    "London": { temp: 16, humidity: 78, wind: 20, condition: "Rainy", icon: "🌧️" },
    "Tokyo": { temp: 28, humidity: 55, wind: 8, condition: "Sunny", icon: "☀️" },
    "Paris": { temp: 19, humidity: 70, wind: 12, condition: "Overcast", icon: "☁️" },
    "Sydney": { temp: 25, humidity: 60, wind: 18, condition: "Clear", icon: "🌤️" },
    "Berlin": { temp: 14, humidity: 82, wind: 22, condition: "Drizzle", icon: "🌦️" }
}

var styles = css.build([
    css.rule("*", { margin: "0", padding: "0", boxSizing: "border-box" }),
    css.rule("body", { fontFamily: "sans-serif", background: "linear-gradient(135deg, #1a1a2e, #16213e)", color: "#eee", minHeight: "100vh", padding: "2rem" }),
    css.rule("h1", { textAlign: "center", fontSize: "2rem", marginBottom: "2rem", color: "#6c5ce7" }),
    css.rule(".grid", { display: "grid", gridTemplateColumns: "repeat(auto-fit, minmax(280px, 1fr))", gap: "1.5rem", maxWidth: "1200px", margin: "0 auto" }),
    css.rule(".card", { background: "rgba(255,255,255,0.08)", borderRadius: "16px", padding: "1.5rem", backdropFilter: "blur(10px)", border: "1px solid rgba(255,255,255,0.1)" }),
    css.rule(".card .icon", { fontSize: "3rem", marginBottom: "0.5rem" }),
    css.rule(".card .city", { fontSize: "1.3rem", fontWeight: "bold", marginBottom: "0.5rem" }),
    css.rule(".card .temp", { fontSize: "2.5rem", fontWeight: "bold", color: "#6c5ce7" }),
    css.rule(".card .details", { marginTop: "1rem", fontSize: "0.9rem", color: "#aaa" }),
    css.rule(".card .detail", { display: "flex", justifyContent: "space-between", padding: "0.3rem 0" }),
    css.rule(".search", { textAlign: "center", marginBottom: "2rem" }),
    css.rule(".search input", { padding: "0.75rem 1.5rem", borderRadius: "25px", border: "2px solid #6c5ce7", background: "transparent", color: "#eee", fontSize: "1rem", width: "300px" })
])

func buildCard(city, data) {
    return html.div({class: "card"},
        html.div({class: "icon"}, data.icon) +
        html.div({class: "city"}, city) +
        html.div({class: "temp"}, toString(data.temp) + "°C") +
        html.div({class: "condition"}, data.condition) +
        html.div({class: "details"},
            html.div({class: "detail"}, html.element("span", {}, "💧 Humidity") + html.element("span", {}, toString(data.humidity) + "%")) +
            html.div({class: "detail"}, html.element("span", {}, "💨 Wind") + html.element("span", {}, toString(data.wind) + " km/h"))
        )
    )
}

server.get("/", func(req) {
    var cards = ""
    var cityNames = object.keys(cities)
    foreach (city in cityNames) {
        cards = cards + buildCard(city, cities[city])
    }

    var body = html.element("h1", {}, "🌍 Weather Dashboard") +
        html.div({class: "grid"}, cards)

    return server.html(html.document("Weather Dashboard", html.style(styles), body))
})

server.get("/api/weather/:city", func(req) {
    var city = req.params.city
    if (cities[city] != null) {
        return server.json(cities[city])
    }
    return server.json({ error: "City not found" })
})

println("Weather Dashboard running on http://localhost:3004")
server.listen(3004)
