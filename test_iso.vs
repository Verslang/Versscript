// Quick ISO module test — create a minimal VersOS ISO
print("=== ISO Creator Test ===")

// Ensure output dir
if (!file.exists("VersOS/dist")) {
    file.mkdir("VersOS/dist")
}

// Collect a few VersOS files for testing
var files = []
files.push({ path: "VERSOS/MAIN.VS;1", source: "VersOS/main.vs" })
files.push({ path: "VERSOS/BOOT/BOOTLOADER.VS;1", source: "VersOS/boot/bootloader.vs" })
files.push({ path: "VERSOS/KERNEL/KERNEL.VS;1", source: "VersOS/kernel/kernel.vs" })
files.push({ path: "BOOT/GRUB/GRUB.CFG;1", content: "set timeout=5\nset default=0\nmenuentry \"VersOS\" {\n  linux /vmlinuz init=/init\n  initrd /initrd.img\n}\n" })
files.push({ path: "README.TXT;1", content: "VersOS - Test ISO\nBoot with QEMU: qemu-system-x86_64 -cdrom VersOS.iso -m 512\n" })
files.push({ path: "INIT.SH;1", content: "#!/bin/sh\nmount -t proc proc /proc\nexec /usr/bin/verss /versos/main.vs\n" })

print("Files to pack: " + toString(len(files)))

var result = iso.create("VersOS/dist/VersOS-test.iso", {
    label: "VERSOS_TEST",
    files: files
})

if (result.success) {
    print("ISO created successfully!")
    print("  Size: " + toString(result.size) + " bytes (" + toString(result.size / 1024) + " KB)")
    print("  Sectors: " + toString(result.sectors))
    print("  Files: " + toString(result.files))

    // Verify ISO exists
    if (file.exists("VersOS/dist/VersOS-test.iso")) {
        var isoSize = file.size("VersOS/dist/VersOS-test.iso")
        print("  Verified on disk: " + toString(isoSize) + " bytes")
    }
} else {
    print("ISO creation failed: " + result.error)
}

print("=== Test Complete ===")
