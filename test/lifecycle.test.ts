import { afterAll, beforeAll, describe, expect, test } from "bun:test";
import { appendFileSync, copyFileSync, existsSync, mkdirSync, readdirSync, readFileSync, renameSync, writeFileSync } from "node:fs";
import { basename, join } from "node:path";
import { awaitWholeIndex, expectAnswer, findSymbolLineColumn1Based, readLines } from "./cases";
import {
    builtinFixtureDir,
    cacheSubdirectory,
    compileDatabasePath,
    copyFixture,
    cppFixtureDir,
    cppFixtureSources,
    createCppFixtureCopy,
    createIsolatedEnv,
    createTempDirectory,
    exitTimeoutCode,
    lingBinary,
    listDaemonPids,
    McpSession,
    portFileExtension,
    recordExpected,
    removeDirectory,
    runCli,
    setFileTime,
    singleTestTimeoutMs,
    stopDaemonsOf,
    writeCompileDatabase,
    type IsolatedEnv,
    type TempDirectory,
} from "./lanes";
import {
    characterOf,
    cliPositionArguments,
    cppAppFile,
    cppShapeHeader,
    corruptDatabaseText,
    createLaneProject,
    documentSymbolOf,
    laneDebugFolder,
    laneDebugSource,
    laneDebugSymbol,
    laneManifestText,
    laneQuery,
    laneReleaseFolder,
    laneReleaseSource,
    laneReleaseSymbol,
    lspSymbolNames,
    manifestFileName,
    newerLogEpochSeconds,
    ninjaLogName,
    olderLogEpochSeconds,
    operationAnswerOf,
    runWorkspaceQuery,
    semanticTier,
    shapeWord,
    symbolCountOf,
    toCommandAnswer,
    waitUntil,
    withIsolatedEnv,
    withLspClient,
    withMcpSession,
    writeModule,
    listFilesUnder,
    writeModulesManifest,
} from "./fixtures";
import { flattenSymbols, LspClient, toFileUri, type LspDocumentSymbol, type LspRange } from "./lsp-client";

const watchTimeoutMs = 60000;
const hashedSymbolPattern = /\.[0-9a-f]{1,16}\.symbols$/;
const reloadSettleMs = 3000;
const unbuiltReplyLimitMs = 10000;
const openHeaderSymbol = "zzOpenHeaderFunction";
const openHeaderLine = `inline int ${openHeaderSymbol}() { return 0; }`;
const diskEditSymbol = "zzDiskEditFunction";
const diskEditLine = `inline int ${diskEditSymbol}() { return 0; }`;
const targetHeader = join("base", "Target.h");
const targetSource = join("base", "Target.cpp");
const targetWord = "targetValue";
const targetSignature = `int ${targetWord} (int input);`;
const targetNewSignature = `int ${targetWord} (int input, int extra = 0);`;
const chainWord = "recursive";
const chainSource = [
    '#include "../base/Target.h"',
    "",
    "int twice (int input)",
    "{",
    "    return targetValue (input) + targetValue (input + 1);",
    "}",
    "",
    "int recursive (int input)",
    "{",
    "    return input > 0 ? recursive (input - 1) : targetValue (input);",
    "}",
    "",
    "int combined (int input)",
    "{",
    "    return twice (input) + recursive (input);",
    "}",
    "",
].join("\n");
const callerWord = "caller0";
const renamedCallerWord = "renamedCaller";
const callerCount = 20;
const referenceCount = callerCount + 2;
const headerReferenceCount = callerCount + 1;
const targetNameCount = 2;
const manyCallerCount = 100;
const affectedLimit = 64;
const requestLimitMs = 30000;
const edgeTestTimeoutMs = 120000;
const reorderDelayMs = 300;
const undoDelaysMs: readonly number[] = [200, 500, 900];
const systemIncludes: readonly string[] = ["#include <algorithm>", "#include <map>", "#include <string>", "#include <vector>"];
const coalesceRow = "| coalesce | 100 |";
const slowCoalesceRow = "| coalesce | 60000 |";
const daemonTable = ["", "## daemon", "", "| name | value |", "|---|---|", coalesceRow, ""].join("\n");
const tierNames: readonly string[] = ["syntactic", semanticTier];
const emptyCallerLine = 1;
const callerNameLine = 2;
const columnInNextName = 6;
const longHeaderLineCount = 20000;
const invalidParamsCode = -32602;
const otherTargetSource = ["", "namespace other", "{", "", "int targetValue (int input)", "{", "    return input;", "}", "", "}// namespace other", ""].join("\n");
const wideSource = ['#include "../base/Target.h"', "", 'const char* label = "éé"; int wide (int input) { return targetValue (input); }', ""].join("\n");
const upperGlobTable = "\n## layout glob\n\n| name | value |\n|---|---|\n| upper | `${CMAKE_CURRENT_SOURCE_DIR}/*.MD` |\n";
const moduleWord = "sharedValue";
const moduleFiles: Readonly<Record<string, string>> = {
    [join("alpha", "alpha.mm")]: "#include \"alpha.cpp\"\n",
    [join("generated", "alpha_Values.h")]: `#pragma once\ninline int ${moduleWord}() { return 1; }\n`,
};

const unitFiles: Readonly<Record<string, string>> = {
    [join("beta", "beta.h")]: "/*\n BEGIN_CUSTOM_MODULE_DECLARATION\n  ID:            beta\n  dependencies:\n  searchpaths:   vendor/include\n END_CUSTOM_MODULE_DECLARATION\n*/\n#pragma once\nint betaValue();\nint betaExtra();\n",
    [join("beta", "beta.cpp")]: "#include \"beta.h\"\n\nint betaValue()\n{\n    return betaExtra();\n}",
    [join("beta", "beta_Extra.cpp")]: "#include \"beta.h\"\n#include \"vendor/Extra.h\"\n#include <beta_Search.h>\n\nint betaExtra()\n{\n    return extraValue() + searchedValue();\n}",
    [join("beta", "beta_Plain.c")]: "int plainValue (void)\n{\n    int class = 1;\n    return class;\n}",
    [join("beta", "vendor", "Extra.h")]: "#pragma once\ninline int extraValue() { return 1; }",
    [join("beta", "vendor", "Orphan.cc")]: "#include \"Extra.h\"\n",
    [join("beta", "vendor", "include", "beta_Search.h")]: "#pragma once\ninline int searchedValue() { return 1; }\n",
    [join("gamma", "gamma.h")]: "/*\n BEGIN_JAM_MODULE_DECLARATION\n  ID:            gamma\n  dependencies:  beta\n END_JAM_MODULE_DECLARATION\n*/\n#pragma once\nint gammaValue();\n",
    [join("gamma", "gamma.cpp")]: "#include \"gamma.h\"\n#include <beta/beta.h>\n\n#if JAM_MODULE_AVAILABLE_gamma && JAM_MODULE_AVAILABLE_beta\nint gammaValue()\n{\n    return betaValue();\n}\n#endif\n",
};

const optionWord = "optionValue";
const optionLine = `inline int ${optionWord}() { return 1; }`;
const optionNewWord = "optionExtra";
const optionNewLine = `inline int ${optionNewWord}() { return 2; }`;
const optionModules: readonly string[] = ["first", "second", "third"];
const baseWord = "baseValue";
const baseHeader = join("base", "base.h");
const vendorWord = "vendorValue";
const vendorHeader = join("vendor", "include", "shared_Vendor.h");
const outsideFileText = "file outside the project";
const damagedTreeText = "not a syntax tree";
const singleSource = "Single.cpp";
const holderWord = "Holder";
const holderLines: readonly string[] = [
    "struct Holder",
    "{",
    "    Holder();",
    "    explicit Holder (int size);",
    "    ~Holder();",
    "    int value { 0 };",
    "};",
    "",
    "Holder::Holder() : value { 1 } {}",
    "",
    "Holder::Holder (int size) : value { size } {}",
    "",
    "Holder::~Holder() {}",
    "",
    "int readHolder()",
    "{",
    "    Holder holder (2);",
    "    return holder.value;",
    "}",
];

interface ArrayAnswer {
    tier: string;
    result: unknown[];
    total: number;
}

interface LocationEntry {
    uri: string;
    range: LspRange;
}

interface WorkspaceEntry {
    name: string;
    location: LocationEntry;
}

interface AffectedEntry {
    name: string;
    depth: number;
}

interface ImpactAnswer {
    tier: string;
    affected: AffectedEntry[];
    total: number;
}

function callerSourceOf(index: number): string {
    return join("callers", `Caller${index}.cpp`);
}

function callerSourcesOf(count: number): string[] {
    return Array.from({ length: count }, (_, index) => callerSourceOf(index));
}

function writeBrokenCaller(root: string): void {
    const databasePath = join(root, compileDatabasePath);
    const entries = JSON.parse(readFileSync(databasePath, "utf8")) as Array<{ file: string; command: string }>;
    const broken = entries.map((entry) => (entry.file === join(root, callerSourceOf(0)) ? { ...entry, command: entry.command.replace("-std=c++17", "-std=invalid") } : entry));
    writeFileSync(databasePath, JSON.stringify(broken), "utf8");
}

function createCallerProject(prefix: string, count: number, includes: readonly string[], owner?: IsolatedEnv): TempDirectory {
    const root = createTempDirectory(prefix, owner);
    const callers = callerSourcesOf(count);
    mkdirSync(join(root.path, "base"));
    mkdirSync(join(root.path, "callers"));
    writeFileSync(join(root.path, manifestFileName), `${laneManifestText(false)}${daemonTable}`, "utf8");
    writeFileSync(join(root.path, targetHeader), ["#pragma once", ...includes, "", targetSignature, ""].join("\n"), "utf8");
    writeFileSync(join(root.path, targetSource), ['#include "Target.h"', "", "int targetValue (int input)", "{", "    return input + 1;", "}", ""].join("\n"), "utf8");
    callers.forEach((caller, index) => {
        writeFileSync(join(root.path, caller), ['#include "../base/Target.h"', "", `int caller${index} (int input)`, "{", "    return targetValue (input);", "}", ""].join("\n"), "utf8");
    });
    writeCompileDatabase(root.path, [targetSource, ...callers]);
    return root;
}

function lspTargetParams(root: string, file: string) {
    const found = findSymbolLineColumn1Based(readLines(join(root, file)), targetWord);
    return {
        textDocument: { uri: toFileUri(join(root, file)) },
        position: { line: found.line - 1, character: found.column - 1 },
        context: { includeDeclaration: true },
    };
}

function mcpTargetArguments(root: string, file: string, word: string = targetWord): Record<string, unknown> {
    const found = findSymbolLineColumn1Based(readLines(join(root, file)), word);
    return { file, line: found.line, column: found.column };
}

function sortedKeys(result: unknown): string[] {
    return ((result ?? []) as unknown[]).map((entry) => JSON.stringify(entry)).sort();
}

async function callTool<Answer>(session: McpSession, name: string, toolArguments: Record<string, unknown>): Promise<Answer> {
    const reply = await session.callTool(name, toolArguments, requestLimitMs);
    expect(reply.error).toBeUndefined();
    const result = reply.result as { isError?: boolean; structuredContent?: Answer };
    expect(result.isError).not.toBe(true);
    return result.structuredContent!;
}

function affectedKeys(answer: ImpactAnswer): string[] {
    return answer.affected.map((entry) => `${entry.name} ${entry.depth}`).sort();
}

