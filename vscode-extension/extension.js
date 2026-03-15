const vscode = require('vscode');

// Module definitions with their functions and descriptions
const MODULES = {
    math: {
        desc: 'Mathematical functions and constants',
        members: {
            'PI': { kind: 'constant', detail: 'number', desc: 'Pi (3.14159...)' },
            'E': { kind: 'constant', detail: 'number', desc: 'Euler\'s number (2.71828...)' },
            'TAU': { kind: 'constant', detail: 'number', desc: 'Tau (2*PI)' },
            'PHI': { kind: 'constant', detail: 'number', desc: 'Golden ratio (1.618...)' },
            'SQRT2': { kind: 'constant', detail: 'number', desc: 'Square root of 2' },
            'INF': { kind: 'constant', detail: 'number', desc: 'Infinity' },
            'abs': { kind: 'function', detail: '(x) → number', desc: 'Absolute value' },
            'ceil': { kind: 'function', detail: '(x) → int', desc: 'Round up' },
            'floor': { kind: 'function', detail: '(x) → int', desc: 'Round down' },
            'round': { kind: 'function', detail: '(x, precision?) → number', desc: 'Round to precision' },
            'sqrt': { kind: 'function', detail: '(x) → number', desc: 'Square root' },
            'cbrt': { kind: 'function', detail: '(x) → number', desc: 'Cube root' },
            'pow': { kind: 'function', detail: '(base, exp) → number', desc: 'Power' },
            'exp': { kind: 'function', detail: '(x) → number', desc: 'e^x' },
            'log': { kind: 'function', detail: '(x) → number', desc: 'Natural log' },
            'log2': { kind: 'function', detail: '(x) → number', desc: 'Base-2 log' },
            'log10': { kind: 'function', detail: '(x) → number', desc: 'Base-10 log' },
            'sin': { kind: 'function', detail: '(x) → number', desc: 'Sine (radians)' },
            'cos': { kind: 'function', detail: '(x) → number', desc: 'Cosine (radians)' },
            'tan': { kind: 'function', detail: '(x) → number', desc: 'Tangent (radians)' },
            'asin': { kind: 'function', detail: '(x) → number', desc: 'Arc sine' },
            'acos': { kind: 'function', detail: '(x) → number', desc: 'Arc cosine' },
            'atan': { kind: 'function', detail: '(x) → number', desc: 'Arc tangent' },
            'atan2': { kind: 'function', detail: '(y, x) → number', desc: 'Two-argument arc tangent' },
            'min': { kind: 'function', detail: '(a, b) → number', desc: 'Minimum value' },
            'max': { kind: 'function', detail: '(a, b) → number', desc: 'Maximum value' },
            'clamp': { kind: 'function', detail: '(val, lo, hi) → number', desc: 'Clamp to range' },
            'sign': { kind: 'function', detail: '(x) → int', desc: 'Sign (-1, 0, 1)' },
            'radians': { kind: 'function', detail: '(deg) → number', desc: 'Degrees to radians' },
            'degrees': { kind: 'function', detail: '(rad) → number', desc: 'Radians to degrees' },
            'random': { kind: 'function', detail: '() → number', desc: 'Random float [0,1)' },
            'lerp': { kind: 'function', detail: '(a, b, t) → number', desc: 'Linear interpolation' },
            'solve': { kind: 'function', detail: '(equation) → object', desc: 'Solve quadratic equation' },
            'isPrime': { kind: 'function', detail: '(n) → bool', desc: 'Check if prime' },
            'factorial': { kind: 'function', detail: '(n) → int', desc: 'Factorial' },
            'fibonacci': { kind: 'function', detail: '(n) → int', desc: 'Nth Fibonacci number' },
            'gcd': { kind: 'function', detail: '(a, b) → int', desc: 'Greatest common divisor' },
            'lcm': { kind: 'function', detail: '(a, b) → int', desc: 'Least common multiple' },
            'sum': { kind: 'function', detail: '(arr) → number', desc: 'Sum of array' },
            'avg': { kind: 'function', detail: '(arr) → number', desc: 'Average of array' },
            'median': { kind: 'function', detail: '(arr) → number', desc: 'Median of array' },
            'stddev': { kind: 'function', detail: '(arr) → number', desc: 'Standard deviation' },
            'distance': { kind: 'function', detail: '(x1, y1, x2, y2) → number', desc: '2D distance' },
            'map': { kind: 'function', detail: '(val, inMin, inMax, outMin, outMax) → number', desc: 'Map range' },
        }
    },
    crypto: {
        desc: 'Cryptographic functions',
        members: {
            'sha256': { kind: 'function', detail: '(data) → string', desc: 'SHA-256 hash' },
            'md5': { kind: 'function', detail: '(data) → string', desc: 'MD5 hash' },
            'uuid': { kind: 'function', detail: '() → string', desc: 'Generate UUID v4' },
            'randomBytes': { kind: 'function', detail: '(n) → string', desc: 'Random hex bytes' },
            'hmac': { kind: 'function', detail: '(data, key) → string', desc: 'HMAC-SHA256' },
            'encrypt': { kind: 'function', detail: '(data, key) → string', desc: 'AES encrypt' },
            'decrypt': { kind: 'function', detail: '(data, key) → string', desc: 'AES decrypt' },
        }
    },
    db: {
        desc: 'Key-value database',
        members: {
            'set': { kind: 'function', detail: '(key, value) → bool', desc: 'Store value' },
            'get': { kind: 'function', detail: '(key) → string', desc: 'Retrieve value' },
            'has': { kind: 'function', detail: '(key) → bool', desc: 'Check if key exists' },
            'delete': { kind: 'function', detail: '(key) → bool', desc: 'Delete key' },
            'keys': { kind: 'function', detail: '() → array', desc: 'List all keys' },
            'values': { kind: 'function', detail: '() → array', desc: 'List all values' },
            'clear': { kind: 'function', detail: '() → bool', desc: 'Clear database' },
            'size': { kind: 'function', detail: '() → int', desc: 'Number of entries' },
            'save': { kind: 'function', detail: '(path) → bool', desc: 'Save to file' },
            'load': { kind: 'function', detail: '(path) → bool', desc: 'Load from file' },
        }
    },
    file: {
        desc: 'File system operations',
        members: {
            'read': { kind: 'function', detail: '(path) → string', desc: 'Read file contents' },
            'write': { kind: 'function', detail: '(path, data) → bool', desc: 'Write to file' },
            'append': { kind: 'function', detail: '(path, data) → bool', desc: 'Append to file' },
            'exists': { kind: 'function', detail: '(path) → bool', desc: 'Check if file exists' },
            'remove': { kind: 'function', detail: '(path) → bool', desc: 'Delete file' },
            'copy': { kind: 'function', detail: '(src, dst) → bool', desc: 'Copy file' },
            'move': { kind: 'function', detail: '(src, dst) → bool', desc: 'Move/rename file' },
            'size': { kind: 'function', detail: '(path) → int', desc: 'File size in bytes' },
            'lines': { kind: 'function', detail: '(path) → array', desc: 'Read file as lines' },
            'getLine': { kind: 'function', detail: '(path, n) → string', desc: 'Get nth line' },
            'setLine': { kind: 'function', detail: '(path, n, text) → bool', desc: 'Set nth line' },
            'deleteLine': { kind: 'function', detail: '(path, n) → bool', desc: 'Delete nth line' },
            'search': { kind: 'function', detail: '(path, query) → array', desc: 'Search for text' },
            'replace': { kind: 'function', detail: '(path, old, new) → bool', desc: 'Replace text in file' },
            'inject': { kind: 'function', detail: '(path, pos, text) → bool', desc: 'Inject text at position' },
            'self': { kind: 'function', detail: '() → string', desc: 'Current script path' },
            'mkdir': { kind: 'function', detail: '(path) → bool', desc: 'Create directory' },
            'list': { kind: 'function', detail: '(path) → array', desc: 'List directory contents' },
            'isDir': { kind: 'function', detail: '(path) → bool', desc: 'Check if directory' },
            'ext': { kind: 'function', detail: '(path) → string', desc: 'File extension' },
            'name': { kind: 'function', detail: '(path) → string', desc: 'File name' },
            'abs': { kind: 'function', detail: '(path) → string', desc: 'Absolute path' },
            'head': { kind: 'function', detail: '(path, n?) → array', desc: 'First n lines (default 10)' },
            'tail': { kind: 'function', detail: '(path, n?) → array', desc: 'Last n lines (default 10)' },
            'count': { kind: 'function', detail: '(path, query) → int', desc: 'Count occurrences' },
            'searchReplace': { kind: 'function', detail: '(path, search, replace) → int', desc: 'Search and replace all' },
            'getRange': { kind: 'function', detail: '(path, start, end) → array', desc: 'Get line range' },
        }
    },
    server: {
        desc: 'HTTP server framework',
        members: {
            'create': { kind: 'function', detail: '(port) → server', desc: 'Create HTTP server' },
            'route': { kind: 'function', detail: '(srv, method, path, handler) → void', desc: 'Define route' },
            'listen': { kind: 'function', detail: '(srv) → void', desc: 'Start listening' },
            'static': { kind: 'function', detail: '(srv, path, dir) → void', desc: 'Serve static files' },
            'stop': { kind: 'function', detail: '(srv) → void', desc: 'Stop server' },
        }
    },
    net: {
        desc: 'Network operations',
        members: {
            'get': { kind: 'function', detail: '(url) → string', desc: 'HTTP GET request' },
            'post': { kind: 'function', detail: '(url, body) → string', desc: 'HTTP POST request' },
            'download': { kind: 'function', detail: '(url, path) → bool', desc: 'Download file' },
            'headers': { kind: 'function', detail: '(url) → object', desc: 'Get HTTP headers' },
        }
    },
    ram: {
        desc: 'Memory management',
        members: {
            'allocate': { kind: 'function', detail: '(name, size) → bool', desc: 'Allocate memory block' },
            'store': { kind: 'function', detail: '(block, key, value) → bool', desc: 'Store value in block' },
            'get': { kind: 'function', detail: '(block, key) → any', desc: 'Get value from block' },
            'remove': { kind: 'function', detail: '(block, key) → bool', desc: 'Remove key from block' },
            'free': { kind: 'function', detail: '(block) → bool', desc: 'Free memory block' },
            'size': { kind: 'function', detail: '(block) → int', desc: 'Block capacity' },
            'used': { kind: 'function', detail: '(block) → int', desc: 'Used bytes' },
            'keys': { kind: 'function', detail: '(block) → array', desc: 'Keys in block' },
            'clear': { kind: 'function', detail: '(block) → bool', desc: 'Clear block data' },
            'exists': { kind: 'function', detail: '(block) → bool', desc: 'Check if block exists' },
            'blocks': { kind: 'function', detail: '() → array', desc: 'List all blocks' },
            'stats': { kind: 'function', detail: '() → object', desc: 'Memory statistics' },
        }
    },
    json: {
        desc: 'JSON parsing and serialization',
        members: {
            'parse': { kind: 'function', detail: '(str) → object', desc: 'Parse JSON string' },
            'stringify': { kind: 'function', detail: '(obj, indent?) → string', desc: 'Serialize to JSON' },
            'isValid': { kind: 'function', detail: '(str) → bool', desc: 'Check if valid JSON' },
        }
    },
    os: {
        desc: 'Operating system info',
        members: {
            'platform': { kind: 'function', detail: '() → string', desc: 'OS platform name' },
            'arch': { kind: 'function', detail: '() → string', desc: 'CPU architecture' },
            'hostname': { kind: 'function', detail: '() → string', desc: 'Machine hostname' },
            'username': { kind: 'function', detail: '() → string', desc: 'Current username' },
            'tmpdir': { kind: 'function', detail: '() → string', desc: 'Temp directory path' },
            'homedir': { kind: 'function', detail: '() → string', desc: 'Home directory path' },
            'cpus': { kind: 'function', detail: '() → int', desc: 'CPU core count' },
            'memory': { kind: 'function', detail: '() → int', desc: 'Total memory bytes' },
            'uptime': { kind: 'function', detail: '() → int', desc: 'System uptime seconds' },
        }
    },
    time: {
        desc: 'Time and date functions',
        members: {
            'now': { kind: 'function', detail: '() → string', desc: 'Current timestamp' },
            'ms': { kind: 'function', detail: '() → int', desc: 'Milliseconds since epoch' },
            'sleep': { kind: 'function', detail: '(ms) → void', desc: 'Sleep for milliseconds' },
            'format': { kind: 'function', detail: '(fmt) → string', desc: 'Format current time' },
        }
    },
    string: {
        desc: 'String utilities',
        members: {
            'split': { kind: 'function', detail: '(str, sep) → array', desc: 'Split string' },
            'join': { kind: 'function', detail: '(arr, sep) → string', desc: 'Join array to string' },
            'trim': { kind: 'function', detail: '(str) → string', desc: 'Trim whitespace' },
            'replace': { kind: 'function', detail: '(str, old, new) → string', desc: 'Replace substring' },
            'repeat': { kind: 'function', detail: '(str, n) → string', desc: 'Repeat string' },
            'padStart': { kind: 'function', detail: '(str, len, fill?) → string', desc: 'Pad start' },
            'padEnd': { kind: 'function', detail: '(str, len, fill?) → string', desc: 'Pad end' },
            'startsWith': { kind: 'function', detail: '(str, prefix) → bool', desc: 'Check prefix' },
            'endsWith': { kind: 'function', detail: '(str, suffix) → bool', desc: 'Check suffix' },
            'contains': { kind: 'function', detail: '(str, sub) → bool', desc: 'Check contains' },
            'reverse': { kind: 'function', detail: '(str) → string', desc: 'Reverse string' },
        }
    },
    regex: {
        desc: 'Regular expressions',
        members: {
            'match': { kind: 'function', detail: '(str, pattern) → array', desc: 'Find matches' },
            'test': { kind: 'function', detail: '(str, pattern) → bool', desc: 'Test pattern' },
            'replace': { kind: 'function', detail: '(str, pattern, replacement) → string', desc: 'Regex replace' },
            'split': { kind: 'function', detail: '(str, pattern) → array', desc: 'Split by pattern' },
        }
    },
    path: {
        desc: 'Path manipulation',
        members: {
            'join': { kind: 'function', detail: '(...parts) → string', desc: 'Join path parts' },
            'dirname': { kind: 'function', detail: '(path) → string', desc: 'Directory name' },
            'basename': { kind: 'function', detail: '(path) → string', desc: 'Base filename' },
            'ext': { kind: 'function', detail: '(path) → string', desc: 'File extension' },
            'resolve': { kind: 'function', detail: '(path) → string', desc: 'Absolute path' },
            'normalize': { kind: 'function', detail: '(path) → string', desc: 'Normalize path' },
        }
    },
    process: {
        desc: 'Process management',
        members: {
            'exec': { kind: 'function', detail: '(cmd) → string', desc: 'Execute command' },
            'spawn': { kind: 'function', detail: '(cmd, args?) → object', desc: 'Spawn process' },
            'pid': { kind: 'function', detail: '() → int', desc: 'Current process ID' },
            'exit': { kind: 'function', detail: '(code?) → void', desc: 'Exit process' },
            'env': { kind: 'function', detail: '(key?) → string', desc: 'Environment variable' },
            'cwd': { kind: 'function', detail: '() → string', desc: 'Current directory' },
        }
    },
    env: {
        desc: 'Environment variables (from .env file)',
        members: {
            'get': { kind: 'function', detail: '(key) → string', desc: 'Get env variable (from .env or system)' },
            'has': { kind: 'function', detail: '(key) → bool', desc: 'Check if env variable exists' },
            'keys': { kind: 'function', detail: '() → array', desc: 'List all .env variable names' },
        }
    },
    project: {
        desc: 'Project configuration (from verscript_config.json)',
        members: {
            'name': { kind: 'constant', detail: 'string', desc: 'Project name' },
            'version': { kind: 'constant', detail: 'string', desc: 'Project version' },
            'main': { kind: 'constant', detail: 'string', desc: 'Entry point file' },
            'configPath': { kind: 'constant', detail: 'string', desc: 'Path to verscript_config.json' },
        }
    },
    html: {
        desc: 'HTML generation and templating',
        members: {
            'element': { kind: 'function', detail: '(tag, attrs?, content?) → string', desc: 'Create HTML element' },
            'escape': { kind: 'function', detail: '(str) → string', desc: 'Escape HTML special characters' },
            'unescape': { kind: 'function', detail: '(str) → string', desc: 'Unescape HTML entities' },
            'document': { kind: 'function', detail: '(title, head?, body) → string', desc: 'Create full HTML5 document' },
            'tag': { kind: 'function', detail: '(name) → object', desc: 'Get open/close tag pair' },
            'link': { kind: 'function', detail: '(href, rel?) → string', desc: 'Create <link> element' },
            'script': { kind: 'function', detail: '(src_or_code, inline?) → string', desc: 'Create <script> element' },
            'style': { kind: 'function', detail: '(css) → string', desc: 'Create <style> element' },
            'img': { kind: 'function', detail: '(src, alt?, attrs?) → string', desc: 'Create <img> element' },
            'a': { kind: 'function', detail: '(href, text, attrs?) → string', desc: 'Create <a> element' },
            'list': { kind: 'function', detail: '(items, ordered?) → string', desc: 'Create list from array' },
            'table': { kind: 'function', detail: '(rows, headers?) → string', desc: 'Create table from 2D array' },
            'form': { kind: 'function', detail: '(action, method?, content) → string', desc: 'Create form element' },
            'input': { kind: 'function', detail: '(type, name, attrs?) → string', desc: 'Create input element' },
            'meta': { kind: 'function', detail: '(name, content) → string', desc: 'Create meta tag' },
            'render': { kind: 'function', detail: '(template, data) → string', desc: 'Render template with {{key}} placeholders' },
            'doctype': { kind: 'function', detail: '() → string', desc: 'HTML5 doctype declaration' },
            'comment': { kind: 'function', detail: '(text) → string', desc: 'HTML comment' },
            'attrs': { kind: 'function', detail: '(obj) → string', desc: 'Convert object to attribute string' },
            'codeblock': { kind: 'function', detail: '(htmlCode, title?) → bool', desc: 'Write HTML to temp file and open in browser' },
        }
    },
    css: {
        desc: 'CSS generation and utilities',
        members: {
            'rule': { kind: 'function', detail: '(selector, props) → string', desc: 'Create CSS rule block' },
            'build': { kind: 'function', detail: '(rules) → string', desc: 'Combine rules into stylesheet' },
            'media': { kind: 'function', detail: '(query, rules) → string', desc: 'Create @media query' },
            'keyframes': { kind: 'function', detail: '(name, frames) → string', desc: 'Create @keyframes animation' },
            'var': { kind: 'function', detail: '(name, value?) → string', desc: 'CSS custom property (set or get)' },
            'inline': { kind: 'function', detail: '(props) → string', desc: 'Generate inline style string' },
            'import': { kind: 'function', detail: '(url) → string', desc: '@import statement' },
            'fontFace': { kind: 'function', detail: '(family, src, props?) → string', desc: '@font-face rule' },
            'gradient': { kind: 'function', detail: '(type, ...colors) → string', desc: 'CSS gradient string' },
            'rgba': { kind: 'function', detail: '(r, g, b, a?) → string', desc: 'rgba/rgb color string' },
            'hsl': { kind: 'function', detail: '(h, s, l, a?) → string', desc: 'hsl/hsla color string' },
            'minify': { kind: 'function', detail: '(css) → string', desc: 'Basic CSS minification' },
            'codeblock': { kind: 'function', detail: '(cssCode, title?, bodyHtml?) → bool', desc: 'Preview CSS in browser with optional HTML body' },
        }
    },
    js: {
        desc: 'JavaScript code generation',
        members: {
            'function': { kind: 'function', detail: '(name, params, body) → string', desc: 'Create JS function' },
            'arrow': { kind: 'function', detail: '(params, body) → string', desc: 'Create arrow function' },
            'var': { kind: 'function', detail: '(name, value) → string', desc: 'Create let declaration' },
            'constant': { kind: 'function', detail: '(name, value) → string', desc: 'Create const declaration' },
            'addEventListener': { kind: 'function', detail: '(elem, event, handler) → string', desc: 'Event listener code' },
            'querySelector': { kind: 'function', detail: '(selector) → string', desc: 'document.querySelector code' },
            'querySelectorAll': { kind: 'function', detail: '(selector) → string', desc: 'document.querySelectorAll code' },
            'getElementById': { kind: 'function', detail: '(id) → string', desc: 'document.getElementById code' },
            'fetch': { kind: 'function', detail: '(url, options?) → string', desc: 'Fetch API call code' },
            'console': { kind: 'function', detail: '(method, msg) → string', desc: 'console.log/warn/error code' },
            'class': { kind: 'function', detail: '(name, body) → string', desc: 'ES6 class declaration' },
            'iife': { kind: 'function', detail: '(body) → string', desc: 'Immediately invoked function' },
            'domReady': { kind: 'function', detail: '(code) → string', desc: 'DOMContentLoaded wrapper' },
            'stringify': { kind: 'function', detail: '(value) → string', desc: 'JSON.stringify code' },
            'import': { kind: 'function', detail: '(module) → string', desc: 'ES module import' },
            'export': { kind: 'function', detail: '(name) → string', desc: 'ES module export' },
            'async': { kind: 'function', detail: '(name, params, body) → string', desc: 'Async function' },
            'minify': { kind: 'function', detail: '(code) → string', desc: 'Basic JS minification' },
            'codeblock': { kind: 'function', detail: '(jsCode, mode?) → string', desc: 'Run JS with Node.js (default) or "browser" mode' },
        }
    },
    cpp: {
        desc: 'C++ native module loader and code generation',
        members: {
            'compile': { kind: 'function', detail: '(source, output, flags?) → object', desc: 'Compile C++ source to DLL' },
            'load': { kind: 'function', detail: '(dllPath) → object', desc: 'Load shared library' },
            'call': { kind: 'function', detail: '(handle, funcName, ...args) → string', desc: 'Call exported DLL function' },
            'unload': { kind: 'function', detail: '(handle) → bool', desc: 'Unload shared library' },
            'hasFunction': { kind: 'function', detail: '(handle, name) → bool', desc: 'Check if DLL exports function' },
            'generate': { kind: 'function', detail: '(name, returnType, params, body) → string', desc: 'Generate C++ source code' },
            'boilerplate': { kind: 'function', detail: '() → string', desc: 'Get C++ module boilerplate code' },
            'codeblock': { kind: 'function', detail: '(cppCode, flags?) → string', desc: 'Compile and run C++ code (g++/clang++)' },
        }
    },
    window: {
        desc: 'Window and GUI module',
        members: {
            'create': { kind: 'function', detail: '(options?) → object', desc: 'Create a window {title, width, height, mode, html, resizable}' },
            'alert': { kind: 'function', detail: '(message, title?) → void', desc: 'Show alert dialog' },
            'confirm': { kind: 'function', detail: '(message, title?) → bool', desc: 'Show yes/no confirmation dialog' },
            'prompt': { kind: 'function', detail: '(message, defaultValue?) → string', desc: 'Show input dialog' },
            'form': { kind: 'function', detail: '(options) → string', desc: 'Create interactive form {title, fields: [{name, type, label, value, options}]}' },
            'notification': { kind: 'function', detail: '(title, message) → bool', desc: 'Show system toast notification' },
            'progress': { kind: 'function', detail: '(title, percent) → bool', desc: 'Show progress bar dialog' },
            'table': { kind: 'function', detail: '(data, title?) → string', desc: 'Display array of objects as HTML table' },
            'select': { kind: 'function', detail: '(message, options, title?) → string', desc: 'Dropdown selection dialog' },
            'fileDialog': { kind: 'function', detail: '(mode?, filter?, title?) → string', desc: 'Open file/save dialog ("open" or "save")' },
            'colorPicker': { kind: 'function', detail: '(title?) → string', desc: 'Open color picker, returns hex color' },
            'folderDialog': { kind: 'function', detail: '(title?) → string', desc: 'Open folder browser dialog' },
            'list': { kind: 'function', detail: '(items, title?) → string', desc: 'Show list selection dialog' },
            'app': { kind: 'function', detail: '(options) → string', desc: 'Create full GUI app {title, body, css, js, width, height}' },
        }
    },
    discord: {
        desc: 'Discord bot API — create bots, send messages, manage guilds',
        members: {
            'Client': { kind: 'function', detail: '(options?) → client', desc: 'Create a Discord client {intents: number}' },
            'Intents': { kind: 'constant', detail: 'object', desc: 'Gateway intent flags (Guilds, GuildMessages, MessageContent, All, ...)' },
            'Embed': { kind: 'function', detail: '(options?) → embed', desc: 'Create a rich embed message' },
            'send': { kind: 'function', detail: '(token, channelId, content) → object', desc: 'Send a message to a channel' },
            'reply': { kind: 'function', detail: '(token, channelId, messageId, content) → object', desc: 'Reply to a message' },
            'editMessage': { kind: 'function', detail: '(token, channelId, messageId, content) → object', desc: 'Edit a message' },
            'deleteMessage': { kind: 'function', detail: '(token, channelId, messageId) → bool', desc: 'Delete a message' },
            'getMessages': { kind: 'function', detail: '(token, channelId, limit?) → string', desc: 'Get channel messages' },
            'getMessage': { kind: 'function', detail: '(token, channelId, messageId) → object', desc: 'Get a specific message' },
            'getGuild': { kind: 'function', detail: '(token, guildId) → object', desc: 'Get guild information' },
            'getGuilds': { kind: 'function', detail: '(token) → string', desc: 'Get all guilds for the bot' },
            'getChannels': { kind: 'function', detail: '(token, guildId) → string', desc: 'Get channels in a guild' },
            'getChannel': { kind: 'function', detail: '(token, channelId) → object', desc: 'Get channel information' },
            'createChannel': { kind: 'function', detail: '(token, guildId, options) → object', desc: 'Create a channel {name, type?}' },
            'deleteChannel': { kind: 'function', detail: '(token, channelId) → bool', desc: 'Delete a channel' },
            'getMembers': { kind: 'function', detail: '(token, guildId, limit?) → string', desc: 'Get guild members' },
            'getMember': { kind: 'function', detail: '(token, guildId, userId) → object', desc: 'Get a specific member' },
            'kickMember': { kind: 'function', detail: '(token, guildId, userId) → bool', desc: 'Kick a member from guild' },
            'banMember': { kind: 'function', detail: '(token, guildId, userId, deleteSeconds?) → bool', desc: 'Ban a member' },
            'unbanMember': { kind: 'function', detail: '(token, guildId, userId) → bool', desc: 'Unban a member' },
            'getRoles': { kind: 'function', detail: '(token, guildId) → string', desc: 'Get guild roles' },
            'createRole': { kind: 'function', detail: '(token, guildId, options) → object', desc: 'Create a role {name, color?}' },
            'addRole': { kind: 'function', detail: '(token, guildId, userId, roleId) → bool', desc: 'Add role to member' },
            'removeRole': { kind: 'function', detail: '(token, guildId, userId, roleId) → bool', desc: 'Remove role from member' },
            'addReaction': { kind: 'function', detail: '(token, channelId, messageId, emoji) → bool', desc: 'Add reaction to message' },
            'removeReaction': { kind: 'function', detail: '(token, channelId, messageId, emoji) → bool', desc: 'Remove reaction' },
            'getUser': { kind: 'function', detail: '(token, userId) → object', desc: 'Get user information' },
            'getBotUser': { kind: 'function', detail: '(token) → object', desc: 'Get bot user info' },
            'setStatus': { kind: 'function', detail: '(token, status, activity?) → bool', desc: 'Set bot presence status' },
            'ActivityType': { kind: 'constant', detail: 'object', desc: 'Activity types: Playing, Streaming, Listening, Watching, Custom, Competing' },
        }
    },
    define: {
        desc: 'Type definitions, interfaces, and validation',
        members: {
            'type': { kind: 'function', detail: '(name, fields) → bool', desc: 'Define a named type with field schemas' },
            'interface': { kind: 'function', detail: '(name, methods) → bool', desc: 'Define an interface contract' },
            'implements': { kind: 'function', detail: '(obj, interfaceName) → bool', desc: 'Check if object implements interface' },
            'validate': { kind: 'function', detail: '(value, typeName) → bool', desc: 'Validate value against type definition' },
            'typeof': { kind: 'function', detail: '(value) → string', desc: 'Get detailed type string' },
            'describe': { kind: 'function', detail: '(name) → object', desc: 'Get type/interface description' },
            'listAll': { kind: 'function', detail: '() → object', desc: 'List all defined types and interfaces' },
            'getType': { kind: 'function', detail: '(name) → object', desc: 'Get type definition' },
            'getFunction': { kind: 'function', detail: '(name) → function', desc: 'Get named function' },
            'getInterface': { kind: 'function', detail: '(name) → object', desc: 'Get interface definition' },
            'create': { kind: 'function', detail: '(typeName, values?) → object', desc: 'Create instance of a defined type' },
            'is': { kind: 'function', detail: '(value, typeName) → bool', desc: 'Check if value is of type' },
            'keys': { kind: 'function', detail: '(typeName) → array', desc: 'Get field names of a type' },
        }
    },
    obfuscate: {
        desc: 'Code obfuscation for Versscript files',
        members: {
            'rename': { kind: 'function', detail: '(code) → string', desc: 'Rename identifiers to random names' },
            'encode': { kind: 'function', detail: '(code) → string', desc: 'Encode string literals' },
            'deadcode': { kind: 'function', detail: '(code) → string', desc: 'Insert dead code blocks' },
            'flatten': { kind: 'function', detail: '(code) → string', desc: 'Flatten control flow' },
            'full': { kind: 'function', detail: '(code) → string', desc: 'Apply all obfuscation passes' },
        }
    },
};

