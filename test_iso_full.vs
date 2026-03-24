// Full VersOS ISO build test — all files, both variants
print("=== Full VersOS ISO Build ===")

if (!file.exists("VersOS/dist")) {
    file.mkdir("VersOS/dist")
}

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

// Collect all VersOS files
print("Collecting files...")
var files = collectFiles("VersOS", "VERSOS/")
print("Found " + toString(len(files)) + " VersOS files")

// Add boot configs
files.push({ path: "BOOT/GRUB/GRUB.CFG;1", content: "set timeout=5\nset default=0\n\nmenuentry \"VersOS Desktop\" {\n  linux /vmlinuz init=/init versos.variant=desktop\n  initrd /initrd.img\n}\n\nmenuentry \"VersOS Lite\" {\n  linux /vmlinuz init=/init versos.variant=lite\n  initrd /initrd.img\n}\n" })
files.push({ path: "INIT.SH;1", content: "#!/bin/sh\nmount -t proc proc /proc\nmount -t sysfs sys /sys\nmount -t devtmpfs dev /dev\nexport TERM=linux\nexec /usr/bin/verss /versos/main.vs\n" })
files.push({ path: "README.TXT;1", content: "VersOS Desktop Edition\nBoot: qemu-system-x86_64 -cdrom VersOS-desktop.iso -m 512\n" })

print("Total files with boot config: " + toString(len(files)))

// Build Desktop ISO
print("\nBuilding Desktop ISO...")
var desktop = iso.create("VersOS/dist/VersOS-desktop.iso", {
    label: "VERSOS_DESKTOP",
    files: files
})

if (desktop.success) {
    print("Desktop ISO: " + toString(desktop.size) + " bytes (" + toString(desktop.size / 1024) + " KB), " + toString(desktop.sectors) + " sectors")
} else {
    print("Desktop ISO failed: " + desktop.error)
}

// Build Lite ISO (same files, different label)
print("Building Lite ISO...")
var lite = iso.create("VersOS/dist/VersOS-lite.iso", {
    label: "VERSOS_LITE",
    files: files
})

if (lite.success) {
    print("Lite ISO: " + toString(lite.size) + " bytes (" + toString(lite.size / 1024) + " KB), " + toString(lite.sectors) + " sectors")
} else {
    print("Lite ISO failed: " + lite.error)
}

print("\n=== Build Complete ===")
print("Output: VersOS/dist/")
