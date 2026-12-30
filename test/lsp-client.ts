import { readFileSync } from "node:fs";
import { resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { coldCppTimeoutMs, defaultCloseTimeoutMs, lingBinary, waitForExit, type PipedProcess } from "./lanes";

const fileUriPrefix = "file://";
const semanticTokenStride = 5;
const contentLengthPattern = /^Content-Length:\s*(\d+)\s*$/im;
const cancelRequestMethod = "$/cancelRequest";
const publishDiagnosticsMethod = "textDocument/publishDiagnostics";
const showMessageMethod = "window/showMessage";
const defaultPositionEncodings: readonly string[] = ["utf-16"];
const utf8Encoder = new TextEncoder();
const utf8Decoder = new TextDecoder("utf-8");
const headerTerminator = utf8Encoder.encode("\r\n\r\n");

export interface LspPosition {
    line: number;
    character: number;
}

export interface LspRange {
    start: LspPosition;
    end: LspPosition;
}

export interface LspLocation {
    uri?: string;
    range?: LspRange;
    targetUri?: string;
    targetRange?: LspRange;
    targetSelectionRange?: LspRange;
}

export interface LspDocumentSymbol {
    name: string;
    kind: number;
    range: LspRange;
    selectionRange?: LspRange;
    location?: { uri: string; range: LspRange };
    children?: LspDocumentSymbol[];
}

export interface LspDiagnostic {
    range: LspRange;
    severity?: number;
    message: string;
    source?: string;
    code?: string | number;
}

export interface LspResponse {
    result?: unknown;
    error?: { code: number; message: string; data?: unknown };
}

export interface DecodedSemanticToken {
    line: number;
    character: number;
    length: number;
    type: string;
    modifiers: number;
}

export function toFileUri(filePath: string): string {
    const normalized = resolve(filePath).replace(/\\/g, "/");
    if (normalized.startsWith("/")) {
        return `${fileUriPrefix}${normalized}`;
    }
    return `${fileUriPrefix}/${normalized}`;
}

export function fromFileUri(uri: string): string {
    return uri.startsWith(fileUriPrefix) ? fileURLToPath(uri) : uri;
}

function diagnosticKey(uri: string): string {
    const resolved = resolve(fromFileUri(uri));
    return process.platform === "win32" ? resolved.toLowerCase() : resolved;
}

export function byteOffsetToUtf16(lineText: string, byteColumn: number): number {
    const bytes = utf8Encoder.encode(lineText);
    const clamped = Math.max(0, Math.min(byteColumn, bytes.length));
    return utf8Decoder.decode(bytes.subarray(0, clamped)).length;
}

export function utf16ToByteOffset(lineText: string, utf16Character: number): number {
    const clamped = Math.max(0, Math.min(utf16Character, lineText.length));
    return utf8Encoder.encode(lineText.slice(0, clamped)).length;
}

export function flattenSymbols(symbols: LspDocumentSymbol[]): LspDocumentSymbol[] {
    const flat: LspDocumentSymbol[] = [];
    const visit = (items: LspDocumentSymbol[]) => {
        for (const symbol of items) {
            flat.push(symbol);
            if (symbol.children !== undefined && symbol.children.length > 0) {
                visit(symbol.children);
            }
        }
    };
    visit(symbols);
    return flat;
}

export function decodeSemanticTokens(data: number[], tokenTypes: string[]): DecodedSemanticToken[] {
    const tokens: DecodedSemanticToken[] = [];
    let line = 0;
    let character = 0;

    for (let index = 0; index + semanticTokenStride <= data.length; index += semanticTokenStride) {
        const deltaLine = data[index]!;
        const deltaStart = data[index + 1]!;
        const length = data[index + 2]!;
        const typeIndex = data[index + 3]!;
        const modifierBits = data[index + 4]!;
        line += deltaLine;
        character = deltaLine === 0 ? character + deltaStart : deltaStart;
        tokens.push({
            line,
            character,
            length,
            type: tokenTypes[typeIndex] ?? "",
            modifiers: modifierBits,
        });
    }

    return tokens;
}

function findHeaderEnd(buffer: Uint8Array): number {
    for (let index = 0; index + headerTerminator.length <= buffer.length; index += 1) {
        if (headerTerminator.every((byte, offset) => buffer[index + offset] === byte)) {
            return index;
        }
    }
    return -1;
}

interface PendingRequest {
    resolve: (response: LspResponse) => void;
    reject: (error: Error) => void;
    timer: ReturnType<typeof setTimeout>;
}

interface DiagnosticsWaiter {
    resolve: (diagnostics: LspDiagnostic[]) => void;
    reject: (error: Error) => void;
    timer: ReturnType<typeof setTimeout>;
}

export class LspClient {
    readonly messages: string[] = [];
    private readonly proc: PipedProcess;
    private readonly pending = new Map<number, PendingRequest>();
    private readonly diagnostics = new Map<string, LspDiagnostic[]>();
    private readonly diagnosticWaiters = new Map<string, DiagnosticsWaiter[]>();
    private readonly documentVersions = new Map<string, number>();
    private readonly stderrChunks: Uint8Array[] = [];
    private readonly readLoopPromise: Promise<void>;
    private readonly stderrLoopPromise: Promise<void>;
    private buffer = new Uint8Array(0);
    private nextId = 1;
    private closed = false;
    private serverCapabilities: Record<string, unknown> | null = null;

    constructor(manifestPath: string, cwd: string, env: Record<string, string>, binary = lingBinary) {
        this.proc = Bun.spawn([binary, manifestPath], {
            cwd,
            env,
            stdin: "pipe",
            stdout: "pipe",
            stderr: "pipe",
        });

        this.readLoopPromise = this.runStdoutReader();
        this.stderrLoopPromise = this.runStderrReader();
    }

    private async runStderrReader(): Promise<void> {
        const reader = this.proc.stderr.getReader();
        try {
            while (true) {
                const { done, value } = await reader.read();
                if (done) {
                    break;
                }
                this.stderrChunks.push(value);
            }
        } finally {
            reader.releaseLock();
        }
    }

    private async runStdoutReader(): Promise<void> {
        const reader = this.proc.stdout.getReader();
        try {
            while (true) {
                const { done, value } = await reader.read();
                if (done) {
                    break;
                }

                const merged = new Uint8Array(this.buffer.length + value.length);
                merged.set(this.buffer, 0);
                merged.set(value, this.buffer.length);
                this.buffer = merged;
                this.drainFrames();
            }
        } finally {
            reader.releaseLock();
            this.failAllPending(new Error("LSP stdout pipe closed"));
        }
    }

    private drainFrames(): void {
        while (true) {
            const headerEnd = findHeaderEnd(this.buffer);
            if (headerEnd < 0) {
                return;
            }

            const headerText = utf8Decoder.decode(this.buffer.subarray(0, headerEnd));
            const match = contentLengthPattern.exec(headerText);
            if (match === null) {
                this.buffer = this.buffer.subarray(headerEnd + headerTerminator.length);
                continue;
            }

            const contentLength = Number.parseInt(match[1]!, 10);
            const bodyStart = headerEnd + headerTerminator.length;
            const bodyEnd = bodyStart + contentLength;
            if (this.buffer.length < bodyEnd) {
                return;
            }

            const bodyText = utf8Decoder.decode(this.buffer.subarray(bodyStart, bodyEnd));
            this.buffer = this.buffer.subarray(bodyEnd);

            const message = JSON.parse(bodyText) as Record<string, unknown>;
            this.handleMessage(message);
        }
    }

    private handleMessage(message: Record<string, unknown>): void {
        const id = message.id;
        if (typeof id === "number") {
            const waiter = this.pending.get(id);
            if (waiter !== undefined) {
                this.pending.delete(id);
                clearTimeout(waiter.timer);
                const response: LspResponse = {};
                if ("result" in message) {
                    response.result = message.result;
                }
                if ("error" in message && typeof message.error === "object" && message.error !== null) {
                    response.error = message.error as LspResponse["error"];
                }
                waiter.resolve(response);
            }
            return;
        }

        if (message.method === publishDiagnosticsMethod) {
            const params = message.params as { uri?: string; diagnostics?: LspDiagnostic[] } | undefined;
            if (params !== undefined && typeof params.uri === "string") {
                const key = diagnosticKey(params.uri);
                const list = params.diagnostics ?? [];
                this.diagnostics.set(key, list);
                const waiters = this.diagnosticWaiters.get(key);
                if (waiters !== undefined) {
                    this.diagnosticWaiters.delete(key);
                    for (const waiter of waiters) {
                        clearTimeout(waiter.timer);
                        waiter.resolve(list);
                    }
                }
            }
        } else if (message.method === showMessageMethod) {
            this.messages.push((message.params as { message: string }).message);
        }
    }

    private failAllPending(error: Error): void {
        for (const [id, waiter] of this.pending.entries()) {
            clearTimeout(waiter.timer);
            waiter.reject(error);
            this.pending.delete(id);
        }
        for (const [key, waiters] of this.diagnosticWaiters.entries()) {
            for (const waiter of waiters) {
                clearTimeout(waiter.timer);
                waiter.reject(error);
            }
            this.diagnosticWaiters.delete(key);
        }
    }

    private async sendMessage(payload: Record<string, unknown>): Promise<void> {
        const body = utf8Encoder.encode(JSON.stringify(payload));
        const header = utf8Encoder.encode(`Content-Length: ${body.length}\r\n\r\n`);
        const frame = new Uint8Array(header.length + body.length);
        frame.set(header, 0);
        frame.set(body, header.length);
        this.proc.stdin.write(frame);
        await this.proc.stdin.flush();
    }

    waitForDiagnostics(uri: string, timeoutMs = coldCppTimeoutMs): Promise<LspDiagnostic[]> {
        const key = diagnosticKey(uri);
        const existing = this.diagnostics.get(key);
        if (existing !== undefined) {
            return Promise.resolve(existing);
        }

        return new Promise<LspDiagnostic[]>((resolvePromise, rejectPromise) => {
            const timer = setTimeout(() => {
                const list = this.diagnosticWaiters.get(key);
                if (list !== undefined) {
                    const remaining = list.filter((entry) => entry.timer !== timer);
                    if (remaining.length === 0) {
                        this.diagnosticWaiters.delete(key);
                    } else {
                        this.diagnosticWaiters.set(key, remaining);
                    }
                }
                rejectPromise(new Error(`Timed out waiting for diagnostics for ${uri} after ${timeoutMs}ms`));
            }, timeoutMs);

            const list = this.diagnosticWaiters.get(key) ?? [];
            list.push({ resolve: resolvePromise, reject: rejectPromise, timer });
            this.diagnosticWaiters.set(key, list);
        });
    }

    async request(
        method: string,
        params?: unknown,
        timeoutMs = coldCppTimeoutMs,
    ): Promise<LspResponse> {
        const id = this.nextId;
        this.nextId += 1;

        const payload: Record<string, unknown> = {
            jsonrpc: "2.0",
            id,
            method,
        };
        if (params !== undefined) {
            payload.params = params;
        }

        const responsePromise = new Promise<LspResponse>((resolvePromise, rejectPromise) => {
            const timer = setTimeout(() => {
                this.pending.delete(id);
                rejectPromise(new Error(`LSP request ${method} timed out after ${timeoutMs}ms`));
            }, timeoutMs);

            this.pending.set(id, { resolve: resolvePromise, reject: rejectPromise, timer });
        });

        await this.sendMessage(payload);
        return responsePromise;
    }

    async requestThenCancel(method: string, params: unknown): Promise<LspResponse> {
        const id = this.nextId;
        const responsePromise = this.request(method, params);
        await this.notify(cancelRequestMethod, { id });
        return responsePromise;
    }

    async notify(method: string, params?: unknown): Promise<void> {
        const payload: Record<string, unknown> = {
            jsonrpc: "2.0",
            method,
        };
        if (params !== undefined) {
            payload.params = params;
        }
        await this.sendMessage(payload);
    }

    async initialize(rootUri: string, positionEncodings: readonly string[] = defaultPositionEncodings): Promise<LspResponse> {
        const capabilities: Record<string, unknown> = {
            general: {
                positionEncodings,
            },
            textDocument: {
                hover: { contentFormat: ["plaintext", "markdown"] },
                definition: { linkSupport: false },
                documentSymbol: { hierarchicalDocumentSymbolSupport: true },
                semanticTokens: {
                    requests: { full: true, range: true },
                },
            },
        };

        const response = await this.request("initialize", {
            processId: process.pid,
            rootUri,
            capabilities,
        });

        if (response.result !== undefined && typeof response.result === "object" && response.result !== null) {
            const resultObj = response.result as Record<string, unknown>;
            if (typeof resultObj.capabilities === "object" && resultObj.capabilities !== null) {
                this.serverCapabilities = resultObj.capabilities as Record<string, unknown>;
            }
        }

        return response;
    }

    async openDocument(filePath: string, languageId: string): Promise<void> {
        const uri = toFileUri(filePath);
        this.diagnostics.delete(diagnosticKey(uri));
        this.documentVersions.set(uri, 1);
        await this.notify("textDocument/didOpen", {
            textDocument: {
                uri,
                languageId,
                version: 1,
                text: readFileSync(filePath, "utf8"),
            },
        });
    }

    async changeDocument(filePath: string, text: string): Promise<void> {
        const uri = toFileUri(filePath);
        const nextVersion = (this.documentVersions.get(uri) ?? 1) + 1;
        this.documentVersions.set(uri, nextVersion);
        await this.notify("textDocument/didChange", {
            textDocument: {
                uri,
                version: nextVersion,
            },
            contentChanges: [{ text }],
        });
    }

    async closeDocument(filePath: string): Promise<void> {
        const uri = toFileUri(filePath);
        this.documentVersions.delete(uri);
        await this.notify("textDocument/didClose", {
            textDocument: { uri },
        });
    }

    async shutdownAndExit(timeoutMs = defaultCloseTimeoutMs): Promise<number> {
        if (!this.closed) {
            this.closed = true;
            await this.request("shutdown", null, timeoutMs);
            await this.notify("exit");
            this.proc.stdin.end();
        }
        return this.waitForExitAndDrain(timeoutMs);
    }

    async exitWithoutShutdown(timeoutMs = defaultCloseTimeoutMs): Promise<number> {
        if (!this.closed) {
            this.closed = true;
            await this.notify("exit");
            this.proc.stdin.end();
        }
        return this.waitForExitAndDrain(timeoutMs);
    }

    private async waitForExitAndDrain(timeoutMs: number): Promise<number> {
        const code = await waitForExit(this.proc, timeoutMs);
        await Promise.all([this.readLoopPromise, this.stderrLoopPromise]);
        return code;
    }

    async terminate(): Promise<void> {
        if (!this.closed) {
            this.closed = true;
            this.proc.kill();
        }
        await this.proc.exited;
        await Promise.all([this.readLoopPromise, this.stderrLoopPromise]);
    }

    getServerCapabilities(): Record<string, unknown> | null {
        return this.serverCapabilities;
    }

    getStderr(): string {
        return Buffer.concat(this.stderrChunks).toString("utf8");
    }
}