// All available module names for import completion
const MODULE_NAMES = Object.keys(MODULES).concat([
    'crypt', 'database', 'uuid', 'base64', 'hex', 'url', 'color', 'random', 'log',
    'assert', 'event', 'async', 'buffer', 'stream', 'config', 'csv', 'html',
    'template', 'validate', 'cache', 'clipboard', 'semver', 'mime', 'hash',
    'encoding', 'router', 'middleware', 'cors', 'session', 'jwt', 'diff',
    'scheduler', 'iter', 'image', 'audio', 'notification', 'compress', 'cron',
    'i18n', 'ansi', 'table', 'perf', 'progress', 'args', 'signal', 'pipe',
    'debug', 'console', 'convert', 'fmt', 'env', 'shell', 'input', 'websocket',
    'xml', 'yaml', 'toml', 'markdown', 'state', 'rx', 'geo', 'physics',
    'chemistry', 'units', 'sql', 'matrix', 'vec', 'ai', 'security', 'ecs',
    'screen', 'define', 'typedef', 'types', 'window', 'http', 'memory', 'settings',
    'javascript', 'native', 'discord', 'obfuscate', 'obf'
]);

// Builtin functions
const BUILTINS = [
    { name: 'println', detail: '(value) → void', desc: 'Print with newline' },
    { name: 'print', detail: '(value) → void', desc: 'Print without newline' },
    { name: 'input', detail: '(prompt?) → string', desc: 'Read user input' },
    { name: 'typeof', detail: '(value) → string', desc: 'Get type name' },
    { name: 'len', detail: '(value) → int', desc: 'Length of string/array' },
    { name: 'toInt', detail: '(value) → int', desc: 'Convert to integer' },
    { name: 'toNumber', detail: '(value) → number', desc: 'Convert to number' },
    { name: 'toFloat', detail: '(value) → number', desc: 'Convert to float' },
    { name: 'toString', detail: '(value) → string', desc: 'Convert to string' },
    { name: 'toBool', detail: '(value) → bool', desc: 'Convert to boolean' },
    { name: 'range', detail: '(start, end, step?) → array', desc: 'Generate number range' },
    { name: 'sleep', detail: '(ms) → void', desc: 'Sleep for milliseconds' },
    { name: 'exit', detail: '(code?) → void', desc: 'Exit program' },
    { name: 'assert', detail: '(condition, msg?) → void', desc: 'Assert condition' },
    { name: 'HashMap', detail: '() → object', desc: 'Create hash map' },
    { name: 'Array', detail: '(...items) → array', desc: 'Create array' },
    { name: 'download', detail: '(url, savePath) → bool', desc: 'Download file from URL (requires net.download permission)' },
    { name: 'run', detail: '(filePath) → string', desc: 'Execute a file and return output (requires file.execute permission)' },
    { name: 'open', detail: '(filePath) → bool', desc: 'Open file with system default app (requires file.execute permission)' },
    { name: 'exec', detail: '(command) → string', desc: 'Execute system command and return output' },
];

