// Test litehtml rendering backend

print("=== Testing LiteHTML Renderer ===")

var html = gui.litehtml("LiteHTML Demo", 600, 500, { dark: true })

html.setBackground(30, 30, 30)
html.setForeground(220, 220, 220)
html.setFontFamily("Segoe UI")
html.setFontSize(14)

html.loadHtml("<html><body>" +
    "<h1 style='color: #4FC3F7; margin: 10px;'>Versscript LiteHTML</h1>" +
    "<p style='margin: 10px; color: #CCC;'>This is a <b>built-in HTML/CSS renderer</b> using GDI.</p>" +
    "<hr style='margin: 10px;'/>" +
    "<div style='background-color: #2D2D2D; padding: 12px; margin: 10px; border: 1px solid #555;'>" +
    "  <h2 style='color: #81C784;'>Features</h2>" +
    "  <ul>" +
    "    <li>Block and inline layout</li>" +
    "    <li>CSS colors (hex, named, rgb)</li>" +
    "    <li>Font sizes and bold/italic</li>" +
    "    <li>Padding, margin, borders</li>" +
    "    <li>Background colors</li>" +
    "    <li>Mousewheel scrolling</li>" +
    "  </ul>" +
    "</div>" +
    "<div style='margin: 10px;'>" +
    "  <h3 style='color: #FFB74D;'>Styled Text</h3>" +
    "  <p>Normal text, <b>bold text</b>, <i>italic text</i>, <b><i>bold italic</i></b>.</p>" +
    "  <p style='font-size: 18px; color: #E57373;'>Larger red text</p>" +
    "  <p style='font-size: 10px; color: #90A4AE;'>Smaller muted text</p>" +
    "</div>" +
    "<div style='background-color: #1B5E20; padding: 8px; margin: 10px; color: white;'>" +
    "  <p>Green background box</p>" +
    "</div>" +
    "<div style='background-color: #0D47A1; padding: 8px; margin: 10px; color: white;'>" +
    "  <p>Blue background box</p>" +
    "</div>" +
    "<div style='background-color: #BF360C; padding: 8px; margin: 10px; color: white;'>" +
    "  <p>Red background box</p>" +
    "</div>" +
    "<p style='margin: 10px; color: #888;'>Scroll down for more content...</p>" +
    "<div style='margin: 10px; padding: 10px; border: 2px solid #FDD835;'>" +
    "  <h2 style='color: #FDD835;'>Scrollable Content</h2>" +
    "  <p>Line 1: The quick brown fox jumps over the lazy dog.</p>" +
    "  <p>Line 2: Pack my box with five dozen liquor jugs.</p>" +
    "  <p>Line 3: How vexingly quick daft zebras jump.</p>" +
    "  <p>Line 4: The five boxing wizards jump quickly.</p>" +
    "  <p>Line 5: Sphinx of black quartz, judge my vow.</p>" +
    "  <p>Line 6: Two driven jocks help fax my big quiz.</p>" +
    "  <p>Line 7: Waltz, bad nymph, for quick jigs vex.</p>" +
    "  <p>Line 8: Mr Jock, TV quiz PhD, bags few lynx.</p>" +
    "</div>" +
    "<p style='margin: 10px; color: #666; font-size: 11px;'>End of document. Built with Versscript gui.litehtml()</p>" +
    "</body></html>")

html.center()
html.show()

print("LiteHTML window shown. Use mousewheel to scroll. Close window to exit.")

gui.run()

print("Done.")
