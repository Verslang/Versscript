// Test all 3 rendering backends + advanced features

print("=== Testing Native Window (Advanced) ===")

var win = gui.window("Advanced Native Window", 700, 550, { dark: true, resizable: true })

// Menu bar
win.addMenu([
    { label: "File", items: [
        { label: "New", onClick: func() { print("Menu: New") } },
        { label: "Open", onClick: func() { print("Menu: Open") } },
        { separator: true },
        { label: "Exit", onClick: func() { win.close() } }
    ]},
    { label: "Edit", items: [
        { label: "Cut", onClick: func() { print("Menu: Cut") } },
        { label: "Copy", onClick: func() { print("Menu: Copy") } },
        { label: "Paste", onClick: func() { print("Menu: Paste") } }
    ]},
    { label: "Help", items: [
        { label: "About", onClick: func() { gui.alert("About", "Versscript GUI v2.0\nNative + WebView2 + LiteHTML") } }
    ]}
])

// Status bar
var status = win.addStatusBar("Ready")

// Group box
win.addGroupBox("Controls", 10, 10, 330, 200)

// Buttons and labels inside group
win.addLabel("Name:", 20, 35, 60, 25)
var nameInput = win.addInput(85, 35, 240, 25, "Enter your name")

win.addLabel("Volume:", 20, 70, 60, 25)
var slider = win.addSlider(85, 70, 240, 30, 0, 100, 50)

// Radio buttons
win.addGroupBox("Theme", 350, 10, 330, 90)
var radioLight = win.addRadio("Light", 360, 35, 100, 25, true, false)
var radioDark = win.addRadio("Dark", 460, 35, 100, 25, false, true)
var radioCustom = win.addRadio("Custom", 560, 35, 100, 25, false, false)

radioLight.onClick(func() {
    win.setDarkMode(false)
    status.setText("Switched to Light mode")
})
radioDark.onClick(func() {
    win.setDarkMode(true)
    status.setText("Switched to Dark mode")
})

// Tab control
var tab = win.addTab(350, 110, 330, 100, ["General", "Advanced", "About"], func(idx) {
    print("Tab changed to: " + toString(idx))
    status.setText("Tab: " + toString(idx))
})

// Tree view
win.addLabel("Project Structure:", 10, 220, 150, 25)
var tree = win.addTreeView(10, 245, 330, 180)
var root1 = tree.addItem("VersOS")
tree.addItem("main.vs", root1)
tree.addItem("config.vs", root1)
var boot = tree.addItem("boot", root1)
tree.addItem("grub.cfg", boot)
tree.addItem("init.sh", boot)
var root2 = tree.addItem("Versscript")
tree.addItem("runtime.cpp", root2)
tree.addItem("module_loader.cpp", root2)

// Rich Edit
win.addLabel("Log Output:", 350, 220, 150, 25)
var richEdit = win.addRichEdit(350, 245, 330, 180)
richEdit.appendText("Versscript GUI v2.0 initialized\r\n")
richEdit.appendText("Backend: Native Win32\r\n")
richEdit.appendText("Features: Menu, StatusBar, Tabs, TreeView, Slider, Radio, RichEdit\r\n")
richEdit.setReadOnly(true)

// Advanced buttons
var btnOpacity = win.addButton("50% Opacity", 10, 440, 120, 30, func() {
    win.setOpacity(0.5)
    status.setText("Opacity set to 50%")
})
var btnOpacFull = win.addButton("Full Opacity", 135, 440, 120, 30, func() {
    win.setOpacity(1.0)
    status.setText("Opacity restored")
})
var btnTopmost = win.addButton("Toggle Topmost", 260, 440, 120, 30, func() {
    win.setTopmost(true)
    status.setText("Window is now topmost")
})
var btnInfo = win.addButton("Window Info", 385, 440, 120, 30, func() {
    var pos = win.getPosition()
    var size = win.getSize()
    var dpi = win.getDpi()
    var screen = win.getScreenSize()
    var vol = slider.getValue()
    gui.alert("Info", "Position: " + toString(pos.x) + "," + toString(pos.y) + "\nSize: " + toString(size.width) + "x" + toString(size.height) + "\nDPI: " + toString(dpi) + "\nScreen: " + toString(screen.width) + "x" + toString(screen.height) + "\nVolume: " + toString(vol))
})
var btnFlash = win.addButton("Flash", 510, 440, 80, 30, func() {
    win.flash()
})

// Tooltips
win.addTooltip(btnOpacity, "Set window to 50% transparent")
win.addTooltip(btnInfo, "Show window info: position, size, DPI, screen")
win.addTooltip(slider, "Adjust volume (0-100)")

// Timer - update status every 2 seconds
var counter = 0
var timerId = win.addTimer(2000, func() {
    counter = counter + 1
    status.setText("Running... tick #" + toString(counter))
})

// Keyboard events
win.onKey(func(evt) {
    if (evt.type == "keydown") {
        richEdit.appendText("Key: " + evt.key + " (ctrl=" + toString(evt.ctrl) + ")\r\n")
        if (evt.key == "Escape") {
            win.close()
        }
    }
})

// Mouse events
win.onMouse(func(evt) {
    if (evt.type == "mousedown") {
        status.setText("Click at " + toString(evt.x) + "," + toString(evt.y))
    }
})

// Resize event
win.onResize(func(w, h) {
    status.setText("Resized: " + toString(w) + "x" + toString(h))
})

win.center()
win.show()

print("Window shown. Press Escape to close.")
gui.run()
print("=== Native window closed ===")
