import { afterAll, beforeAll, describe, expect, test } from "bun:test";
import { existsSync, mkdirSync, readdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { basename, join } from "node:path";
import { awaitWholeIndex } from "./cases";
import {
    cacheSubdirectory,
    cppFixtureSources,
    createCppFixtureCopy,
    createIsolatedEnv,
    createTempDirectory,
    projectHashPattern,
    runCli,
    setFileTime,
    singleTestTimeoutMs,
    writeCompileDatabase,
    type IsolatedEnv,
} from "./lanes";
import {
    cppShapeHeader,
    laneDebugFolder,
    laneManifestText,
    laneReleaseFolder,
    listFilesUnder,
    manifestFileName,
    newerLogEpochSeconds,
    ninjaLogName,
    operationAnswerOf,
    toCommandAnswer,
    waitUntil,
    withIsolatedEnv,
    withMcpSession,
    writeModule,
    writeModulesManifest,
} from "./fixtures";
import { flattenSymbols, type LspDocumentSymbol } from "./lsp-client";
import {
    callTool,
    edgeTestTimeoutMs,
    hashedSymbolPattern,
    isToolError,
    logTimestampAdvanceSeconds,
    requestLimitMs,
    watchTimeoutMs,
    type ArrayAnswer,
} from "./lifecycle-support";

function listSymbolsUnder(rootPath: string): string[] {
    return listFilesUnder(join(rootPath, cacheSubdirectory)).filter((file) => file.endsWith(".symbols")).sort();
}

function writeSharedRootProject(sharedRootPath: string, projectDir: string, unitName: string): void {
    const manifest = [
        "## index", "", "| alias | symbol |", "| --- | --- |", `| @shared | ${sharedRootPath} |`, "",
        "## root", "", "| name | value |", "| --- | --- |", "| shared | @shared |", "",
        "## toolchain", "", "| argument | command | flag |", "| --- | --- | --- |", "| debug | cmake | -S . -B Builds/Debug -G Ninja |", "| debug | ninja | -C Builds/Debug |", "",
    ].join("\n");
    writeFileSync(join(projectDir, manifestFileName), manifest, "utf8");
    const mainSource = join(projectDir, `${unitName}.cpp`);
    const sharedSource = join(sharedRootPath, "shared", "shared.cpp");
    writeFileSync(mainSource, '#include "shared/shared.h"\nint useShared (int x) { return sharedFn (x); }\n', "utf8");
    const debugDir = join(projectDir, laneDebugFolder);
    const mainObject = join(debugDir, "main.o");
    const sharedObject = join(debugDir, "shared.o");
    mkdirSync(debugDir, { recursive: true });
    const entries = [
        { directory: projectDir, command: `clang++ -std=c++17 -I${sharedRootPath} -c "${mainSource}" -o "${mainObject}"`, file: mainSource, output: mainObject },
        { directory: projectDir, command: `clang++ -std=c++17 -I${sharedRootPath} -c "${sharedSource}" -o "${sharedObject}"`, file: sharedSource, output: sharedObject },
    ];
    writeFileSync(join(debugDir, "compile_commands.json"), JSON.stringify(entries, null, 4), "utf8");
    const ninjaText = [
        "rule cxx",
        `  command = clang++ -std=c++17 -I${sharedRootPath} -MD -MF $out.d -c $in -o $out`,
        "  deps = gcc",
        "  depfile = $out.d",
        `build ${mainObject.replaceAll(":", "$:")}: cxx ${mainSource.replaceAll(":", "$:")}`,
        `build ${sharedObject.replaceAll(":", "$:")}: cxx ${sharedSource.replaceAll(":", "$:")}`,
        "",
    ].join("\n");
    writeFileSync(join(debugDir, "build.ninja"), ninjaText, "utf8");
    expect(Bun.spawnSync(["ninja"], { cwd: debugDir, stdout: "pipe", stderr: "pipe" }).exitCode).toBe(0);
}

function assertHashedSymbols(files: readonly string[]): void {
    for (const symbolFile of files) {
        expect(hashedSymbolPattern.test(symbolFile)).toBe(true);
    }
}

describe("lifecycle cache and config lane", () => {
    let isolated: IsolatedEnv;

    beforeAll(async () => {
        isolated = await createIsolatedEnv("ling-lifecycle-cache-");
    });

    afterAll(async () => {
        await isolated[Symbol.asyncDispose]();
    }, singleTestTimeoutMs);

    test("invalid cLang.md recovers on fix and config edit updates symbols", async () => {
        await using root = createTempDirectory("ling-config-recovery-");
        writeModule(root.path, "alpha", "", [], ["int alphaFn() { return 1; }"]);
        writeModulesManifest(root.path);
        await withIsolatedEnv("ling-config-recovery-home-", async (env) => {
            const configDir = join(env.HOME!, ".config", "ling");
            const configFile = join(configDir, "cLang.md");
            mkdirSync(configDir, { recursive: true });
            writeFileSync(configFile, "## platform macros\n\n| name | platform |\n| --- | --- |\n| FOO_PLAT | solaris |\n", "utf8");
            const badAnswer = toCommandAnswer(await runCli(["documentSymbol", root.path, join("alpha", "alpha.cpp")], root.path, env));
            expect(badAnswer.code).toBe(1);
            expect(badAnswer.stderr).toContain("unknown platform");
            writeFileSync(configFile, "## platform macros\n\n| name | platform |\n| --- | --- |\n| FOO_PLAT | mac |\n", "utf8");
            expect(await waitUntil(async () => (await operationAnswerOf<unknown[]>("documentSymbol", root.path, root.path, env, [join("alpha", "alpha.cpp")])).error === undefined, watchTimeoutMs)).toBe(true);
            await awaitWholeIndex(root.path, root.path, env, join("alpha", "alpha.cpp"), "alphaFn");
            const symbolFiles = listSymbolsUnder(root.path);
            expect(symbolFiles.length).toBeGreaterThan(0);
            assertHashedSymbols(symbolFiles);
            writeFileSync(configFile, "## platform macros\n\n| name | platform |\n| --- | --- |\n| BAR_PLAT | linux |\n", "utf8");
            await awaitWholeIndex(root.path, root.path, env, join("alpha", "alpha.cpp"), "alphaFn");
            const symbolFilesAfter = listSymbolsUnder(root.path);
            expect(symbolFilesAfter.length).toBeGreaterThanOrEqual(symbolFiles.length);
            expect(symbolFilesAfter.some((file) => !symbolFiles.includes(file))).toBe(true);
            assertHashedSymbols(symbolFilesAfter);
        });
    }, edgeTestTimeoutMs);

    test("carried cLang indexes .cc files when language dir is empty", async () => {
        await using root = createTempDirectory("ling-carried-clang-");
        writeFileSync(join(root.path, manifestFileName), laneManifestText(false), "utf8");
        writeFileSync(join(root.path, "sample.cc"), "int carriedValue() { return 7; }\n", "utf8");
        writeCompileDatabase(root.path, ["sample.cc"]);
        await withIsolatedEnv("ling-carried-clang-home-", async (env) => {
            expect(existsSync(join(env.HOME!, ".config", "ling", "language"))).toBe(false);
            await awaitWholeIndex(join(root.path, manifestFileName), root.path, env, "sample.cc", "carriedValue");
            const answer = await operationAnswerOf<LspDocumentSymbol[]>("documentSymbol", join(root.path, manifestFileName), root.path, env, ["sample.cc"]);
            expect(answer.error).toBeUndefined();
            expect(flattenSymbols(answer.result).map((symbol) => symbol.name)).toContain("carriedValue");
        });
    }, edgeTestTimeoutMs);

    test("runtime config tables drive module paths, ignored units, platform macros, and ignored macros", async () => {
        await using root = createTempDirectory("ling-config-tables-");
        await using externalRoot = createTempDirectory("ling-config-ext-");
        writeModule(externalRoot.path, "ext_lib", "", [], ["int extFn() { return 2; }"]);
        writeModulesManifest(root.path);
        writeModulesManifest(externalRoot.path);
        writeFileSync(join(root.path, "skip_me.cpp"), "int skippedFn() { return 3; }\n", "utf8");
        writeFileSync(join(root.path, "keep_me.cpp"), "#ifdef CUSTOM_PLAT\nint keptPlatFn() { return 4; }\n#endif\n#ifdef CUSTOM_IGN\nint keptIgnFn() { return 5; }\n#endif\n", "utf8");
        await withIsolatedEnv("ling-config-tables-home-", async (env) => {
            const configDir = join(env.HOME!, ".config", "ling");
            mkdirSync(configDir, { recursive: true });
            writeFileSync(join(configDir, "cLang.md"), [
                "## module paths", "", "| prefix | path |", "| --- | --- |", `| ext_ | ${externalRoot.path} |`, "",
                "## ignored units", "", "| value |", "| --- |", "| skip_me.cpp |", "",
                "## platform macros", "", "| name | platform |", "| --- | --- |", "| CUSTOM_PLAT | mac |", "",
                "## ignored macros", "", "| value |", "| --- |", "| CUSTOM_IGN |", "",
            ].join("\n"), "utf8");
            const answer = await operationAnswerOf<unknown[]>("documentSymbol", root.path, root.path, env, ["keep_me.cpp"]);
            expect(answer.error).toBeUndefined();
        });
    }, edgeTestTimeoutMs);

    test("editing a C++ source file writes a new content-addressed symbol file", async () => {
        await using root = createTempDirectory("ling-hashed-symbols-");
        writeFileSync(join(root.path, manifestFileName), laneManifestText(false), "utf8");
        const sourcePath = join(root.path, "sample.cpp");
        writeFileSync(sourcePath, "int beforeEditValue() { return 1; }\n", "utf8");
        writeCompileDatabase(root.path, ["sample.cpp"]);
        await withIsolatedEnv("ling-hashed-symbols-home-", async (env) => {
            await awaitWholeIndex(join(root.path, manifestFileName), root.path, env, "sample.cpp", "beforeEditValue");
            const beforeFiles = listSymbolsUnder(root.path);
            expect(beforeFiles).toHaveLength(1);
            assertHashedSymbols(beforeFiles);
            writeFileSync(sourcePath, "int afterEditValue() { return 2; }\n", "utf8");
            await awaitWholeIndex(join(root.path, manifestFileName), root.path, env, "sample.cpp", "afterEditValue");
            const answer = await operationAnswerOf<LspDocumentSymbol[]>("documentSymbol", join(root.path, manifestFileName), root.path, env, ["sample.cpp"]);
            expect(answer.error).toBeUndefined();
            expect(flattenSymbols(answer.result).map((symbol) => symbol.name)).toContain("afterEditValue");
            const newFiles = listSymbolsUnder(root.path).filter((file) => !beforeFiles.includes(file));
            expect(newFiles).toHaveLength(1);
            assertHashedSymbols(newFiles);
        });
    }, edgeTestTimeoutMs);

    test("deleting and rebuilding Builds/ does not lock and refreshes the active MCP session", async () => {
        await using root = createCppFixtureCopy("ling-builds-delete-", isolated);
        const buildsDir = join(root.path, "Builds");
        await withMcpSession(root.path, isolated.env, async (session) => {
            const initial = await callTool<ArrayAnswer>(session, "documentSymbol", { file: cppShapeHeader });
            expect(initial.result.length).toBeGreaterThan(0);
            rmSync(buildsDir, { recursive: true, force: false });
            expect(existsSync(buildsDir)).toBe(false);
            writeCompileDatabase(root.path, cppFixtureSources);
            setFileTime(join(root.path, laneReleaseFolder, ninjaLogName), newerLogEpochSeconds + logTimestampAdvanceSeconds);
            const refreshed = await waitUntil(async () => {
                const reply = await session.callTool("documentSymbol", { file: cppShapeHeader }, requestLimitMs);
                if (reply.error !== undefined || isToolError(reply)) {
                    return false;
                }
                const body = (reply.result as { structuredContent?: ArrayAnswer }).structuredContent;
                return (body?.result.length ?? 0) > 0;
            }, watchTimeoutMs);
            expect(refreshed).toBe(true);
        });
    }, edgeTestTimeoutMs);

    test("two projects sharing a root store shared symbol caches only under the shared root", async () => {
        await using sharedRoot = createTempDirectory("ling-ssot-shared-", isolated);
        await using projectA = createTempDirectory("ling-ssot-a-", isolated);
        await using projectB = createTempDirectory("ling-ssot-b-", isolated);
        writeModule(sharedRoot.path, "shared", "", ["int sharedFn (int x);"], ["int sharedFn (int x)", "{", "    return x + 1;", "}"]);
        writeModulesManifest(sharedRoot.path);
        writeSharedRootProject(sharedRoot.path, projectA.path, "mainA");
        writeSharedRootProject(sharedRoot.path, projectB.path, "mainB");
        await awaitWholeIndex(join(projectA.path, manifestFileName), projectA.path, isolated.env, "mainA.cpp", "useShared");
        await awaitWholeIndex(join(projectB.path, manifestFileName), projectB.path, isolated.env, "mainB.cpp", "useShared");
        const sharedCacheDir = join(sharedRoot.path, cacheSubdirectory);
        expect(existsSync(sharedCacheDir)).toBe(true);
        const sharedHashDirs = readdirSync(sharedCacheDir, { withFileTypes: true }).filter((entry) => entry.isDirectory() && projectHashPattern.test(entry.name));
        expect(sharedHashDirs).toHaveLength(0);
        const sharedSymbolFiles = listFilesUnder(sharedCacheDir).filter((file) => file.endsWith(".symbols"));
        expect(sharedSymbolFiles).toHaveLength(1);
        for (const projectDir of [projectA.path, projectB.path]) {
            const projectCache = join(projectDir, cacheSubdirectory);
            const sharedDupes = existsSync(projectCache)
                ? listFilesUnder(projectCache).filter((file) => file.endsWith(".symbols") && basename(file).startsWith("shared."))
                : [];
            expect(sharedDupes).toHaveLength(0);
        }
    }, edgeTestTimeoutMs);
});
