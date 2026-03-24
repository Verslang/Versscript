// ============================================================================
// VersOS ISO Creator — Native GUI Application
// Creates bootable ISO images for VersOS (Desktop, Lite, Flasher, VM)
// Uses gui.* and iso.* native C++ modules
// Run: verss run iso-creator.vs --dev
// ============================================================================

<settings: commentMode=javascript>

print("VersOS ISO Creator starting...")

// --- Config ---
var VERSOS_DIR = "VersOS"
var OUTPUT_DIR = "VersOS/dist"

// --- Collect VersOS files recursively ---
func collectFiles(baseDir, prefix) {
    var result = []
    var entries = file.list(baseDir)
    for (var i = 0; i < len(entries); i++) {
        var entry = entries[i]
        if (entry == "." || entry == ".." || entry == ".git" || entry == ".github" || entry == "dist" || entry == "node_modules") {
            continue
        }
        var fullPath = baseDir + "/" + entry
        var isoPath = prefix + entry
        if (file.isDir(fullPath)) {
            var sub = collectFiles(fullPath, isoPath + "/")
            for (var j = 0; j < len(sub); j++) {
                result.push(sub[j])
            }
        } else {
            result.push({ path: isoPath, source: fullPath })
        }
    }
    return result
}

// --- Build ISO ---
func buildISO(variant, format, outputPath, progress, statusLabel) {
    statusLabel.setText("Collecting VersOS files...")
    progress.setValue(10)

    var files = collectFiles(VERSOS_DIR, "VERSOS/")
    statusLabel.setText("Found " + toString(len(files)) + " files")
    progress.setValue(30)

    // Add variant-specific boot config
    if (variant == "Desktop") {
        files.push({ path: "VERSOS/VARIANT.TXT", content: "DESKTOP" })
        files.push({ path: "BOOT/GRUB/GRUB.CFG", content: grubConfig("desktop") })
    } else {
        files.push({ path: "VERSOS/VARIANT.TXT", content: "LITE" })
        files.push({ path: "BOOT/GRUB/GRUB.CFG", content: grubConfig("lite") })
    }

    // Add init script
    files.push({ path: "INIT.SH", content: initScript(variant) })

    // Add README
    files.push({ path: "README.TXT", content: readmeContent(variant, format) })

    statusLabel.setText("Building ISO 9660 image...")
    progress.setValue(60)

    var label = "VERSOS_"
    if (variant == "Desktop") {
        label = label + "DESKTOP"
    } else {
        label = label + "LITE"
    }

    var result = iso.create(outputPath, {
        label: label,
        files: files
    })

    progress.setValue(90)

    if (result.success) {
        var sizeMB = result.size / 1048576
        statusLabel.setText("ISO created: " + toString(result.files) + " files, " + toString(result.sectors) + " sectors")
        progress.setValue(100)
        gui.alert("Success", "ISO created successfully!\n\nPath: " + outputPath + "\nSize: " + toString(result.size) + " bytes\nFiles: " + toString(result.files))
    } else {
        statusLabel.setText("Error: " + result.error)
        gui.alert("Error", "Failed to create ISO:\n" + result.error)
    }
}

func grubConfig(variant) {
    var cfg = "set timeout=5\nset default=0\n\n"
    cfg = cfg + "menuentry \"VersOS"
    if (variant == "desktop") {
        cfg = cfg + " Desktop"
    } else {
        cfg = cfg + " Lite (CLI)"
    }
    cfg = cfg + "\" {\n"
    cfg = cfg + "    linux /vmlinuz root=/dev/ram0 init=/init.sh versos.variant=" + variant + "\n"
    cfg = cfg + "    initrd /initrd.img\n"
    cfg = cfg + "}\n\n"
    cfg = cfg + "menuentry \"VersOS Recovery\" {\n"
    cfg = cfg + "    linux /vmlinuz root=/dev/ram0 init=/bin/sh\n"
    cfg = cfg + "    initrd /initrd.img\n"
    cfg = cfg + "}\n"
    return cfg
}

func initScript(variant) {
    var script = "#!/bin/sh\n"
    script = script + "mount -t proc proc /proc\n"
    script = script + "mount -t sysfs sys /sys\n"
    script = script + "mount -t devtmpfs dev /dev\n"
    script = script + "export TERM=linux\n"
    script = script + "export HOME=/root\n"
    script = script + "echo \"Booting VersOS...\"\n"
    if (variant == "Desktop") {
        script = script + "exec /usr/bin/verss /versos/main.vs\n"
    } else {
        script = script + "exec /usr/bin/verss /versos/main.vs --cli\n"
    }
    return script
}

