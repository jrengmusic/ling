import { beforeAll, afterAll, describe, expect, test } from "bun:test";
import { readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { awaitWholeIndex, expectAnswer, findSymbolLineColumn1Based, readLines } from "./cases";
import {
    cacheSubdirectory,
    compileDatabasePath,
    createIsolatedEnv,
    makeCppFixtureCopy,
    runCli,
    singleTestTimeoutMs,
    type IsolatedEnv,
} from "./lanes";
import {
    type CommandAnswer,
    corruptDatabaseText,
    cppShapeHeader,
    documentSymbolOf,
    toCommandAnswer,
    laneDebugSource,
    laneReleaseSource,
    laneDebugFolder,
    laneDebugSymbol,
    laneDebugWord,
    laneQuery,
    laneReleaseFolder,
    laneReleaseSymbol,
    makeLaneProject,
    manifestFileName,
    newerLogEpochSeconds,
    olderLogEpochSeconds,
    runWorkspaceQuery,
    shapeWord,
    withIsolatedEnv,
    listFilesUnder,
} from "./fixtures";

const validationFailureCode = 1;
const swapFileExtension = ".swap";
const symbolFileExtension = ".symbols";
const invertMask = 0xff;
const damagedHeaderBytes = 64;
const staleSwapStamp = "version=0 source=stale";
const emptyArrayResult = '"result":[]';
const brokenTableRow = "\n## broken table\n\n+-------+-------+\n| a     | b     |\n| c     |\n";
const daemonTimeoutRow = "\n## daemon\n\n| key | value |\n|---|---|\n| timeout | 0 |\n";
const unbuiltBinaryRow = "\n## binary\n\n| name | value |\n|---|---|\n| app | Builds/Release/app |\n";
const missingCommandColumnFrom = "| argument | command | flag";
const missingCommandColumnTo = "| argument | flag";
const missingExtensionColumnFrom = "| path  | extension | description";
const missingExtensionColumnTo = "| path  | description";
const unknownAliasFrom = "@root | cpp";
const unknownAliasTo = "@missing | cpp";

function symbolNamesOf(answer: CommandAnswer): string[] {
    const parsed = JSON.parse(answer.stdout) as { result: Array<{ name: string }> };
    return parsed.result.map((item) => item.name);
}

describe("manifest validation lane", () => {
    let isolated: IsolatedEnv;

    beforeAll(async () => {
        isolated = await createIsolatedEnv("ling-validate-test-");
    });

    afterAll(async () => {
        await isolated.cleanup();
    });

    async function rejectedManifest(name: string, mutate: (text: string) => string): Promise<void> {
        const root = makeCppFixtureCopy(`ling-${name}-`);
        try {
            const manifestPath = join(root, manifestFileName);
            writeFileSync(manifestPath, mutate(readFileSync(manifestPath, "utf8")), "utf8");
            const answer = await documentSymbolOf(manifestPath, root, isolated.env);
            expect(answer.code).toBe(validationFailureCode);
            expectAnswer(`validate-${name}`, answer, root);
        } finally {
            rmSync(root, { recursive: true, force: true });
        }
    }

    test("V-01 malformed markdown table in the manifest is rejected", async () => {
        await rejectedManifest("V-01", (text) => text + brokenTableRow);
    }, singleTestTimeoutMs);

    test("V-02 unknown @alias in a glob row is rejected", async () => {
        await rejectedManifest("V-02", (text) => text.replace(unknownAliasFrom, unknownAliasTo));
    }, singleTestTimeoutMs);

    test("V-03 zero daemon timeout is rejected", async () => {
        await rejectedManifest("V-03", (text) => text + daemonTimeoutRow);
    }, singleTestTimeoutMs);

    test("V-04 glob table without an extension column is rejected", async () => {
        await rejectedManifest("V-04", (text) => text.replace(missingExtensionColumnFrom, missingExtensionColumnTo));
    }, singleTestTimeoutMs);

    test("V-05 toolchain table without a command column is rejected", async () => {
        await rejectedManifest("V-05", (text) => text.replace(missingCommandColumnFrom, missingCommandColumnTo));
    }, singleTestTimeoutMs);

    test("V-07 unbuilt project answers with a build message, never an empty array", async () => {
        const root = makeCppFixtureCopy("ling-V-07-");
        try {
            rmSync(join(root, "Builds"), { recursive: true, force: true });
            const manifestPath = join(root, manifestFileName);
            writeFileSync(manifestPath, readFileSync(manifestPath, "utf8") + unbuiltBinaryRow, "utf8");
            const answer = await documentSymbolOf(manifestPath, root, isolated.env);
            expect(answer.stdout).not.toContain(emptyArrayResult);
            expectAnswer("validate-V-07", answer, root);
        } finally {
            rmSync(root, { recursive: true, force: true });
        }
    }, singleTestTimeoutMs);

    test("V-08 truncated compile_commands.json gives a rebuild message and no empty array", async () => {
        const root = makeCppFixtureCopy("ling-V-08-");
        try {
            writeFileSync(join(root, compileDatabasePath), corruptDatabaseText, "utf8");
            const answer = await documentSymbolOf(join(root, manifestFileName), root, isolated.env);
            expect(answer.stdout).not.toContain(emptyArrayResult);
            expectAnswer("validate-V-08", answer, root);
        } finally {
            rmSync(root, { recursive: true, force: true });
        }
    }, singleTestTimeoutMs);

    test("V-09 a swap file stamped with another version is rejected and the answer is unchanged", async () => {
        const root = makeCppFixtureCopy("ling-V-09-");
        try {
            const manifestPath = join(root, manifestFileName);
            await awaitWholeIndex(manifestPath, root, isolated.env, cppShapeHeader, shapeWord);
            const fresh = await documentSymbolOf(manifestPath, root, isolated.env);
            const swapFiles = listFilesUnder(join(root, cacheSubdirectory)).filter((file) => file.endsWith(swapFileExtension));
            expect(swapFiles.length).toBeGreaterThan(0);
            for (const swapFile of swapFiles) {
                writeFileSync(swapFile, `${staleSwapStamp}\n`, "utf8");
            }
            await awaitWholeIndex(manifestPath, root, isolated.env, cppShapeHeader, shapeWord);
            const rebuilt = await documentSymbolOf(manifestPath, root, isolated.env);
            expect(rebuilt.stdout).toBe(fresh.stdout);
            expectAnswer("validate-V-09", rebuilt, root);
        } finally {
            rmSync(root, { recursive: true, force: true });
        }
    }, singleTestTimeoutMs);

    test.each([
        ["V-10 a truncated symbol file is rejected and the answer is unchanged", (bytes: Uint8Array) => bytes.subarray(0, bytes.length / 2)],
        ["V-11 a symbol file with a damaged header is rejected and the answer is unchanged", (bytes: Uint8Array) => bytes.map((byte, index) => (index < damagedHeaderBytes ? byte ^ invertMask : byte))],
    ])("%s", async (title, damage: (bytes: Uint8Array) => Uint8Array) => {
        const root = makeCppFixtureCopy("ling-V-symbols-");
        try {
            const manifestPath = join(root, manifestFileName);
            await awaitWholeIndex(manifestPath, root, isolated.env, cppShapeHeader, shapeWord);
            const fresh = await documentSymbolOf(manifestPath, root, isolated.env);
            const found = findSymbolLineColumn1Based(readLines(join(root, cppShapeHeader)), shapeWord);
            const referencesArguments = [manifestPath, cppShapeHeader, String(found.line), String(found.column)];
            const freshReferences = toCommandAnswer(await runCli(["findReferences", ...referencesArguments], root, isolated.env));
            const symbolFiles = listFilesUnder(join(root, cacheSubdirectory)).filter((file) => file.endsWith(symbolFileExtension));
            expect(symbolFiles.length).toBeGreaterThan(0);
            for (const symbolFile of symbolFiles) {
                writeFileSync(symbolFile, damage(readFileSync(symbolFile)));
            }
            await withIsolatedEnv("ling-V-symbols-second-", async (env) => {
                await awaitWholeIndex(manifestPath, root, env, cppShapeHeader, shapeWord);
                expect((await documentSymbolOf(manifestPath, root, env)).stdout).toBe(fresh.stdout);
                expect(toCommandAnswer(await runCli(["findReferences", ...referencesArguments], root, env)).stdout).toBe(freshReferences.stdout);
            });
        } finally {
            rmSync(root, { recursive: true, force: true });
        }
    }, singleTestTimeoutMs);
    test.each([
        ["rejects module paths missing path column", "\n## module paths\n\n| prefix |\n| --- |\n| ext_ |\n", "pattern column not declared"],
        ["rejects ignored units with empty value cell", "\n## ignored units\n\n| value |\n| --- |\n| |\n", "pattern value is empty"],
        ["rejects unknown alias in module paths", "\n## module paths\n\n| prefix | path |\n| --- | --- |\n| ext_ | @missing |\n", "unknown index alias"],
        ["rejects unknown platform in platform macros", "\n## platform macros\n\n| name | platform |\n| --- | --- |\n| FOO_PLAT | solaris |\n", "unknown platform"],
    ])("%s", async (title, appendix, expectedError) => {
        const root = makeCppFixtureCopy("ling-manifest-config-");
        try {
            const manifestPath = join(root, manifestFileName);
            writeFileSync(manifestPath, readFileSync(manifestPath, "utf8") + appendix, "utf8");
            const answer = await documentSymbolOf(manifestPath, root, isolated.env);
            expect(answer.code).toBe(validationFailureCode);
            expect(answer.stderr).toContain(expectedError);
        } finally {
            rmSync(root, { recursive: true, force: true });
        }
    }, singleTestTimeoutMs);
});

describe("toolchain lane selection lane", () => {
    let isolated: IsolatedEnv;
    const roots: string[] = [];

    beforeAll(async () => {
        isolated = await createIsolatedEnv("ling-lane-test-");
    });

    afterAll(async () => {
        await isolated.cleanup();
        for (const root of roots) {
            rmSync(root, { recursive: true, force: true });
        }
    });

    async function laneAnswer(name: string, root: string, word?: string): Promise<CommandAnswer> {
        const answer = toCommandAnswer(await runWorkspaceQuery(join(root, manifestFileName), root, isolated.env, laneQuery, word));
        expectAnswer(`lane-${name}`, answer, root);
        return answer;
    }

    test("L-01 only Builds/Debug built selects debug with no word", async () => {
        const root = makeLaneProject("ling-L-01-", [{ folder: laneDebugFolder, logEpochSeconds: newerLogEpochSeconds }], true);
        roots.push(root);
        await awaitWholeIndex(join(root, manifestFileName), root, isolated.env, laneDebugSource, laneDebugSymbol);
        const names = symbolNamesOf(await laneAnswer("L-01", root));
        expect(names).toContain(laneDebugSymbol);
        expect(names).not.toContain(laneReleaseSymbol);
    }, singleTestTimeoutMs);

    test("L-02 only Builds/Release built selects the default lane", async () => {
        const root = makeLaneProject("ling-L-02-", [{ folder: laneReleaseFolder, logEpochSeconds: newerLogEpochSeconds }], true);
        roots.push(root);
        await awaitWholeIndex(join(root, manifestFileName), root, isolated.env, laneReleaseSource, laneReleaseSymbol);
        const names = symbolNamesOf(await laneAnswer("L-02", root));
        expect(names).toContain(laneReleaseSymbol);
        expect(names).not.toContain(laneDebugSymbol);
    }, singleTestTimeoutMs);

    test("L-03 newer Release .ninja_log selects the default lane", async () => {
        const root = makeLaneProject(
            "ling-L-03-",
            [
                { folder: laneDebugFolder, logEpochSeconds: olderLogEpochSeconds },
                { folder: laneReleaseFolder, logEpochSeconds: newerLogEpochSeconds },
            ],
            true,
        );
        roots.push(root);
        await awaitWholeIndex(join(root, manifestFileName), root, isolated.env, laneReleaseSource, laneReleaseSymbol);
        const names = symbolNamesOf(await laneAnswer("L-03", root));
        expect(names).toContain(laneReleaseSymbol);
        expect(names).not.toContain(laneDebugSymbol);
    }, singleTestTimeoutMs);

    test("L-04 equal .ninja_log mtimes tie-break to the first lane of the toolchain table", async () => {
        const root = makeLaneProject(
            "ling-L-04-",
            [
                { folder: laneDebugFolder, logEpochSeconds: newerLogEpochSeconds },
                { folder: laneReleaseFolder, logEpochSeconds: newerLogEpochSeconds },
            ],
            true,
        );
        roots.push(root);
        await awaitWholeIndex(join(root, manifestFileName), root, isolated.env, laneReleaseSource, laneReleaseSymbol);
        await laneAnswer("L-04", root);
    }, singleTestTimeoutMs);

    test("L-05 no lane built, manifest declares debug: the answer is the build message", async () => {
        const root = makeLaneProject("ling-L-05-", [], true);
        roots.push(root);
        await laneAnswer("L-05", root);
    }, singleTestTimeoutMs);

    test("L-06 no lane built, no debug lane: the answer is the build message", async () => {
        const root = makeLaneProject("ling-L-06-", [], false);
        roots.push(root);
        await laneAnswer("L-06", root);
    }, singleTestTimeoutMs);

    test("L-07 explicit --debug overrides a newer Release .ninja_log", async () => {
        const root = makeLaneProject(
            "ling-L-07-",
            [
                { folder: laneDebugFolder, logEpochSeconds: olderLogEpochSeconds },
                { folder: laneReleaseFolder, logEpochSeconds: newerLogEpochSeconds },
            ],
            true,
        );
        roots.push(root);
        await awaitWholeIndex(join(root, manifestFileName), root, isolated.env, laneDebugSource, laneDebugSymbol, laneDebugWord);
        const names = symbolNamesOf(await laneAnswer("L-07", root, laneDebugWord));
        expect(names).toContain(laneDebugSymbol);
        expect(names).not.toContain(laneReleaseSymbol);
    }, singleTestTimeoutMs);
});
