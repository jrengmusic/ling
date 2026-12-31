import { beforeAll, afterAll, describe, expect, test } from "bun:test";
import { existsSync, mkdirSync, readdirSync, readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { awaitWholeIndex, expectAnswer, findSymbolLineColumn1Based, readLines } from "./cases";
import {
    cacheSubdirectory,
    compileDatabasePath,
    createCppFixtureCopy,
    createIsolatedEnv,
    manifestOwnerFileName,
    projectHashPattern,
    removeDirectory,
    runCli,
    singleTestTimeoutMs,
    type IsolatedEnv,
} from "./lanes";
import {
    type CommandAnswer,
    corruptDatabaseText,
    cppShapeHeader,
    createLaneProject,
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

function seedStaleCacheDirectories(directories: readonly string[], unmarkedHash: string, orphanedHash: string, deletedManifestPath: string): void {
    for (const baseDir of directories) {
        const unmarkedDir = join(baseDir, unmarkedHash);
        const orphanedDir = join(baseDir, orphanedHash);
        mkdirSync(unmarkedDir, { recursive: true });
        writeFileSync(join(unmarkedDir, "stale.symbols"), "stale", "utf8");
        mkdirSync(orphanedDir, { recursive: true });
        writeFileSync(join(orphanedDir, manifestOwnerFileName), deletedManifestPath, "utf8");
        writeFileSync(join(orphanedDir, "stale.symbols"), "stale", "utf8");
    }
}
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
        await isolated[Symbol.asyncDispose]();
    }, singleTestTimeoutMs);

    async function rejectedManifest(name: string, mutate: (text: string) => string): Promise<void> {
        await using root = createCppFixtureCopy(`ling-${name}-`, isolated);
        const manifestPath = join(root.path, manifestFileName);
        writeFileSync(manifestPath, mutate(readFileSync(manifestPath, "utf8")), "utf8");
        const answer = await documentSymbolOf(manifestPath, root.path, isolated.env);
        expect(answer.code).toBe(validationFailureCode);
        expectAnswer(`validate-${name}`, answer, root.path);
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
        await using root = createCppFixtureCopy("ling-V-07-", isolated);
        await removeDirectory(join(root.path, "Builds"));
        const manifestPath = join(root.path, manifestFileName);
        writeFileSync(manifestPath, readFileSync(manifestPath, "utf8") + unbuiltBinaryRow, "utf8");
        const answer = await documentSymbolOf(manifestPath, root.path, isolated.env);
        expect(answer.stdout).not.toContain(emptyArrayResult);
        expectAnswer("validate-V-07", answer, root.path);
    }, singleTestTimeoutMs);

    test("V-08 truncated compile_commands.json gives a rebuild message and no empty array", async () => {
        await using root = createCppFixtureCopy("ling-V-08-", isolated);
        writeFileSync(join(root.path, compileDatabasePath), corruptDatabaseText, "utf8");
        const answer = await documentSymbolOf(join(root.path, manifestFileName), root.path, isolated.env);
        expect(answer.stdout).not.toContain(emptyArrayResult);
        expectAnswer("validate-V-08", answer, root.path);
    }, singleTestTimeoutMs);

    test("V-09 a swap file stamped with another version is rejected and the answer is unchanged", async () => {
        await using root = createCppFixtureCopy("ling-V-09-", isolated);
        const manifestPath = join(root.path, manifestFileName);
        await awaitWholeIndex(manifestPath, root.path, isolated.env, cppShapeHeader, shapeWord);
        const fresh = await documentSymbolOf(manifestPath, root.path, isolated.env);
        const swapFiles = listFilesUnder(join(root.path, cacheSubdirectory)).filter((file) => file.endsWith(swapFileExtension));
        expect(swapFiles.length).toBeGreaterThan(0);
        for (const swapFile of swapFiles) {
            writeFileSync(swapFile, `${staleSwapStamp}\n`, "utf8");
        }
        await awaitWholeIndex(manifestPath, root.path, isolated.env, cppShapeHeader, shapeWord);
        const rebuilt = await documentSymbolOf(manifestPath, root.path, isolated.env);
        expect(rebuilt.stdout).toBe(fresh.stdout);
        expectAnswer("validate-V-09", rebuilt, root.path);
    }, singleTestTimeoutMs);

    test.each([
        ["V-10 a truncated symbol file is rejected and the answer is unchanged", (bytes: Uint8Array) => bytes.subarray(0, bytes.length / 2)],
        ["V-11 a symbol file with a damaged header is rejected and the answer is unchanged", (bytes: Uint8Array) => bytes.map((byte, index) => (index < damagedHeaderBytes ? byte ^ invertMask : byte))],
    ])("%s", async (title, damage: (bytes: Uint8Array) => Uint8Array) => {
        await using root = createCppFixtureCopy("ling-V-symbols-");
        const manifestPath = join(root.path, manifestFileName);
        const found = findSymbolLineColumn1Based(readLines(join(root.path, cppShapeHeader)), shapeWord);
        const referencesArguments = [manifestPath, cppShapeHeader, String(found.line), String(found.column)];
        let freshStdout = "";
        let freshReferencesStdout = "";
        await withIsolatedEnv("ling-V-symbols-first-", async (env) => {
            await awaitWholeIndex(manifestPath, root.path, env, cppShapeHeader, shapeWord);
            freshStdout = (await documentSymbolOf(manifestPath, root.path, env)).stdout;
            freshReferencesStdout = toCommandAnswer(await runCli(["findReferences", ...referencesArguments], root.path, env)).stdout;
        });
        const symbolFiles = listFilesUnder(join(root.path, cacheSubdirectory)).filter((file) => file.endsWith(symbolFileExtension));
        expect(symbolFiles.length).toBeGreaterThan(0);
        for (const symbolFile of symbolFiles) {
            writeFileSync(symbolFile, damage(readFileSync(symbolFile)));
        }
        await withIsolatedEnv("ling-V-symbols-second-", async (env) => {
            await awaitWholeIndex(manifestPath, root.path, env, cppShapeHeader, shapeWord);
            expect((await documentSymbolOf(manifestPath, root.path, env)).stdout).toBe(freshStdout);
            expect(toCommandAnswer(await runCli(["findReferences", ...referencesArguments], root.path, env)).stdout).toBe(freshReferencesStdout);
        });
    }, singleTestTimeoutMs);

    test.each([
        ["rejects module paths missing path column", "\n## module paths\n\n| prefix |\n| --- |\n| ext_ |\n", "pattern column not declared"],
        ["rejects ignored units with empty value cell", "\n## ignored units\n\n| value |\n| --- |\n| |\n", "pattern value is empty"],
        ["rejects unknown alias in module paths", "\n## module paths\n\n| prefix | path |\n| --- | --- |\n| ext_ | @missing |\n", "unknown index alias"],
        ["rejects unknown platform in platform macros", "\n## platform macros\n\n| name | platform |\n| --- | --- |\n| FOO_PLAT | solaris |\n", "unknown platform"],
    ])("%s", async (title, appendix, expectedError) => {
        await using root = createCppFixtureCopy("ling-manifest-config-", isolated);
        const manifestPath = join(root.path, manifestFileName);
        writeFileSync(manifestPath, readFileSync(manifestPath, "utf8") + appendix, "utf8");
        const answer = await documentSymbolOf(manifestPath, root.path, isolated.env);
        expect(answer.code).toBe(validationFailureCode);
        expect(answer.stderr).toContain(expectedError);
    }, singleTestTimeoutMs);

    test("prunes stale project hash caches while keeping the active project cache", async () => {
        await using root = createCppFixtureCopy("ling-cache-prune-", isolated);
        const manifestPath = join(root.path, manifestFileName);
        const swapCacheDir = join(root.path, cacheSubdirectory);
        const globalCacheDir = join(isolated.env.HOME!, cacheSubdirectory);
        const unmarkedStaleHash = "0123456789abcdef";
        const orphanedStaleHash = "fedcba9876543210";
        const deletedManifestPath = join(root.path, "deleted-project-info.md");

        seedStaleCacheDirectories([swapCacheDir, globalCacheDir], unmarkedStaleHash, orphanedStaleHash, deletedManifestPath);

        await awaitWholeIndex(manifestPath, root.path, isolated.env, cppShapeHeader, shapeWord);

        for (const baseDir of [swapCacheDir, globalCacheDir]) {
            expect(existsSync(join(baseDir, unmarkedStaleHash))).toBe(false);
            expect(existsSync(join(baseDir, orphanedStaleHash))).toBe(false);
        }

        const activeHashDirs = readdirSync(swapCacheDir, { withFileTypes: true })
            .filter((entry) => entry.isDirectory() && projectHashPattern.test(entry.name))
            .map((entry) => entry.name);
        expect(activeHashDirs).toHaveLength(1);
        const activeHash = activeHashDirs[0]!;
        const normalizeForCompare = (value: string): string => process.platform === "win32" ? value.replaceAll("\\", "/").toLowerCase() : value;
        expect(normalizeForCompare(readFileSync(join(swapCacheDir, activeHash, manifestOwnerFileName), "utf8").trim())).toBe(normalizeForCompare(manifestPath));
        expect(normalizeForCompare(readFileSync(join(globalCacheDir, activeHash, manifestOwnerFileName), "utf8").trim())).toBe(normalizeForCompare(manifestPath));
        expect(listFilesUnder(join(swapCacheDir, activeHash)).some((file) => file.endsWith(symbolFileExtension))).toBe(true);
    }, singleTestTimeoutMs);
});

