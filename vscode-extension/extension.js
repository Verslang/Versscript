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

function activate(context) {
    // ==================== Diagnostics ====================
    const diagnosticCollection = vscode.languages.createDiagnosticCollection('versscript');
    context.subscriptions.push(diagnosticCollection);

    function runDiagnostics(document) {
        if (document.languageId !== 'versscript') return;

        const filePath = document.fileName;
        const { execFile } = require('child_process');
        const verssPath = vscode.workspace.getConfiguration('versscript').get('executablePath', 'verss');

        execFile(verssPath, ['check', filePath], { timeout: 10000 }, (error, stdout, stderr) => {
            const diagnostics = [];

            if (error) {
                if (error.code === 'ENOENT') {
                    // verss not found — skip silently
                    return;
                }
                // Parse error output: "SyntaxError: <message> at <file>:<line>:<col>"
                const output = stderr || stdout || '';
                // Strip ANSI codes
                const clean = output.replace(/\x1b\[[0-9;]*m/g, '');
                const match = clean.match(/(?:SyntaxError|Error):\s*(.+)\s+at\s+.+:(\d+):(\d+)/);
                if (match) {
                    const message = match[1];
                    const line = Math.max(0, parseInt(match[2]) - 1);
                    const col = Math.max(0, parseInt(match[3]) - 1);
                    const range = new vscode.Range(line, col, line, col + 1);
                    diagnostics.push(new vscode.Diagnostic(range, message, vscode.DiagnosticSeverity.Error));
                } else {
                    // Fallback: show generic error on line 0
                    const cleanMsg = clean.trim().split('\n')[0] || 'Syntax error';
                    const range = new vscode.Range(0, 0, 0, 1);
                    diagnostics.push(new vscode.Diagnostic(range, cleanMsg, vscode.DiagnosticSeverity.Error));
                }
            }

            diagnosticCollection.set(document.uri, diagnostics);
        });
    }

    // Run on open
    if (vscode.window.activeTextEditor) {
        runDiagnostics(vscode.window.activeTextEditor.document);
    }

    // Run on save
    context.subscriptions.push(
        vscode.workspace.onDidSaveTextDocument(doc => runDiagnostics(doc))
    );

    // Run on open/switch
    context.subscriptions.push(
        vscode.workspace.onDidOpenTextDocument(doc => runDiagnostics(doc))
    );

    // Run on edit (debounced) — only re-checks after auto-save completes
    let diagnosticTimer = null;
    context.subscriptions.push(
        vscode.workspace.onDidChangeTextDocument(e => {
            if (e.document.languageId !== 'versscript') return;
            if (diagnosticTimer) clearTimeout(diagnosticTimer);
            diagnosticTimer = setTimeout(() => {
                if (!e.document.isDirty) {
                    runDiagnostics(e.document);
                }
            }, 1000);
        })
    );

    // Clear diagnostics when file is closed
    context.subscriptions.push(
        vscode.workspace.onDidCloseTextDocument(doc => diagnosticCollection.delete(doc.uri))
    );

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

            const mod = MODULES[resolvedModule];
            if (!mod) return undefined;

            const items = [];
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

                const mod = MODULES[resolvedMod];
                if (mod && mod.members[memberName]) {
                    const m = mod.members[memberName];
                    const md = new vscode.MarkdownString();
                    md.appendCodeblock(`${resolvedMod}.${memberName}${m.detail}`, 'versscript');
                    md.appendText('\n' + m.desc);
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

            const mod = MODULES[resolvedMod];
            if (!mod || !mod.members[match[2]]) return null;

            const m = mod.members[match[2]];
            if (m.kind !== 'function') return null;

            const sig = new vscode.SignatureInformation(`${resolvedMod}.${match[2]}${m.detail}`, m.desc);
            const help = new vscode.SignatureHelp();
            help.signatures = [sig];
            help.activeSignature = 0;
            return help;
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