func readmeContent(variant, format) {
    var txt = "VersOS - " + variant + " Edition (" + format + ")\n"
    txt = txt + "=========================================\n\n"
    txt = txt + "VersOS is an operating system built entirely in Versscript.\n\n"
    txt = txt + "To boot: Use QEMU, VirtualBox, or flash to USB.\n"
    txt = txt + "  qemu-system-x86_64 -cdrom VersOS.iso -m 512\n\n"
    txt = txt + "For GRUB dual boot, add this to /etc/grub.d/40_custom:\n"
    txt = txt + "  menuentry \"VersOS\" {\n"
    txt = txt + "    set root=(hdX,Y)\n"
    txt = txt + "    linux /vmlinuz init=/init.sh\n"
    txt = txt + "    initrd /initrd.img\n"
    txt = txt + "  }\n"
    return txt
}

// --- GUI ---
var win = gui.window("VersOS ISO Creator", 550, 440, { dark: true, resizable: false })
win.setBackground(25, 25, 30)
win.center()

// Title
win.addLabel("VersOS ISO Creator", 20, 15, 510, 28)
win.addLabel("Build bootable VersOS images", 20, 42, 510, 18)

// Separator
win.addLabel("________________________________________", 20, 58, 510, 15)

// Variant selection
win.addLabel("Variant:", 20, 85, 80, 22)
var variants = ["Desktop (Full GUI)", "Lite (CLI Only)"]
var variantDD = win.addDropdown(variants, 100, 83, 200, 26)

// Format selection
win.addLabel("Format:", 320, 85, 70, 22)
var formats = ["ISO Image", "VM Ready", "USB Flasher"]
var formatDD = win.addDropdown(formats, 390, 83, 140, 26)

// Output path
win.addLabel("Output:", 20, 125, 70, 22)
var outputInput = win.addInput(90, 123, 340, 26, "VersOS/dist/VersOS.iso")
outputInput.setText("VersOS/dist/VersOS.iso")

var browseBtn = win.addButton("Browse...", 440, 123, 90, 26, func() {
    var path = gui.fileDialog("save", "ISO Files|*.iso|All Files|*.*", "Save VersOS ISO")
    if (path != "") {
        outputInput.setText(path)
    }
})

// Options
var grubCb = win.addCheckbox("Include GRUB config", 20, 165, 200, 22, true)
var readmeCb = win.addCheckbox("Include README", 230, 165, 200, 22, true)

// Log area
win.addLabel("Build Log:", 20, 200, 100, 20)
var logList = win.addList(20, 222, 510, 100)
logList.addItem("Ready. Select options and click Build.")

// Progress
var progressBar = win.addProgress(20, 335, 510, 22)

// Status
var statusLabel = win.addLabel("Ready", 20, 365, 400, 20)

// Build button
var buildBtn = win.addButton("Build ISO", 20, 393, 150, 35, func() {
    var variantIdx = variantDD.getValue()
    var formatIdx = formatDD.getValue()
    var outputPath = outputInput.getText()

    if (outputPath == "") {
        gui.alert("Error", "Please specify an output path")
        return null
    }

    var variant = "Desktop"
    if (variantIdx == 1) {
        variant = "Lite"
    }

    var formatName = formats[formatIdx]

    logList.addItem("Building: " + variant + " / " + formatName)
    logList.addItem("Output: " + outputPath)

    // Ensure output directory exists
    var lastSlash = outputPath.lastIndexOf("/")
    if (lastSlash < 0) {
        lastSlash = outputPath.lastIndexOf("\\")
    }
    if (lastSlash > 0) {
        var dir = outputPath.substring(0, lastSlash)
        if (!file.exists(dir)) {
            file.mkdir(dir)
            logList.addItem("Created dir: " + dir)
        }
    }

    buildISO(variant, formatName, outputPath, progressBar, statusLabel)
    logList.addItem("Build complete!")
})

// Open output folder
var openBtn = win.addButton("Open Output", 180, 393, 130, 35, func() {
    var outputPath = outputInput.getText()
    var lastSlash = outputPath.lastIndexOf("/")
    if (lastSlash < 0) {
        lastSlash = outputPath.lastIndexOf("\\")
    }
    if (lastSlash > 0) {
        var dir = outputPath.substring(0, lastSlash)
        window.openAsync("explorer", [dir])
    }
})

// Close button
var closeBtn = win.addButton("Close", 440, 393, 90, 35, func() {
    win.close()
})

win.onClose(func() {
    print("ISO Creator closed")
})

win.show()
gui.run()
print("Done")