// Keywords for completion
const KEYWORDS = [
    'var', 'let', 'const', 'func', 'function', 'class', 'extends', 'constructor',
    'new', 'this', 'super', 'if', 'else', 'elseif', 'while', 'for', 'foreach',
    'return', 'break', 'continue', 'switch', 'case', 'default', 'try', 'catch',
    'throw', 'finally', 'forever', 'in', 'import', 'module', 'enum', 'static',
    'private', 'public', 'instance', 'runtime', 'modify', 'delete', 'and', 'or', 'not',
    'true', 'false', 'null', 'none'
];

// Settings keys and their valid values (for <settings:> and .vconf autocomplete)
const SETTINGS_KEYS = {
    commentMode: {
        values: ['versscript', 'javascript', 'python', 'lua', 'c', 'hash'],
        desc: 'Comment syntax mode (§, //, #, --)'
    },
    CommentMode: {
        values: ['versscript', 'javascript', 'python', 'lua', 'c', 'hash'],
        desc: 'Comment syntax mode (case-insensitive alias)'
    },
    strictMode: {
        values: ['true', 'false'],
        desc: 'Enable strict type checking'
    },
    devMode: {
        values: ['true', 'false'],
        desc: 'Enable development mode (extra logging)'
    },
    runtime: {
        values: ['mutable', 'locked'],
        desc: 'Whether the runtime can be modified at runtime'
    },
    functions: {
        values: ['mutable', 'immutable'],
        desc: 'Whether functions can be redefined'
    },
    ram: {
        values: ['64', '128', '256', '512', '1024'],
        desc: 'Memory limit in MB for ram module'
    },
    instances: {
        values: ['single', 'parallel'],
        desc: 'Instance execution mode'
    },
    maxIterations: {
        values: ['100000', '1000000', '5000000', '10000000'],
        desc: 'Loop iteration safety limit'
    },
    SecurityMode: {
        values: ['Normal', 'Strict'],
        desc: 'Security enforcement level'
    },
    profile: {
        values: ['dev', 'development', 'server', 'secure', 'production'],
        desc: 'Apply a preset profile'
    },
    Permissions: {
        values: ['allow *', 'deny *', 'file.read', 'file.write', 'file.execute', 'net.http', 'net.tcp', 'net.download', 'process.exec', 'process.spawn', 'window', 'clipboard', 'discord'],
        desc: 'Permission grants (space-separated list)'
    }
};

// Vconf block names for autocomplete
const VCONF_BLOCKS = {
    performance: {
        keys: { monitor: ['true', 'false'], maxIterations: ['1000000', '5000000', '10000000'] },
        desc: 'Performance tuning settings'
    },
    network: {
        keys: { tcp: ['true', 'false'], timeout: ['5000', '10000', '30000', '60000'] },
        desc: 'Network configuration'
    },
    database: {
        keys: { host: ['localhost'], port: ['5432', '3306', '27017'], name: [] },
        desc: 'Database connection settings'
    },
    security: {
        keys: { mode: ['Normal', 'Strict'], sandbox: ['true', 'false'] },
        desc: 'Security settings'
    }
};

// ==================== Linter Engine ====================

// Determine the active comment style from settings blocks
function getCommentMode(text) {
    const m = text.match(/<settings:.*?commentMode\s*=\s*(\w+)/i);
    if (m) {
        const mode = m[1].toLowerCase();
        if (['javascript', 'c', 'java'].includes(mode)) return 'js';
        if (['python', 'hash'].includes(mode)) return 'hash';
        if (['lua'].includes(mode)) return 'lua';
    }
    return 'vs'; // default versscript (§)
}

// Build a mask: for each character, true = inside string or comment (skip linting)
function buildMask(text, commentMode) {
    const mask = new Uint8Array(text.length); // 0 = code, 1 = string, 2 = comment
    let i = 0;
    while (i < text.length) {
        const ch = text[i];
        const next = text[i + 1];
        // Block comments /* */
        if (ch === '/' && next === '*') {
            mask[i] = 2; mask[i + 1] = 2; i += 2;
            while (i < text.length) {
                if (text[i] === '*' && text[i + 1] === '/') { mask[i] = 2; mask[i + 1] = 2; i += 2; break; }
                mask[i] = 2; i++;
            }
            continue;
        }
        // Line comments
        if ((ch === '/' && next === '/') ||
            (ch === '#' && commentMode === 'hash') ||
            (ch === '-' && next === '-' && commentMode === 'lua') ||
            (ch === '§')) {
            while (i < text.length && text[i] !== '\n') { mask[i] = 2; i++; }
            continue;
        }
        // Strings
        if (ch === '"' || ch === "'" || ch === '`') {
            const quote = ch;
            mask[i] = 1; i++;
            while (i < text.length) {
                if (text[i] === '\\') { mask[i] = 1; i++; if (i < text.length) { mask[i] = 1; i++; } continue; }
                if (text[i] === quote) { mask[i] = 1; i++; break; }
                if (quote !== '`' && text[i] === '\n') break; // unterminated (non-template)
                mask[i] = 1; i++;
            }
            continue;
        }
        i++;
    }
    return mask;
}

// Check if a position is inside a string or comment
function isCode(mask, pos) { return pos < mask.length && mask[pos] === 0; }