async function awaitDiskEdit(manifestPath: string, root: string, env: Record<string, string>, shouldExist: boolean): Promise<boolean> {
    return waitUntil(async () => {
        const answer = toCommandAnswer(await runWorkspaceQuery(manifestPath, root, env, diskEditSymbol));
        return answer.code === 0 && answer.stdout.includes(diskEditSymbol) === shouldExist;
    }, watchTimeoutMs);
}

function isToolError(answer: Record<string, unknown>): boolean {
    return (answer.result as { isError?: boolean } | undefined)?.isError === true;
}

async function awaitUnitFailure(session: McpSession, root: string): Promise<Record<string, unknown>> {
    let reply: Record<string, unknown> = {};
    await waitUntil(async () => {
        reply = await session.callTool("findReferences", mcpTargetArguments(root, targetHeader), requestLimitMs);
        return isToolError(reply);
    }, requestLimitMs);
    return reply;
}

function placesOf(lines: readonly string[], word: string): string[] {
    const pattern = new RegExp(`(?<![A-Za-z0-9_])${word}(?![A-Za-z0-9_])`, "g");
    return lines.flatMap((line, index) => [...line.matchAll(pattern)].map((match) => `${index}:${match.index}`)).sort();
}

function placeOf(lines: readonly string[], lineText: string, word: string): string {
    return `${lines.indexOf(lineText)}:${lineText.lastIndexOf(word)}`;
}

function startKeysOf(entries: ReadonlyArray<{ range: LspRange }>): string[] {
    return entries.map((entry) => `${entry.range.start.line}:${entry.range.start.character}`).sort();
}

function placeArguments(place: string): { file: string; line: number; column: number } {
    const [line, character] = place.split(":").map(Number);
    return { file: singleSource, line: line! + 1, column: character! + 1 };
}

async function referencePlacesOf(session: McpSession, place: string): Promise<string[]> {
    const answer = await callTool<ArrayAnswer>(session, "findReferences", placeArguments(place));
    return startKeysOf(answer.result as LocationEntry[]);
}

