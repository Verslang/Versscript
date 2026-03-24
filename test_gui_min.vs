// GUI test - progressive
print("Start")
let win = gui.window("Test", 500, 400, { dark: true, resizable: false })
win.setBackground(30, 30, 30)
win.center()
print("1: window")

let lbl1 = win.addLabel("Title", 20, 15, 460, 30)
let lbl2 = win.addLabel("Subtitle", 20, 45, 460, 20)
print("2: labels")

let inp = win.addInput(20, 80, 340, 28, "Enter name...")
print("3: input")

let btn1 = win.addButton("Greet", 370, 80, 110, 28, func() {
    let name = inp.getText()
    if (name == "") {
        gui.alert("Error", "No input!")
    } else {
        gui.alert("Hi", "Hello " + name + "!")
    }
})
print("4: btn1")

let items = ["Desktop", "Lite", "VM", "USB"]
let dd = win.addDropdown(items, 20, 125, 200, 28)
print("5: dropdown")

let btn2 = win.addButton("Show", 230, 125, 130, 28, func() {
    let idx = dd.getValue()
    gui.alert("Sel", "Chose: " + items[idx])
})
print("6: btn2")

let cb = win.addCheckbox("Dark mode", 20, 170, 200, 25, true)
print("7: checkbox")

let pb = win.addProgress(20, 210, 460, 22)
pb.setValue(0)
print("8: progress")

let pv = 0
let btn3 = win.addButton("Fill", 20, 245, 130, 30, func() {
    pv = pv + 10
    if (pv > 100) {
        pv = 0
    }
    pb.setValue(pv)
})
print("9: btn3 (fill)")

let btn4 = win.addButton("Reset", 160, 245, 100, 30, func() {
    pv = 0
    pb.setValue(0)
    inp.setText("")
})
print("10: btn4 (reset)")

let lst = win.addList(20, 290, 460, 80)
lst.addItem("Log 1")
lst.addItem("Log 2")
print("11: list")

let btn5 = win.addButton("Log", 370, 245, 110, 30, func() {
    lst.addItem("Event pv=" + toString(pv))
})
print("12: btn5 (log)")

win.onClose(func() {
    print("Closed")
})

win.show()
print("Shown")
gui.run()
print("Done")
