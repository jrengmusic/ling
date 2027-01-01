import { expect, test } from "bun:test";
import { join } from "node:path";
import { awaitWholeIndex, findSymbolLineColumn1Based, readLines } from "./cases";
import { semanticTier, waitUntil, writeModule, writeModulesManifest } from "./fixtures";
import { createIsolatedEnv, createTempDirectory, listWorkerPids, McpSession, recordExpected, type IsolatedEnv, type TempDirectory } from "./lanes";

const moduleCount = 48;
const impactCallCount = 20;
const callersPerModule = 2;
const coldIndexLimitMs = 3000;
const impactLimitMs = 200;
const peakMemoryLimitBytes = 600000000;
const performanceTimeoutMs = 120000;
const workerExitTimeoutMs = 10000;
const rootName = "base";
const rootWord = "baseValue";
const rootHeader = join(rootName, `${rootName}.h`);
const systemHeaders: readonly string[] = ["algorithm", "filesystem", "functional", "iostream", "map", "regex", "string", "unordered_map", "vector"];

async function createModuleProject(owner?: IsolatedEnv): Promise<TempDirectory> {
    const root = createTempDirectory("ling-P-01-", owner);
    try {
        writeModule(root.path, rootName, "", [...systemHeaders.map((header) => `#include <${header}>`), `int ${rootWord} (int input);`], [`int ${rootWord} (int input)`, "{", "    return input + 1;", "}"]);
        writeModulesManifest(root.path);

        for (let index = 0; index < moduleCount; index += 1) {
            const name = `part${index}`;
            const body = ["{", `    return ${rootWord} (input);`, "}"];
            writeModule(
                root.path,
                name,
                rootName,
                [`#include <${rootName}/${rootName}.h>`, `int ${name}Value (int input);`],
                [`int ${name}Value (int input)`, ...body, "", `#if PART_${index}_EXTRA`, `int ${name}Extra (int input)`, ...body, "#endif"],
            );
        }

        return root;
    } catch (error) {
        await root[Symbol.asyncDispose]();
        throw error;
    }
}

async function measureImpactCalls(rootPath: string, env: Record<string, string>, toolArguments: Record<string, unknown>): Promise<{ impactMs: number; answers: Array<Record<string, unknown>> }> {
    const answers: Array<Record<string, unknown>> = [];
    const session = new McpSession(rootPath, rootPath, env);
    let impactMs = 0;
    let closed: { code: number; stderr: string };

    try {
        const discovered = await session.discover();
        expect(discovered.error).toBeUndefined();
        const warmup = await session.callTool("impact", toolArguments, performanceTimeoutMs);
        expect(warmup.error).toBeUndefined();
        const impactStartMs = performance.now();

        for (let call = 0; call < impactCallCount; call += 1) {
            answers.push(await session.callTool("impact", toolArguments, performanceTimeoutMs));
        }

        impactMs = performance.now() - impactStartMs;
    } finally {
        closed = await session.close();
    }

    expect(closed.code).toBe(0);
    return { impactMs, answers };
}

test.skipIf(recordExpected)("P-01 the index time, the impact time and the peak memory stay under their limits", async () => {
    await using isolated = await createIsolatedEnv("ling-P-01-home-");
    await using root = await createModuleProject(isolated);

    const coldStartMs = performance.now();
    await awaitWholeIndex(root.path, root.path, isolated.env, rootHeader, rootWord);
    const coldIndexMs = performance.now() - coldStartMs;

    const found = findSymbolLineColumn1Based(readLines(join(root.path, rootHeader)), rootWord);
    const { impactMs, answers } = await measureImpactCalls(root.path, isolated.env, { file: rootHeader, line: found.line, column: found.column });

    for (const answer of answers) {
        expect(answer.error).toBeUndefined();
        const result = answer.result as { isError?: boolean; structuredContent?: { tier: string; total: number } };
        expect(result.isError).not.toBe(true);
        expect(result.structuredContent?.tier).toBe(semanticTier);
        expect(result.structuredContent?.total).toBe(moduleCount * callersPerModule);
    }

    expect(await waitUntil(async () => (await listWorkerPids()).length === 0, workerExitTimeoutMs)).toBe(true);

    const peakMemoryBytes = isolated.getPeakMemoryBytes();
    console.log(`P-01 cold index ${Math.round(coldIndexMs)} ms, impact ${Math.round(impactMs)} ms, peak memory ${peakMemoryBytes} bytes`);
    expect(coldIndexMs).toBeLessThan(coldIndexLimitMs);
    expect(impactMs).toBeLessThan(impactLimitMs);
    expect(peakMemoryBytes).toBeLessThan(peakMemoryLimitBytes);
}, performanceTimeoutMs);
