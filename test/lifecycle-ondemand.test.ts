import { describe, expect, test } from "bun:test";
import { writeFileSync } from "node:fs";
import { join } from "node:path";
import {
    createIsolatedEnv,
    createTempDirectory,
    listDaemonPids,
    listWorkerPids,
    McpSession,
    runCli,
    writeCompileDatabase,
} from "./lanes";
import { laneManifestText, manifestFileName, waitUntil } from "./fixtures";
import {
    awaitSemanticReady,
    createCallerProject,
    createSimpleCppProject,
    edgeTestTimeoutMs,
    isToolError,
    mcpTargetArguments,
    requestLimitMs,
    systemIncludes,
    targetHeader,
    toolErrorText,
    watchTimeoutMs,
    workerExitTimeoutMs,
} from "./lifecycle-support";

const daemonLostMessage = "daemon connection lost";
const midStopCallerCount = 12;

async function verifyMidSessionStop(rootPath: string, homeDir: string, env: Record<string, string>): Promise<void> {
    const session = new McpSession(join(rootPath, manifestFileName), rootPath, env);

    try {
        expect((await session.discover()).error).toBeUndefined();
        const inFlight = session.callTool("impact", mcpTargetArguments(rootPath, targetHeader), requestLimitMs);
        expect(await waitUntil(async () => (await listDaemonPids(homeDir)).length > 0, watchTimeoutMs)).toBe(true);
        expect((await runCli(["--stop"], rootPath, env)).code).toBe(0);
        const failedReply = await inFlight;
        expect(isToolError(failedReply)).toBe(true);
        expect(toolErrorText(failedReply)).toContain(daemonLostMessage);
        expect(await waitUntil(async () => (await listDaemonPids(homeDir)).length === 0, watchTimeoutMs)).toBe(true);
        expect(await listDaemonPids(homeDir)).toHaveLength(0);

        const resumed = await session.callTool("documentSymbol", { file: targetHeader }, requestLimitMs);
        expect(resumed.error).toBeUndefined();
        expect(isToolError(resumed)).toBe(false);
        expect((await listDaemonPids(homeDir)).length).toBeGreaterThan(0);
    } finally {
        await session.close();
    }
}

describe("on-demand MCP and worker lifecycle lane", () => {
    test("MCP session starts daemon lazily, indexes semantically in background, reconnects after --stop, and exits on close", async () => {
        await using lazyEnv = await createIsolatedEnv("ling-mcp-ondemand-", false);
        const lazyHome = lazyEnv.env.HOME!;
        await using root = createSimpleCppProject("ling-mcp-ondemand-src-", "sample.cpp", ["int lazyValue() { return 1; }", "int lazyCaller() { return lazyValue(); }"], lazyEnv);
        const session = new McpSession(join(root.path, manifestFileName), root.path, lazyEnv.env);

        try {
            expect((await session.discover()).error).toBeUndefined();
            expect(await listDaemonPids(lazyHome)).toHaveLength(0);
            const firstReply = await session.callTool("documentSymbol", { file: "sample.cpp" }, requestLimitMs);
            expect(firstReply.error).toBeUndefined();
            expect(isToolError(firstReply)).toBe(false);
            expect(await awaitSemanticReady(session, root.path, "sample.cpp", "lazyValue")).toBe(true);
            expect((await listDaemonPids(lazyHome)).length).toBeGreaterThan(0);
            expect((await runCli(["--stop"], root.path, lazyEnv.env)).code).toBe(0);
            expect(await waitUntil(async () => (await listDaemonPids(lazyHome)).length === 0, watchTimeoutMs)).toBe(true);
            const reconnected = await session.callTool("documentSymbol", { file: "sample.cpp" }, requestLimitMs);
            expect(reconnected.error).toBeUndefined();
            expect(isToolError(reconnected)).toBe(false);
        } finally {
            await session.close();
        }

        expect(await waitUntil(async () => (await listDaemonPids(lazyHome)).length === 0, watchTimeoutMs)).toBe(true);
    }, edgeTestTimeoutMs);

    test("mid-session --stop fails an active request with daemon connection lost and stays idle until the next tool call", async () => {
        await using isolated = await createIsolatedEnv("ling-mcp-midstop-", false);
        await using root = createCallerProject("ling-mcp-midstop-src-", midStopCallerCount, systemIncludes, isolated);
        await verifyMidSessionStop(root.path, isolated.env.HOME!, isolated.env);
    }, edgeTestTimeoutMs);

    test("IndexWorker exits after idle timeout while daemon remains alive", async () => {
        await using isolated = await createIsolatedEnv("ling-worker-idle-", false);
        const homeDir = isolated.env.HOME!;
        await using root = createTempDirectory("ling-worker-idle-src-", isolated);
        const manifest = `${laneManifestText(false)}\n## daemon\n\n| name | value |\n|---|---|\n| timeout | 30000 |\n`;
        writeFileSync(join(root.path, manifestFileName), manifest, "utf8");
        writeFileSync(join(root.path, "sample.cpp"), "int idleValue() { return 1; }\nint idleCaller() { return idleValue(); }\n", "utf8");
        writeCompileDatabase(root.path, ["sample.cpp"]);
        const session = new McpSession(join(root.path, manifestFileName), root.path, isolated.env);

        try {
            expect((await session.discover()).error).toBeUndefined();
            const reply = await session.callTool("documentSymbol", { file: "sample.cpp" }, requestLimitMs);
            expect(reply.error).toBeUndefined();
            expect(await awaitSemanticReady(session, root.path, "sample.cpp", "idleValue")).toBe(true);
            expect(await waitUntil(async () => (await listWorkerPids()).length === 0, workerExitTimeoutMs)).toBe(true);
            expect((await listDaemonPids(homeDir)).length).toBeGreaterThan(0);
        } finally {
            await session.close();
        }
    }, edgeTestTimeoutMs);
});
