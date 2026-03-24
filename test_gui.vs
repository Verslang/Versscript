print("Start")
let win = gui.window("Versscript GUI Test", 500, 400, { dark: true, resizable: false })
win.setBackground(30, 30, 30)
win.center()
print("1: window")

let lbl1 = win.addLabel("Versscript Native GUI", 20, 15, 460, 30)
let lbl2 = win.addLabel("Win32 Dark Mode Window", 20, 45, 460, 20)
print("2: labels")

let nameInput = win.addInput(20, 80, 340, 28, "Enter your name...")
print("3: input")

let greetBtn = win.addButton("Greet", 370, 80, 110, 28, func() {
    let name = nameInput.getText()
    if (name == "") {
        gui.alert("Error", "Please enter a name!")
    } else {
        gui.alert("Hello!", "Hello, " + name + "!")
    }
})
print("4: greetBtn")

let items = ["Desktop ISO", "Lite CLI ISO", "VM Image", "USB Flasher"]
let dropdown = win.addDropdown(items, 20, 125, 200, 28)
print("5: dropdown")

let selBtn = win.addButton("Show Selection", 230, 125, 130, 28, func() {
    let idx = dropdown.getValue()
    gui.alert("Selected", "You chose index " + toString(idx))
})
print("6: selBtn")

let darkCb = win.addCheckbox("Enable dark mode", 20, 170, 200, 25, true)
print("7: checkbox")

let progressBar = win.addProgress(20, 210, 460, 22)
progressBar.setValue(0)
print("8: progress")

let pv = 0
let fillBtn = win.addButton("Fill Progress", 20, 245, 130, 30, func() {
    pv = pv + 10
    if (pv > 100) {
        pv = 0
    }
    progressBar.setValue(pv)
})
print("9: fillBtn")

let resetBtn = win.addButton("Reset", 160, 245, 100, 30, func() {
    pv = 0
    progressBar.setValue(0)
    nameInput.setText("")
})
print("10: resetBtn")

let logList = win.addList(20, 290, 460, 80)
logList.addItem("GUI initialized")
logList.addItem("Window created 500x400")
logList.addItem("Dark mode enabled")
logList.addItem("Ready")
print("11: list")

let logBtn = win.addButton("Add Log Entry", 370, 245, 110, 30, func() {
    logList.addItem("Event at pv=" + toString(pv))
})
print("12: logBtn")

win.onClose(func() {
    print("Closed")
})

win.show()
print("Shown")
gui.run()
print("Done")