function lintDocument(document) {
    const text = document.getText();
    const lines = text.split('\n');
    const commentMode = getCommentMode(text);
    const mask = buildMask(text, commentMode);
    const diagnostics = [];

    // Read lint configuration
    const config = vscode.workspace.getConfiguration('versscript.lint');
    if (config.get('enabled') === false) return diagnostics;
    const checkBrackets = config.get('bracketMatching', true);
    const checkUnusedImports = config.get('unusedImports', true);
    const checkUnusedVars = config.get('unusedVariables', true);
    const checkUnreachable = config.get('unreachableCode', true);
    const checkAssignCond = config.get('assignmentInCondition', true);
    const checkDuplicates = config.get('duplicateDeclarations', true);
    const checkSettings = config.get('settingsValidation', true);
    const nestingThreshold = config.get('deepNestingThreshold', 5);

    function addDiag(line, colStart, colEnd, msg, severity, code) {
        const diag = new vscode.Diagnostic(
            new vscode.Range(line, colStart, line, colEnd),
            msg, severity
        );
        if (code) diag.code = code;
        diag.source = 'versscript';
        diagnostics.push(diag);
    }

    const E = vscode.DiagnosticSeverity.Error;
    const W = vscode.DiagnosticSeverity.Warning;
    const I = vscode.DiagnosticSeverity.Information;
    const H = vscode.DiagnosticSeverity.Hint;

    // ---- 1. Bracket/Brace/Paren Matching ----
    if (!checkBrackets) { /* skip */ } else {
    const bracketStack = []; // { char, line, col, offset }
    const OPEN = { '(': ')', '[': ']', '{': '}' };
    const CLOSE = { ')': '(', ']': '[', '}': '{' };
    let offset = 0;
    for (let ln = 0; ln < lines.length; ln++) {
        for (let c = 0; c < lines[ln].length; c++) {
            const pos = offset + c;
            if (!isCode(mask, pos)) continue;
            const ch = lines[ln][c];
            if (OPEN[ch]) {
                bracketStack.push({ char: ch, line: ln, col: c, offset: pos });
            } else if (CLOSE[ch]) {
                if (bracketStack.length === 0) {
                    addDiag(ln, c, c + 1, `Unexpected '${ch}' — no matching '${CLOSE[ch]}'`, E, 'unmatched-bracket');
                } else {
                    const top = bracketStack[bracketStack.length - 1];
                    if (top.char !== CLOSE[ch]) {
                        addDiag(ln, c, c + 1, `Mismatched '${ch}' — expected '${OPEN[top.char]}' to close '${top.char}' from line ${top.line + 1}`, E, 'mismatched-bracket');
                        bracketStack.pop();
                    } else {
                        bracketStack.pop();
                    }
                }
            }
        }
        offset += lines[ln].length + 1; // +1 for \n
    }
    for (const b of bracketStack) {
        addDiag(b.line, b.col, b.col + 1, `Unclosed '${b.char}' — missing '${OPEN[b.char]}'`, E, 'unclosed-bracket');
    }
    } // end bracket matching

    // ---- 2. Unclosed Strings ----
    offset = 0;
    for (let ln = 0; ln < lines.length; ln++) {
        const line = lines[ln];
        for (let c = 0; c < line.length; c++) {
            const pos = offset + c;
            if (mask[pos] === 2) continue; // skip comments
            const ch = line[c];
            if ((ch === '"' || ch === "'") && mask[pos] === 1) {
                // Find end of string on this line
                let closed = false;
                for (let j = c + 1; j < line.length; j++) {
                    if (line[j] === '\\') { j++; continue; }
                    if (line[j] === ch) { closed = true; c = j; break; }
                }
                if (!closed) {
                    addDiag(ln, c, line.length, `Unterminated string — missing closing ${ch === '"' ? 'double' : 'single'} quote`, E, 'unclosed-string');
                }
            }
        }
        offset += line.length + 1;
    }

    // ---- 3. Track Declarations, Imports, and Usage ----
    const declaredVars = new Map(); // name -> { line, col, used: bool, kind: 'var'|'let'|'const'|'func'|'param' }
    const importedModules = new Map(); // name -> { line, col, used: bool, alias?: string }
    const usedIdentifiers = new Set();
    const funcNames = new Map(); // name -> [{ line, col }]

    offset = 0;
    for (let ln = 0; ln < lines.length; ln++) {
        const line = lines[ln];
        const trimmed = line.trim();

        // Skip lines fully in comments/strings
        let lineStart = offset;
        let allMasked = true;
        for (let c = 0; c < line.length; c++) {
            if (isCode(mask, lineStart + c) && line[c].trim()) { allMasked = false; break; }
        }
        if (allMasked && trimmed.length > 0) { offset += line.length + 1; continue; }

        // --- Imports ---
        const importMatch = trimmed.match(/^import\s+(module:)?(\w+)(?:\s+-as\s+(\w+))?/);
        if (importMatch && isCode(mask, lineStart + line.indexOf('import'))) {
            const modName = importMatch[2];
            const alias = importMatch[3] || modName;
            const col = line.indexOf(modName, line.indexOf('import') + 6);
            if (!importedModules.has(alias)) {
                importedModules.set(alias, { line: ln, col, used: false, module: modName });
            }
        }

        // --- Community imports ---
        const communityMatch = trimmed.match(/^import\s+@(\w+):(\w+)(?:\s+-as\s+(\w+))?/);
        if (communityMatch && isCode(mask, lineStart + line.indexOf('import'))) {
            const alias = communityMatch[3] || communityMatch[2];
            const col = line.indexOf('@');
            if (!importedModules.has(alias)) {
                importedModules.set(alias, { line: ln, col, used: false, module: communityMatch[2] });
            }
        }

        // --- Variable declarations ---
        const declRe = /\b(var|let|const)\s+(\w+)/g;
        let dm;
        while ((dm = declRe.exec(line)) !== null) {
            if (!isCode(mask, lineStart + dm.index)) continue;
            const kind = dm[1];
            const name = dm[2];
            const col = dm.index + dm[0].indexOf(name);
            if (checkDuplicates && declaredVars.has(name)) {
                const prev = declaredVars.get(name);
                if (prev.kind !== 'param') {
                    addDiag(ln, col, col + name.length, `'${name}' is already declared (line ${prev.line + 1})`, W, 'duplicate-declaration');
                }
            }
            declaredVars.set(name, { line: ln, col, used: false, kind });
        }

        // --- Function declarations ---
        const funcRe = /\b(?:func|function)\s+(\w+)/g;
        let fm;
        while ((fm = funcRe.exec(line)) !== null) {
            if (!isCode(mask, lineStart + fm.index)) continue;
            const name = fm[1];
            const col = fm.index + fm[0].indexOf(name);
            if (funcNames.has(name)) {
                funcNames.get(name).push({ line: ln, col });
            } else {
                funcNames.set(name, [{ line: ln, col }]);
            }
            declaredVars.set(name, { line: ln, col, used: false, kind: 'func' });
        }

        // --- Require declarations ---
        const reqMatch = line.match(/\b(var|let|const)\s+(\w+)\s*=\s*require\s*\(/);
        if (reqMatch && isCode(mask, lineStart + line.indexOf(reqMatch[0]))) {
            const rName = reqMatch[2];
            const rCol = line.indexOf(rName);
            importedModules.set(rName, { line: ln, col: rCol, used: false, module: rName });
        }

        // --- Collect used identifiers ---
        const identRe = /\b([a-zA-Z_]\w*)\b/g;
        let im;
        while ((im = identRe.exec(line)) !== null) {
            if (!isCode(mask, lineStart + im.index)) continue;
            usedIdentifiers.add(im[1]);
        }

        offset += line.length + 1;
    }

    // ---- 4. Unused Imports ----
    if (checkUnusedImports)
    for (const [alias, info] of importedModules) {
        // Check if the module name is used anywhere in code besides the import line
        let found = false;
        offset = 0;
        for (let ln = 0; ln < lines.length; ln++) {
            if (ln === info.line) { offset += lines[ln].length + 1; continue; }
            const re = new RegExp(`\\b${alias}\\b`);
            const m = lines[ln].match(re);
            if (m) {
                const pos = offset + lines[ln].indexOf(m[0]);
                if (isCode(mask, pos)) { found = true; break; }
            }
            offset += lines[ln].length + 1;
        }
        if (!found) {
            addDiag(info.line, info.col, info.col + alias.length, `'${alias}' is imported but never used`, W, 'unused-import');
        }
    }

    // ---- 5. Unused Variables (only in small-medium files to avoid noise) ----
    if (checkUnusedVars && lines.length < 2000) {
        for (const [name, info] of declaredVars) {
            if (info.kind === 'func') continue; // functions checked separately
            if (name.startsWith('_')) continue; // underscore prefix = intentionally unused
            // Count usages outside declaration line
            let usageCount = 0;
            offset = 0;
            for (let ln = 0; ln < lines.length; ln++) {
                if (ln === info.line) { offset += lines[ln].length + 1; continue; }
                const re = new RegExp(`\\b${name}\\b`, 'g');
                let m;
                while ((m = re.exec(lines[ln])) !== null) {
                    if (isCode(mask, offset + m.index)) { usageCount++; break; }
                }
                if (usageCount > 0) break;
                offset += lines[ln].length + 1;
            }
            if (usageCount === 0) {
                addDiag(info.line, info.col, info.col + name.length, `'${name}' is declared but never used`, H, 'unused-variable');
            }
        }
    }

    // ---- 6. Duplicate Function Declarations ----
    if (checkDuplicates)
    for (const [name, locs] of funcNames) {
        if (locs.length > 1) {
            for (let i = 1; i < locs.length; i++) {
                addDiag(locs[i].line, locs[i].col, locs[i].col + name.length,
                    `Function '${name}' is already defined (line ${locs[0].line + 1})`, W, 'duplicate-function');
            }
        }
    }

    // ---- 7. Line-by-line Checks ----
    offset = 0;
    let braceDepth = 0;
    let afterReturn = false;
    let returnLine = -1;
    for (let ln = 0; ln < lines.length; ln++) {
        const line = lines[ln];
        const trimmed = line.trim();

        // Track brace depth for unreachable check
        for (let c = 0; c < line.length; c++) {
            if (!isCode(mask, offset + c)) continue;
            if (line[c] === '{') { braceDepth++; afterReturn = false; }
            if (line[c] === '}') { braceDepth--; afterReturn = false; }
        }

        // Skip masked lines
        let hasCode = false;
        for (let c = 0; c < line.length; c++) {
            if (isCode(mask, offset + c) && line[c].trim()) { hasCode = true; break; }
        }
        if (!hasCode) {
            offset += line.length + 1;
            continue;
        }

        // --- Unreachable code after return/break/continue/throw ---
        if (checkUnreachable && afterReturn && trimmed && !trimmed.startsWith('}') && !trimmed.startsWith('//') &&
            !trimmed.startsWith('#') && !trimmed.startsWith('§') && !trimmed.startsWith('/*') &&
            !trimmed.startsWith('case ') && !trimmed.startsWith('default') &&
            !trimmed.startsWith('catch') && !trimmed.startsWith('finally') &&
            !trimmed.startsWith('else') && !trimmed.startsWith('elseif')) {
            addDiag(ln, 0, line.length, 'Unreachable code after return/break/continue/throw', W, 'unreachable-code');
        }

        // Check for return/break/continue/throw at statement level
        const retMatch = trimmed.match(/^(return|break|continue|throw)\b/);
        if (retMatch) {
            const rIdx = line.indexOf(retMatch[0]);
            if (isCode(mask, offset + rIdx)) {
                afterReturn = true;
                returnLine = ln;
            }
        } else if (trimmed && !trimmed.startsWith('}')) {
            afterReturn = false;
        }

        // --- a. === or !== usage ---
        let eqIdx = line.indexOf('===');
        if (eqIdx >= 0 && isCode(mask, offset + eqIdx)) {
            addDiag(ln, eqIdx, eqIdx + 3, "Versscript uses '==' for equality, not '==='", I, 'strict-equality');
        }
        let neqIdx = line.indexOf('!==');
        if (neqIdx >= 0 && isCode(mask, offset + neqIdx)) {
            addDiag(ln, neqIdx, neqIdx + 3, "Versscript uses '!=' for inequality, not '!=='", I, 'strict-inequality');
        }

        // --- b. Assignment in condition ---
        if (checkAssignCond) {
        const condMatch = trimmed.match(/^(if|while|elseif)\s*\(/);
        if (condMatch) {
            const condStart = line.indexOf(condMatch[0]);
            // Find the opening paren, scan for = but not == or != or <= or >= or =>
            let parenDepth = 0;
            let inCond = false;
            for (let c = condStart; c < line.length; c++) {
                if (!isCode(mask, offset + c)) continue;
                if (line[c] === '(') { parenDepth++; inCond = true; }
                else if (line[c] === ')') { parenDepth--; if (parenDepth === 0) break; }
                else if (inCond && parenDepth === 1 && line[c] === '=') {
                    const prev = c > 0 ? line[c - 1] : '';
                    const next = c < line.length - 1 ? line[c + 1] : '';
                    if (next !== '=' && prev !== '!' && prev !== '<' && prev !== '>' && prev !== '=' && next !== '>') {
                        addDiag(ln, c, c + 1, `Possible accidental assignment in condition — use '==' for comparison`, W, 'assignment-in-condition');
                    }
                }
            }
        }
        } // end assignment-in-condition check

        // --- c. Empty catch block ---
        if (trimmed.match(/^catch\s*\(?\w*\)?\s*\{\s*\}\s*$/)) {
            const catchCol = line.indexOf('catch');
            addDiag(ln, catchCol, catchCol + 5, 'Empty catch block — errors will be silently ignored', W, 'empty-catch');
        }

        // --- d. Settings validation ---
        if (checkSettings) {
        const settingsMatch = trimmed.match(/^<settings:\s*(.+?)>/);
        if (settingsMatch) {
            const pairs = settingsMatch[1].split(',').map(s => s.trim());
            for (const pair of pairs) {
                const kv = pair.match(/(\w+)\s*=\s*(\w+)/);
                if (kv) {
                    const key = kv[1];
                    const val = kv[2];
                    if (!SETTINGS_KEYS[key]) {
                        const col = line.indexOf(key);
                        addDiag(ln, col, col + key.length, `Unknown setting '${key}'`, W, 'unknown-setting');
                    } else if (!SETTINGS_KEYS[key].values.includes(val)) {
                        const col = line.indexOf(val, line.indexOf('='));
                        addDiag(ln, col, col + val.length,
                            `Invalid value '${val}' for setting '${key}' — expected: ${SETTINGS_KEYS[key].values.join(', ')}`, W, 'invalid-setting-value');
                    }
                }
            }
        }
        } // end settings validation

        // --- e. Suspicious patterns ---
        // console.log (likely leftover from debugging)
        if (trimmed.match(/\bconsole\.log\b/) && isCode(mask, offset + line.indexOf('console'))) {
            const col = line.indexOf('console');
            addDiag(ln, col, col + 11, "'console.log' is not a Versscript builtin — use 'println()' instead", I, 'wrong-print');
        }

        // var without initialization in a loop body (potential issue)
        // (skip — too many false positives)

        // --- f. import without module name ---
        if (trimmed.match(/^import\s*$/) && isCode(mask, offset + line.indexOf('import'))) {
            addDiag(ln, line.indexOf('import'), line.indexOf('import') + 6, "'import' statement is missing a module name", E, 'empty-import');
        }

        // --- g. Semicolons after block-start keywords ---
        const blockSemiMatch = trimmed.match(/^(if|else|elseif|while|for|foreach|func|function|class|try|catch|finally|switch)\s*.*;\s*$/);
        if (blockSemiMatch && !trimmed.includes('{')) {
            const kw = blockSemiMatch[1];
            if (!['return', 'break', 'continue', 'throw'].includes(kw)) {
                // Check if it's a one-liner (has both statement and semicolon, no brace)
                // Only warn if it looks like a block keyword followed by condition and semicolon
                if (trimmed.match(/^(if|while|for|foreach)\s*\(.*\)\s*;\s*$/)) {
                    const col = line.lastIndexOf(';');
                    addDiag(ln, col, col + 1, `Suspicious semicolon after '${kw}' — this creates an empty body`, W, 'empty-body-semi');
                }
            }
        }

        // --- h. Deeply nested code (> threshold levels) ---
        if (nestingThreshold > 0 && braceDepth > nestingThreshold && trimmed && !trimmed.startsWith('}') && !trimmed.startsWith('//')) {
            // Only report once per nesting group
            if (trimmed.match(/^(if|while|for|foreach|func|function)\b/)) {
                addDiag(ln, 0, line.length, `Deeply nested code (${braceDepth} levels) — consider refactoring`, H, 'deep-nesting');
            }
        }

        // --- i. require() with missing path ---
        const reqBad = trimmed.match(/\brequire\s*\(\s*\)/);
        if (reqBad && isCode(mask, offset + line.indexOf('require'))) {
            const col = line.indexOf('require');
            addDiag(ln, col, col + 9, "'require()' is missing a module path", E, 'empty-require');
        }

        // --- j. Unused expression (standalone literal or identifier) ---
        if (trimmed.match(/^\d+\.?\d*\s*$/) && isCode(mask, offset + line.search(/\S/))) {
            addDiag(ln, 0, line.length, 'Standalone number expression has no effect', W, 'no-effect');
        }
        if (trimmed.match(/^"[^"]*"\s*$/) && isCode(mask, offset + line.search(/\S/))) {
            addDiag(ln, 0, line.length, 'Standalone string expression has no effect', W, 'no-effect');
        }

        offset += line.length + 1;
    }

    return diagnostics;
}

function activate(context) {
    // ==================== Diagnostics ====================
    const diagnosticCollection = vscode.languages.createDiagnosticCollection('versscript');
    context.subscriptions.push(diagnosticCollection);

    // External check via verss binary (deep syntax/semantic check)
    function runExternalCheck(document) {
        if (document.languageId !== 'versscript') return;
        const config = vscode.workspace.getConfiguration('versscript.lint');
        if (config.get('externalCheck') === false) return;
        const filePath = document.fileName;
        const { execFile } = require('child_process');
        const verssPath = vscode.workspace.getConfiguration('versscript').get('executablePath', 'verss');

        execFile(verssPath, ['check', filePath], { timeout: 10000 }, (error, stdout, stderr) => {
            if (error && error.code === 'ENOENT') return; // verss not found — skip

            // Merge with inline lint results
            const inlineDiags = lintDocument(document);

            if (error) {
                const output = stderr || stdout || '';
                const clean = output.replace(/\x1b\[[0-9;]*m/g, '');
                // Parse multiple errors from output
                const errorLines = clean.split('\n');
                for (const eLine of errorLines) {
                    const match = eLine.match(/(?:SyntaxError|TypeError|ReferenceError|Error):\s*(.+?)\s+at\s+.+:(\d+):(\d+)/);
                    if (match) {
                        const message = match[1];
                        const line = Math.max(0, parseInt(match[2]) - 1);
                        const col = Math.max(0, parseInt(match[3]) - 1);
                        const range = new vscode.Range(line, col, line, col + 1);
                        const diag = new vscode.Diagnostic(range, message, vscode.DiagnosticSeverity.Error);
                        diag.source = 'verss';
                        inlineDiags.push(diag);
                    }
                }
                if (inlineDiags.filter(d => d.source === 'verss').length === 0 && error.code !== 0) {
                    const cleanMsg = clean.trim().split('\n')[0] || 'Syntax error';
                    if (cleanMsg && cleanMsg !== 'Syntax error') {
                        const diag = new vscode.Diagnostic(new vscode.Range(0, 0, 0, 1), cleanMsg, vscode.DiagnosticSeverity.Error);
                        diag.source = 'verss';
                        inlineDiags.push(diag);
                    }
                }
            }

            diagnosticCollection.set(document.uri, inlineDiags);
        });
    }

    // Inline lint (runs instantly, no binary needed)
    function runInlineLint(document) {
        if (document.languageId !== 'versscript') return;
        const diags = lintDocument(document);
        diagnosticCollection.set(document.uri, diags);
    }

    // Run on open
    if (vscode.window.activeTextEditor) {
        runInlineLint(vscode.window.activeTextEditor.document);
        runExternalCheck(vscode.window.activeTextEditor.document);
    }

    // Run on save — full check (inline + external)
    context.subscriptions.push(
        vscode.workspace.onDidSaveTextDocument(doc => {
            runInlineLint(doc);
            runExternalCheck(doc);
        })
    );

    // Run on open/switch
    context.subscriptions.push(
        vscode.workspace.onDidOpenTextDocument(doc => {
            runInlineLint(doc);
            runExternalCheck(doc);
        })
    );

    // Run inline lint on edit (debounced 300ms for real-time feedback)
    let lintTimer = null;
    context.subscriptions.push(
        vscode.workspace.onDidChangeTextDocument(e => {
            if (e.document.languageId !== 'versscript') return;
            if (lintTimer) clearTimeout(lintTimer);
            lintTimer = setTimeout(() => runInlineLint(e.document), 300);
        })
    );

    // Clear diagnostics when file is closed
    context.subscriptions.push(
        vscode.workspace.onDidCloseTextDocument(doc => diagnosticCollection.delete(doc.uri))
    );

    // ==================== Code Actions (Quick Fixes) ====================
    const codeActionProvider = vscode.languages.registerCodeActionsProvider('versscript', {
        provideCodeActions(document, range, context) {
            const actions = [];
            for (const diag of context.diagnostics) {
                if (diag.source !== 'versscript') continue;

                // Fix === to ==
                if (diag.code === 'strict-equality') {
                    const fix = new vscode.CodeAction("Replace '===' with '=='", vscode.CodeActionKind.QuickFix);
                    fix.edit = new vscode.WorkspaceEdit();
                    fix.edit.replace(document.uri, diag.range, '==');
                    fix.diagnostics = [diag];
                    fix.isPreferred = true;
                    actions.push(fix);
                }

                // Fix !== to !=
                if (diag.code === 'strict-inequality') {
                    const fix = new vscode.CodeAction("Replace '!==' with '!='", vscode.CodeActionKind.QuickFix);
                    fix.edit = new vscode.WorkspaceEdit();
                    fix.edit.replace(document.uri, diag.range, '!=');
                    fix.diagnostics = [diag];
                    fix.isPreferred = true;
                    actions.push(fix);
                }

                // Remove unused import
                if (diag.code === 'unused-import') {
                    const fix = new vscode.CodeAction('Remove unused import', vscode.CodeActionKind.QuickFix);
                    fix.edit = new vscode.WorkspaceEdit();
                    const line = diag.range.start.line;
                    const fullLine = new vscode.Range(line, 0, line + 1, 0);
                    fix.edit.delete(document.uri, fullLine);
                    fix.diagnostics = [diag];
                    actions.push(fix);
                }

                // Prefix unused variable with _
                if (diag.code === 'unused-variable') {
                    const varName = document.getText(diag.range);
                    const fix = new vscode.CodeAction(`Prefix with _ to mark as intentionally unused`, vscode.CodeActionKind.QuickFix);
                    fix.edit = new vscode.WorkspaceEdit();
                    fix.edit.replace(document.uri, diag.range, '_' + varName);
                    fix.diagnostics = [diag];
                    actions.push(fix);
                }

                // Remove unreachable code
                if (diag.code === 'unreachable-code') {
                    const fix = new vscode.CodeAction('Remove unreachable code', vscode.CodeActionKind.QuickFix);
                    fix.edit = new vscode.WorkspaceEdit();
                    const line = diag.range.start.line;
                    const fullLine = new vscode.Range(line, 0, line + 1, 0);
                    fix.edit.delete(document.uri, fullLine);
                    fix.diagnostics = [diag];
                    actions.push(fix);
                }

                // Fix console.log to println
                if (diag.code === 'wrong-print') {
                    const line = document.lineAt(diag.range.start.line).text;
                    const clMatch = line.match(/console\.log\s*\((.+)\)/);
                    if (clMatch) {
                        const fix = new vscode.CodeAction("Replace with 'println()'", vscode.CodeActionKind.QuickFix);
                        fix.edit = new vscode.WorkspaceEdit();
                        const startCol = line.indexOf('console.log');
                        const endCol = line.indexOf(')', startCol) + 1;
                        fix.edit.replace(document.uri, new vscode.Range(diag.range.start.line, startCol, diag.range.start.line, endCol),
                            'println(' + clMatch[1] + ')');
                        fix.diagnostics = [diag];
                        fix.isPreferred = true;
                        actions.push(fix);
                    }
                }

                // Fix assignment in condition
                if (diag.code === 'assignment-in-condition') {
                    const fix = new vscode.CodeAction("Change '=' to '==' for comparison", vscode.CodeActionKind.QuickFix);
                    fix.edit = new vscode.WorkspaceEdit();
                    fix.edit.replace(document.uri, diag.range, '==');
                    fix.diagnostics = [diag];
                    fix.isPreferred = true;
                    actions.push(fix);
                }

                // Remove empty semicolon body
                if (diag.code === 'empty-body-semi') {
                    const fix = new vscode.CodeAction('Remove semicolon', vscode.CodeActionKind.QuickFix);
                    fix.edit = new vscode.WorkspaceEdit();
                    fix.edit.replace(document.uri, diag.range, '');
                    fix.diagnostics = [diag];
                    actions.push(fix);
                }
            }
            return actions;
        }
    }, { providedCodeActionKinds: [vscode.CodeActionKind.QuickFix] });

    context.subscriptions.push(codeActionProvider);

    // =========================================================
    // Custom Module Parsing & Object Property Inference
    // =========================================================

    const _moduleCache = new Map(); // filePath -> { mtime, data }

    /**
     * Parse a .vs module file for exports and doc comments.
     * Understands: __meta__ objects, /// doc comments, exports.X, top-level func/var declarations.
     * Returns: { desc: string, members: { name: { kind, detail, desc } } }
     */
    function parseModuleFile(filePath) {
        const fs = require('fs');
        const path = require('path');
        try {
            const stat = fs.statSync(filePath);
            const cached = _moduleCache.get(filePath);
            if (cached && cached.mtime >= stat.mtimeMs) return cached.data;

            const content = fs.readFileSync(filePath, 'utf-8');
            const lines = content.split('\n');
            const result = { desc: '', members: {} };

            // 1. Try to parse __meta__ variable
            const metaMatch = content.match(/var\s+__meta__\s*=\s*\{([\s\S]*?)\n\}/);
            if (metaMatch) {
                try {
                    const metaStr = '{' + metaMatch[1] + '\n}';
                    // Simple approach: extract description and exports from __meta__
                    const descMatch = metaStr.match(/description\s*:\s*"([^"]*)"/);
                    if (descMatch) result.desc = descMatch[1];
                    // Extract export entries
                    const exportsMatch = metaStr.match(/exports\s*:\s*\{([\s\S]*?)\n\s*\}/);
                    if (exportsMatch) {
                        const exBlock = exportsMatch[1];
                        const entryPattern = /(\w+)\s*:\s*\{([^}]*)\}/g;
                        let em;
                        while ((em = entryPattern.exec(exBlock)) !== null) {
                            const eName = em[1];
                            const eBody = em[2];
                            const eType = (eBody.match(/type\s*:\s*"(\w+)"/) || [])[1] || 'variable';
                            const eParams = (eBody.match(/params\s*:\s*"([^"]*)"/) || [])[1] || '';
                            const eReturns = (eBody.match(/returns\s*:\s*"([^"]*)"/) || [])[1] || '';
                            const eDesc = (eBody.match(/desc\s*:\s*"([^"]*)"/) || [])[1] || '';
                            result.members[eName] = {
                                kind: eType === 'function' ? 'function' : (eType === 'constant' ? 'constant' : 'variable'),
                                detail: eType === 'function' ? (eParams ? `${eParams} → ${eReturns || 'any'}` : '(...)') : (eReturns || 'any'),
                                desc: eDesc
                            };
                        }
                    }
                } catch (e) { /* meta parse failed, continue with doc comments */ }
            }

            // 2. Parse /// doc comments and declarations
            let docBuffer = [];
            const exportedNames = new Set();

            for (let i = 0; i < lines.length; i++) {
                const line = lines[i].trim();

                if (line.startsWith('///')) {
                    docBuffer.push(line.substring(3).trim());
                    continue;
                }

                // Track exports.X = Y
                const exportMatch = line.match(/^exports\.(\w+)\s*=/);
                if (exportMatch) {
                    exportedNames.add(exportMatch[1]);
                    if (!result.members[exportMatch[1]]) {
                        const doc = docBuffer.filter(l => !l.startsWith('@')).join(' ');
                        const paramLines = docBuffer.filter(l => l.startsWith('@param'));
                        const returnLine = docBuffer.find(l => l.startsWith('@returns'));
                        result.members[exportMatch[1]] = {
                            kind: 'variable',
                            detail: 'any',
                            desc: doc || ''
                        };
                    }
                    docBuffer = [];
                    continue;
                }

                // func declarations
                const funcMatch = line.match(/^(?:func|function)\s+(\w+)\s*\(([^)]*)\)/);
                if (funcMatch) {
                    const name = funcMatch[1];
                    if (!name.startsWith('_') && !result.members[name]) {
                        const doc = docBuffer.filter(l => !l.startsWith('@')).join(' ');
                        const returnLine = docBuffer.find(l => l.startsWith('@returns'));
                        const retType = returnLine ? returnLine.replace(/@returns\s*/, '').split('—')[0].trim() : 'any';
                        const params = funcMatch[2].trim();
                        result.members[name] = {
                            kind: 'function',
                            detail: `(${params}) → ${retType}`,
                            desc: doc || ''
                        };
                    }
                    docBuffer = [];
                    continue;
                }

                // var/let/const declarations
                const varMatch = line.match(/^(?:var|let|const)\s+(\w+)/);
                if (varMatch) {
                    const name = varMatch[1];
                    if (!name.startsWith('_') && name !== '__meta__' && !result.members[name]) {
                        const doc = docBuffer.filter(l => !l.startsWith('@')).join(' ');
                        const isConst = name === name.toUpperCase();
                        result.members[name] = {
                            kind: isConst ? 'constant' : 'variable',
                            detail: 'any',
                            desc: doc || ''
                        };
                    }
                    docBuffer = [];
                    continue;
                }

                if (line !== '' && !line.startsWith('//')) {
                    docBuffer = [];
                }
            }

            // If exports.X entries found, keep only exported names (unless __meta__ already populated)
            if (exportedNames.size > 0 && !metaMatch) {
                const filtered = {};
                for (const eName of exportedNames) {
                    if (result.members[eName]) filtered[eName] = result.members[eName];
                }
                result.members = filtered;
            }

            _moduleCache.set(filePath, { mtime: stat.mtimeMs, data: result });
            return result;
        } catch (e) {
            return null;
        }
    }

    /**
     * Resolve custom modules imported/required in a document.
     * Returns: Map<aliasName, { desc, members }> 
     */
    function resolveCustomModules(document) {
        const fs = require('fs');
        const path = require('path');
        const text = document.getText();
        const docDir = path.dirname(document.uri.fsPath);
        const result = new Map();

        // Pattern 1: var X = require("path")
        const requirePattern = /(?:var|let|const)\s+(\w+)\s*=\s*require\s*\(\s*"([^"]+)"\s*\)/g;
        let rm;
        while ((rm = requirePattern.exec(text)) !== null) {
            const alias = rm[1];
            const reqPath = rm[2];
            if (MODULES[reqPath]) continue; // Skip builtin modules

            const resolved = _resolveModulePath(docDir, reqPath);
            if (resolved) {
                const mod = parseModuleFile(resolved);
                if (mod) result.set(alias, mod);
            }
        }

        // Pattern 2: import moduleName (non-builtin)
        const importPattern = /import\s+(?:module:)?(\w+)(?:\s+-as\s+(\w+))?/g;
        let im;
        while ((im = importPattern.exec(text)) !== null) {
            const modName = im[1];
            const alias = im[2] || modName;
            if (MODULES[modName]) continue; // Skip known modules

            const resolved = _resolveNativeModulePath(modName);
            if (resolved) {
                const mod = parseModuleFile(resolved);
                if (mod) result.set(alias, mod);
            }
        }

        return result;
    }

    /**
     * Resolve a require() path to an absolute file path.
     */
    function _resolveModulePath(fromDir, reqPath) {
        const fs = require('fs');
        const path = require('path');

        // Relative path
        if (reqPath.startsWith('./') || reqPath.startsWith('../')) {
            const candidates = [
                path.join(fromDir, reqPath + '.vs'),
                path.join(fromDir, reqPath + '.verss'),
                path.join(fromDir, reqPath, 'main.vs'),
                path.join(fromDir, reqPath, 'index.vs')
            ];
            for (const c of candidates) {
                if (fs.existsSync(c)) return c;
            }
            return null;
        }

        // Bare name — check native modules
        return _resolveNativeModulePath(reqPath);
    }

    /**
     * Resolve a native module name to its file path.
     * Searches workspace folders for vsnativemodules/ and src/vsnativemodules/
     */
    function _resolveNativeModulePath(name) {
        const fs = require('fs');
        const path = require('path');
        const folders = vscode.workspace.workspaceFolders || [];

        for (const folder of folders) {
            const searchDirs = [
                path.join(folder.uri.fsPath, 'src', 'vsnativemodules'),
                path.join(folder.uri.fsPath, 'vsnativemodules'),
                path.join(folder.uri.fsPath, 'build', 'vsnativemodules')
            ];
            for (const dir of searchDirs) {
                const candidates = [
                    path.join(dir, name + '.vs'),
                    path.join(dir, name + '.verss'),
                    path.join(dir, name, 'main.vs'),
                    path.join(dir, name, 'index.vs'),
                    path.join(dir, name, 'main.verss'),
                    path.join(dir, name, 'index.verss')
                ];
                for (const c of candidates) {
                    if (fs.existsSync(c)) return c;
                }
            }
        }
        return null;
    }

    /**
     * Infer object properties from the document for a given variable name.
     * Tracks: object literals, property assignments, json.parse results.
     */
    function getObjectProperties(document, varName) {
        const text = document.getText();
        const props = new Map(); // name -> desc

        // 1. Object literal: var X = { key1: ..., key2: ... }
        const litPattern = new RegExp(`(?:var|let|const)\\s+${varName}\\s*=\\s*\\{([^}]*)\\}`, 's');
        const litMatch = text.match(litPattern);
        if (litMatch) {
            const body = litMatch[1];
            const keyPattern = /(\w+)\s*:/g;
            let km;
            while ((km = keyPattern.exec(body)) !== null) {
                props.set(km[1], 'object property');
            }
        }

        // 2. Property assignments: X.key = ...
        const assignPattern = new RegExp(`${varName}\\.(\\w+)\\s*=`, 'g');
        let am;
        while ((am = assignPattern.exec(text)) !== null) {
            if (!props.has(am[1])) props.set(am[1], 'assigned property');
        }

        // 3. Property access patterns: X.key (used anywhere, suggests shape)
        const accessPattern = new RegExp(`${varName}\\.(\\w+)`, 'g');
        let acm;
        while ((acm = accessPattern.exec(text)) !== null) {
            if (!props.has(acm[1])) props.set(acm[1], 'used property');
        }

        // 4. Check if var comes from json.parse — look for doc comments about structure
        const jsonParsePattern = new RegExp(`(?:var|let|const)\\s+${varName}\\s*=\\s*json\\.parse`);
        if (jsonParsePattern.test(text)) {
            // Scan for all uses of varName.X in file for inference
            const usePattern = new RegExp(`(?<!\\.)\\b${varName}\\.(\\w+)`, 'g');
            let um;
            while ((um = usePattern.exec(text)) !== null) {
                if (!props.has(um[1])) props.set(um[1], 'json property (inferred)');
            }
        }

        return props;
    }

    // 1. Module member completion (after dot)
    const dotProvider = vscode.languages.registerCompletionItemProvider('versscript', {
        provideCompletionItems(document, position) {
            const linePrefix = document.lineAt(position).text.substring(0, position.character);
            const dotMatch = linePrefix.match(/(\w+)\.$/);
            if (!dotMatch) return undefined;

            const moduleName = dotMatch[1];

            // Check aliases in the document
            let resolvedModule = moduleName;
            const text = document.getText();
            const aliasMatch = text.match(new RegExp(`import\\s+(?:module:)?(\\w+)\\s+-as\\s+${moduleName}\\b`));
            if (aliasMatch) {
                resolvedModule = aliasMatch[1];
            }

            const items = [];

            // A. Check hardcoded MODULES
            const mod = MODULES[resolvedModule];
            if (mod) {
                for (const [name, info] of Object.entries(mod.members)) {
                    const item = new vscode.CompletionItem(name, 
                        info.kind === 'function' ? vscode.CompletionItemKind.Method : vscode.CompletionItemKind.Constant
                    );
                    item.detail = info.detail;
                    item.documentation = new vscode.MarkdownString(info.desc);
                    if (info.kind === 'function') {
                        item.insertText = new vscode.SnippetString(name + '($0)');
                    }
                    items.push(item);
                }
                return items;
            }

            // B. Check custom imported modules
            const customModules = resolveCustomModules(document);
            const customMod = customModules.get(moduleName);
            if (customMod) {
                for (const [name, info] of Object.entries(customMod.members)) {
                    const item = new vscode.CompletionItem(name,
                        info.kind === 'function' ? vscode.CompletionItemKind.Method :
                        info.kind === 'constant' ? vscode.CompletionItemKind.Constant :
                        vscode.CompletionItemKind.Property
                    );
                    item.detail = info.detail || '';
                    item.documentation = new vscode.MarkdownString(info.desc || '');
                    if (info.kind === 'function') {
                        item.insertText = new vscode.SnippetString(name + '($0)');
                    }
                    items.push(item);
                }
                return items;
            }

            // C. Check object properties (object literals, json.parse results, etc.)
            const objProps = getObjectProperties(document, moduleName);
            if (objProps.size > 0) {
                for (const [propName, propDesc] of objProps) {
                    const item = new vscode.CompletionItem(propName, vscode.CompletionItemKind.Property);
                    item.detail = propDesc;
                    items.push(item);
                }
                return items;
            }

            return undefined;
        }
    }, '.');

    // 2. Import module name completion
    const importProvider = vscode.languages.registerCompletionItemProvider('versscript', {
        provideCompletionItems(document, position) {
            const linePrefix = document.lineAt(position).text.substring(0, position.character);
            
            // After "import module:" — show module names immediately
            if (linePrefix.match(/import\s+module:\s*\w*$/)) {
                return MODULE_NAMES.map(name => {
                    const item = new vscode.CompletionItem(name, vscode.CompletionItemKind.Module);
                    const mod = MODULES[name];
                    if (mod) item.documentation = new vscode.MarkdownString(mod.desc);
                    // Replace any partial text after module:
                    const colonIdx = linePrefix.lastIndexOf(':');
                    const typed = linePrefix.substring(colonIdx + 1).trim();
                    if (typed.length > 0) {
                        item.range = new vscode.Range(
                            position.line, colonIdx + 1,
                            position.line, position.character
                        );
                    }
                    return item;
                });
            }
            
            // After "import " (simple form)
            if (linePrefix.match(/import\s+$/)) {
                const items = MODULE_NAMES.map(name => {
                    const item = new vscode.CompletionItem(name, vscode.CompletionItemKind.Module);
                    const mod = MODULES[name];
                    if (mod) item.documentation = new vscode.MarkdownString(mod.desc);
                    return item;
                });
                // Add "module:" option
                const modItem = new vscode.CompletionItem('module:', vscode.CompletionItemKind.Keyword);
                modItem.detail = 'Import with module: prefix';
                modItem.command = { command: 'editor.action.triggerSuggest', title: 'Re-trigger' };
                items.unshift(modItem);
                // Add "@" for community module
                const atItem = new vscode.CompletionItem('@', vscode.CompletionItemKind.Reference);
                atItem.detail = 'Import community module (@author:name)';
                atItem.insertText = '@';
                items.unshift(atItem);
                return items;
            }
            
            // After "import @author:" — suggest module names from vs_modules
            if (linePrefix.match(/import\s+@\w+:$/)) {
                const item = new vscode.CompletionItem('modulename', vscode.CompletionItemKind.Module);
                item.detail = 'Community module name';
                item.documentation = new vscode.MarkdownString('Replace with the actual module name from the community package');
                return [item];
            }

            return undefined;
        }
    }, ':', ' ');

    // 3. General completion (keywords, builtins, module names)
    const generalProvider = vscode.languages.registerCompletionItemProvider('versscript', {
        provideCompletionItems(document, position) {
            const linePrefix = document.lineAt(position).text.substring(0, position.character);
            // Don't suggest in strings or comments
            if (linePrefix.match(/["']/) || linePrefix.match(/\/\//) || linePrefix.match(/#/)) return undefined;
            // Don't suggest after dot (handled by dotProvider)
            if (linePrefix.match(/\.\w*$/)) return undefined;

            const items = [];

            // Keywords
            for (const kw of KEYWORDS) {
                const item = new vscode.CompletionItem(kw, vscode.CompletionItemKind.Keyword);
                items.push(item);
            }

            // Builtins
            for (const b of BUILTINS) {
                const item = new vscode.CompletionItem(b.name, vscode.CompletionItemKind.Function);
                item.detail = b.detail;
                item.documentation = new vscode.MarkdownString(b.desc);
                item.insertText = new vscode.SnippetString(b.name + '($0)');
                items.push(item);
            }

            // Module names
            for (const [name, mod] of Object.entries(MODULES)) {
                const item = new vscode.CompletionItem(name, vscode.CompletionItemKind.Module);
                item.documentation = new vscode.MarkdownString(mod.desc);
                items.push(item);
            }

            // Document symbols (variables and functions defined in file)
            const text = document.getText();
            const varMatches = text.matchAll(/\b(?:var|let|const)\s+(\w+)/g);
            const seen = new Set();
            for (const m of varMatches) {
                if (!seen.has(m[1])) {
                    seen.add(m[1]);
                    items.push(new vscode.CompletionItem(m[1], vscode.CompletionItemKind.Variable));
                }
            }
            const funcMatches = text.matchAll(/\b(?:func|function)\s+(\w+)/g);
            for (const m of funcMatches) {
                if (!seen.has(m[1])) {
                    seen.add(m[1]);
                    const item = new vscode.CompletionItem(m[1], vscode.CompletionItemKind.Function);
                    item.insertText = new vscode.SnippetString(m[1] + '($0)');
                    items.push(item);
                }
            }

            return items;
        }
    });

    // 4. Hover information
    const hoverProvider = vscode.languages.registerHoverProvider('versscript', {
        provideHover(document, position) {
            const range = document.getWordRangeAtPosition(position, /[\w.]+/);
            if (!range) return null;
            const word = document.getText(range);

            // Check module.member pattern
            const dotIdx = word.indexOf('.');
            if (dotIdx > 0) {
                const modName = word.substring(0, dotIdx);
                const memberName = word.substring(dotIdx + 1);

                // Resolve aliases
                let resolvedMod = modName;
                const text = document.getText();
                const aliasMatch = text.match(new RegExp(`import\\s+(?:module:)?(\\w+)\\s+-as\\s+${modName}\\b`));
                if (aliasMatch) resolvedMod = aliasMatch[1];

                // A. Check hardcoded MODULES
                const mod = MODULES[resolvedMod];
                if (mod && mod.members[memberName]) {
                    const m = mod.members[memberName];
                    const md = new vscode.MarkdownString();
                    md.appendCodeblock(`${resolvedMod}.${memberName}${m.detail}`, 'versscript');
                    md.appendText('\n' + m.desc);
                    return new vscode.Hover(md);
                }

                // B. Check custom modules
                const customModules = resolveCustomModules(document);
                const customMod = customModules.get(modName);
                if (customMod && customMod.members[memberName]) {
                    const cm = customMod.members[memberName];
                    const md = new vscode.MarkdownString();
                    md.appendCodeblock(`${modName}.${memberName}${cm.detail || ''}`, 'versscript');
                    if (cm.desc) md.appendText('\n' + cm.desc);
                    return new vscode.Hover(md);
                }

                // C. Check object properties
                const objProps = getObjectProperties(document, modName);
                if (objProps.has(memberName)) {
                    const md = new vscode.MarkdownString();
                    md.appendCodeblock(`${modName}.${memberName}`, 'versscript');
                    md.appendText('\n' + objProps.get(memberName));
                    return new vscode.Hover(md);
                }
            }

            // Check if it's a module name
            const mod = MODULES[word];
            if (mod) {
                const md = new vscode.MarkdownString();
                md.appendText(`**${word}** module\n\n${mod.desc}\n\nMembers: ${Object.keys(mod.members).join(', ')}`);
                return new vscode.Hover(md);
            }

            // Check custom modules by name
            const customModules = resolveCustomModules(document);
            const customMod = customModules.get(word);
            if (customMod) {
                const md = new vscode.MarkdownString();
                md.appendText(`**${word}** (custom module)\n\n${customMod.desc || ''}\n\nExports: ${Object.keys(customMod.members).join(', ')}`);
                return new vscode.Hover(md);
            }

            // Check builtins
            const builtin = BUILTINS.find(b => b.name === word);
            if (builtin) {
                const md = new vscode.MarkdownString();
                md.appendCodeblock(`${builtin.name}${builtin.detail}`, 'versscript');
                md.appendText('\n' + builtin.desc);
                return new vscode.Hover(md);
            }

            return null;
        }
    });

    // 5. Signature help
    const signatureProvider = vscode.languages.registerSignatureHelpProvider('versscript', {
        provideSignatureHelp(document, position) {
            const linePrefix = document.lineAt(position).text.substring(0, position.character);
            // Find the function call
            const match = linePrefix.match(/(\w+)\.(\w+)\s*\(/);
            if (!match) {
                // Check builtin function
                const builtinMatch = linePrefix.match(/(\w+)\s*\(/);
                if (builtinMatch) {
                    const builtin = BUILTINS.find(b => b.name === builtinMatch[1]);
                    if (builtin) {
                        const sig = new vscode.SignatureInformation(`${builtin.name}${builtin.detail}`, builtin.desc);
                        const help = new vscode.SignatureHelp();
                        help.signatures = [sig];
                        help.activeSignature = 0;
                        return help;
                    }
                }
                return null;
            }

            let resolvedMod = match[1];
            const text = document.getText();
            const aliasMatch = text.match(new RegExp(`import\\s+(?:module:)?(\\w+)\\s+-as\\s+${match[1]}\\b`));
            if (aliasMatch) resolvedMod = aliasMatch[1];

            // A. Check hardcoded MODULES
            const mod = MODULES[resolvedMod];
            if (mod && mod.members[match[2]]) {
                const m = mod.members[match[2]];
                if (m.kind === 'function') {
                    const sig = new vscode.SignatureInformation(`${resolvedMod}.${match[2]}${m.detail}`, m.desc);
                    const help = new vscode.SignatureHelp();
                    help.signatures = [sig];
                    help.activeSignature = 0;
                    return help;
                }
            }

            // B. Check custom modules
            const customModules = resolveCustomModules(document);
            const customMod = customModules.get(match[1]);
            if (customMod && customMod.members[match[2]]) {
                const cm = customMod.members[match[2]];
                if (cm.kind === 'function') {
                    const sig = new vscode.SignatureInformation(`${match[1]}.${match[2]}${cm.detail || '(...)'}`, cm.desc || '');
                    const help = new vscode.SignatureHelp();
                    help.signatures = [sig];
                    help.activeSignature = 0;
                    return help;
                }
            }

            return null;
        }
    }, '(', ',');

    context.subscriptions.push(dotProvider, importProvider, generalProvider, hoverProvider, signatureProvider);

    // ==================== Settings Autocomplete ====================

    // 6. Settings block completion (inside <settings: ...>)
    const settingsProvider = vscode.languages.registerCompletionItemProvider('versscript', {
        provideCompletionItems(document, position) {
            const line = document.lineAt(position).text;
            const prefix = line.substring(0, position.character);

            // Check if cursor is inside <settings: ...>
            if (!prefix.match(/<settings:\s*/i)) return undefined;

            // After = sign — suggest values
            const eqMatch = prefix.match(/<settings:.*?(\w+)\s*=\s*(\w*)$/i);
            if (eqMatch) {
                const key = eqMatch[1];
                const setting = SETTINGS_KEYS[key];
                if (setting && setting.values) {
                    return setting.values.map(v => {
                        const item = new vscode.CompletionItem(v, vscode.CompletionItemKind.Value);
                        item.detail = setting.desc;
                        return item;
                    });
                }
                return undefined;
            }

            // After comma or space — suggest setting keys
            if (prefix.match(/<settings:\s*\w*$|,\s*\w*$/i)) {
                return Object.entries(SETTINGS_KEYS).map(([key, info]) => {
                    const item = new vscode.CompletionItem(key, vscode.CompletionItemKind.Property);
                    item.detail = info.desc;
                    item.insertText = new vscode.SnippetString(key + '=${1:' + (info.values[0] || 'value') + '}');
                    item.documentation = new vscode.MarkdownString(
                        '**' + key + '**\n\n' + info.desc + '\n\nValues: `' + info.values.join('`, `') + '`'
                    );
                    return item;
                });
            }

            return undefined;
        }
    }, ' ', ',', ':');

    // 7. Vconf file completion (versscript.vconf, versscript.vsettings, config.vconf)
    const vconfProvider = vscode.languages.registerCompletionItemProvider(
        [{ pattern: '**/*.vconf' }, { pattern: '**/*.vsettings' }],
        {
            provideCompletionItems(document, position) {
                const line = document.lineAt(position).text;
                const prefix = line.substring(0, position.character).trim();

                // After = sign — suggest values for the key
                const eqMatch = prefix.match(/^(\w+)\s*=\s*(\w*)$/);
                if (eqMatch) {
                    const key = eqMatch[1];
                    const setting = SETTINGS_KEYS[key];
                    if (setting && setting.values) {
                        return setting.values.map(v => {
                            const item = new vscode.CompletionItem(v, vscode.CompletionItemKind.Value);
                            item.detail = setting.desc;
                            return item;
                        });
                    }
                    // Check if we're inside a block
                    for (let i = position.line - 1; i >= 0; i--) {
                        const prevLine = document.lineAt(i).text.trim();
                        if (prevLine === '}') break;
                        const blockMatch = prevLine.match(/^(\w+)\s*\{$/);
                        if (blockMatch) {
                            const block = VCONF_BLOCKS[blockMatch[1]];
                            if (block && block.keys[key]) {
                                return block.keys[key].map(v => {
                                    const item = new vscode.CompletionItem(v, vscode.CompletionItemKind.Value);
                                    return item;
                                });
                            }
                            break;
                        }
                    }
                    return undefined;
                }

                // At start of line — suggest keys, blocks, directives
                const items = [];

                // Top-level setting keys
                for (const [key, info] of Object.entries(SETTINGS_KEYS)) {
                    const item = new vscode.CompletionItem(key, vscode.CompletionItemKind.Property);
                    item.detail = info.desc;
                    item.insertText = new vscode.SnippetString(key + '=${1:' + (info.values[0] || 'value') + '}');
                    items.push(item);
                }

                // Block names
                for (const [name, info] of Object.entries(VCONF_BLOCKS)) {
                    const item = new vscode.CompletionItem(name, vscode.CompletionItemKind.Struct);
                    item.detail = info.desc;
                    item.insertText = new vscode.SnippetString(name + ' {\n\t${0}\n}');
                    items.push(item);
                }

                // Profile directive
                const profileItem = new vscode.CompletionItem('profile:', vscode.CompletionItemKind.Keyword);
                profileItem.detail = 'Apply a preset profile';
                profileItem.insertText = new vscode.SnippetString('profile:${1|dev,server,secure,production|}');
                items.push(profileItem);

                // Permissions directive
                const permItem = new vscode.CompletionItem('Permissions:', vscode.CompletionItemKind.Keyword);
                permItem.detail = 'Grant permissions to the script';
                permItem.insertText = new vscode.SnippetString('Permissions: ${1:file.read file.write net.http}');
                items.push(permItem);

                // Check if in a block — suggest block-specific keys
                for (let i = position.line - 1; i >= 0; i--) {
                    const prevLine = document.lineAt(i).text.trim();
                    if (prevLine === '}') break;
                    const blockMatch = prevLine.match(/^(\w+)\s*\{$/);
                    if (blockMatch) {
                        const block = VCONF_BLOCKS[blockMatch[1]];
                        if (block) {
                            for (const [key, vals] of Object.entries(block.keys)) {
                                const bItem = new vscode.CompletionItem(key, vscode.CompletionItemKind.Property);
                                bItem.detail = blockMatch[1] + '.' + key;
                                if (vals.length > 0) {
                                    bItem.insertText = new vscode.SnippetString(key + '=${1|' + vals.join(',') + '|}');
                                } else {
                                    bItem.insertText = new vscode.SnippetString(key + '=${1:value}');
                                }
                                bItem.sortText = '0' + key;  // prioritize block keys
                                items.push(bItem);
                            }
                        }
                        break;
                    }
                }

                return items;
            }
        },
        '=', ' '
    );

    context.subscriptions.push(settingsProvider, vconfProvider);

    // ==================== Go to Definition ====================
    const definitionProvider = vscode.languages.registerDefinitionProvider('versscript', {
        provideDefinition(document, position, token) {
            const fs = require('fs');
            const pathMod = require('path');
            const line = document.lineAt(position).text;
            const text = document.getText();
            const docDir = pathMod.dirname(document.uri.fsPath);

            // Get the word under cursor
            const wordRange = document.getWordRangeAtPosition(position, /[a-zA-Z_]\w*/);
            if (!wordRange) return null;
            const word = document.getText(wordRange);

            // ---- A. require("path") — jump to the file ----
            const requireMatch = line.match(/require\s*\(\s*"([^"]+)"\s*\)/);
            if (requireMatch) {
                const reqStr = requireMatch[1];
                const reqStart = line.indexOf('"' + reqStr + '"');
                // Check if cursor is on the path string
                if (position.character >= reqStart && position.character <= reqStart + reqStr.length + 2) {
                    const resolved = _resolveModulePath(docDir, reqStr);
                    if (resolved && fs.existsSync(resolved)) {
                        return new vscode.Location(vscode.Uri.file(resolved), new vscode.Position(0, 0));
                    }
                }
            }

            // ---- B. import moduleName — jump to module file ----
            const importMatch = line.match(/^(\s*)import\s+(?:module:)?(\w+)/);
            if (importMatch) {
                const modName = importMatch[2];
                if (word === modName) {
                    // Check native .vs modules
                    const resolved = _resolveNativeModulePath(modName);
                    if (resolved && fs.existsSync(resolved)) {
                        return new vscode.Location(vscode.Uri.file(resolved), new vscode.Position(0, 0));
                    }
                }
            }

            // ---- C. import @author:name — jump to community module ----
            const communityImportMatch = line.match(/^(\s*)import\s+@(\w+):(\w+)/);
            if (communityImportMatch) {
                const modName = communityImportMatch[3];
                if (word === modName) {
                    const resolved = _resolveNativeModulePath(modName);
                    if (resolved && fs.existsSync(resolved)) {
                        return new vscode.Location(vscode.Uri.file(resolved), new vscode.Position(0, 0));
                    }
                }
            }

            // ---- D. module.member — jump to member in module file ----
            const dotAccess = line.substring(0, position.character + word.length).match(/(\w+)\.(\w+)$/);
            if (dotAccess) {
                const objName = dotAccess[1];
                const memberName = dotAccess[2];
                if (word === memberName) {
                    // Resolve which module objName refers to
                    let moduleName = objName;
                    const aliasMatch = text.match(new RegExp(`import\\s+(?:module:)?(\\w+)\\s+-as\\s+${objName}\\b`));
                    if (aliasMatch) moduleName = aliasMatch[1];

                    // Check if it's a require alias
                    const reqAliasMatch = text.match(new RegExp(`(?:var|let|const)\\s+${objName}\\s*=\\s*require\\s*\\(\\s*"([^"]+)"\\s*\\)`));
                    let resolvedPath = null;
                    if (reqAliasMatch) {
                        resolvedPath = _resolveModulePath(docDir, reqAliasMatch[1]);
                    } else {
                        resolvedPath = _resolveNativeModulePath(moduleName);
                    }

                    if (resolvedPath && fs.existsSync(resolvedPath)) {
                        const loc = _findSymbolInFile(resolvedPath, memberName);
                        if (loc) return loc;
                        // Also check the module directory for sub-files
                        const moduleDir = pathMod.dirname(resolvedPath);
                        const subLoc = _findSymbolInModuleDir(moduleDir, memberName, resolvedPath);
                        if (subLoc) return subLoc;
                    }

                    // If objName is a local variable with object properties, look for it locally
                    const localObjDef = _findLocalDefinition(document, objName);
                    if (localObjDef) return localObjDef;
                }
            }

            // ---- E. Local definition — same file ----
            const localDef = _findLocalDefinition(document, word);
            if (localDef) return localDef;

            // ---- F. Spread-imported symbol — find in imported modules ----
            const spreadDef = _findSpreadImportDefinition(document, word, docDir);
            if (spreadDef) return spreadDef;

            return null;
        }
    });

    /**
     * Find a symbol definition within a single file.
     * Returns Location or null.
     */
    function _findSymbolInFile(filePath, symbolName) {
        const fs = require('fs');
        try {
            const content = fs.readFileSync(filePath, 'utf-8');
            const lines = content.split('\n');
            const uri = vscode.Uri.file(filePath);

            for (let i = 0; i < lines.length; i++) {
                const line = lines[i];

                // func/function declaration
                const funcMatch = line.match(new RegExp(`\\b(?:func|function)\\s+(${symbolName})\\b`));
                if (funcMatch) {
                    const col = line.indexOf(funcMatch[1], line.indexOf(funcMatch[0]));
                    return new vscode.Location(uri, new vscode.Position(i, col));
                }

                // var/let/const declaration
                const varMatch = line.match(new RegExp(`\\b(?:var|let|const)\\s+(${symbolName})\\b`));
                if (varMatch) {
                    const col = line.indexOf(varMatch[1], line.indexOf(varMatch[0]));
                    return new vscode.Location(uri, new vscode.Position(i, col));
                }

                // class declaration
                const classMatch = line.match(new RegExp(`\\bclass\\s+(${symbolName})\\b`));
                if (classMatch) {
                    const col = line.indexOf(classMatch[1], line.indexOf(classMatch[0]));
                    return new vscode.Location(uri, new vscode.Position(i, col));
                }

                // exports.X = Y — if X matches, find what Y is
                const exportMatch = line.match(new RegExp(`^\\s*exports\\.(${symbolName})\\s*=\\s*(\\w+)`));
                if (exportMatch) {
                    const actualName = exportMatch[2];
                    // If stored name differs, look for that actual function/var
                    if (actualName !== symbolName) {
                        const innerLoc = _findSymbolInFile(filePath, actualName);
                        if (innerLoc) return innerLoc;
                    }
                    // Otherwise point to export line
                    const col = line.indexOf(exportMatch[1]);
                    return new vscode.Location(uri, new vscode.Position(i, col));
                }
            }
        } catch (e) { /* file read error */ }
        return null;
    }

    /**
     * Search all .vs files in a module directory for a symbol.
     */
    function _findSymbolInModuleDir(moduleDir, symbolName, excludePath) {
        const fs = require('fs');
        const pathMod = require('path');
        try {
            const files = fs.readdirSync(moduleDir);
            for (const file of files) {
                if (!file.endsWith('.vs') && !file.endsWith('.verss')) continue;
                const fullPath = pathMod.join(moduleDir, file);
                if (fullPath === excludePath) continue;
                const loc = _findSymbolInFile(fullPath, symbolName);
                if (loc) return loc;
            }
        } catch (e) { /* dir read error */ }
        return null;
    }

    /**
     * Find a local definition (function, variable, class, parameter) in the document.
     */
    function _findLocalDefinition(document, word) {
        const text = document.getText();
        const lines = text.split('\n');
        const commentMode = getCommentMode(text);
        const mask = buildMask(text, commentMode);
        let offset = 0;

        for (let i = 0; i < lines.length; i++) {
            const line = lines[i];

            // Function declaration
            const funcRe = new RegExp(`\\b(?:func|function)\\s+(${word})\\s*\\(`);
            const funcMatch = line.match(funcRe);
            if (funcMatch && _isCode(mask, offset + line.indexOf(funcMatch[0]))) {
                const col = line.indexOf(funcMatch[1], line.indexOf(funcMatch[0]));
                return new vscode.Location(document.uri, new vscode.Position(i, col));
            }

            // Variable/constant declaration
            const varRe = new RegExp(`\\b(?:var|let|const)\\s+(${word})\\b`);
            const varMatch = line.match(varRe);
            if (varMatch && _isCode(mask, offset + line.indexOf(varMatch[0]))) {
                const col = line.indexOf(varMatch[1], line.indexOf(varMatch[0]));
                return new vscode.Location(document.uri, new vscode.Position(i, col));
            }

            // Class declaration
            const classRe = new RegExp(`\\bclass\\s+(${word})\\b`);
            const classMatch = line.match(classRe);
            if (classMatch && _isCode(mask, offset + line.indexOf(classMatch[0]))) {
                const col = line.indexOf(classMatch[1], line.indexOf(classMatch[0]));
                return new vscode.Location(document.uri, new vscode.Position(i, col));
            }

            // Function parameter (inside parentheses after func/function name)
            const paramLineRe = /\b(?:func|function)\s+\w+\s*\(([^)]*)\)/;
            const paramLineMatch = line.match(paramLineRe);
            if (paramLineMatch && _isCode(mask, offset + line.indexOf(paramLineMatch[0]))) {
                const params = paramLineMatch[1].split(',').map(p => p.trim());
                for (const param of params) {
                    const pName = param.replace(/\s*=.*$/, '').trim(); // strip default values
                    if (pName === word) {
                        const col = line.indexOf(pName, line.indexOf('('));
                        return new vscode.Location(document.uri, new vscode.Position(i, col));
                    }
                }
            }

            // For-loop variable: for (var X ...) or for (X in ...) or for (X of ...)
            const forVarRe = new RegExp(`\\bfor\\s*\\(\\s*(?:var\\s+)?(${word})\\b`);
            const forMatch = line.match(forVarRe);
            if (forMatch && _isCode(mask, offset + line.indexOf(forMatch[0]))) {
                const col = line.indexOf(forMatch[1], line.indexOf('for'));
                return new vscode.Location(document.uri, new vscode.Position(i, col));
            }

            offset += line.length + 1;
        }

        return null;
    }

    /**
     * For a symbol that was spread into scope via `import moduleName`,
     * find its definition in the imported module file.
     */
    function _findSpreadImportDefinition(document, word, docDir) {
        const fs = require('fs');
        const text = document.getText();

        // Collect all imported module names
        const imports = [];
        const importRe = /import\s+(?:module:)?(\w+)(?:\s+-as\s+(\w+))?/g;
        let im;
        while ((im = importRe.exec(text)) !== null) {
            if (!im[2]) { // no alias = functions are spread
                imports.push(im[1]);
            }
        }
        // Also check community imports without alias
        const communityRe = /import\s+@\w+:(\w+)(?:\s+-as\s+(\w+))?/g;
        while ((im = communityRe.exec(text)) !== null) {
            if (!im[2]) imports.push(im[1]);
        }

        // Search each imported module for the symbol
        for (const modName of imports) {
            if (MODULES[modName]) {
                // Built-in C++ module — no source file to navigate to
                continue;
            }
            const resolved = _resolveNativeModulePath(modName);
            if (resolved && fs.existsSync(resolved)) {
                const loc = _findSymbolInFile(resolved, word);
                if (loc) return loc;
                // Search the module directory too
                const pathMod = require('path');
                const moduleDir = pathMod.dirname(resolved);
                const subLoc = _findSymbolInModuleDir(moduleDir, word, resolved);
                if (subLoc) return subLoc;
            }
        }

        // Check require imports too
        const requireRe = /(?:var|let|const)\s+\w+\s*=\s*require\s*\(\s*"([^"]+)"\s*\)/g;
        while ((im = requireRe.exec(text)) !== null) {
            const resolved = _resolveModulePath(docDir, im[1]);
            if (resolved && fs.existsSync(resolved)) {
                const loc = _findSymbolInFile(resolved, word);
                if (loc) return loc;
            }
        }

        return null;
    }

    /**
     * Helper: check if a position is in code (not string/comment) using the mask.
     */
    function _isCode(mask, pos) {
        return pos >= 0 && pos < mask.length && mask[pos] === 0;
    }

    context.subscriptions.push(definitionProvider);

    // ==================== Debugger Integration ====================
    const { VersscriptDebugAdapterFactory } = require('./debugAdapter');

    // Register debug adapter factory
    const debugFactory = new VersscriptDebugAdapterFactory();
    context.subscriptions.push(
        vscode.debug.registerDebugAdapterDescriptorFactory('versscript', debugFactory)
    );

    // Register debug configuration provider
    context.subscriptions.push(
        vscode.debug.registerDebugConfigurationProvider('versscript', {
            resolveDebugConfiguration(folder, config, token) {
                // If no config, create a default one for the active file
                if (!config.type && !config.request && !config.name) {
                    const editor = vscode.window.activeTextEditor;
                    if (editor && (editor.document.languageId === 'versscript' || 
                                   editor.document.fileName.endsWith('.vs') || 
                                   editor.document.fileName.endsWith('.verss'))) {
                        config.type = 'versscript';
                        config.name = 'Debug Versscript';
                        config.request = 'launch';
                        config.program = '${file}';
                        config.stopOnEntry = false;
                    }
                }

                if (!config.program) {
                    return vscode.window.showInformationMessage('Cannot find a Versscript file to debug').then(_ => undefined);
                }

                return config;
            }
        })
    );

    // Register "Run and Debug" commands
    context.subscriptions.push(
        vscode.commands.registerCommand('versscript.debugFile', () => {
            const editor = vscode.window.activeTextEditor;
            if (!editor) return;
            vscode.debug.startDebugging(undefined, {
                type: 'versscript',
                name: 'Debug Versscript',
                request: 'launch',
                program: editor.document.fileName,
                stopOnEntry: false
            });
        }),
        vscode.commands.registerCommand('versscript.debugFileStopOnEntry', () => {
            const editor = vscode.window.activeTextEditor;
            if (!editor) return;
            vscode.debug.startDebugging(undefined, {
                type: 'versscript',
                name: 'Debug Versscript (Stop on Entry)',
                request: 'launch',
                program: editor.document.fileName,
                stopOnEntry: true
            });
        })
    );
}

function deactivate() {}

module.exports = { activate, deactivate };
