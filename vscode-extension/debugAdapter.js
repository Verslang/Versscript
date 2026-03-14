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
        this._breakpoints = new Map(); // file -> breakpoints[]
        this._process = null;
        this._sendResponse = null;
        this._sendEvent = null;
        this._buffer = '';
        this._variableRefs = new Map();
        this._scopeRefs = new Map();
        this._launchArgs = null;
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
            const body = {
                reason: msg.reason || 'breakpoint',
                threadId: msg.threadId || 1,
                allThreadsStopped: msg.allThreadsStopped !== undefined ? msg.allThreadsStopped : true
            };
            if (msg.description) body.description = msg.description;
            if (msg.text) body.text = msg.text;
            this._sendEvent('stopped', body);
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
            // Script execution started — pause on first line if configured
            if (this._stopOnEntry) {
                this._sendToRuntime({ cmd: 'pause' });
            }
        } else if (msg.event === 'loadedSource') {
            this._sendEvent('loadedSource', {
                reason: msg.reason || 'new',
                source: msg.source || {}
            });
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
        return new Promise((resolve, reject) => {
            // Timeout after 10 seconds
            const timeout = setTimeout(() => {
                this._pendingResponses.delete(cmd.cmd);
                reject(new Error(`Timeout waiting for ${cmd.cmd} response`));
            }, 10000);

            this._pendingResponses.set(cmd.cmd, (msg) => {
                clearTimeout(timeout);
                resolve(msg);
            });
            this._sendToRuntime(cmd);
        });
    }

    // ==================== DAP Request Handlers ====================

    async initialize(args) {
        return {
            supportsConfigurationDoneRequest: true,
            supportsFunctionBreakpoints: false,
            supportsConditionalBreakpoints: true,
            supportsHitConditionalBreakpoints: true,
            supportsLogPoints: true,
            supportsEvaluateForHovers: true,
            supportsSetVariable: true,
            supportsStepBack: false,
            supportsRestartFrame: false,
            supportsGotoTargetsRequest: false,
            supportsStepInTargetsRequest: false,
            supportsCompletionsRequest: false,
            supportsTerminateRequest: true,
            supportTerminateDebuggee: true,
            supportsRestartRequest: true,
            supportsLoadedSourcesRequest: true,
            supportsDelayedStackTraceLoading: false,
            supportsExceptionInfoRequest: true,
            supportsValueFormattingOptions: false,
            supportsExceptionOptions: true,
            exceptionBreakpointFilters: [
                {
                    filter: 'all',
                    label: 'All Exceptions',
                    description: 'Break when any exception is raised',
                    default: false,
                    supportsCondition: false
                },
                {
                    filter: 'uncaught',
                    label: 'Uncaught Exceptions',
                    description: 'Break on exceptions not caught by try/catch',
                    default: true,
                    supportsCondition: false
                }
            ]
        };
    }

    async launch(args) {
        const program = args.program;
        this._stopOnEntry = args.stopOnEntry || false;
        this._launchArgs = args;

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
        // Normalize path for Windows
        const normalizedPath = filePath.replace(/\//g, '\\');

        // Build breakpoint objects with conditions
        const breakpoints = (args.breakpoints || []).map(bp => ({
            line: bp.line,
            condition: bp.condition || '',
            hitCondition: bp.hitCondition || '',
            logMessage: bp.logMessage || ''
        }));

        this._breakpoints.set(normalizedPath, breakpoints);

        // Send to runtime with full breakpoint info
        const resp = await this._requestRuntime({
            cmd: 'setBreakpoints',
            file: normalizedPath,
            breakpoints: breakpoints
        });

        // Return verified breakpoints
        const respBreakpoints = (resp.breakpoints || breakpoints).map((bp, i) => ({
            verified: bp.verified !== undefined ? bp.verified : true,
            line: bp.line || (breakpoints[i] ? breakpoints[i].line : 0),
            source: args.source
        }));

        return { breakpoints: respBreakpoints };
    }

    async setExceptionBreakpoints(args) {
        const filters = args.filters || [];
        await this._requestRuntime({
            cmd: 'setExceptionBreakpoints',
            filters: filters
        });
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
            source: f.source || {
                name: path.basename(f.file || ''),
                path: f.file || ''
            },
            line: f.line || 0,
            column: (f.column || 0) + 1, // DAP uses 1-based columns
        }));

        return {
            stackFrames: frames,
            totalFrames: resp.totalFrames || frames.length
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
                expensive: s.expensive || false,
                presentationHint: s.presentationHint || undefined
            };
        });

        return { scopes };
    }

    async variables(args) {
        const resp = await this._requestRuntime({
            cmd: 'variables',
            ref: args.variablesReference,
            start: args.start,
            count: args.count
        });

        const variables = (resp.variables || []).map(v => {
            const info = v.info || {};
            let varRef = 0;
            if (info.ref) {
                varRef = info.ref;
            }
            const result = {
                name: v.name,
                value: info.value || 'undefined',
                type: info.type || 'unknown',
                variablesReference: varRef
            };
            if (info.indexedVariables) result.indexedVariables = info.indexedVariables;
            if (info.namedVariables) result.namedVariables = info.namedVariables;
            return result;
        });

        return { variables };
    }

    async setVariable(args) {
        const resp = await this._requestRuntime({
            cmd: 'setVariable',
            variablesReference: args.variablesReference,
            name: args.name,
            value: args.value
        });

        if (resp.success) {
            const info = resp.result || {};
            return {
                value: info.value || args.value,
                type: info.type,
                variablesReference: info.ref || 0
            };
        } else {
            throw new Error(resp.error || 'Failed to set variable');
        }
    }

    async evaluate(args) {
        const resp = await this._requestRuntime({
            cmd: 'evaluate',
            expr: args.expression,
            frameId: args.frameId || 0,
            context: args.context || 'repl'
        });

        if (resp.success) {
            const info = resp.result || {};
            return {
                result: info.value || 'undefined',
                type: info.type,
                variablesReference: info.ref || 0
            };
        } else {
            if (args.context === 'hover') {
                // Don't show errors for hover
                return { result: '', variablesReference: 0 };
            }
            throw new Error(resp.error || 'Cannot evaluate');
        }
    }

    async loadedSources() {
        const resp = await this._requestRuntime({ cmd: 'loadedSources' });
        const sources = (resp.sources || []).map(s => ({
            name: s.name || '',
            path: s.path || ''
        }));
        return { sources };
    }

    async source(args) {
        const resp = await this._requestRuntime({
            cmd: 'source',
            path: args.source ? args.source.path : ''
        });

        if (resp.success) {
            return { content: resp.content || '' };
        } else {
            throw new Error('Source not available');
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

    async restart(args) {
        // Kill current process
        if (this._process) {
            this._sendToRuntime({ cmd: 'disconnect' });
            this._process.kill();
            this._process = null;
        }
        // Clear pending responses
        this._pendingResponses.clear();
        this._buffer = '';
        // Relaunch
        if (this._launchArgs) {
            await this.launch(this._launchArgs);
        }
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
                case 'setExceptionBreakpoints':
                    await this._session.setExceptionBreakpoints(message.arguments || {});
                    sendResponse();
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
                case 'setVariable':
                    sendResponse(await this._session.setVariable(message.arguments || {}));
                    break;
                case 'evaluate':
                    sendResponse(await this._session.evaluate(message.arguments || {}));
                    break;
                case 'loadedSources':
                    sendResponse(await this._session.loadedSources());
                    break;
                case 'source':
                    sendResponse(await this._session.source(message.arguments || {}));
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
                case 'restart':
                    await this._session.restart(message.arguments || {});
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
