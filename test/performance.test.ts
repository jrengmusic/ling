import { afterAll, expect, test } from "bun:test";
import { rmSync } from "node:fs";
import { join } from "node:path";
import { awaitWholeIndex } from "./cases";
import { cliPositionArguments, semanticTier, toCommandAnswer, writeModule, writeModulesManifest, type OperationAnswer } from "./fixtures";
import { createIsolatedEnv, makeTempDirectory, recordExpected, runCli, type ProcessResult } from "./lanes";

const moduleCount = 48;
const impactCallCount = 20;
const callersPerModule = 2;
const coldIndexLimitMs = 3000;
const impactLimitMs = 200;
const peakMemoryLimitBytes = 600000000;
const performanceTimeoutMs = 120000;
const rootName = "base";
const rootWord = "baseValue";
const rootHeader = join(rootName, `${rootName}.h`);
const systemHeaders: readonly string[] = ["algorithm", "filesystem", "functional", "iostream", "map", "regex", "string", "unordered_map", "vector"];
const roots: string[] = [];

function makeModuleProject(): string {
    const root = makeTempDirectory("ling-P-01-");
    roots.push(root);
    writeModule(root, rootName, "", [...systemHeaders.map((header) => `#include <${header}>`), `int ${rootWord} (int input);`], [`int ${rootWord} (int input)`, "{", "    return input + 1;", "}"]);
    writeModulesManifest(root);

    for (let index = 0; index < moduleCount; index += 1) {
        const name = `part${index}`;
        const body = ["{", `    return ${rootWord} (input);`, "}"];
        writeModule(
            root,
            name,
            rootName,
            [`#include <${rootName}/${rootName}.h>`, `int ${name}Value (int input);`],
            [`int ${name}Value (int input)`, ...body, "", `#if PART_${index}_EXTRA`, `int ${name}Extra (int input)`, ...body, "#endif"],
        );
    }

    return root;
}

afterAll(() => {
    for (const root of roots) rmSync(root, { recursive: true, force: true });
});

test.skipIf(recordExpected)("P-01 the index time, the impact time and the peak memory stay under their limits", async () => {
    const root = makeModuleProject();
    const isolated = await createIsolatedEnv("ling-P-01-home-");
    let coldIndexMs = 0;
    let impactMs = 0;

    try {
        const coldStartMs = performance.now();
        await awaitWholeIndex(root, root, isolated.env, rootHeader, rootWord);
        coldIndexMs = performance.now() - coldStartMs;

        const impactArguments = ["impact", root, ...cliPositionArguments(root, rootHeader, rootWord)];
        const answers: ProcessResult[] = [];
        const impactStartMs = performance.now();

        for (let call = 0; call < impactCallCount; call += 1) {
            answers.push(await runCli(impactArguments, root, isolated.env));
        }

        impactMs = performance.now() - impactStartMs;

        for (const answer of answers) {
            expect(answer.code).toBe(0);
            const { result } = JSON.parse(toCommandAnswer(answer).stdout) as OperationAnswer<{ tier: string; total: number }>;
            expect(result.tier).toBe(semanticTier);
            expect(result.total).toBe(moduleCount * callersPerModule);
        }
    } finally {
        await isolated.cleanup();
    }

    const peakMemoryBytes = isolated.getPeakMemoryBytes();

    console.log(`P-01 cold index ${Math.round(coldIndexMs)} ms, impact ${Math.round(impactMs)} ms, peak memory ${peakMemoryBytes} bytes`);
    expect(coldIndexMs).toBeLessThan(coldIndexLimitMs);
    expect(impactMs).toBeLessThan(impactLimitMs);
    expect(peakMemoryBytes).toBeLessThan(peakMemoryLimitBytes);
}, performanceTimeoutMs);
