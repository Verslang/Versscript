// Versscript Debug Adapter — implements the Debug Adapter Protocol (DAP)
// Communicates with the verss runtime via JSON-lines over stdin/stdout

const vscode = require('vscode');
const { spawn } = require('child_process');
const path = require('path');
const fs = require('fs');

class VersscriptDebugSession {
    constructor() {
        this._seq = 1;
        this._pendingResponses = new Map();
        this._breakpoints = new Map(); // file -> line[]
        this._process = null;
        this._sendResponse = null;
        this._sendEvent = null;
        this._buffer = '';
        this._variableRefs = new Map();
        this._scopeRefs = new Map();
    }

    // Called by the debug adapter to set response/event senders
    setSenders(sendResponse, sendEvent) {
        this._sendResponse = sendResponse;
        this._sendEvent = sendEvent;
    }

    // Send a command to the verss debug process
    _sendToRuntime(cmd) {
        if (this._process && this._process.stdin.writable) {
            this._process.stdin.write(JSON.stringify(cmd) + '\n');
        }
    }

    // Handle a line of JSON from the runtime
    _handleRuntimeMessage(line) {
        line = line.trim();
        if (!line) return;

        let msg;
        try {
            msg = JSON.parse(line);
        } catch (e) {
            return;
        }

        if (msg.event === 'initialized') {
            this._sendEvent('initialized');
        } else if (msg.event === 'stopped') {
            this._sendEvent('stopped', {
                reason: msg.reason || 'breakpoint',
                threadId: 1,
                allThreadsStopped: true
            });
        } else if (msg.event === 'output') {
            if (msg.text) {
                this._sendEvent('output', {
                    category: msg.category || 'stdout',
                    output: msg.text
                });
            }
        } else if (msg.event === 'terminated') {
            this._sendEvent('terminated');
        } else if (msg.event === 'started') {
            // Script execution started — send a step-in to stop on first line if configured
            if (this._stopOnEntry) {
                this._sendToRuntime({ cmd: 'pause' });
            }
        } else if (msg.event === 'response') {
            // Handle responses to our commands
            const cmd = msg.cmd;
            const resolve = this._pendingResponses.get(cmd);
            if (resolve) {
                this._pendingResponses.delete(cmd);
                resolve(msg);
            }
        }
    }

    // Send a command and wait for response
    async _requestRuntime(cmd) {
        return new Promise(resolve => {
            this._pendingResponses.set(cmd.cmd, resolve);
            this._sendToRuntime(cmd);
        });
    }

    // ==================== DAP Request Handlers ====================

    async initialize(args) {
        return {
            supportsConfigurationDoneRequest: true,
            supportsFunctionBreakpoints: false,
            supportsConditionalBreakpoints: false,
            supportsEvaluateForHovers: true,
            supportsStepBack: false,
            supportsSetVariable: false,
            supportsRestartFrame: false,
            supportsGotoTargetsRequest: false,
            supportsStepInTargetsRequest: false,
            supportsCompletionsRequest: false,
            supportsTerminateRequest: true,
            supportTerminateDebuggee: true,
            supportsDelayedStackTraceLoading: false,
        };
    }

