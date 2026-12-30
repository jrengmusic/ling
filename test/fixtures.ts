import { expect } from "bun:test";
import { mkdirSync, readdirSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { awaitWholeIndex, findSymbolLineColumn1Based, readLines } from "./cases";
import { createCppFixtureCopy, createIsolatedEnv, createTempDirectory, exitTimeoutCode, McpSession, recordExpected, runCli, setFileTime, stripDebugBanner, writeCompileDatabase, type IsolatedEnv, type ProcessResult, type TempDirectory } from "./lanes";
import { LspClient, flattenSymbols, toFileUri, utf16ToByteOffset, type LspDocumentSymbol } from "./lsp-client";

export const manifestFileName = "project-info.md";
export const cppShapeHeader = join("base", "Shape.h");
export const shapeWord = "Shape";
export const cppAppFile = join("app", "main.cpp");
export const corruptDatabaseText = '[{"directory": ';
export const ninjaLogName = ".ninja_log";
export const semanticTier = "semantic";
export const laneDebugSource = join("lane", "LaneDebug.cpp");
export const laneReleaseSource = join("lane", "LaneRelease.cpp");
export const laneDebugFolder = join("Builds", "Debug");
export const laneReleaseFolder = join("Builds", "Release");
export const olderLogEpochSeconds = 1700000000;
export const newerLogEpochSeconds = 1800000000;
export const laneDebugSymbol = "laneOnlyDebug";
export const laneReleaseSymbol = "laneOnlyRelease";
export const laneQuery = "laneOnly";
export const laneDebugWord = "debug";
const pollIntervalMs = 500;
const laneSources: Record<string, string> = { [laneDebugFolder]: laneDebugSource, [laneReleaseFolder]: laneReleaseSource };
const laneDebugSourceText = ["int laneOnlyDebug()", "{", "    return 1;", "}", ""].join("\n");
const laneReleaseSourceText = ["int laneOnlyRelease()", "{", "    return 2;", "}", ""].join("\n");

export interface ManifestTable {
    title: string;
    columns: readonly string[];
    rows: readonly (readonly string[])[];
}

export const rootIndexTable: ManifestTable = indexTable([["@root", "${CMAKE_CURRENT_SOURCE_DIR}"]]);

export const releaseToolchainRows: readonly (readonly string[])[] = [
    ["", "cmake", "-S . -B Builds/Release -G Ninja -DCMAKE_BUILD_TYPE=Release"],
    ["", "ninja", "-C Builds/Release"],
];

const debugToolchainRows: readonly (readonly string[])[] = [
    ["debug", "cmake", "-S . -B Builds/Debug -G Ninja -DCMAKE_BUILD_TYPE=Debug"],
    ["debug", "ninja", "-C Builds/Debug"],
];

export function projectInfoTable(projectName: string): ManifestTable {
    return {
        title: "project info",
        columns: ["name", "value"],
        rows: [
            ["projectName", projectName],
            ["versionString", "0.0.1"],
        ],
    };
}

export function indexTable(rows: readonly (readonly string[])[]): ManifestTable {
    return { title: "index", columns: ["alias", "symbol"], rows };
}

export function sourceGlobTable(path: string, extension: string, description: string): ManifestTable {
    return { title: "source glob", columns: ["path", "extension", "description"], rows: [[path, extension, description]] };
}

function moduleHeaderOf(name: string, dependencies: string, lines: readonly string[], searchPaths: string): string {
    const searchPathLines = searchPaths === "" ? [] : [`  searchpaths:   ${searchPaths}`];
    return ["/*", " BEGIN_JAM_MODULE_DECLARATION", `  ID:            ${name}`, `  dependencies:  ${dependencies}`, ...searchPathLines, " END_JAM_MODULE_DECLARATION", "*/", "#pragma once", ...lines, ""].join("\n");
}

export function writeModule(root: string, name: string, dependencies: string, headerLines: readonly string[], sourceLines: readonly string[], searchPaths = ""): void {
    mkdirSync(join(root, name));
    writeFileSync(join(root, name, `${name}.h`), moduleHeaderOf(name, dependencies, headerLines, searchPaths), "utf8");
    writeFileSync(join(root, name, `${name}.cpp`), [`#include "${name}.h"`, "", ...sourceLines, ""].join("\n"), "utf8");
}

export function writeModulesManifest(root: string): void {
    writeFileSync(join(root, "modules.md"), ["## identity", "", "| key | value |", "| --- | --- |", "| macroPrefix | JAM_ |", ""].join("\n"), "utf8");
}

export function toolchainTable(rows: readonly (readonly string[])[]): ManifestTable {
    return { title: "toolchain", columns: ["argument", "command", "flag"], rows };
}

export function manifestText(tables: readonly ManifestTable[]): string {
    const lines = ["# Project Info"];
    for (const table of tables) {
        const widths = table.columns.map((column, index) => Math.max(column.length, ...table.rows.map((row) => row[index]!.length)));
        const border = `+${widths.map((width) => "-".repeat(width + 2)).join("+")}+`;
        const rule = `+${widths.map((width) => "=".repeat(width + 2)).join("+")}+`;
        const formatRow = (cells: readonly string[]): string => `|${cells.map((cell, index) => ` ${cell.padEnd(widths[index]!)} `).join("|")}|`;
        lines.push("", `## ${table.title}`, "", border, formatRow(table.columns), rule);
        for (const row of table.rows) lines.push(formatRow(row), border);
    }
    return `${lines.join("\n")}\n`;
}

export interface LaneBuild {
    folder: string;
    logEpochSeconds: number;
}

export function laneManifestText(withDebugLane: boolean): string {
    const toolchainRows = withDebugLane ? [...releaseToolchainRows, ...debugToolchainRows] : releaseToolchainRows;
    return manifestText([
        rootIndexTable,
        projectInfoTable("lanes"),
        sourceGlobTable("@root", "cpp", "Lane source files"),
        toolchainTable(toolchainRows),
    ]);
}

export function createLaneProject(prefix: string, builds: readonly LaneBuild[], withDebugLane: boolean, owner?: IsolatedEnv): TempDirectory {
    const root = createTempDirectory(prefix, owner);
    writeFileSync(join(root.path, manifestFileName), laneManifestText(withDebugLane), "utf8");
    mkdirSync(join(root.path, "lane"), { recursive: true });
    writeFileSync(join(root.path, laneDebugSource), laneDebugSourceText, "utf8");
    writeFileSync(join(root.path, laneReleaseSource), laneReleaseSourceText, "utf8");
    for (const build of builds) {
        writeCompileDatabase(root.path, [laneSources[build.folder]!], build.folder);
        setFileTime(join(root.path, build.folder, ninjaLogName), build.logEpochSeconds);
    }
    return root;
}

export async function waitUntil(check: () => Promise<boolean>, timeoutMs: number): Promise<boolean> {
    const deadline = Date.now() + timeoutMs;
    while (Date.now() < deadline) {
        if (await check()) return true;
        await Bun.sleep(pollIntervalMs);
    }
    return false;
}

export async function runWorkspaceQuery(manifestPath: string, root: string, env: Record<string, string>, query: string, word?: string) {
    const args = word === undefined ? ["workspaceSymbol", manifestPath, query] : ["workspaceSymbol", manifestPath, `--${word}`, query];
    return runCli(args, root, env);
}

export async function withLspClient(root: string, env: Record<string, string>, run: (client: LspClient) => Promise<void>, positionEncodings?: readonly string[]): Promise<string> {
    const client = new LspClient(join(root, manifestFileName), root, env);
    let exitCode = exitTimeoutCode;
    try {
        expect((await client.initialize(toFileUri(root), positionEncodings)).error).toBeUndefined();
        await client.notify("initialized", {});
        await run(client);
    } finally {
        exitCode = await client.shutdownAndExit();
    }
    expect(exitCode).toBe(0);
    return stripDebugBanner(client.getStderr());
}

export async function withMcpSession(root: string, env: Record<string, string>, run: (session: McpSession) => Promise<void>): Promise<string> {
    const session = new McpSession(join(root, manifestFileName), root, env);
    let closed = { code: exitTimeoutCode, stderr: "" };
    try {
        await run(session);
    } finally {
        closed = await session.close();
    }
    expect(closed.code).toBe(0);
    return stripDebugBanner(closed.stderr);
}

export async function withIsolatedEnv(prefix: string, run: (env: Record<string, string>) => Promise<void>): Promise<void> {
    await using isolated = await createIsolatedEnv(prefix);
    await run(isolated.env);
}

export interface CppLane
{
    fixtureDir: TempDirectory;
    fixtureRoot: string;
    isolated: IsolatedEnv;
    manifestPath: string;
}

export async function setupCppLane(envPrefix: string, fixturePrefix: string): Promise<CppLane>
{
    const isolated = await createIsolatedEnv(envPrefix);
    const fixtureDir = createCppFixtureCopy(fixturePrefix, isolated);
    const fixtureRoot = fixtureDir.path;
    const manifestPath = join(fixtureRoot, manifestFileName);
    await awaitWholeIndex(manifestPath, fixtureRoot, isolated.env, cppShapeHeader, shapeWord);
    return { fixtureDir, fixtureRoot, isolated, manifestPath };
}

export async function teardownCppLane(fixtureDir: TempDirectory | undefined, isolated: IsolatedEnv | undefined): Promise<void>
{
    try
    {
        await fixtureDir?.[Symbol.asyncDispose]();
    }
    finally
    {
        await isolated?.[Symbol.asyncDispose]();
    }
}

export function lspSymbolNames(response: { result?: unknown }): string[] {
    return flattenSymbols((response.result as LspDocumentSymbol[]) ?? []).map((symbol) => symbol.name);
}

export interface CommandAnswer {
    code: number;
    stdout: string;
    stderr: string;
}

const utf8Decoder = new TextDecoder("utf-8");

export function removeRepeatedMessage(text: string): string {
    const lines = text.replace(/\n$/, "").split("\n");
    const half = lines.length / 2;
    const isRepeated = Number.isInteger(half) && lines.slice(0, half).join("\n") === lines.slice(half).join("\n");
    if (isRepeated) return `${lines.slice(0, half).join("\n")}\n`;
    return text;
}

export function toCommandAnswer(result: ProcessResult): CommandAnswer {
    const stderr = stripDebugBanner(utf8Decoder.decode(result.stderr));
    return {
        code: result.code,
        stdout: stripDebugBanner(utf8Decoder.decode(result.stdout)),
        stderr: recordExpected ? removeRepeatedMessage(stderr) : stderr,
    };
}

export interface OperationAnswer<Result> {
    error?: { code: number; message: string };
    result: Result;
}

export async function operationAnswerOf<Result>(operation: string, manifestPath: string, root: string, env: Record<string, string>, operationArguments: readonly string[]): Promise<OperationAnswer<Result>> {
    return JSON.parse(toCommandAnswer(await runCli([operation, manifestPath, ...operationArguments], root, env)).stdout) as OperationAnswer<Result>;
}

export function cliPositionArguments(root: string, file: string, word: string): string[] {
    const found = findSymbolLineColumn1Based(readLines(join(root, file)), word);
    return [file, String(found.line), String(found.column)];
}

export function characterOf(line: string, word: string, encoding: string): number {
    const offset = line.indexOf(word);
    return encoding === "utf-16" ? offset : utf16ToByteOffset(line, offset);
}

export function symbolCountOf(answer: CommandAnswer): number {
    const parsed = JSON.parse(answer.stdout) as { result?: unknown[] };
    return parsed.result?.length ?? 0;
}

export async function documentSymbolOf(manifestPath: string, root: string, env: Record<string, string>): Promise<CommandAnswer> {
    return toCommandAnswer(await runCli(["documentSymbol", manifestPath, cppShapeHeader], root, env));
}

export function listFilesUnder(directory: string): string[] {
    return readdirSync(directory, { withFileTypes: true }).flatMap((entry) => {
        const entryPath = join(directory, entry.name);
        return entry.isDirectory() ? listFilesUnder(entryPath) : [entryPath];
    });
}