describe("toolchain lane selection lane", () => {
    let isolated: IsolatedEnv;

    beforeAll(async () => {
        isolated = await createIsolatedEnv("ling-lane-test-");
    });

    afterAll(async () => {
        await isolated[Symbol.asyncDispose]();
    }, singleTestTimeoutMs);

    async function laneAnswer(name: string, root: string, word?: string): Promise<CommandAnswer> {
        const answer = toCommandAnswer(await runWorkspaceQuery(join(root, manifestFileName), root, isolated.env, laneQuery, word));
        expectAnswer(`lane-${name}`, answer, root);
        return answer;
    }

    test("L-01 only Builds/Debug built selects debug with no word", async () => {
        await using root = createLaneProject("ling-L-01-", [{ folder: laneDebugFolder, logEpochSeconds: newerLogEpochSeconds }], true, isolated);
        await awaitWholeIndex(join(root.path, manifestFileName), root.path, isolated.env, laneDebugSource, laneDebugSymbol);
        const names = symbolNamesOf(await laneAnswer("L-01", root.path));
        expect(names).toContain(laneDebugSymbol);
        expect(names).not.toContain(laneReleaseSymbol);
    }, singleTestTimeoutMs);

    test("L-02 only Builds/Release built selects the default lane", async () => {
        await using root = createLaneProject("ling-L-02-", [{ folder: laneReleaseFolder, logEpochSeconds: newerLogEpochSeconds }], true, isolated);
        await awaitWholeIndex(join(root.path, manifestFileName), root.path, isolated.env, laneReleaseSource, laneReleaseSymbol);
        const names = symbolNamesOf(await laneAnswer("L-02", root.path));
        expect(names).toContain(laneReleaseSymbol);
        expect(names).not.toContain(laneDebugSymbol);
    }, singleTestTimeoutMs);

    test("L-03 newer Release .ninja_log selects the default lane", async () => {
        await using root = createLaneProject(
            "ling-L-03-",
            [
                { folder: laneDebugFolder, logEpochSeconds: olderLogEpochSeconds },
                { folder: laneReleaseFolder, logEpochSeconds: newerLogEpochSeconds },
            ],
            true,
            isolated,
        );
        await awaitWholeIndex(join(root.path, manifestFileName), root.path, isolated.env, laneReleaseSource, laneReleaseSymbol);
        const names = symbolNamesOf(await laneAnswer("L-03", root.path));
        expect(names).toContain(laneReleaseSymbol);
        expect(names).not.toContain(laneDebugSymbol);
    }, singleTestTimeoutMs);

    test("L-04 equal .ninja_log mtimes tie-break to the first lane of the toolchain table", async () => {
        await using root = createLaneProject(
            "ling-L-04-",
            [
                { folder: laneDebugFolder, logEpochSeconds: newerLogEpochSeconds },
                { folder: laneReleaseFolder, logEpochSeconds: newerLogEpochSeconds },
            ],
            true,
            isolated,
        );
        await awaitWholeIndex(join(root.path, manifestFileName), root.path, isolated.env, laneReleaseSource, laneReleaseSymbol);
        await laneAnswer("L-04", root.path);
    }, singleTestTimeoutMs);

    test("L-05 no lane built, manifest declares debug: the answer is the build message", async () => {
        await using root = createLaneProject("ling-L-05-", [], true, isolated);
        await laneAnswer("L-05", root.path);
    }, singleTestTimeoutMs);

    test("L-06 no lane built, no debug lane: the answer is the build message", async () => {
        await using root = createLaneProject("ling-L-06-", [], false, isolated);
        await laneAnswer("L-06", root.path);
    }, singleTestTimeoutMs);

    test("L-07 explicit --debug overrides a newer Release .ninja_log", async () => {
        await using root = createLaneProject(
            "ling-L-07-",
            [
                { folder: laneDebugFolder, logEpochSeconds: olderLogEpochSeconds },
                { folder: laneReleaseFolder, logEpochSeconds: newerLogEpochSeconds },
            ],
            true,
            isolated,
        );
        await awaitWholeIndex(join(root.path, manifestFileName), root.path, isolated.env, laneDebugSource, laneDebugSymbol, laneDebugWord);
        const names = symbolNamesOf(await laneAnswer("L-07", root.path, laneDebugWord));
        expect(names).toContain(laneDebugSymbol);
        expect(names).not.toContain(laneReleaseSymbol);
    }, singleTestTimeoutMs);
});