    async launch(args) {
        const program = args.program;
        this._stopOnEntry = args.stopOnEntry || false;

        // Find verss executable
        let verssPath = args.verssPath || 'verss';

        // Try to find verss in common locations
        if (verssPath === 'verss') {
            const candidates = [
                path.join(process.env.LOCALAPPDATA || '', 'Versscript', 'bin', 'verss.exe'),
                path.join(process.env.PROGRAMFILES || '', 'Versscript', 'bin', 'verss.exe'),
                'C:\\Versscript\\bin\\verss.exe',
            ];
            for (const candidate of candidates) {
                if (fs.existsSync(candidate)) {
                    verssPath = candidate;
                    break;
                }
            }
        }

        // Spawn verss debug process
        const cwd = args.cwd || path.dirname(program);
        this._process = spawn(verssPath, ['debug', program], {
            cwd: cwd,
            stdio: ['pipe', 'pipe', 'pipe'],
            env: { ...process.env, ...(args.env || {}) }
        });

        // Debug protocol comes over stderr
        this._process.stderr.on('data', (data) => {
            this._buffer += data.toString();
            const lines = this._buffer.split('\n');
            this._buffer = lines.pop() || '';
            for (const line of lines) {
                this._handleRuntimeMessage(line);
            }
        });

        // Program output (print statements) comes over stdout
        this._process.stdout.on('data', (data) => {
            this._sendEvent('output', {
                category: 'stdout',
                output: data.toString()
            });
        });

        this._process.on('exit', (code) => {
            this._sendEvent('terminated');
        });

        this._process.on('error', (err) => {
            this._sendEvent('output', {
                category: 'stderr',
                output: `Failed to start verss: ${err.message}\n`
            });
            this._sendEvent('terminated');
        });
    }

    async setBreakpoints(args) {
        const filePath = args.source.path;
        const lines = (args.breakpoints || []).map(bp => bp.line);

        // Normalize path for Windows
        const normalizedPath = filePath.replace(/\//g, '\\');
        this._breakpoints.set(normalizedPath, lines);

        // Send to runtime
        const resp = await this._requestRuntime({
            cmd: 'setBreakpoints',
            file: normalizedPath,
            lines: lines
        });

        // Return verified breakpoints
        const breakpoints = lines.map(line => ({
            verified: true,
            line: line,
            source: args.source
        }));

        return { breakpoints };
    }

    async configurationDone() {
        this._sendToRuntime({ cmd: 'configurationDone' });
    }

    async threads() {
        return {
            threads: [{ id: 1, name: 'Main Thread' }]
        };
    }

    async stackTrace(args) {
        const resp = await this._requestRuntime({ cmd: 'stackTrace' });
        const frames = (resp.frames || []).map((f, i) => ({
            id: f.id !== undefined ? f.id : i,
            name: f.name || '<unknown>',
            source: {
                name: path.basename(f.file || ''),
                path: f.file || ''
            },
            line: f.line || 0,
            column: (f.column || 0) + 1, // DAP uses 1-based columns
        }));

        return {
            stackFrames: frames,
            totalFrames: frames.length
        };
    }

    async scopes(args) {
        const resp = await this._requestRuntime({
            cmd: 'scopes',
            frameId: args.frameId
        });

        this._scopeRefs.clear();
        const scopes = (resp.scopes || []).map(s => {
            this._scopeRefs.set(s.ref, s);
            return {
                name: s.name,
                variablesReference: s.ref,
                expensive: s.expensive || false
            };
        });

        return { scopes };
    }

    async variables(args) {
        const resp = await this._requestRuntime({
            cmd: 'variables',
            ref: args.variablesReference
        });

        const variables = (resp.variables || []).map(v => {
            const info = v.info || {};
            let varRef = 0;
            if (info.ref) {
                varRef = info.ref;
            }
            return {
                name: v.name,
                value: info.value || 'undefined',
                type: info.type || 'unknown',
                variablesReference: varRef
            };
        });

        return { variables };
    }

    async evaluate(args) {
        const resp = await this._requestRuntime({
            cmd: 'evaluate',
            expr: args.expression,
            frameId: args.frameId || 0
        });

        if (resp.success) {
            const info = resp.result || {};
            return {
                result: info.value || 'undefined',
                type: info.type,
                variablesReference: info.ref || 0
            };
        } else {
            return {
                result: resp.error || 'Cannot evaluate',
                variablesReference: 0
            };
        }
    }

    async continue_() {
        this._sendToRuntime({ cmd: 'continue' });
        return { allThreadsContinued: true };
    }

    async next() {
        this._sendToRuntime({ cmd: 'stepOver' });
    }

    async stepIn() {
        this._sendToRuntime({ cmd: 'stepIn' });
    }

    async stepOut() {
        this._sendToRuntime({ cmd: 'stepOut' });
    }

    async pause() {
        this._sendToRuntime({ cmd: 'pause' });
    }

    async terminate() {
        this._sendToRuntime({ cmd: 'disconnect' });
        if (this._process) {
            this._process.kill();
        }
    }

    async disconnect(args) {
        this._sendToRuntime({ cmd: 'disconnect' });
        if (this._process) {
            setTimeout(() => {
                try { this._process.kill(); } catch (e) {}
            }, 1000);
        }
    }
}

// ==================== Debug Adapter Factory ====================

class VersscriptDebugAdapterFactory {
    createDebugAdapterDescriptor(session, executable) {
        return new vscode.DebugAdapterInlineImplementation(
            new VersscriptInlineDebugAdapter()
        );
    }
}

// ==================== Inline DAP Implementation ====================

class VersscriptInlineDebugAdapter {
    constructor() {
        this._session = new VersscriptDebugSession();
        this._seq = 1;
        this._onDidSendMessage = new vscode.EventEmitter();
        this.onDidSendMessage = this._onDidSendMessage.event;
    }

