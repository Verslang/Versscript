#include "permissions.h"
#include <sstream>

namespace versscript {

void PermissionSystem::grant(const std::string& perm) {
    granted_.insert(perm);
}

void PermissionSystem::revoke(const std::string& perm) {
    granted_.erase(perm);
}

void PermissionSystem::check(const std::string& perm) const {
    if (override_) return;
    if (!granted_.count(perm)) {
        auto dot = perm.find('.');
        if (dot != std::string::npos) {
            std::string parent = perm.substr(0, dot);
            if (granted_.count(parent)) return;
            auto dot2 = parent.find('.');
            if (dot2 != std::string::npos) {
                if (granted_.count(parent.substr(0, dot2))) return;
            }
        }
        if (granted_.count("*")) return;
        throw std::runtime_error("Permission denied: " + perm + 
            "\nGrant with: <permissions: " + perm + ">");
    }
}

bool PermissionSystem::has(const std::string& perm) const {
    if (override_) return true;
    if (granted_.count(perm) || granted_.count("*")) return true;
    auto dot = perm.find('.');
    if (dot != std::string::npos) {
        std::string parent = perm.substr(0, dot);
        if (granted_.count(parent)) return true;
        auto dot2 = parent.find('.');
        if (dot2 != std::string::npos) {
            if (granted_.count(parent.substr(0, dot2))) return true;
        }
    }
    return false;
}

void PermissionSystem::grantAll() {
    granted_.insert("*");
}

void PermissionSystem::denyAll() {
    granted_.clear();
}

std::unordered_set<std::string> PermissionSystem::listGranted() const {
    return granted_;
}

bool PermissionSystem::isPortAllowed(int port) const {
    if (override_) return true;
    if (allowedPorts_.empty()) return true;
    return allowedPorts_.count(port) > 0;
}

void PermissionSystem::setAllowedPorts(const std::string& portSpec) {
    allowedPorts_.clear();
    std::istringstream iss(portSpec);
    std::string token;
    while (std::getline(iss, token, ',')) {
        size_t s = token.find_first_not_of(" \t");
        size_t e = token.find_last_not_of(" \t");
        if (s != std::string::npos) {
            std::string p = token.substr(s, e - s + 1);
            auto dash = p.find('-');
            if (dash != std::string::npos) {
                int lo = std::stoi(p.substr(0, dash));
                int hi = std::stoi(p.substr(dash + 1));
                for (int i = lo; i <= hi && i <= 65535; i++) allowedPorts_.insert(i);
            } else {
                try { allowedPorts_.insert(std::stoi(p)); } catch (...) {}
            }
        }
    }
}

void PermissionSystem::addAllowedPort(int port) {
    allowedPorts_.insert(port);
}

void PermissionSystem::setModuleSetting(const std::string& module, const std::string& key, const std::string& value) {
    moduleSettings_[module][key] = value;
}

std::string PermissionSystem::getModuleSetting(const std::string& module, const std::string& key) const {
    auto mit = moduleSettings_.find(module);
    if (mit == moduleSettings_.end()) return "";
    auto kit = mit->second.find(key);
    if (kit == mit->second.end()) return "";
    return kit->second;
}

bool PermissionSystem::hasModuleSetting(const std::string& module, const std::string& key) const {
    auto mit = moduleSettings_.find(module);
    if (mit == moduleSettings_.end()) return false;
    return mit->second.count(key) > 0;
}

const std::unordered_map<std::string, std::string>& PermissionSystem::allPermissions() {
    static const std::unordered_map<std::string, std::string> perms = {
        // ============ File System (30) ============
        {"file", "All file operations"},
        {"file.read", "Read files from disk"},
        {"file.write", "Write files to disk"},
        {"file.delete", "Delete files from disk"},
        {"file.execute", "Execute files"},
        {"file.create", "Create new files"},
        {"file.rename", "Rename files"},
        {"file.copy", "Copy files"},
        {"file.move", "Move files"},
        {"file.link", "Create symbolic/hard links"},
        {"file.stat", "Get file metadata/stats"},
        {"file.chmod", "Change file permissions"},
        {"file.chown", "Change file ownership"},
        {"file.watch", "Watch files for changes"},
        {"file.lock", "Lock files for exclusive access"},
        {"file.temp", "Create temporary files"},
        {"file.append", "Append to existing files"},
        {"file.truncate", "Truncate file contents"},
        {"file.glob", "Search files with glob patterns"},
        {"file.archive", "Create/extract archives"},
        {"file.compress", "Compress files"},
        {"file.decompress", "Decompress files"},
        {"file.encrypt", "Encrypt files on disk"},
        {"file.decrypt", "Decrypt files on disk"},
        {"file.hash", "Hash file contents"},
        {"file.upload", "Upload files"},
        {"file.download", "Download files to disk"},
        {"file.stream", "Stream file contents"},
        {"file.mmap", "Memory-map files"},
        {"file.hidden", "Access hidden/system files"},
        // ============ Directory (15) ============
        {"dir", "All directory operations"},
        {"dir.read", "List directory contents"},
        {"dir.create", "Create directories"},
        {"dir.delete", "Delete directories"},
        {"dir.rename", "Rename directories"},
        {"dir.watch", "Watch directories for changes"},
        {"dir.temp", "Create temporary directories"},
        {"dir.recurse", "Recursive directory operations"},
        {"dir.link", "Create directory links"},
        {"dir.stat", "Get directory metadata"},
        {"dir.copy", "Copy directories"},
        {"dir.move", "Move directories"},
        {"dir.tree", "Get directory tree"},
        {"dir.home", "Access home directory"},
        {"dir.app", "Access app data directories"},
        // ============ Network (50) ============
        {"net", "All network operations"},
        {"net.http", "Make HTTP requests"},
        {"net.http.get", "HTTP GET requests"},
        {"net.http.post", "HTTP POST requests"},
        {"net.http.put", "HTTP PUT requests"},
        {"net.http.delete", "HTTP DELETE requests"},
        {"net.http.patch", "HTTP PATCH requests"},
        {"net.http.head", "HTTP HEAD requests"},
        {"net.http.options", "HTTP OPTIONS requests"},
        {"net.tcp", "Open TCP connections"},
        {"net.tcp.connect", "Connect TCP sockets"},
        {"net.tcp.listen", "Listen on TCP ports"},
        {"net.tcp.bind", "Bind TCP sockets"},
        {"net.udp", "Open UDP connections"},
        {"net.udp.send", "Send UDP datagrams"},
        {"net.udp.receive", "Receive UDP datagrams"},
        {"net.udp.bind", "Bind UDP sockets"},
        {"net.udp.multicast", "UDP multicast operations"},
        {"net.websocket", "Open WebSocket connections"},
        {"net.websocket.connect", "Connect WebSocket"},
        {"net.websocket.listen", "Listen for WebSocket"},
        {"net.websocket.send", "Send WebSocket messages"},
        {"net.listen", "Listen on network ports"},
        {"net.dns", "DNS resolution"},
        {"net.dns.resolve", "Resolve DNS names"},
        {"net.dns.reverse", "Reverse DNS lookup"},
        {"net.download", "Download files from the internet"},
        {"net.upload", "Upload data to network"},
        {"net.ssl", "Use SSL/TLS connections"},
        {"net.ssl.verify", "Verify SSL certificates"},
        {"net.ssl.custom", "Use custom SSL certificates"},
        {"net.proxy", "Use network proxies"},
        {"net.ftp", "FTP operations"},
        {"net.ftp.upload", "FTP upload"},
        {"net.ftp.download", "FTP download"},
        {"net.smtp", "Send email via SMTP"},
        {"net.imap", "Read email via IMAP"},
        {"net.ssh", "SSH connections"},
        {"net.ssh.exec", "Execute commands via SSH"},
        {"net.ssh.tunnel", "Create SSH tunnels"},
        {"net.mqtt", "MQTT messaging"},
        {"net.grpc", "gRPC calls"},
        {"net.raw", "Raw socket access"},
        {"net.icmp", "ICMP/ping operations"},
        {"net.arp", "ARP operations"},
        {"net.bluetooth", "Bluetooth operations"},
        {"net.serial", "Serial port access"},
        {"net.pipe", "Named pipe operations"},
        {"net.ipc", "Inter-process communication"},
        {"net.multicast", "Multicast operations"},
        {"net.broadcast", "Broadcast operations"},
        // ============ System (40) ============
        {"sys", "All system operations"},
        {"sys.exec", "Execute system commands"},
        {"sys.exec.shell", "Execute shell commands"},
        {"sys.exec.process", "Execute processes"},
        {"sys.exec.pipe", "Pipe between processes"},
        {"sys.env", "Access environment variables"},
        {"sys.env.read", "Read environment variables"},
        {"sys.env.write", "Set environment variables"},
        {"sys.env.delete", "Delete environment variables"},
        {"sys.process", "Manage processes"},
        {"sys.process.spawn", "Spawn new processes"},
        {"sys.process.kill", "Kill processes"},
        {"sys.process.signal", "Send signals to processes"},
        {"sys.process.list", "List running processes"},
        {"sys.process.priority", "Change process priority"},
        {"sys.info", "Access system info"},
        {"sys.info.cpu", "Access CPU information"},
        {"sys.info.memory", "Access memory information"},
        {"sys.info.disk", "Access disk information"},
        {"sys.info.network", "Access network interface info"},
        {"sys.info.gpu", "Access GPU information"},
        {"sys.info.os", "Access OS information"},
        {"sys.info.user", "Access user information"},
        {"sys.registry", "Access system registry"},
        {"sys.registry.read", "Read registry"},
        {"sys.registry.write", "Write registry"},
        {"sys.service", "Manage system services"},
        {"sys.service.start", "Start services"},
        {"sys.service.stop", "Stop services"},
        {"sys.service.status", "Check service status"},
        {"sys.clock", "Access system clock"},
        {"sys.clock.read", "Read system time"},
        {"sys.clock.set", "Set system time"},
        {"sys.power", "Power management"},
        {"sys.power.shutdown", "Shutdown system"},
        {"sys.power.restart", "Restart system"},
        {"sys.power.sleep", "Sleep/hibernate system"},
        {"sys.clipboard", "Access clipboard"},
        {"sys.clipboard.read", "Read clipboard"},
        {"sys.clipboard.write", "Write clipboard"},
        {"sys.notification", "Send system notifications"},
        // ============ Memory (15) ============
        {"memory", "All memory operations"},
        {"memory.allocate", "Allocate RAM blocks"},
        {"memory.free", "Free RAM blocks"},
        {"memory.read", "Read memory blocks"},
        {"memory.write", "Write memory blocks"},
        {"memory.shared", "Shared memory access"},
        {"memory.map", "Memory-mapped I/O"},
        {"memory.lock", "Lock memory pages"},
        {"memory.pool", "Memory pool operations"},
        {"memory.gc", "Garbage collection control"},
        {"memory.limit", "Set memory limits"},
        {"memory.stats", "Memory statistics"},
        {"memory.buffer", "Buffer operations"},
        {"memory.view", "Memory view/inspection"},
        {"memory.unsafe", "Unsafe memory access"},
        // ============ Instance/Thread (15) ============
        {"instance", "All instance operations"},
        {"instance.create", "Create instances/threads"},
        {"instance.manage", "Manage instances"},
        {"instance.kill", "Kill instances"},
        {"instance.join", "Join/wait for instances"},
        {"instance.detach", "Detach instances"},
        {"instance.pool", "Manage thread pools"},
        {"instance.mutex", "Mutex operations"},
        {"instance.semaphore", "Semaphore operations"},
        {"instance.atomic", "Atomic operations"},
        {"instance.channel", "Channel communication"},
        {"instance.shared", "Shared state access"},
        {"instance.priority", "Set thread priority"},
        {"instance.affinity", "Set thread CPU affinity"},
        {"instance.barrier", "Thread barriers"},
        // ============ Crypto (20) ============
        {"crypto", "All crypto operations"},
        {"crypto.hash", "Hash operations"},
        {"crypto.hash.md5", "MD5 hashing"},
        {"crypto.hash.sha1", "SHA-1 hashing"},
        {"crypto.hash.sha256", "SHA-256 hashing"},
        {"crypto.hash.sha512", "SHA-512 hashing"},
        {"crypto.encrypt", "Encryption operations"},
        {"crypto.encrypt.aes", "AES encryption"},
        {"crypto.encrypt.rsa", "RSA encryption"},
        {"crypto.encrypt.chacha", "ChaCha20 encryption"},
        {"crypto.decrypt", "Decryption operations"},
        {"crypto.sign", "Signing operations"},
        {"crypto.sign.hmac", "HMAC signing"},
        {"crypto.sign.rsa", "RSA signing"},
        {"crypto.sign.ecdsa", "ECDSA signing"},
        {"crypto.verify", "Signature verification"},
        {"crypto.random", "Crypto-grade random"},
        {"crypto.key", "Key generation/management"},
        {"crypto.key.generate", "Generate cryptographic keys"},
        {"crypto.key.import", "Import cryptographic keys"},
        {"crypto.cert", "Certificate operations"},
        // ============ Database (20) ============
        {"db", "All database operations"},
        {"db.create", "Create databases"},
        {"db.read", "Read from databases"},
        {"db.write", "Write to databases"},
        {"db.delete", "Delete from databases"},
        {"db.connect", "Connect to databases"},
        {"db.disconnect", "Disconnect from databases"},
        {"db.query", "Execute database queries"},
        {"db.transaction", "Database transactions"},
        {"db.schema", "Modify database schema"},
        {"db.index", "Manage database indexes"},
        {"db.backup", "Backup databases"},
        {"db.restore", "Restore databases"},
        {"db.migrate", "Run database migrations"},
        {"db.sqlite", "SQLite operations"},
        {"db.postgres", "PostgreSQL operations"},
        {"db.mysql", "MySQL operations"},
        {"db.mongo", "MongoDB operations"},
        {"db.redis", "Redis operations"},
        {"db.keyvalue", "Key-value store operations"},
        // ============ Server (20) ============
        {"server", "All server operations"},
        {"server.create", "Create servers"},
        {"server.listen", "Listen on ports"},
        {"server.stop", "Stop servers"},
        {"server.http", "Create HTTP servers"},
        {"server.https", "Create HTTPS servers"},
        {"server.websocket", "Create WebSocket servers"},
        {"server.tcp", "Create TCP servers"},
        {"server.udp", "Create UDP servers"},
        {"server.grpc", "Create gRPC servers"},
        {"server.static", "Serve static files"},
        {"server.proxy", "Create proxy servers"},
        {"server.cors", "Configure CORS"},
        {"server.middleware", "Use server middleware"},
        {"server.route", "Define server routes"},
        {"server.ssl", "Configure server SSL"},
        {"server.auth", "Server authentication"},
        {"server.ratelimit", "Rate limiting"},
        {"server.compress", "Response compression"},
        {"server.log", "Server access logging"},
        // ============ Module (15) ============
        {"module", "All module operations"},
        {"module.load", "Load modules"},
        {"module.native", "Load native modules"},
        {"module.community", "Load community modules"},
        {"module.install", "Install modules"},
        {"module.uninstall", "Uninstall modules"},
        {"module.update", "Update modules"},
        {"module.publish", "Publish modules"},
        {"module.compile", "Compile modules"},
        {"module.hot", "Hot-reload modules"},
        {"module.dynamic", "Dynamic module loading"},
        {"module.ffi", "Foreign function interface"},
        {"module.wasm", "WebAssembly modules"},
        {"module.dll", "Load DLL/shared libraries"},
        {"module.plugin", "Plugin system"},
        // ============ Runtime (20) ============
        {"runtime", "All runtime operations"},
        {"runtime.modify", "Modify functions at runtime"},
        {"runtime.delete", "Delete functions at runtime"},
        {"runtime.eval", "Evaluate code strings"},
        {"runtime.reflect", "Reflection operations"},
        {"runtime.inspect", "Inspect runtime state"},
        {"runtime.hook", "Hook into runtime events"},
        {"runtime.intercept", "Intercept function calls"},
        {"runtime.proxy", "Create runtime proxies"},
        {"runtime.compile", "Compile code at runtime"},
        {"runtime.optimize", "Runtime optimization"},
        {"runtime.debug", "Runtime debugging access"},
        {"runtime.profile", "Runtime profiling"},
        {"runtime.trace", "Runtime tracing"},
        {"runtime.gc", "Control garbage collection"},
        {"runtime.memory", "Runtime memory management"},
        {"runtime.stack", "Access call stack"},
        {"runtime.source", "Access source code"},
        {"runtime.ast", "Access AST"},
        {"runtime.bytecode", "Access bytecode"},
        // ============ Code (15) ============
        {"code", "All code operations"},
        {"code.split", "Split code into files"},
        {"code.generate", "Generate code"},
        {"code.parse", "Parse code/AST"},
        {"code.transform", "Transform code"},
        {"code.minify", "Minify code"},
        {"code.obfuscate", "Obfuscate code"},
        {"code.format", "Format code"},
        {"code.lint", "Lint code"},
        {"code.analyze", "Static analysis"},
        {"code.compile", "Compile code"},
        {"code.decompile", "Decompile code"},
        {"code.execute", "Execute generated code"},
        {"code.template", "Code templating"},
        {"code.macro", "Code macros"},
        // ============ UI (30) ============
        {"ui", "All UI operations"},
        {"ui.window", "Create windows"},
        {"ui.window.create", "Create new windows"},
        {"ui.window.modify", "Modify window properties"},
        {"ui.window.close", "Close windows"},
        {"ui.window.fullscreen", "Fullscreen windows"},
        {"ui.window.topmost", "Always-on-top windows"},
        {"ui.dialog", "Show dialogs"},
        {"ui.dialog.file", "File picker dialogs"},
        {"ui.dialog.folder", "Folder picker dialogs"},
        {"ui.dialog.color", "Color picker dialogs"},
        {"ui.dialog.font", "Font picker dialogs"},
        {"ui.dialog.print", "Print dialogs"},
        {"ui.menu", "Create menus"},
        {"ui.tray", "System tray access"},
        {"ui.notification", "Desktop notifications"},
        {"ui.webview", "WebView rendering"},
        {"ui.litehtml", "LiteHTML rendering"},
        {"ui.canvas", "Canvas drawing"},
        {"ui.opengl", "OpenGL rendering"},
        {"ui.directx", "DirectX rendering"},
        {"ui.vulkan", "Vulkan rendering"},
        {"ui.clipboard", "UI clipboard access"},
        {"ui.drag", "Drag and drop"},
        {"ui.input", "UI input handling"},
        {"ui.keyboard", "Keyboard input events"},
        {"ui.mouse", "Mouse input events"},
        {"ui.gamepad", "Gamepad input events"},
        {"ui.touch", "Touch input events"},
        {"ui.accessibility", "Accessibility features"},
        // ============ Input (20) ============
        {"input", "All input operations"},
        {"input.keyboard", "Keyboard input"},
        {"input.keyboard.read", "Read keyboard input"},
        {"input.keyboard.hook", "Global keyboard hooks"},
        {"input.keyboard.simulate", "Simulate keyboard input"},
        {"input.mouse", "Mouse input"},
        {"input.mouse.read", "Read mouse state"},
        {"input.mouse.hook", "Global mouse hooks"},
        {"input.mouse.simulate", "Simulate mouse clicks"},
        {"input.mouse.cursor", "Modify mouse cursor"},
        {"input.gamepad", "Gamepad/controller input"},
        {"input.gamepad.read", "Read gamepad state"},
        {"input.gamepad.vibrate", "Gamepad vibration"},
        {"input.gamepad.list", "List connected gamepads"},
        {"input.touch", "Touch input"},
        {"input.pen", "Pen/stylus input"},
        {"input.gesture", "Gesture recognition"},
        {"input.voice", "Voice input"},
        {"input.hotkey", "Global hotkey registration"},
        {"input.raw", "Raw input device access"},
        // ============ Audio (15) ============
        {"audio", "All audio operations"},
        {"audio.play", "Play audio files"},
        {"audio.record", "Record audio"},
        {"audio.stream", "Stream audio"},
        {"audio.capture", "Capture system audio"},
        {"audio.midi", "MIDI operations"},
        {"audio.synth", "Audio synthesis"},
        {"audio.effect", "Audio effects"},
        {"audio.analyze", "Audio analysis"},
        {"audio.device", "Audio device management"},
        {"audio.volume", "Volume control"},
        {"audio.codec", "Audio codec operations"},
        {"audio.mix", "Audio mixing"},
        {"audio.tts", "Text-to-speech"},
        {"audio.stt", "Speech-to-text"},
        // ============ Video/Media (15) ============
        {"media", "All media operations"},
        {"media.capture", "Screen/camera capture"},
        {"media.record", "Record video"},
        {"media.stream", "Stream media"},
        {"media.encode", "Encode media"},
        {"media.decode", "Decode media"},
        {"media.convert", "Convert media formats"},
        {"media.thumbnail", "Generate thumbnails"},
        {"media.metadata", "Read/write media metadata"},
        {"media.camera", "Camera access"},
        {"media.screen", "Screen capture"},
        {"media.webcam", "Webcam access"},
        {"media.gif", "GIF operations"},
        {"media.image", "Image manipulation"},
        {"media.ocr", "Optical character recognition"},
        // ============ Image (10) ============
        {"image", "All image operations"},
        {"image.read", "Read image files"},
        {"image.write", "Write image files"},
        {"image.resize", "Resize images"},
        {"image.crop", "Crop images"},
        {"image.filter", "Apply image filters"},
        {"image.draw", "Draw on images"},
        {"image.convert", "Convert image formats"},
        {"image.metadata", "Image metadata"},
        {"image.screenshot", "Take screenshots"},
        // ============ Hardware (20) ============
        {"hw", "All hardware operations"},
        {"hw.gpu", "GPU access"},
        {"hw.gpu.compute", "GPU compute (CUDA/OpenCL)"},
        {"hw.gpu.render", "GPU rendering"},
        {"hw.usb", "USB device access"},
        {"hw.serial", "Serial port access"},
        {"hw.bluetooth", "Bluetooth access"},
        {"hw.wifi", "WiFi management"},
        {"hw.camera", "Camera hardware"},
        {"hw.microphone", "Microphone hardware"},
        {"hw.speaker", "Speaker hardware"},
        {"hw.display", "Display management"},
        {"hw.sensor", "Sensor access"},
        {"hw.battery", "Battery information"},
        {"hw.cpu", "CPU-specific operations"},
        {"hw.memory", "Hardware memory info"},
        {"hw.disk", "Disk hardware info"},
        {"hw.pci", "PCI device access"},
        {"hw.hid", "HID device access"},
        {"hw.gpio", "GPIO pin access"},
        // ============ Security (20) ============
        {"security", "All security operations"},
        {"security.sandbox", "Sandbox management"},
        {"security.sandbox.create", "Create sandboxes"},
        {"security.sandbox.escape", "Escape sandbox"},
        {"security.auth", "Authentication"},
        {"security.auth.password", "Password operations"},
        {"security.auth.token", "Token operations"},
        {"security.auth.oauth", "OAuth operations"},
        {"security.auth.mfa", "Multi-factor auth"},
        {"security.acl", "Access control lists"},
        {"security.rbac", "Role-based access control"},
        {"security.audit", "Security auditing"},
        {"security.scan", "Security scanning"},
        {"security.firewall", "Firewall rules"},
        {"security.vault", "Secret vault access"},
        {"security.cert", "Certificate management"},
        {"security.ssl", "SSL/TLS management"},
        {"security.keystore", "Keystore operations"},
        {"security.policy", "Security policy management"},
        {"security.encrypt", "Security encryption"},
        // ============ Data (20) ============
        {"data", "All data operations"},
        {"data.json", "JSON operations"},
        {"data.xml", "XML operations"},
        {"data.yaml", "YAML operations"},
        {"data.csv", "CSV operations"},
        {"data.toml", "TOML operations"},
        {"data.msgpack", "MessagePack operations"},
        {"data.protobuf", "Protocol Buffers"},
        {"data.avro", "Avro operations"},
        {"data.parquet", "Parquet operations"},
        {"data.sqlite", "SQLite operations"},
        {"data.binary", "Binary data operations"},
        {"data.serialize", "Data serialization"},
        {"data.deserialize", "Data deserialization"},
        {"data.validate", "Data validation"},
        {"data.transform", "Data transformation"},
        {"data.compress", "Data compression"},
        {"data.encrypt", "Data encryption"},
        {"data.cache", "Data caching"},
        {"data.stream", "Data streaming"},
        // ============ Cloud (20) ============
        {"cloud", "All cloud operations"},
        {"cloud.aws", "AWS operations"},
        {"cloud.azure", "Azure operations"},
        {"cloud.gcp", "GCP operations"},
        {"cloud.storage", "Cloud storage"},
        {"cloud.compute", "Cloud compute"},
        {"cloud.function", "Cloud functions"},
        {"cloud.queue", "Cloud message queues"},
        {"cloud.pubsub", "Cloud pub/sub"},
        {"cloud.cdn", "CDN operations"},
        {"cloud.dns", "Cloud DNS"},
        {"cloud.container", "Container operations"},
        {"cloud.kubernetes", "Kubernetes operations"},
        {"cloud.docker", "Docker operations"},
        {"cloud.ci", "CI/CD operations"},
        {"cloud.deploy", "Deployment operations"},
        {"cloud.monitor", "Cloud monitoring"},
        {"cloud.log", "Cloud logging"},
        {"cloud.secret", "Cloud secret management"},
        {"cloud.iam", "Cloud IAM"},
        // ============ AI/ML (15) ============
        {"ai", "All AI/ML operations"},
        {"ai.inference", "Run AI inference"},
        {"ai.train", "Train ML models"},
        {"ai.model", "Model management"},
        {"ai.model.load", "Load ML models"},
        {"ai.model.save", "Save ML models"},
        {"ai.data", "AI data processing"},
        {"ai.gpu", "AI GPU compute"},
        {"ai.nlp", "Natural language processing"},
        {"ai.vision", "Computer vision"},
        {"ai.speech", "Speech AI"},
        {"ai.embedding", "Vector embeddings"},
        {"ai.api", "External AI API access"},
        {"ai.generate", "AI content generation"},
        {"ai.classify", "AI classification"},
        // ============ Debug/Dev (15) ============
        {"debug", "All debug operations"},
        {"debug.breakpoint", "Set breakpoints"},
        {"debug.step", "Step debugging"},
        {"debug.inspect", "Inspect variables"},
        {"debug.console", "Debug console"},
        {"debug.log", "Debug logging"},
        {"debug.profile", "Profiling"},
        {"debug.trace", "Tracing"},
        {"debug.heap", "Heap inspection"},
        {"debug.stack", "Stack inspection"},
        {"debug.attach", "Attach to processes"},
        {"debug.remote", "Remote debugging"},
        {"debug.core", "Core dump analysis"},
        {"debug.symbol", "Symbol table access"},
        {"debug.memory", "Memory debugging"},
        // ============ Shell (15) ============
        {"shell", "All shell operations"},
        {"shell.exec", "Execute shell commands"},
        {"shell.pipe", "Shell pipes"},
        {"shell.redirect", "Shell I/O redirection"},
        {"shell.env", "Shell environment"},
        {"shell.alias", "Shell aliases"},
        {"shell.path", "Shell PATH manipulation"},
        {"shell.script", "Run shell scripts"},
        {"shell.bash", "Bash execution"},
        {"shell.powershell", "PowerShell execution"},
        {"shell.cmd", "CMD execution"},
        {"shell.ssh", "SSH shell"},
        {"shell.terminal", "Terminal access"},
        {"shell.pty", "Pseudo-terminal"},
        {"shell.job", "Shell job control"},
        // ============ Scheduler (10) ============
        {"scheduler", "All scheduler operations"},
        {"scheduler.cron", "Cron scheduling"},
        {"scheduler.interval", "Interval scheduling"},
        {"scheduler.timeout", "Timeout scheduling"},
        {"scheduler.queue", "Job queues"},
        {"scheduler.worker", "Worker management"},
        {"scheduler.priority", "Priority scheduling"},
        {"scheduler.recurring", "Recurring tasks"},
        {"scheduler.delay", "Delayed execution"},
        {"scheduler.throttle", "Throttling"},
        // ============ Logging (10) ============
        {"log", "All logging operations"},
        {"log.file", "Log to files"},
        {"log.console", "Log to console"},
        {"log.remote", "Remote logging"},
        {"log.structured", "Structured logging"},
        {"log.rotate", "Log rotation"},
        {"log.level", "Log level management"},
        {"log.filter", "Log filtering"},
        {"log.format", "Log formatting"},
        {"log.metric", "Metric logging"},
        // ============ Testing (10) ============
        {"test", "All testing operations"},
        {"test.assert", "Test assertions"},
        {"test.mock", "Mocking"},
        {"test.spy", "Spying"},
        {"test.stub", "Stubbing"},
        {"test.fixture", "Test fixtures"},
        {"test.coverage", "Code coverage"},
        {"test.benchmark", "Benchmarking"},
        {"test.fuzz", "Fuzz testing"},
        {"test.snapshot", "Snapshot testing"},
        // ============ Config (10) ============
        {"config", "All config operations"},
        {"config.read", "Read config files"},
        {"config.write", "Write config files"},
        {"config.env", "Environment config"},
        {"config.secret", "Secret config"},
        {"config.remote", "Remote config"},
        {"config.watch", "Watch config changes"},
        {"config.validate", "Validate config"},
        {"config.merge", "Merge configs"},
        {"config.profile", "Config profiles"},
        // ============ Plugin (10) ============
        {"plugin", "All plugin operations"},
        {"plugin.load", "Load plugins"},
        {"plugin.unload", "Unload plugins"},
        {"plugin.install", "Install plugins"},
        {"plugin.hook", "Plugin hooks"},
        {"plugin.event", "Plugin events"},
        {"plugin.api", "Plugin API access"},
        {"plugin.sandbox", "Plugin sandboxing"},
        {"plugin.config", "Plugin configuration"},
        {"plugin.manifest", "Plugin manifest access"},
        // ============ IPC (10) ============
        {"ipc", "All IPC operations"},
        {"ipc.pipe", "Named pipes"},
        {"ipc.shm", "Shared memory"},
        {"ipc.socket", "Unix/domain sockets"},
        {"ipc.mmap", "Memory-mapped IPC"},
        {"ipc.signal", "Process signals"},
        {"ipc.message", "Message passing"},
        {"ipc.semaphore", "IPC semaphores"},
        {"ipc.mutex", "IPC mutexes"},
        {"ipc.queue", "Message queues"},
        // ============ Wildcard ============
        {"*", "All permissions"},
    };
    return perms;
}

} // namespace versscript
