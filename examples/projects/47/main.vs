<settings: commentMode=javascript>
// Project 47: GUI Notepad
import window
import file
import json
import string as str

var currentFile = ""
var modified = false
var fontSize = 14
var theme = "dark"

var win = window.create("Versscript Notepad", 800, 600)

func updateTitle() {
    var title = "Versscript Notepad"
    if (currentFile != "") {
        title = title + " - " + currentFile
    }
    if (modified) {
        title = title + " *"
    }
    win.setTitle(title)
}

func newFile() {
    currentFile = ""
    modified = false
    win.getElementById("editor").setValue("")
    updateTitle()
}

func openFile() {
    var path = win.showOpenDialog("Open File", "All Files (*.*)|*.*|Versscript (*.vs)|*.vs|Text (*.txt)|*.txt")
    if (path != null && path != "") {
        var content = file.read(path)
        currentFile = path
        modified = false
        win.getElementById("editor").setValue(content)
        updateTitle()
        win.getElementById("status").setText("Opened: " + path)
    }
}

func saveFile() {
    if (currentFile == "") {
        saveAsFile()
        return
    }
    var content = win.getElementById("editor").getValue()
    file.write(currentFile, content)
    modified = false
    updateTitle()
    win.getElementById("status").setText("Saved: " + currentFile)
}

func saveAsFile() {
    var path = win.showSaveDialog("Save As", "Versscript (*.vs)|*.vs|Text (*.txt)|*.txt|All Files (*.*)|*.*")
    if (path != null && path != "") {
        currentFile = path
        saveFile()
    }
}

func findText() {
    var query = win.showInputDialog("Find", "Search for:")
    if (query != null && query != "") {
        var content = win.getElementById("editor").getValue()
        var index = str.indexOf(content, query)
        if (index >= 0) {
            win.getElementById("editor").setSelection(index, index + length(query))
            win.getElementById("status").setText("Found at position " + toString(index))
        } else {
            win.getElementById("status").setText("Not found: " + query)
        }
    }
}

func wordCount() {
    var content = win.getElementById("editor").getValue()
    var lines = str.split(content, "\n")
    var words = str.split(str.trim(content), " ")
    var chars = length(content)
    win.showMessageDialog("Word Count",
        "Lines: " + toString(length(lines)) + "\n" +
        "Words: " + toString(length(words)) + "\n" +
        "Characters: " + toString(chars)
    )
}

// Build UI
var menuBar = win.createMenuBar()
var fileMenu = menuBar.addMenu("File")
fileMenu.addItem("New", newFile)
fileMenu.addItem("Open...", openFile)
fileMenu.addItem("Save", saveFile)
fileMenu.addItem("Save As...", saveAsFile)
fileMenu.addSeparator()
fileMenu.addItem("Exit", func() { win.close() })

var editMenu = menuBar.addMenu("Edit")
editMenu.addItem("Find...", findText)
editMenu.addItem("Word Count", wordCount)

var viewMenu = menuBar.addMenu("View")
viewMenu.addItem("Zoom In", func() {
    fontSize = fontSize + 2
    win.getElementById("editor").setStyle("fontSize", toString(fontSize) + "px")
})
viewMenu.addItem("Zoom Out", func() {
    if (fontSize > 8) {
        fontSize = fontSize - 2
        win.getElementById("editor").setStyle("fontSize", toString(fontSize) + "px")
    }
})

win.setMenuBar(menuBar)

// Editor area
var layout = win.createLayout("vertical")

var toolbar = win.createLayout("horizontal")
toolbar.add(win.createButton("New", newFile))
toolbar.add(win.createButton("Open", openFile))
toolbar.add(win.createButton("Save", saveFile))
toolbar.add(win.createButton("Find", findText))
layout.add(toolbar)

var editor = win.createTextArea({
    id: "editor",
    font: "Consolas",
    fontSize: toString(fontSize) + "px",
    wrap: true,
    lineNumbers: true
})
editor.onChange(func() {
    modified = true
    updateTitle()
    var content = editor.getValue()
    var lines = str.split(content, "\n")
    win.getElementById("linecount").setText("Ln " + toString(length(lines)) + ", Col 1")
})
layout.add(editor, { flex: 1 })

var statusBar = win.createLayout("horizontal")
var statusLabel = win.createLabel({ id: "status", text: "Ready" })
var lineLabel = win.createLabel({ id: "linecount", text: "Ln 1, Col 1" })
statusBar.add(statusLabel, { flex: 1 })
statusBar.add(lineLabel)
layout.add(statusBar)

win.setLayout(layout)
updateTitle()
win.show()