    // Called by VS Code to handle incoming DAP messages
    handleMessage(message) {
        this._handleRequest(message);
    }

    dispose() {
        if (this._session._process) {
            this._session._process.kill();
        }
        this._onDidSendMessage.dispose();
    }

    _fire(msg) {
        this._onDidSendMessage.fire(msg);
    }

    async _handleRequest(message) {
        if (message.type !== 'request') return;

        const sendResponse = (body) => {
            this._fire({
                type: 'response',
                request_seq: message.seq,
                seq: this._seq++,
                success: true,
                command: message.command,
                body: body || {}
            });
        };

        const sendErrorResponse = (errorMessage) => {
            this._fire({
                type: 'response',
                request_seq: message.seq,
                seq: this._seq++,
                success: false,
                command: message.command,
                message: errorMessage
            });
        };

        const sendEvent = (event, body) => {
            this._fire({
                type: 'event',
                seq: this._seq++,
                event: event,
                body: body || {}
            });
        };

        // Hook up event sender to the session
        this._session.setSenders(sendResponse, sendEvent);

        try {
            switch (message.command) {
                case 'initialize':
                    sendResponse(await this._session.initialize(message.arguments || {}));
                    // Send initialized event after response
                    setTimeout(() => sendEvent('initialized'), 100);
                    break;
                case 'launch':
                    await this._session.launch(message.arguments || {});
                    sendResponse();
                    break;
                case 'setBreakpoints':
                    sendResponse(await this._session.setBreakpoints(message.arguments || {}));
                    break;
                case 'configurationDone':
                    await this._session.configurationDone();
                    sendResponse();
                    break;
                case 'threads':
                    sendResponse(await this._session.threads());
                    break;
                case 'stackTrace':
                    sendResponse(await this._session.stackTrace(message.arguments || {}));
                    break;
                case 'scopes':
                    sendResponse(await this._session.scopes(message.arguments || {}));
                    break;
                case 'variables':
                    sendResponse(await this._session.variables(message.arguments || {}));
                    break;
                case 'evaluate':
                    sendResponse(await this._session.evaluate(message.arguments || {}));
                    break;
                case 'continue':
                    sendResponse(await this._session.continue_());
                    break;
                case 'next':
                    await this._session.next();
                    sendResponse();
                    break;
                case 'stepIn':
                    await this._session.stepIn();
                    sendResponse();
                    break;
                case 'stepOut':
                    await this._session.stepOut();
                    sendResponse();
                    break;
                case 'pause':
                    await this._session.pause();
                    sendResponse();
                    break;
                case 'terminate':
                    await this._session.terminate();
                    sendResponse();
                    break;
                case 'disconnect':
                    await this._session.disconnect(message.arguments || {});
                    sendResponse();
                    break;
                default:
                    sendResponse();
            }
        } catch (e) {
            sendErrorResponse(e.message || 'Internal error');
        }
    }
}

module.exports = {
    VersscriptDebugAdapterFactory,
    VersscriptInlineDebugAdapter,
    VersscriptDebugSession
};
