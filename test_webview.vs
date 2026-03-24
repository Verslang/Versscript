// Test WebView2 rendering backend
// Requires Microsoft Edge WebView2 Runtime installed

print("=== Testing WebView2 Renderer ===")

var wv = gui.webview("WebView2 Demo", 800, 600, { dark: true })

wv.center()
wv.show()

// Load inline HTML content
wv.loadHtml("<!DOCTYPE html><html><head><style>" +
    "body { font-family: 'Segoe UI', sans-serif; background: #1e1e1e; color: #ddd; margin: 0; padding: 20px; }" +
    "h1 { color: #4FC3F7; border-bottom: 2px solid #333; padding-bottom: 10px; }" +
    "h2 { color: #81C784; }" +
    ".card { background: #2d2d2d; border-radius: 8px; padding: 16px; margin: 12px 0; border: 1px solid #444; }" +
    ".card:hover { border-color: #4FC3F7; }" +
    "code { background: #333; padding: 2px 6px; border-radius: 3px; font-family: 'Cascadia Code', monospace; color: #CE9178; }" +
    "button { background: #0078D4; color: white; border: none; padding: 8px 16px; border-radius: 4px; cursor: pointer; margin: 4px; }" +
    "button:hover { background: #1a8ae8; }" +
    ".flex { display: flex; gap: 12px; flex-wrap: wrap; }" +
    ".tag { background: #333; padding: 4px 10px; border-radius: 12px; font-size: 12px; color: #aaa; }" +
    "</style></head><body>" +
    "<h1>Versscript WebView2</h1>" +
    "<p>This window is rendered using <b>Microsoft Edge WebView2</b> — a full Chromium-based browser engine.</p>" +
    "<div class='card'>" +
    "  <h2>Features</h2>" +
    "  <ul>" +
    "    <li>Full HTML5, CSS3, and JavaScript support</li>" +
    "    <li>Flexbox, Grid, and modern layout</li>" +
    "    <li>CSS animations and transitions</li>" +
    "    <li>Canvas, WebGL, SVG rendering</li>" +
    "    <li>Local and remote URL navigation</li>" +
    "  </ul>" +
    "</div>" +
    "<div class='card'>" +
    "  <h2>Usage in Versscript</h2>" +
    "  <p>Create a webview: <code>gui.webview(title, w, h)</code></p>" +
    "  <p>Load HTML: <code>wv.loadHtml(htmlString)</code></p>" +
    "  <p>Navigate: <code>wv.navigate(url)</code></p>" +
    "</div>" +
    "<div class='card'>" +
    "  <h2>Interactive Demo</h2>" +
    "  <button onclick=\"document.getElementById('out').textContent = 'Button clicked at ' + new Date().toLocaleTimeString()\">Click Me</button>" +
    "  <button onclick=\"document.body.style.background = '#0d1117'\">Dark Theme</button>" +
    "  <button onclick=\"document.body.style.background = '#1e1e1e'\">Default Theme</button>" +
    "  <p id='out' style='color: #FFB74D; margin-top: 8px;'></p>" +
    "</div>" +
    "<div class='card'>" +
    "  <h2>Tags</h2>" +
    "  <div class='flex'>" +
    "    <span class='tag'>Versscript</span>" +
    "    <span class='tag'>WebView2</span>" +
    "    <span class='tag'>Chromium</span>" +
    "    <span class='tag'>Win32</span>" +
    "    <span class='tag'>COM</span>" +
    "  </div>" +
    "</div>" +
    "</body></html>")

wv.onClose(func() {
    print("WebView closed.")
})

print("WebView2 window shown. Close window to exit.")
print("Note: If WebView2Loader.dll is not found, the window will be empty.")

gui.run()

print("Done.")