describe("watcher and cache lifecycle lane", () => {
    let isolated: IsolatedEnv;

    beforeAll(async () => {
        isolated = await createIsolatedEnv("ling-lifecycle-test-");
    });

    afterAll(async () => {
        await isolated[Symbol.asyncDispose]();
    }, singleTestTimeoutMs);

    function cppCopy(prefix: string): TempDirectory {
        return createCppFixtureCopy(prefix, isolated);
    }

    function callerCopy(prefix: string, count = callerCount, includes: readonly string[] = systemIncludes): TempDirectory {
        return createCallerProject(prefix, count, includes, isolated);
    }

    async function indexedCallerCopy(prefix: string, count = callerCount, includes: readonly string[] = systemIncludes): Promise<TempDirectory> {
        const root = callerCopy(prefix, count, includes);
        try {
            await awaitWholeIndex(join(root.path, manifestFileName), root.path, isolated.env, targetHeader, targetWord);
            return root;
        } catch (error) {
            await root[Symbol.asyncDispose]();
            throw error;
        }
    }

    async function indexedSourceCopy(prefix: string, lines: readonly string[], word: string): Promise<TempDirectory> {
        const root = createTempDirectory(prefix, isolated);
        try {
            writeFileSync(join(root.path, singleSource), [...lines, ""].join("\n"), "utf8");
            writeFileSync(join(root.path, manifestFileName), `${laneManifestText(false)}${daemonTable}`, "utf8");
            writeCompileDatabase(root.path, [singleSource]);
            await awaitWholeIndex(join(root.path, manifestFileName), root.path, isolated.env, singleSource, word);
            return root;
        } catch (error) {
            await root[Symbol.asyncDispose]();
            throw error;
        }
    }

    async function referenceUrisOf(root: string, file: string, word: string): Promise<string[]> {
        const answer = await operationAnswerOf<LocationEntry[]>("findReferences", root, root, isolated.env, cliPositionArguments(root, file, word));
        expect(answer.error).toBeUndefined();
        return [...new Set(answer.result.map((location) => location.uri))].sort();
    }

    async function renameChangesOf(manifestPath: string, root: string, positionArguments: readonly string[], env: Record<string, string> = isolated.env): Promise<Record<string, Array<{ range: LspRange }>>> {
        const answer = await operationAnswerOf<{ changes: Record<string, Array<{ range: LspRange }>> }>("rename", manifestPath, root, env, positionArguments);
        expect(answer.error).toBeUndefined();
        return answer.result.changes;
    }

    async function renamedUrisOf(manifestPath: string, root: string, file: string, word: string, env: Record<string, string> = isolated.env): Promise<string[]> {
        return Object.keys(await renameChangesOf(manifestPath, root, cliPositionArguments(root, file, word), env)).sort();
    }

    async function renamedPlacesOf(root: string, place: string): Promise<string[]> {
        const { file, line, column } = placeArguments(place);
        return startKeysOf(Object.values(await renameChangesOf(join(root, manifestFileName), root, [file, String(line), String(column)])).flat());
    }

    function sortedUrisOf(root: string, files: readonly string[]): string[] {
        return files.map((file) => toFileUri(join(root, file))).sort();
    }

    test("W-01 cold cache: the first query creates the cache and exits 0", async () => {
        await using root = cppCopy("ling-W-01-");
        await removeDirectory(join(root.path, cacheSubdirectory));
        const manifestPath = join(root.path, manifestFileName);
        const first = await documentSymbolOf(manifestPath, root.path, isolated.env);
        expect(first.code).toBe(0);
        expect(existsSync(join(root.path, cacheSubdirectory))).toBe(true);
        await awaitWholeIndex(manifestPath, root.path, isolated.env, cppShapeHeader, shapeWord);
        expectAnswer("lifecycle-W-01", await documentSymbolOf(manifestPath, root.path, isolated.env), root.path);
    }, singleTestTimeoutMs);

    test("W-02 a build after the start is picked up without a restart", async () => {
        await using root = createTempDirectory("ling-W-02-", isolated);
        copyFixture(cppFixtureDir, root.path);
        const manifestPath = join(root.path, manifestFileName);
        const before = await documentSymbolOf(manifestPath, root.path, isolated.env);
        expectAnswer("lifecycle-W-02-before", before, root.path);

        writeCompileDatabase(root.path, cppFixtureSources);
        const built = await waitUntil(async () => symbolCountOf(await documentSymbolOf(manifestPath, root.path, isolated.env)) > 0, watchTimeoutMs);
        expect(built).toBe(true);
        await awaitWholeIndex(manifestPath, root.path, isolated.env, cppShapeHeader, shapeWord);
        expectAnswer("lifecycle-W-02-after", await documentSymbolOf(manifestPath, root.path, isolated.env), root.path);
    }, edgeTestTimeoutMs);

    test("W-03 a damaged compile database is reported, then recovers when restored", async () => {
        await using root = cppCopy("ling-W-03-");
        const manifestPath = join(root.path, manifestFileName);
        await awaitWholeIndex(manifestPath, root.path, isolated.env, cppShapeHeader, shapeWord);
        const before = await documentSymbolOf(manifestPath, root.path, isolated.env);
        expectAnswer("lifecycle-W-03-before", before, root.path);

        writeFileSync(join(root.path, compileDatabasePath), corruptDatabaseText, "utf8");
        const isReported = await waitUntil(async () => (await documentSymbolOf(manifestPath, root.path, isolated.env)).code !== 0, watchTimeoutMs);
        expect(isReported).toBe(true);
        expectAnswer("lifecycle-W-03-damaged", await documentSymbolOf(manifestPath, root.path, isolated.env), root.path);

        writeCompileDatabase(root.path, cppFixtureSources);
        const recovered = await waitUntil(async () => symbolCountOf(await documentSymbolOf(manifestPath, root.path, isolated.env)) > 0, watchTimeoutMs);
        expect(recovered).toBe(true);
        await awaitWholeIndex(manifestPath, root.path, isolated.env, cppShapeHeader, shapeWord);
        const after = await documentSymbolOf(manifestPath, root.path, isolated.env);
        expect(after.stdout).toBe(before.stdout);
        expectAnswer("lifecycle-W-03-recovered", after, root.path);
    }, edgeTestTimeoutMs);

    test("W-04 a newer Release .ninja_log switches a live Debug lane to Release", async () => {
        await using root = createLaneProject("ling-W-04-", [{ folder: laneDebugFolder, logEpochSeconds: olderLogEpochSeconds }], true, isolated);
        const manifestPath = join(root.path, manifestFileName);
        await awaitWholeIndex(manifestPath, root.path, isolated.env, laneDebugSource, laneDebugSymbol);
        const debugAnswer = toCommandAnswer(await runWorkspaceQuery(manifestPath, root.path, isolated.env, laneQuery));
        expect(debugAnswer.stdout).toContain(laneDebugSymbol);
        expectAnswer("lifecycle-W-04-debug", debugAnswer, root.path);

        writeCompileDatabase(root.path, [laneReleaseSource], laneReleaseFolder);
        const logPath = join(root.path, laneReleaseFolder, ninjaLogName);
        setFileTime(logPath, newerLogEpochSeconds);

        const switched = await waitUntil(async () => {
            const answer = await runWorkspaceQuery(manifestPath, root.path, isolated.env, laneQuery);
            return toCommandAnswer(answer).stdout.includes(laneReleaseSymbol);
        }, watchTimeoutMs);
        expect(switched).toBe(true);
        await awaitWholeIndex(manifestPath, root.path, isolated.env, laneReleaseSource, laneReleaseSymbol);
        expectAnswer("lifecycle-W-04-release", toCommandAnswer(await runWorkspaceQuery(manifestPath, root.path, isolated.env, laneQuery)), root.path);
    }, edgeTestTimeoutMs);

    test.skipIf(recordExpected)("W-05 an open header buffer resolves live edits, and didClose restores the disk state", async () => {
        await using root = cppCopy("ling-W-05-");
        const manifestPath = join(root.path, manifestFileName);
        const headerPath = join(root.path, cppShapeHeader);
        await awaitWholeIndex(manifestPath, root.path, isolated.env, cppShapeHeader, shapeWord);

        await withLspClient(root.path, isolated.env, async (client) => {
            const documentRequest = () => client.request("textDocument/documentSymbol", { textDocument: { uri: toFileUri(headerPath) } }, singleTestTimeoutMs);
            const beforeOpen = (await documentRequest()).result;

            await client.openDocument(headerPath, "cpp");
            await client.changeDocument(headerPath, `${readFileSync(headerPath, "utf8")}\n${openHeaderLine}\n`);
            const seen = await waitUntil(async () => lspSymbolNames(await documentRequest()).includes(openHeaderSymbol), watchTimeoutMs);
            expect(seen).toBe(true);
            expect(lspSymbolNames(await documentRequest())).toContain(openHeaderSymbol);

            await client.closeDocument(headerPath);
            const restored = await waitUntil(async () => !lspSymbolNames(await documentRequest()).includes(openHeaderSymbol), watchTimeoutMs);
            expect(restored).toBe(true);
            expect((await documentRequest()).result).toEqual(beforeOpen);
        });
    }, edgeTestTimeoutMs);

    test("W-06 a disk edit of a header updates the index", async () => {
        await using root = cppCopy("ling-W-06-");
        const manifestPath = join(root.path, manifestFileName);
        const headerPath = join(root.path, cppShapeHeader);
        await awaitWholeIndex(manifestPath, root.path, isolated.env, cppShapeHeader, shapeWord);

        writeFileSync(headerPath, `${readFileSync(headerPath, "utf8")}\n${diskEditLine}\n`, "utf8");
        const updated = await awaitDiskEdit(manifestPath, root.path, isolated.env, true);
        expect(updated).toBe(true);
        await awaitWholeIndex(manifestPath, root.path, isolated.env, cppShapeHeader, diskEditSymbol);
        expectAnswer("lifecycle-W-06", toCommandAnswer(await runWorkspaceQuery(manifestPath, root.path, isolated.env, diskEditSymbol)), root.path);
    }, edgeTestTimeoutMs);

    test("W-07 cold, warm and post-reload answers are identical", async () => {
        await using root = cppCopy("ling-W-07-");
        const manifestPath = join(root.path, manifestFileName);
        const headerPath = join(root.path, cppShapeHeader);
        const impactOf = async (env: Record<string, string>): Promise<string> =>
            toCommandAnswer(await runCli(["impact", manifestPath, ...cliPositionArguments(root.path, cppShapeHeader, shapeWord)], root.path, env)).stdout;

        await awaitWholeIndex(manifestPath, root.path, isolated.env, cppShapeHeader, shapeWord);
        const cold = await documentSymbolOf(manifestPath, root.path, isolated.env);
        const coldImpact = await impactOf(isolated.env);

        await withIsolatedEnv("ling-W-07-warm-", async (env) => {
            await awaitWholeIndex(manifestPath, root.path, env, cppShapeHeader, shapeWord);
            expect((await documentSymbolOf(manifestPath, root.path, env)).stdout).toBe(cold.stdout);
            expect(await impactOf(env)).toBe(coldImpact);
        });

        const original = readFileSync(headerPath, "utf8");
        writeFileSync(headerPath, `${original}\n${diskEditLine}\n`, "utf8");
        const isAdded = await awaitDiskEdit(manifestPath, root.path, isolated.env, true);
        writeFileSync(headerPath, original, "utf8");
        const isRemoved = await awaitDiskEdit(manifestPath, root.path, isolated.env, false);
        expect(isAdded).toBe(true);
        expect(isRemoved).toBe(true);
        await awaitWholeIndex(manifestPath, root.path, isolated.env, cppShapeHeader, shapeWord);
        expect((await documentSymbolOf(manifestPath, root.path, isolated.env)).stdout).toBe(cold.stdout);
        expect(await impactOf(isolated.env)).toBe(coldImpact);
        expectAnswer("lifecycle-W-07", cold, root.path);
    }, edgeTestTimeoutMs);

    test("T-02 an MCP server routes a file of a second project to that project's manifest", async () => {
        await using root = cppCopy("ling-T-02-");
        copyFixture(builtinFixtureDir, join(root.path, "nested"));
        await withMcpSession(root.path, isolated.env, async (session) => {
            const reply = await session.callTool("documentSymbol", { file: join("nested", "sample.md") });
            expect(reply.error).toBeUndefined();
            const result = reply.result as { isError?: boolean; structuredContent?: { tier?: string; result?: unknown[] } };
            expect(result.isError).not.toBe(true);
            expect(result.structuredContent?.tier).toBe(semanticTier);
            expect((result.structuredContent?.result ?? []).length).toBeGreaterThan(0);
            expectAnswer("lifecycle-T-02", result, root.path);
        });
    }, singleTestTimeoutMs);

    test("T-03 a query on a C++ file of an unbuilt project fails fast with a message", async () => {
        await using root = createTempDirectory("ling-T-03-", isolated);
        copyFixture(cppFixtureDir, root.path);
        await withMcpSession(root.path, isolated.env, async (session) => {
            const started = Date.now();
            const reply = await session.callTool("documentSymbol", { file: cppAppFile });
            expect(Date.now() - started).toBeLessThan(unbuiltReplyLimitMs);
            expectAnswer("lifecycle-T-03", { error: reply.error, result: reply.result }, root.path);
        });
    }, singleTestTimeoutMs);

    test.each([
        ["G-01 an edit of a source buffer keeps every answer complete", targetSource],
        ["G-02 an edit of a header buffer keeps every answer complete", targetHeader],
    ])("%s", async (title, editedFile) => {
        await using root = await indexedCallerCopy("ling-G-edit-");
        await withLspClient(root.path, isolated.env, async (client) => {
            const items = (await client.request("textDocument/prepareCallHierarchy", lspTargetParams(root.path, targetHeader), requestLimitMs)).result as unknown[];
            const requests: Array<{ method: string; params: unknown }> = [
                { method: "textDocument/references", params: lspTargetParams(root.path, targetSource) },
                { method: "textDocument/definition", params: lspTargetParams(root.path, targetSource) },
                { method: "textDocument/references", params: lspTargetParams(root.path, targetHeader) },
                { method: "callHierarchy/incomingCalls", params: { item: items[0] } },
            ];
            const complete: string[][] = [];
            for (const request of requests) {
                complete.push(sortedKeys((await client.request(request.method, request.params, requestLimitMs)).result));
            }
            expect(complete[0]!.length).toBe(referenceCount);
            expect(complete[1]!.length).toBeGreaterThan(0);
            expect(complete[2]!.length).toBe(referenceCount);
            expect(complete[3]!.length).toBe(callerCount);
            const documentPath = join(root.path, editedFile);
            const documentText = readFileSync(documentPath, "utf8");
            await client.openDocument(documentPath, "cpp");
            for (const [index, request] of requests.entries()) {
                await client.changeDocument(documentPath, `${documentText}// edit ${index}\n`);
                const reply = await client.request(request.method, request.params, requestLimitMs);
                expect(sortedKeys(reply.result)).toEqual(complete[index]!);
            }
        });
    }, edgeTestTimeoutMs);

    test("G-03 a new signature in a header buffer: the first answer is the final answer", async () => {
        await using root = await indexedCallerCopy("ling-G-03-");
        await withLspClient(root.path, isolated.env, async (client) => {
            const params = lspTargetParams(root.path, targetHeader);
            const headerPath = join(root.path, targetHeader);
            await client.openDocument(headerPath, "cpp");
            await client.changeDocument(headerPath, readFileSync(headerPath, "utf8").replace(targetSignature, targetNewSignature));
            const first = await client.request("textDocument/references", params, requestLimitMs);
            await awaitWholeIndex(join(root.path, manifestFileName), root.path, isolated.env, targetHeader, targetWord);
            const final = await client.request("textDocument/references", params, requestLimitMs);
            expect(sortedKeys(first.result)).toEqual(sortedKeys(final.result));
            expect(sortedKeys(final.result).length).toBe(headerReferenceCount);
        });
    }, edgeTestTimeoutMs);

    test("G-04 an edit of two files of one unit keeps the symbols of both", async () => {
        await using root = await indexedCallerCopy("ling-G-04-");
        await withLspClient(root.path, isolated.env, async (client) => {
            const files = [targetSource, targetHeader];
            const symbolParams = (file: string) => ({ textDocument: { uri: toFileUri(join(root.path, file)) } });
            const before: unknown[] = [];
            for (const file of files) {
                before.push((await client.request("textDocument/documentSymbol", symbolParams(file), requestLimitMs)).result);
            }
            for (const file of files) {
                const filePath = join(root.path, file);
                await client.openDocument(filePath, "cpp");
                await client.changeDocument(filePath, `${readFileSync(filePath, "utf8")}// edit\n`);
            }
            const after = await Promise.all(files.map((file) => client.request("textDocument/documentSymbol", symbolParams(file), requestLimitMs)));
            after.forEach((reply, index) => {
                expect(reply.result).toEqual(before[index]);
                expect((reply.result as unknown[]).length).toBeGreaterThan(0);
            });
        });
    }, edgeTestTimeoutMs);

    test.each([
        ["G-05 a disk edit of a source keeps findReferences complete", targetSource],
        ["G-06 a disk edit of a header keeps findReferences complete", targetHeader],
    ])("%s", async (title, editedFile) => {
        await using root = await indexedCallerCopy("ling-G-disk-");
        await withMcpSession(root.path, isolated.env, async (session) => {
            const complete = await callTool<ArrayAnswer>(session, "findReferences", mcpTargetArguments(root.path, targetHeader));
            expect(complete.tier).toBe(semanticTier);
            expect(complete.result.length).toBe(referenceCount);
            const editPath = join(root.path, editedFile);
            writeFileSync(editPath, `${readFileSync(editPath, "utf8")}\n${diskEditLine}\n`, "utf8");
            const seen = await waitUntil(async () => {
                const references = await callTool<ArrayAnswer>(session, "findReferences", mcpTargetArguments(root.path, targetHeader));
                expect(references.tier).toBe(semanticTier);
                expect(sortedKeys(references.result)).toEqual(sortedKeys(complete.result));
                const symbols = await callTool<ArrayAnswer>(session, "workspaceSymbol", { query: diskEditSymbol });
                return symbols.result.length > 0;
            }, requestLimitMs);
            expect(seen).toBe(true);
            const final = await callTool<ArrayAnswer>(session, "findReferences", mcpTargetArguments(root.path, targetHeader));
            expect(final.tier).toBe(complete.tier);
            expect(sortedKeys(final.result)).toEqual(sortedKeys(complete.result));
        });
    }, edgeTestTimeoutMs);

    test("G-07 two requests on a cold start both answer", async () => {
        await using root = callerCopy("ling-G-07-");
        await withLspClient(root.path, isolated.env, async (client) => {
            const [hover, symbols] = await Promise.all([
                client.request("textDocument/hover", lspTargetParams(root.path, targetSource), requestLimitMs),
                client.request("textDocument/documentSymbol", { textDocument: { uri: toFileUri(join(root.path, targetSource)) } }, requestLimitMs),
            ]);
            expect(hover.result).not.toBeNull();
            expect((symbols.result as unknown[]).length).toBeGreaterThan(0);
        });
    }, edgeTestTimeoutMs);

    test("G-08 a new order of the compile database during the index loses no request", async () => {
        await using root = callerCopy("ling-G-08-");
        await withLspClient(root.path, isolated.env, async (client) => {
            const params = lspTargetParams(root.path, targetHeader);
            let isAnswered = false;
            const first = client.request("textDocument/rename", { ...params, newName: renamedCallerWord }, requestLimitMs).then((reply) => {
                isAnswered = true;
                return reply;
            });
            await Bun.sleep(reorderDelayMs);
            expect(isAnswered).toBe(false);
            writeCompileDatabase(root.path, [targetSource, ...callerSourcesOf(callerCount)].reverse());
            const settleDeadline = Date.now() + reloadSettleMs;
            while (Date.now() < settleDeadline) {
                const reply = await client.request("textDocument/references", params, requestLimitMs);
                expect(reply.error).toBeUndefined();
            }
            expect((await first).error).toBeUndefined();
            const final = await client.request("textDocument/references", params, requestLimitMs);
            expect(sortedKeys(final.result).length).toBe(referenceCount);
        });
    }, edgeTestTimeoutMs);

    test.each([
        ["G-09 an undone disk edit of a source gives the first answer again", [targetSource]],
        ["G-10 an undone disk edit of a unit and its header gives the first answer again", [targetSource, targetHeader]],
    ])("%s", async (title, editedFiles: string[]) => {
        await using root = await indexedCallerCopy("ling-G-undo-");
        const askTools = async (session: McpSession): Promise<ArrayAnswer[]> => [
            await callTool<ArrayAnswer>(session, "findReferences", mcpTargetArguments(root.path, targetHeader)),
            await callTool<ArrayAnswer>(session, "documentSymbol", { file: targetSource }),
            await callTool<ArrayAnswer>(session, "documentSymbol", { file: targetHeader }),
        ];
        let first: ArrayAnswer[] = [];
        await withMcpSession(root.path, isolated.env, async (session) => {
            first = await askTools(session);
            const originals = editedFiles.map((file) => ({ path: join(root.path, file), text: readFileSync(join(root.path, file), "utf8") }));
            for (const undoDelay of undoDelaysMs) {
                for (const original of originals) {
                    writeFileSync(original.path, `\n${original.text}`, "utf8");
                }
                await Bun.sleep(undoDelay);
                for (const original of originals) {
                    writeFileSync(original.path, original.text, "utf8");
                }
                await Bun.sleep(reloadSettleMs);
                const again = await askTools(session);
                again.forEach((answer, index) => expect(answer).toEqual(first[index]!));
            }
        });
        await withIsolatedEnv("ling-G-undo-second-", async (env) => {
            await awaitWholeIndex(join(root.path, manifestFileName), root.path, env, targetHeader, targetWord);
            await withMcpSession(root.path, env, async (session) => {
                const second = await askTools(session);
                second.forEach((answer, index) => expect(answer).toEqual(first[index]!));
            });
        });
    }, edgeTestTimeoutMs);

    test("G-11 a unit that cannot index gives an error that names it", async () => {
        await using root = callerCopy("ling-G-11-");
        writeBrokenCaller(root.path);
        await withMcpSession(root.path, isolated.env, async (session) => {
            const reply = await awaitUnitFailure(session, root.path);
            expect(isToolError(reply)).toBe(true);
            expect(JSON.stringify(reply)).toContain("Caller0.cpp");
        });
    }, edgeTestTimeoutMs);

    test("G-12 the first answer of a cold start is not empty and states its tier", async () => {
        await using root = callerCopy("ling-G-12-");
        writeFileSync(join(root.path, callerSourceOf(0)), `${readFileSync(join(root.path, callerSourceOf(0)), "utf8")}${otherTargetSource}`, "utf8");
        await withMcpSession(root.path, isolated.env, async (session) => {
            const first = await callTool<ArrayAnswer>(session, "findReferences", mcpTargetArguments(root.path, targetHeader));
            expect(first.result.length).toBeGreaterThan(0);
            expect(tierNames).toContain(first.tier);
            await awaitWholeIndex(join(root.path, manifestFileName), root.path, isolated.env, targetHeader, targetWord);
            const final = await callTool<ArrayAnswer>(session, "findReferences", mcpTargetArguments(root.path, targetHeader));
            expect(final.tier).toBe(semanticTier);
            expect(final.result.length).toBe(referenceCount);
            expect(first.tier === semanticTier).toBe(Bun.deepEquals(sortedKeys(first.result), sortedKeys(final.result)));
        });
    }, edgeTestTimeoutMs);

    test("G-13 impact states its total and holds the first 64 declarations", async () => {
        await using root = await indexedCallerCopy("ling-G-13-", manyCallerCount, []);
        await withMcpSession(root.path, isolated.env, async (session) => {
            const answer = await callTool<ImpactAnswer>(session, "impact", mcpTargetArguments(root.path, targetHeader));
            expect(answer.tier).toBe(semanticTier);
            expect(answer.affected.length).toBe(affectedLimit);
            expect(answer.total).toBe(manyCallerCount);
            const firstCallers = Array.from({ length: manyCallerCount }, (_, index) => `caller${index}`).sort().slice(0, affectedLimit);
            expect(affectedKeys(answer)).toEqual(firstCallers.map((name) => `${name} 1`));
        });
    }, edgeTestTimeoutMs);

    test("G-14 impact gives each declaration one time", async () => {
        await using root = callerCopy("ling-G-14-", 1, []);
        writeFileSync(join(root.path, callerSourceOf(0)), chainSource, "utf8");
        await awaitWholeIndex(join(root.path, manifestFileName), root.path, isolated.env, targetHeader, targetWord);
        await withMcpSession(root.path, isolated.env, async (session) => {
            const target = await callTool<ImpactAnswer>(session, "impact", mcpTargetArguments(root.path, targetHeader));
            expect(affectedKeys(target)).toEqual(["combined 2", "recursive 1", "twice 1"]);
            expect(target.total).toBe(target.affected.length);
            const chain = await callTool<ImpactAnswer>(session, "impact", mcpTargetArguments(root.path, callerSourceOf(0), chainWord));
            expect(affectedKeys(chain)).toEqual(["combined 1", "recursive 1"]);
            expect(chain.total).toBe(chain.affected.length);
        });
    }, edgeTestTimeoutMs);

    test("G-15 impact reads the names of an open buffer", async () => {
        await using root = await indexedCallerCopy("ling-G-15-", 1, []);
        const callerPath = join(root.path, callerSourceOf(0));
        await withLspClient(root.path, isolated.env, async (client) => {
            await client.openDocument(callerPath, "cpp");
            await client.changeDocument(callerPath, readFileSync(callerPath, "utf8").replace(callerWord, renamedCallerWord));
            await withMcpSession(root.path, isolated.env, async (session) => {
                const isRenamed = await waitUntil(async () => {
                    const answer = await callTool<ImpactAnswer>(session, "impact", mcpTargetArguments(root.path, targetHeader));
                    return answer.total === 1 && affectedKeys(answer).join() === `${renamedCallerWord} 1`;
                }, watchTimeoutMs);
                expect(isRenamed).toBe(true);
            });
        });
    }, edgeTestTimeoutMs);

    test("G-16 a header keeps its symbols when its owner unit goes away", async () => {
        await using root = await indexedCallerCopy("ling-G-16-");
        const manifestPath = join(root.path, manifestFileName);
        expect((await operationAnswerOf<string | null>("switchSourceHeader", manifestPath, root.path, isolated.env, [targetHeader])).result).toBe(toFileUri(join(root.path, targetSource)));
        await withMcpSession(root.path, isolated.env, async (session) => {
            const complete = await callTool<ArrayAnswer>(session, "findReferences", mcpTargetArguments(root.path, targetHeader));
            expect(complete.result.length).toBe(referenceCount);
            const symbols = await callTool<ArrayAnswer>(session, "documentSymbol", { file: targetHeader });
            writeCompileDatabase(root.path, callerSourcesOf(callerCount));
            const isMoved = await waitUntil(async () => {
                const references = await callTool<ArrayAnswer>(session, "findReferences", mcpTargetArguments(root.path, targetHeader));
                return references.tier === semanticTier && references.result.length === headerReferenceCount;
            }, watchTimeoutMs);
            expect(isMoved).toBe(true);
            expect(await callTool<ArrayAnswer>(session, "documentSymbol", { file: targetHeader })).toEqual(symbols);
        });
        expect((await operationAnswerOf<string | null>("switchSourceHeader", manifestPath, root.path, isolated.env, [targetHeader])).result).toBeNull();
    }, edgeTestTimeoutMs);

    test("G-17 a column after the end of a line names nothing", async () => {
        await using root = await indexedCallerCopy("ling-G-17-", 1, []);
        const callerUri = toFileUri(join(root.path, callerSourceOf(0)));
        await withLspClient(root.path, isolated.env, async (client) => {
            const empty = await client.request("textDocument/definition", { textDocument: { uri: callerUri }, position: { line: emptyCallerLine, character: columnInNextName } }, requestLimitMs);
            expect(empty.error).toBeUndefined();
            expect(sortedKeys(empty.result).length).toBe(0);
            const named = await client.request("textDocument/definition", { textDocument: { uri: callerUri }, position: { line: callerNameLine, character: columnInNextName } }, requestLimitMs);
            expect(sortedKeys(named.result).length).toBeGreaterThan(0);
        });
    }, edgeTestTimeoutMs);

    test("G-18 a heading in a table cell with an escape gives an answer", async () => {
        await using root = createTempDirectory("ling-G-18-", isolated);
        copyFixture(builtinFixtureDir, root.path);
        writeFileSync(join(root.path, "escape.md"), "# Escapes\n\n| # One \\| Two | b |\n|---|---|\n| # Three \\\\ | d |\n", "utf8");
        await withMcpSession(root.path, isolated.env, async (session) => {
            const escaped = await callTool<ArrayAnswer>(session, "documentSymbol", { file: "escape.md" });
            expect(escaped.tier).toBe(semanticTier);
            expect(flattenSymbols(escaped.result as LspDocumentSymbol[]).map((symbol) => symbol.name)).toContain("Escapes");
            const sample = await callTool<ArrayAnswer>(session, "documentSymbol", { file: "sample.md" });
            expect(sample.result.length).toBeGreaterThan(0);
        });
    }, edgeTestTimeoutMs);

    test("G-19 semantic tokens of a unit that cannot index give an answer", async () => {
        await using root = callerCopy("ling-G-19-");
        writeBrokenCaller(root.path);
        await withMcpSession(root.path, isolated.env, async (session) => {
            expect(isToolError(await awaitUnitFailure(session, root.path))).toBe(true);
        });
        await withLspClient(root.path, isolated.env, async (client) => {
            const headerPath = join(root.path, targetHeader);
            const fillerLines = Array.from({ length: longHeaderLineCount }, (_, index) => `int filler${index} (int input);`);
            await client.openDocument(headerPath, "cpp");
            await client.changeDocument(headerPath, `${readFileSync(headerPath, "utf8")}${fillerLines.join("\n")}\n`);
            const reply = await client.request("textDocument/semanticTokens/full", { textDocument: { uri: toFileUri(join(root.path, callerSourceOf(0))) } }, requestLimitMs);
            expect(reply.error).toBeUndefined();
            expect((reply.result as { data: number[] }).data.length).toBeGreaterThan(0);
        });
    }, edgeTestTimeoutMs);

    test("G-20 a file that changed before the watcher reports it gives the answer of its new text", async () => {
        await using root = callerCopy("ling-G-20-", 1, []);
        const manifestPath = join(root.path, manifestFileName);
        writeFileSync(manifestPath, readFileSync(manifestPath, "utf8").replace(coalesceRow, slowCoalesceRow), "utf8");
        await awaitWholeIndex(manifestPath, root.path, isolated.env, callerSourceOf(0), callerWord);
        writeFileSync(join(root.path, targetSource), `${readFileSync(join(root.path, targetSource), "utf8")}int ${diskEditSymbol}() { return 0; }\n`, "utf8");
        const documentAnswer = await operationAnswerOf<LspDocumentSymbol[]>("documentSymbol", manifestPath, root.path, isolated.env, [targetSource]);
        expect(documentAnswer.error).toBeUndefined();
        expect(flattenSymbols(documentAnswer.result).map((symbol) => symbol.name)).toContain(diskEditSymbol);
        writeFileSync(join(root.path, targetHeader), `// edit\n${readFileSync(join(root.path, targetHeader), "utf8")}`, "utf8");
        const definitionAnswer = await operationAnswerOf<LocationEntry[]>("goToDefinition", manifestPath, root.path, isolated.env, cliPositionArguments(root.path, callerSourceOf(0), targetWord));
        expect(definitionAnswer.error).toBeUndefined();
        const targetPosition = findSymbolLineColumn1Based(readLines(join(root.path, targetHeader)), targetWord);
        expect(definitionAnswer.result.some((location) => location.uri === toFileUri(join(root.path, targetHeader)) && location.range.start.line === targetPosition.line - 1)).toBe(true);
        expect(await renamedUrisOf(manifestPath, root.path, targetHeader, targetWord)).toEqual(sortedUrisOf(root.path, [targetHeader, targetSource, callerSourceOf(0)]));
    }, edgeTestTimeoutMs);

    test.each([
        ["G-21 a position counts utf-16 units", "utf-16"],
        ["G-22 a position counts utf-8 bytes", "utf-8"],
    ])("%s", async (title, encoding: string) => {
        await using root = callerCopy("ling-G-encoding-", 1, []);
        writeFileSync(join(root.path, callerSourceOf(0)), wideSource, "utf8");
        await awaitWholeIndex(join(root.path, manifestFileName), root.path, isolated.env, targetHeader, targetWord);
        const wideLines = wideSource.split("\n");
        const wideLine = wideLines.findIndex((line) => line.includes(targetWord));
        const character = characterOf(wideLines[wideLine]!, targetWord, encoding);
        const callerUri = toFileUri(join(root.path, callerSourceOf(0)));
        await withLspClient(root.path, isolated.env, async (client) => {
            const params = { textDocument: { uri: callerUri }, position: { line: wideLine, character } };
            const definition = await client.request("textDocument/definition", params, requestLimitMs);
            expect(sortedKeys(definition.result).length).toBeGreaterThan(0);
            const references = await client.request("textDocument/references", { ...params, context: { includeDeclaration: true } }, requestLimitMs);
            const locations = references.result as LocationEntry[];
            expect(locations.some((location) => location.uri === callerUri && location.range.start.character === character)).toBe(true);
        }, [encoding]);
    }, edgeTestTimeoutMs);

    test("G-23 a glob row with an upper case extension stops no request", async () => {
        await using root = createTempDirectory("ling-G-23-", isolated);
        copyFixture(builtinFixtureDir, root.path);
        writeFileSync(join(root.path, "UPPER.MD"), "# Upper\n", "utf8");
        const manifestPath = join(root.path, manifestFileName);
        writeFileSync(manifestPath, `${readFileSync(manifestPath, "utf8")}${upperGlobTable}`, "utf8");
        await awaitWholeIndex(manifestPath, root.path, isolated.env, "sample.md", "Overview");
        await withMcpSession(root.path, isolated.env, async (session) => {
            const answer = await callTool<ArrayAnswer>(session, "documentSymbol", { file: "sample.md" });
            expect(answer.tier).toBe(semanticTier);
            expect(answer.result.length).toBeGreaterThan(0);
        });
    }, edgeTestTimeoutMs);

    test("G-24 a folder with no manifest indexes the files that a module includes", async () => {
        await using root = createTempDirectory("ling-G-24-", isolated);
        writeModule(root.path, "alpha", "", ["#include <generated/alpha_Values.h>"], ["int sharedUse()", "{", `    return ${moduleWord}();`, "}"]);
        writeModulesManifest(root.path);
        mkdirSync(join(root.path, "generated"));
        for (const [relativePath, contents] of Object.entries(moduleFiles)) writeFileSync(join(root.path, relativePath), contents, "utf8");
        const alphaSource = join("alpha", "alpha.cpp");
        expect(await renamedUrisOf(root.path, root.path, alphaSource, moduleWord)).toEqual(sortedUrisOf(root.path, [alphaSource, join("generated", "alpha_Values.h")]));
    }, edgeTestTimeoutMs);

    test.skipIf(recordExpected)("G-25 a running MCP server answers after an install replaces its executable", async () => {
        await using installRoot = createTempDirectory("ling-G-25-install-");
        await using root = createTempDirectory("ling-G-25-");
        copyFixture(builtinFixtureDir, root.path);
        const binary = join(installRoot.path, basename(lingBinary));
        copyFileSync(lingBinary, binary);
        await using installed = await createIsolatedEnv("ling-G-25-home-", true, binary);
        const portFiles = (): string[] => readdirSync(join(installed.env.HOME!, cacheSubdirectory)).filter((name) => name.endsWith(portFileExtension));
        const session = new McpSession(join(root.path, manifestFileName), root.path, installed.env, binary);
        let closed = { code: exitTimeoutCode, stderr: "" };
        try {
            const first = await callTool<ArrayAnswer>(session, "documentSymbol", { file: "sample.md" });
            expect(first.result.length).toBeGreaterThan(0);
            const firstPortFiles = portFiles();

            const incoming = `${binary}.tmp`;
            copyFileSync(binary, incoming);
            appendFileSync(incoming, "\n");
            renameSync(binary, `${binary}.old`);
            renameSync(incoming, binary);

            const isReplaced = await waitUntil(async () => portFiles().some((name) => !firstPortFiles.includes(name)), watchTimeoutMs);
            expect(isReplaced).toBe(true);
            const second = await callTool<ArrayAnswer>(session, "documentSymbol", { file: "sample.md" });
            expect(second).toEqual(first);
        } finally {
            closed = await session.close();
        }
        expect(closed.code).toBe(0);
    }, edgeTestTimeoutMs);

    test("G-26 a folder with no manifest indexes each source of a module", async () => {
        await using root = createTempDirectory("ling-G-26-");
        writeModulesManifest(root.path);
        mkdirSync(join(root.path, "gamma"));
        mkdirSync(join(root.path, "beta", "vendor", "include"), { recursive: true });
        for (const [relativePath, contents] of Object.entries(unitFiles)) writeFileSync(join(root.path, relativePath), contents, "utf8");
        const betaHeader = join("beta", "beta.h");
        const betaSource = join("beta", "beta.cpp");
        const extraSource = join("beta", "beta_Extra.cpp");
        const gammaSource = join("gamma", "gamma.cpp");
        await withIsolatedEnv("ling-G-26-home-", async (g26Env) => {
            const configDir = join(g26Env.HOME!, ".config", "ling");
            mkdirSync(configDir, { recursive: true });
            writeFileSync(join(configDir, "cLang.md"), ["## module declarations", "", "| begin | end | available | define |", "| --- | --- | --- | --- |", "| BEGIN_CUSTOM_MODULE_DECLARATION | END_CUSTOM_MODULE_DECLARATION | CUSTOM_MODULE_AVAILABLE_ | |", ""].join("\n"), "utf8");
            expect(await renamedUrisOf(root.path, root.path, betaSource, "betaExtra", g26Env)).toEqual(sortedUrisOf(root.path, [betaHeader, betaSource, extraSource]));
            expect(await renamedUrisOf(root.path, root.path, extraSource, "extraValue", g26Env)).toEqual(sortedUrisOf(root.path, [extraSource, join("beta", "vendor", "Extra.h")]));
            expect(await renamedUrisOf(root.path, root.path, extraSource, "searchedValue", g26Env)).toEqual(sortedUrisOf(root.path, [extraSource, join("beta", "vendor", "include", "beta_Search.h")]));
            const plainAnswer = await operationAnswerOf<unknown[]>("diagnostics", root.path, root.path, g26Env, [join("beta", "beta_Plain.c")]);
            expect(plainAnswer.error).toBeUndefined();
            expect(plainAnswer.result).toEqual([]);
            expect(await renamedUrisOf(root.path, root.path, gammaSource, "betaValue", g26Env)).toEqual(sortedUrisOf(root.path, [gammaSource, betaHeader, betaSource]));
        });
    }, edgeTestTimeoutMs);

    test("G-27 a relative include folder gives the records of its headers", async () => {
        await using root = createTempDirectory("ling-G-27-", isolated);
        mkdirSync(join(root.path, "include"));
        mkdirSync(join(root.path, "src"));
        writeFileSync(join(root.path, "include", "Relative.h"), "#pragma once\ninline int relativeValue() { return 1; }", "utf8");
        writeFileSync(join(root.path, "src", "Use.cpp"), "#include \"Relative.h\"\n\nint use()\n{\n    return relativeValue();\n}", "utf8");
        writeFileSync(join(root.path, manifestFileName), `${laneManifestText(false)}${daemonTable}`, "utf8");
        writeCompileDatabase(root.path, [join("src", "Use.cpp")], undefined, ["-Iinclude", `-I${join(root.path, "include")}`]);
        await awaitWholeIndex(join(root.path, manifestFileName), root.path, isolated.env, join("src", "Use.cpp"), "relativeValue");
        await withMcpSession(root.path, isolated.env, async (session) => {
            const answer = await callTool<ArrayAnswer>(session, "findReferences", mcpTargetArguments(root.path, join("src", "Use.cpp"), "relativeValue"));
            expect(answer.tier).toBe(semanticTier);
            const uris = (answer.result as Array<{ uri: string }>).map((location) => location.uri);
            expect(uris).toContain(toFileUri(join(root.path, "include", "Relative.h")));
            expect(uris).toContain(toFileUri(join(root.path, "src", "Use.cpp")));
        });
    }, edgeTestTimeoutMs);

    test("G-28 a saved tree that cannot be read does not stop the daemon", async () => {
        await using root = createTempDirectory("ling-G-28-", isolated);
        const smallSourceCount = 70;
        const largeFunctionCount = 4000;
        const smallWord = "smallValue7";
        const largeSwapPath = join(root.path, cacheSubdirectory, "Large.cpp.swap");
        const smallSources = Array.from({ length: smallSourceCount }, (_, index) => `small${index}.cpp`);
        for (const [index, source] of smallSources.entries()) writeFileSync(join(root.path, source), `int smallValue${index}() { return ${index}; }\n`, "utf8");
        const largeText = Array.from({ length: largeFunctionCount }, (_, index) => `int largeValue${index}() { return ${index}; }`).join("\n");
        writeFileSync(join(root.path, "Large.cpp"), `${largeText}\n`, "utf8");
        writeFileSync(join(root.path, manifestFileName), `${laneManifestText(false)}${daemonTable}`, "utf8");
        writeCompileDatabase(root.path, [...smallSources, "Large.cpp"]);
        await awaitWholeIndex(join(root.path, manifestFileName), root.path, isolated.env, "Large.cpp", "largeValue0");
        await withMcpSession(root.path, isolated.env, async (session) => {
            const large = await callTool<ArrayAnswer>(session, "workspaceSymbol", { query: "largeValue" });
            expect(large.result.length).toBeGreaterThan(0);
            for (const source of smallSources) await callTool<ArrayAnswer>(session, "documentSymbol", { file: source });
            expect(existsSync(largeSwapPath)).toBe(true);
            writeFileSync(largeSwapPath, damagedTreeText, "utf8");
            const small = await callTool<ArrayAnswer>(session, "workspaceSymbol", { query: smallWord });
            expect(JSON.stringify(small.result)).toContain(smallWord);
        });
    }, edgeTestTimeoutMs);

    test("G-29 a compiled file keeps the declarations that the compiler does not report", async () => {
        await using root = createTempDirectory("ling-G-29-", isolated);
        const linkedHeaderText = ["#pragma once", "extern \"C\"", "{", "struct LinkedShape", "{", "    int linkedSide;", "};", "int linkedValue (int side);", "}", ""].join("\n");
        const linkedSourceLines = ["#include \"Linked.h\"", "#define CHOSEN 1", "", "int linkedValue (int side)", "{", "    return side;", "}", "", "namespace held", "{", "struct Holder", "{", "    Holder();", "    ~Holder();", "};", "#ifdef OPTION_ONE", "int optionValue()", "{", "    return 2;", "}", "#endif", "#ifndef CHOSEN", "int skippedValue()", "{", "    return 1;", "}", "#endif", "}", ""];
        writeFileSync(join(root.path, "Linked.h"), linkedHeaderText, "utf8");
        writeFileSync(join(root.path, "Linked.cpp"), linkedSourceLines.join("\n"), "utf8");
        writeFileSync(join(root.path, manifestFileName), `${laneManifestText(false)}${daemonTable}`, "utf8");
        writeCompileDatabase(root.path, ["Linked.cpp"]);
        await awaitWholeIndex(join(root.path, manifestFileName), root.path, isolated.env, "Linked.cpp", "linkedValue");
        const sourceUri = toFileUri(join(root.path, "Linked.cpp"));
        const destructorLine = readLines(join(root.path, "Linked.cpp")).findIndex((line) => line.includes("~Holder();"));
        await withMcpSession(root.path, isolated.env, async (session) => {
            const headerAnswer = await callTool<ArrayAnswer>(session, "documentSymbol", { file: "Linked.h" });
            expect(headerAnswer.tier).toBe(semanticTier);
            const headerNames = flattenSymbols(headerAnswer.result as LspDocumentSymbol[]).map((symbol) => symbol.name);
            for (const name of ["LinkedShape", "linkedSide", "linkedValue"]) expect(headerNames.filter((entry) => entry === name)).toHaveLength(1);
            expect(headerNames).not.toContain("side");

            const sourceAnswer = await callTool<ArrayAnswer>(session, "documentSymbol", { file: "Linked.cpp" });
            const sourceNames = flattenSymbols(sourceAnswer.result as LspDocumentSymbol[]).map((symbol) => symbol.name);
            for (const name of ["held", "Holder", "optionValue", "skippedValue"]) expect(sourceNames).toContain(name);
            for (const name of ["optionValue", "skippedValue"]) expect(sourceNames.filter((entry) => entry === name)).toHaveLength(1);
            expect(sourceNames.filter((entry) => entry.includes("~Holder"))).toHaveLength(1);
            const held = (sourceAnswer.result as LspDocumentSymbol[]).find((symbol) => symbol.name === "held");
            expect(held?.children?.map((child) => child.name)).toEqual(expect.arrayContaining(["optionValue", "skippedValue"]));

            for (const query of ["optionValue", "skippedValue"]) {
                const answer = await callTool<ArrayAnswer>(session, "workspaceSymbol", { query });
                expect((answer.result as WorkspaceEntry[]).filter((entry) => entry.location.uri === sourceUri)).toHaveLength(1);
            }

            const holderAnswer = await callTool<ArrayAnswer>(session, "workspaceSymbol", { query: "Holder" });
            expect((holderAnswer.result as WorkspaceEntry[]).some((entry) => entry.location.range.start.line === destructorLine)).toBe(true);
        });
    }, edgeTestTimeoutMs);

    test("G-30 a saved tree that is damaged keeps the answer and is written again", async () => {
        await using root = await indexedCallerCopy("ling-G-30-", manyCallerCount, []);
        const manifestPath = join(root.path, manifestFileName);
        const swapPath = join(root.path, cacheSubdirectory, "base", "Target.cpp.swap");
        const complete = await operationAnswerOf<unknown[]>("documentSymbol", manifestPath, root.path, isolated.env, [targetSource]);
        expect(complete.error).toBeUndefined();
        expect(complete.result.length).toBeGreaterThan(0);
        expect(existsSync(swapPath)).toBe(true);
        await withMcpSession(root.path, isolated.env, async (session) => {
            for (const source of callerSourcesOf(manyCallerCount)) await callTool<ArrayAnswer>(session, "documentSymbol", { file: source });
        });
        writeFileSync(swapPath, damagedTreeText, "utf8");
        expect(await operationAnswerOf<unknown[]>("documentSymbol", manifestPath, root.path, isolated.env, [targetSource])).toEqual(complete);
        expect(readFileSync(swapPath, "utf8")).not.toBe(damagedTreeText);
    }, edgeTestTimeoutMs);

    test("G-31 a definition answer of the compiler tier holds the definition in another unit", async () => {
        await using root = callerCopy("ling-G-31-");
        await withMcpSession(root.path, isolated.env, async (session) => {
            let answer: ArrayAnswer = { tier: "", result: [], total: 0 };
            expect(await waitUntil(async () => {
                answer = await callTool<ArrayAnswer>(session, "goToDefinition", mcpTargetArguments(root.path, callerSourceOf(0)));
                return answer.tier === semanticTier;
            }, requestLimitMs)).toBe(true);
            const uris = (answer.result as Array<{ uri: string }>).map((location) => location.uri);
            expect(uris).toContain(toFileUri(join(root.path, targetSource)));
            expect(uris).toContain(toFileUri(join(root.path, targetHeader)));
        });
    }, edgeTestTimeoutMs);

    test("G-32 a file outside the project gives an error at once, and an editor gets one message", async () => {
        await using root = await indexedCallerCopy("ling-G-32-", 1, []);
        const outsidePath = join(root.path, "Outside.cpp");
        writeFileSync(outsidePath, "int outsideValue() { return 0; }\n", "utf8");
        await withMcpSession(root.path, isolated.env, async (session) => {
            const reply = await session.callTool("documentSymbol", { file: "Outside.cpp" }, requestLimitMs);
            expect(isToolError(reply)).toBe(true);
            expect(JSON.stringify(reply)).toContain(`Outside.cpp: ${outsideFileText}`);
        });
        await withLspClient(root.path, isolated.env, async (client) => {
            await client.openDocument(outsidePath, "cpp");
            const reply = await client.request("textDocument/documentSymbol", { textDocument: { uri: toFileUri(outsidePath) } }, requestLimitMs);
            expect(reply.error).toBeUndefined();
            expect(reply.result).toEqual([]);
            expect(await waitUntil(async () => client.messages.filter((message) => message.includes(outsideFileText)).length === 1, requestLimitMs)).toBe(true);
            await client.changeDocument(outsidePath, "int outsideValue() { return 1; }\n");
            await client.request("textDocument/documentSymbol", { textDocument: { uri: toFileUri(outsidePath) } }, requestLimitMs);
            expect(client.messages.filter((message) => message.includes(outsideFileText))).toHaveLength(1);
        });
    }, edgeTestTimeoutMs);

    test.each([
        ["G-33 a definition outside the project counts its column in utf-16 units", "utf-16"],
        ["G-33 a definition outside the project counts its column in utf-8 bytes", "utf-8"],
    ])("%s", async (title, encoding: string) => {
        await using farRoot = createTempDirectory("ling-G-33-far-", isolated);
        const farHeader = join(farRoot.path, "Far.h");
        writeFileSync(farHeader, "#pragma once\n/* éé */ inline int farValue (int input) { return input; }\n", "utf8");
        await using root = callerCopy("ling-G-33-", 1, []);
        writeFileSync(join(root.path, callerSourceOf(0)), `#include "${farHeader.replaceAll("\\", "/")}"\n\nint near0 (int input) { return farValue (input); }\n`, "utf8");
        await awaitWholeIndex(join(root.path, manifestFileName), root.path, isolated.env, callerSourceOf(0), "farValue");
        const callerLines = readLines(join(root.path, callerSourceOf(0)));
        const callerLine = callerLines.findIndex((line) => line.includes("farValue"));
        const callerCharacter = characterOf(callerLines[callerLine]!, "farValue", encoding);
        const farLines = readLines(farHeader);
        const farLine = 1;
        const character = characterOf(farLines[farLine]!, "inline", encoding);
        await withLspClient(root.path, isolated.env, async (client) => {
            const params = { textDocument: { uri: toFileUri(join(root.path, callerSourceOf(0))) }, position: { line: callerLine, character: callerCharacter } };
            const definition = await client.request("textDocument/definition", params, requestLimitMs);
            const locations = definition.result as LocationEntry[];
            expect(locations).toHaveLength(1);
            expect(locations[0]!.uri).toBe(toFileUri(farHeader));
            expect(locations[0]!.range.start.line).toBe(farLine);
            expect(locations[0]!.range.start.character).toBe(character);
        }, [encoding]);
    }, edgeTestTimeoutMs);

    test("G-34 a region that changes the text of a root header gives its uses", async () => {
        await using root = createTempDirectory("ling-G-34-", isolated);
        writeModule(root.path, "base", "", [`int ${baseWord}();`, "#if BASE_OPTION", "#include <absent_Option.h>", optionLine, "#endif"], [`int ${baseWord}()`, "{", "    return 1;", "}"]);
        writeModulesManifest(root.path);
        for (const name of optionModules) writeModule(root.path, name, "base", ["#include <base/base.h>"], ["#if BASE_OPTION", `int ${name}Value()`, "{", `    return ${optionWord}();`, "}", "", `int ${name}Extra()`, "{", `    return ${optionNewWord}();`, "}", "#endif"]);
        writeModule(root.path, "plain", "base", ["#include <base/base.h>"], ["#if PLAIN_OPTION && ! __has_include (<absent_Plain.h>)", "int plainValue()", "{", `    return ${baseWord}();`, "}", "#endif"]);
        const optionUris = sortedUrisOf(root.path, [baseHeader, ...optionModules.map((name) => join(name, `${name}.cpp`))]);
        await awaitWholeIndex(root.path, root.path, isolated.env, baseHeader, baseWord);
        expect(await referenceUrisOf(root.path, baseHeader, baseWord)).toEqual(sortedUrisOf(root.path, [baseHeader, join("base", "base.cpp"), join("plain", "plain.cpp")]));
        expect(await referenceUrisOf(root.path, baseHeader, optionWord)).toEqual(optionUris);
        writeFileSync(join(root.path, baseHeader), readFileSync(join(root.path, baseHeader), "utf8").replace(optionLine, `${optionLine}\n${optionNewLine}`), "utf8");
        await awaitWholeIndex(root.path, root.path, isolated.env, baseHeader, baseWord);
        expect(await referenceUrisOf(root.path, baseHeader, optionNewWord)).toEqual(optionUris);
    }, edgeTestTimeoutMs);

    test("G-35 a shared header belongs to the module that finds it", async () => {
        await using root = createTempDirectory("ling-G-35-", isolated);
        writeModule(root.path, "alpha", "", ["int alphaValue();"], ["#include <shared_Vendor.h>", "", "int alphaValue()", "{", "    return 1;", "}"]);
        writeModulesManifest(root.path);
        writeModule(root.path, "delta", "", ["int deltaValue();"], ["#include <shared_Vendor.h>", "", "int deltaValue()", "{", `    return ${vendorWord}();`, "}"], "../vendor/include");
        mkdirSync(join(root.path, "vendor", "include"), { recursive: true });
        writeFileSync(join(root.path, vendorHeader), `#pragma once\ninline int ${vendorWord}() { return 1; }\n`, "utf8");
        await awaitWholeIndex(root.path, root.path, isolated.env, vendorHeader, vendorWord);
        expect(await referenceUrisOf(root.path, vendorHeader, vendorWord)).toEqual(sortedUrisOf(root.path, [vendorHeader, join("delta", "delta.cpp")]));
    }, edgeTestTimeoutMs);

    test("G-36 a region in a file that one platform does not read gives its uses", async () => {
        await using root = createTempDirectory("ling-G-36-", isolated);
        const otherPlatformMacro = process.platform === "win32" ? "__APPLE__" : "_WIN32";
        writeModule(root.path, "base", "", [`int ${baseWord}();`], [`int ${baseWord}()`, "{", "    return 1;", "}", "", `#if defined (${otherPlatformMacro})`, "int otherPlatformValue()", "{", "    return 2;", "}", "#else", "#include \"entry.cpp\"", "#endif"]);
        writeModulesManifest(root.path);
        writeFileSync(join(root.path, "base", "entry.cpp"), ["#if ENTRY_OPTION", "int entryValue()", "{", `    return ${baseWord}();`, "}", "#endif", ""].join("\n"), "utf8");
        await awaitWholeIndex(root.path, root.path, isolated.env, baseHeader, baseWord);
        expect(await referenceUrisOf(root.path, baseHeader, baseWord)).toEqual(sortedUrisOf(root.path, [baseHeader, join("base", "base.cpp"), join("base", "entry.cpp")]));
    }, edgeTestTimeoutMs);

    test("G-37 a macro name in a directive gives its definition", async () => {
        await using root = createTempDirectory("ling-G-37-", isolated);
        const source = join("base", "base.cpp");
        const heldOptionCount = 4;
        writeModule(root.path, "base", "", [`int ${baseWord}();`], ["#define HELD_OPTION 1", "", `int ${baseWord}()`, "{", "    return HELD_OPTION;", "}", "", "#if 0", "int heldValue()", "{", "#if HELD_OPTION", "    return 1;", "#endif", "    return 0;", "}", "#endif", "", "#define HELD_CHECK(value) \\", "    ((value) + HELD_OPTION)"]);
        writeModulesManifest(root.path);
        await awaitWholeIndex(root.path, root.path, isolated.env, baseHeader, baseWord);
        const places = readLines(join(root.path, source)).map((text, index) => ({ line: index + 1, column: text.indexOf("HELD_OPTION") + 1 })).filter((place) => place.column > 0);
        expect(places).toHaveLength(heldOptionCount);
        for (const place of places.slice(1)) {
            const answer = await operationAnswerOf<LocationEntry[]>("goToDefinition", root.path, root.path, isolated.env, [source, String(place.line), String(place.column)]);
            expect(answer.error).toBeUndefined();
            expect(answer.result.map((location) => [location.uri, location.range.start.line + 1])).toEqual([[toFileUri(join(root.path, source)), places[0]!.line]]);
        }
    }, edgeTestTimeoutMs);

    test("G-38 a region with many errors gives its uses", async () => {
        await using root = createTempDirectory("ling-G-38-", isolated);
        const unknownLineCount = 25;
        const unknownLines = Array.from({ length: unknownLineCount }, (value, index) => `UnknownType${index} unknown${index};`);
        writeModule(root.path, "base", "", [`int ${baseWord}();`, "template <typename Value> struct Box { Value value; };", "Box<int> boxValue();"], [`int ${baseWord}()`, "{", "    return 1;", "}", "", "#if HELD_OPTION", ...unknownLines, "int heldValue()", "{", "    return boxValue().value;", "}", "#endif"]);
        writeModulesManifest(root.path);
        await awaitWholeIndex(root.path, root.path, isolated.env, baseHeader, baseWord);
        expect(await referenceUrisOf(root.path, baseHeader, "boxValue")).toEqual(sortedUrisOf(root.path, [baseHeader, join("base", "base.cpp")]));
    }, edgeTestTimeoutMs);

    test("G-39 an argument below an implicit conversion gives its parameter", async () => {
        await using root = createTempDirectory("ling-G-39-", isolated);
        const source = join("base", "base.cpp");
        const callLine = "    return convertedValue (makeText (heldCode));";
        writeModule(root.path, "base", "", [`int ${baseWord}();`, "struct Text { int value; operator int() const { return value; } };", "Text makeText (int codepoint);", "int convertedValue (int length);", "static constexpr int heldCode { 7 };"], [`int ${baseWord}()`, "{", callLine, "}"]);
        writeModulesManifest(root.path);
        await awaitWholeIndex(root.path, root.path, isolated.env, baseHeader, baseWord);
        const line = readLines(join(root.path, source)).indexOf(callLine) + 1;
        const answer = await runCli(["hover", root.path, source, String(line), String(callLine.indexOf("heldCode") + 1)], root.path, isolated.env);
        expect(toCommandAnswer(answer).stdout).toContain("Passed as codepoint");
    }, edgeTestTimeoutMs);

    test("G-40 a request with no argument gives an error and stops no daemon", async () => {
        await using root = await indexedCallerCopy("ling-G-40-", 1, []);
        const daemonPids = await listDaemonPids(isolated.env.HOME!);
        expect(daemonPids).toHaveLength(1);
        const answer = await operationAnswerOf<unknown>("hover", join(root.path, manifestFileName), root.path, isolated.env, []);
        expect(answer.error?.code).toBe(invalidParamsCode);
        expect(await listDaemonPids(isolated.env.HOME!)).toEqual(daemonPids);
    }, edgeTestTimeoutMs);

    test("G-41 a compile database with fewer files during the index loses no request", async () => {
        await using root = callerCopy("ling-G-41-");
        const daemonPids = await listDaemonPids(isolated.env.HOME!);
        expect(daemonPids).toHaveLength(1);
        await withLspClient(root.path, isolated.env, async (client) => {
            const params = lspTargetParams(root.path, targetHeader);
            let isAnswered = false;
            const first = client.request("textDocument/rename", { ...params, newName: renamedCallerWord }, requestLimitMs).then((reply) => {
                isAnswered = true;
                return reply;
            });
            await Bun.sleep(reorderDelayMs);
            expect(isAnswered).toBe(false);
            writeCompileDatabase(root.path, [targetSource]);
            expect((await first).error).toBeUndefined();
            expect(await waitUntil(async () => {
                const reply = await client.request("textDocument/references", params, requestLimitMs);
                expect(reply.error).toBeUndefined();
                return sortedKeys(reply.result).length === targetNameCount;
            }, watchTimeoutMs)).toBe(true);
        });
        expect(await listDaemonPids(isolated.env.HOME!)).toEqual(daemonPids);
    }, edgeTestTimeoutMs);

    test("G-42 an editor that ends with no didClose leaves the disk state", async () => {
        await using root = await indexedCallerCopy("ling-G-42-", 1, []);
        const headerPath = join(root.path, targetHeader);
        await withMcpSession(root.path, isolated.env, async (session) => {
            const holdsOpenSymbol = async (): Promise<boolean> => {
                const answer = await callTool<ArrayAnswer>(session, "documentSymbol", { file: targetHeader });
                return flattenSymbols(answer.result as LspDocumentSymbol[]).some((symbol) => symbol.name === openHeaderSymbol);
            };
            const client = new LspClient(join(root.path, manifestFileName), root.path, isolated.env);
            try {
                expect((await client.initialize(toFileUri(root.path))).error).toBeUndefined();
                await client.notify("initialized", {});
                await client.openDocument(headerPath, "cpp");
                await client.changeDocument(headerPath, `${readFileSync(headerPath, "utf8")}\n${openHeaderLine}\n`);
                expect(await waitUntil(holdsOpenSymbol, watchTimeoutMs)).toBe(true);
            } finally {
                await client.terminate();
            }
            expect(await waitUntil(async () => !(await holdsOpenSymbol()), watchTimeoutMs)).toBe(true);
        });
    }, edgeTestTimeoutMs);

    test("G-43 a rename at a constructor name renames the class", async () => {
        await using root = await indexedSourceCopy("ling-G-43-", holderLines, holderWord);
        expect(await renamedPlacesOf(root.path, placeOf(holderLines, "    Holder();", holderWord))).toEqual(placesOf(holderLines, holderWord));
    }, edgeTestTimeoutMs);

    test("G-44 a rename changes the name in the body of a macro", async () => {
        const lines = ["int heldValue() { return 1; }", "", "#define READ_VALUE() heldValue()", "", "int readMacro() { return READ_VALUE(); }", "", "int readDirect() { return heldValue(); }"];
        await using root = await indexedSourceCopy("ling-G-44-", lines, "heldValue");
        expect(await renamedPlacesOf(root.path, placeOf(lines, "int heldValue() { return 1; }", "heldValue"))).toEqual(placesOf(lines, "heldValue"));
    }, edgeTestTimeoutMs);

    test("G-45 a destructor name gives its declaration and its definition", async () => {
        await using root = await indexedSourceCopy("ling-G-45-", holderLines, holderWord);
        const declarationPlace = placeOf(holderLines, "    ~Holder();", holderWord);
        const destructorPlaces = [declarationPlace, placeOf(holderLines, "Holder::~Holder() {}", holderWord)].sort();
        await withMcpSession(root.path, isolated.env, async (session) => {
            const definition = await callTool<ArrayAnswer>(session, "goToDefinition", placeArguments(declarationPlace));
            expect(startKeysOf(definition.result as LocationEntry[])).toEqual(expect.arrayContaining(destructorPlaces));
            const items = await callTool<ArrayAnswer>(session, "prepareCallHierarchy", placeArguments(declarationPlace));
            expect(startKeysOf(items.result as LocationEntry[])).toEqual(destructorPlaces);
        });
    }, edgeTestTimeoutMs);

    test("G-46 a completion in the middle of a word uses the text before the cursor", async () => {
        const prefix = "pick";
        const useLine = "    return pickAlpha();";
        const lines = ["int pickAlpha() { return 1; }", "int pickBeta() { return 2; }", "", "int usePick()", "{", useLine, "}"];
        await using root = await indexedSourceCopy("ling-G-46-", lines, "pickAlpha");
        await withMcpSession(root.path, isolated.env, async (session) => {
            const start = placeArguments(placeOf(lines, useLine, "pickAlpha"));
            const answer = await callTool<ArrayAnswer>(session, "completion", { ...start, column: start.column + prefix.length });
            const labels = (answer.result as Array<{ label: string }>).map((item) => item.label);
            expect(labels).toEqual(expect.arrayContaining(["pickAlpha", "pickBeta"]));
        });
    }, edgeTestTimeoutMs);

    test("G-47 a name in a skipped region links to its declaration, and a local name hides a global name", async () => {
        const totalLine = "int total() { return 1; }";
        const totalUseLine = "    return total();";
        const derivedLine = "struct Derived : Holder";
        const pickLine = "    auto localPick = [] { return 1; };";
        const lines = [
            "struct Holder",
            "{",
            "    Holder();",
            "};",
            "",
            totalLine,
            "",
            "int use()",
            "{",
            "    {",
            "        int total { 2 };",
            "        ++total;",
            "    }",
            "",
            totalUseLine,
            "}",
            "",
            "#if 0",
            derivedLine,
            "{",
            "};",
            "",
            "int held (Holder& holder)",
            "{",
            pickLine,
            "    return localPick();",
            "}",
            "#endif",
        ];
        await using root = await indexedSourceCopy("ling-G-47-", lines, holderWord);
        await withMcpSession(root.path, isolated.env, async (session) => {
            const classPlace = placeOf(lines, "struct Holder", holderWord);
            expect(await referencePlacesOf(session, classPlace)).toEqual(placesOf(lines, holderWord));
            const implementation = await callTool<ArrayAnswer>(session, "goToImplementation", placeArguments(classPlace));
            expect(startKeysOf(implementation.result as LocationEntry[])).toEqual([placeOf(lines, derivedLine, "Derived")]);
            const totalPlace = placeOf(lines, totalLine, "total");
            expect(await referencePlacesOf(session, totalPlace)).toEqual([totalPlace, placeOf(lines, totalUseLine, "total")].sort());
            expect(await referencePlacesOf(session, placeOf(lines, pickLine, "localPick"))).toEqual(placesOf(lines, "localPick"));
        });
    }, edgeTestTimeoutMs);

    test("G-48 the conditions of a skipped region give each use of a local name", async () => {
        const lines = [
            "int before() { return 0; }",
            "",
            "#if 0",
            "int readShapes (bool ready, int flags, int mask)",
            "{",
            "    for (int index { 0 }; index < flags; ++index)",
            "        return index;",
            "",
            "    if (auto total { flags + mask }; total > 0)",
            "        return total;",
            "",
            "    if (not ready)",
            "        return flags;",
            "",
            "    if (flags & mask)",
            "        return mask;",
            "",
            "    if (ready and flags > 0)",
            "        return flags;",
            "",
            "    return 0;",
            "}",
            "#endif",
        ];
        await using root = await indexedSourceCopy("ling-G-48-", lines, "before");
        await withMcpSession(root.path, isolated.env, async (session) => {
            for (const word of ["ready", "flags", "mask", "index", "total"]) {
                const found = findSymbolLineColumn1Based(lines, word);
                expect(await referencePlacesOf(session, `${found.line - 1}:${found.column - 1}`)).toEqual(placesOf(lines, word));
            }
        });
    }, edgeTestTimeoutMs);

    test("G-49 the outline of a skipped region names operators, specializations and template members", async () => {
        const lines = [
            "int before() { return 0; }",
            "",
            "#if 0",
            "struct Table",
            "{",
            "    int operator[] (int index) const;",
            "    int operator() (int first, int second) const;",
            "};",
            "",
            "template <>",
            "struct hash<Table>",
            "{",
            "    int size() const;",
            "};",
            "",
            "template <typename Type>",
            "void List<Type>::add (Type value) {}",
            "#endif",
        ];
        const operatorCount = 2;
        await using root = await indexedSourceCopy("ling-G-49-", lines, "before");
        await withMcpSession(root.path, isolated.env, async (session) => {
            const answer = await callTool<ArrayAnswer>(session, "documentSymbol", { file: singleSource });
            const names = flattenSymbols(answer.result as LspDocumentSymbol[]).map((symbol) => symbol.name);
            expect(names.filter((name) => name === "operator")).toHaveLength(operatorCount);
            expect(names).toEqual(expect.arrayContaining(["Table", "hash", "List<Type>::add"]));
        });
    }, edgeTestTimeoutMs);

    test("G-50 the outline of a skipped region names function pointers", async () => {
        const lines = [
            "int before() { return 0; }",
            "",
            "#if 0",
            "LIST_BEGIN typedef Value (*Reader)( Value code );",
            "Value (*current) (Value);",
            "",
            "struct Holder",
            "{",
            "    int (*field) (int);",
            "    int (Holder::*method) (int);",
            "};",
            "",
            "void run (Value (*callback) (int), int count);",
            "#endif",
        ];
        await using root = await indexedSourceCopy("ling-G-50-", lines, "before");
        await withMcpSession(root.path, isolated.env, async (session) => {
            const answer = await callTool<ArrayAnswer>(session, "documentSymbol", { file: singleSource });
            const names = flattenSymbols(answer.result as LspDocumentSymbol[]).map((symbol) => symbol.name);
            expect(names).toEqual(expect.arrayContaining(["Reader", "current", "Holder", "field", "method", "run", "callback", "count"]));
            expect(names).not.toContain("Value");
        });
    }, edgeTestTimeoutMs);

    test("G-51 an MCP answer over the limit holds its first entries and states its total", async () => {
        const functionCount = 12000;
        const replyLimitBytes = 4 * 1024 * 1024;
        const lines = [
            "int shared() { return 1; }",
            "",
            "namespace large",
            "{",
            ...Array.from({ length: functionCount }, (_, index) => `int largeValue${index}() { return shared(); }`),
            "}",
        ];
        await using root = await indexedSourceCopy("ling-G-51-", lines, "shared");
        const manifestPath = join(root.path, manifestFileName);
        const toolPosition = mcpTargetArguments(root.path, singleSource, "shared");
        const cliPosition = cliPositionArguments(root.path, singleSource, "shared");
        const flatCalls = [
            { name: "workspaceSymbol", toolArguments: { query: "largeValue" }, cliArguments: ["largeValue"] },
            { name: "findReferences", toolArguments: toolPosition, cliArguments: cliPosition },
            { name: "incomingCalls", toolArguments: toolPosition, cliArguments: cliPosition },
        ];
        await withMcpSession(root.path, isolated.env, async (session) => {
            for (const call of flatCalls) {
                const complete = await operationAnswerOf<unknown[]>(call.name, manifestPath, root.path, isolated.env, call.cliArguments);
                const reply = await session.callTool(call.name, call.toolArguments, requestLimitMs);
                const answer = (reply.result as { structuredContent: ArrayAnswer }).structuredContent;
                expect(Buffer.byteLength(JSON.stringify(reply), "utf8")).toBeLessThan(replyLimitBytes);
                expect(answer.total).toBe(complete.result.length);
                expect(answer.result.length).toBeGreaterThan(0);
                expect(answer.result.length).toBeLessThan(answer.total);
                expect(answer.result).toEqual(complete.result.slice(0, answer.result.length));
            }

            const completeTree = await operationAnswerOf<LspDocumentSymbol[]>("documentSymbol", manifestPath, root.path, isolated.env, [singleSource]);
            const reply = await session.callTool("documentSymbol", { file: singleSource }, requestLimitMs);
            const tree = (reply.result as { structuredContent: ArrayAnswer }).structuredContent;
            expect(Buffer.byteLength(JSON.stringify(reply), "utf8")).toBeLessThan(replyLimitBytes);
            const completeNames = flattenSymbols(completeTree.result).map((symbol) => symbol.name);
            const names = flattenSymbols(tree.result as LspDocumentSymbol[]).map((symbol) => symbol.name);
            expect(tree.total).toBe(completeNames.length);
            expect(names.length).toBeGreaterThan(0);
            expect(names.length).toBeLessThan(tree.total);
            expect(names).toEqual(completeNames.slice(0, names.length));
        });
    }, edgeTestTimeoutMs);

    test("G-52 an exact query finds a short name", async () => {
        const lines = ["int in() { return 1; }", "int index() { return 2; }", "int input() { return 3; }"];
        await using root = await indexedSourceCopy("ling-G-52-", lines, "in");
        await withMcpSession(root.path, isolated.env, async (session) => {
            const answer = await callTool<ArrayAnswer>(session, "workspaceSymbol", { query: "^in$" });
            expect((answer.result as WorkspaceEntry[]).map((entry) => entry.name)).toEqual(["in"]);
            expect(answer.total).toBe(1);
        });
    }, edgeTestTimeoutMs);

    test("G-53 a result too large for one message gives a tool error", async () => {
        const callCount = 30000;
        const lines = ["int shared() { return 1; }", "", "void callMany()", "{", ...Array.from({ length: callCount }, () => "    shared();"), "}"];
        await using root = await indexedSourceCopy("ling-G-53-", lines, "shared");
        await withMcpSession(root.path, isolated.env, async (session) => {
            const refused = await session.callTool("incomingCalls", mcpTargetArguments(root.path, singleSource, "shared"), requestLimitMs);
            expect(isToolError(refused)).toBe(true);
            expect(JSON.stringify(refused)).toContain("Result too large: use a more exact request");
            const answer = await callTool<ArrayAnswer>(session, "workspaceSymbol", { query: "^callMany$" });
            expect(answer.total).toBe(1);
        });
    }, edgeTestTimeoutMs);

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
            const recovered = await waitUntil(async () => (await operationAnswerOf<unknown[]>("documentSymbol", root.path, root.path, env, [join("alpha", "alpha.cpp")])).error === undefined, watchTimeoutMs);
            expect(recovered).toBe(true);
            await awaitWholeIndex(root.path, root.path, env, join("alpha", "alpha.cpp"), "alphaFn");
            const symbolFiles = listFilesUnder(join(root.path, cacheSubdirectory)).filter((file) => file.endsWith(".symbols")).sort();
            expect(symbolFiles.length).toBeGreaterThan(0);
            for (const symbolFile of symbolFiles) {
                expect(hashedSymbolPattern.test(symbolFile)).toBe(true);
            }
            writeFileSync(configFile, "## platform macros\n\n| name | platform |\n| --- | --- |\n| BAR_PLAT | linux |\n", "utf8");
            let symbolFilesAfter: string[] = [];
            const rehashed = await waitUntil(async () => {
                await operationAnswerOf<unknown[]>("documentSymbol", root.path, root.path, env, [join("alpha", "alpha.cpp")]);
                symbolFilesAfter = listFilesUnder(join(root.path, cacheSubdirectory)).filter((file) => file.endsWith(".symbols")).sort();
                return symbolFilesAfter.length === symbolFiles.length
                    && symbolFilesAfter.some((file, index) => file !== symbolFiles[index]);
            }, watchTimeoutMs);
            expect(rehashed).toBe(true);
            for (const symbolFile of symbolFilesAfter) {
                expect(hashedSymbolPattern.test(symbolFile)).toBe(true);
            }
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

    test("editing a C++ source file replaces its content-addressed symbol file and prunes the old hash", async () => {
        await using root = createTempDirectory("ling-hashed-symbols-");
        writeFileSync(join(root.path, manifestFileName), laneManifestText(false), "utf8");
        const sourcePath = join(root.path, "sample.cpp");
        writeFileSync(sourcePath, "int beforeEditValue() { return 1; }\n", "utf8");
        writeCompileDatabase(root.path, ["sample.cpp"]);
        await withIsolatedEnv("ling-hashed-symbols-home-", async (env) => {
            await awaitWholeIndex(join(root.path, manifestFileName), root.path, env, "sample.cpp", "beforeEditValue");
            const beforeFiles = listFilesUnder(join(root.path, cacheSubdirectory)).filter((file) => file.endsWith(".symbols")).sort();
            expect(beforeFiles.length).toBe(1);
            expect(hashedSymbolPattern.test(beforeFiles[0]!)).toBe(true);
            writeFileSync(sourcePath, "int afterEditValue() { return 2; }\n", "utf8");
            let afterFiles: string[] = [];
            const updated = await waitUntil(async () => {
                const answer = await operationAnswerOf<LspDocumentSymbol[]>("documentSymbol", join(root.path, manifestFileName), root.path, env, ["sample.cpp"]);
                if (answer.error !== undefined || !flattenSymbols(answer.result).map((symbol) => symbol.name).includes("afterEditValue")) {
                    return false;
                }
                afterFiles = listFilesUnder(join(root.path, cacheSubdirectory)).filter((file) => file.endsWith(".symbols")).sort();
                return afterFiles.length === 1 && afterFiles[0] !== beforeFiles[0];
            }, watchTimeoutMs);
            expect(updated).toBe(true);
            expect(hashedSymbolPattern.test(afterFiles[0]!)).toBe(true);
        });
    }, edgeTestTimeoutMs);
});
