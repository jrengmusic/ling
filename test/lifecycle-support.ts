import { expect } from "bun:test";
import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { awaitWholeIndex, findSymbolLineColumn1Based, readLines } from "./cases";
import {
    compileDatabasePath,
    createIsolatedEnv,
    createTempDirectory,
    writeCompileDatabase,
    type IsolatedEnv,
    type TempDirectory,
} from "./lanes";
import {
    cliPositionArguments,
    laneManifestText,
    manifestFileName,
    operationAnswerOf,
    runWorkspaceQuery,
    semanticTier,
    toCommandAnswer,
    waitUntil,
} from "./fixtures";
import { toFileUri, type LspRange } from "./lsp-client";
import type { McpSession } from "./lanes";

export const watchTimeoutMs = 60000;
export const hashedSymbolPattern = /\.[0-9a-f]{1,16}\.symbols$/;
export const reloadSettleMs = 3000;
export const logTimestampAdvanceSeconds = 10;
export const workerExitTimeoutMs = 10000;
export const unbuiltReplyLimitMs = 10000;
export const openHeaderSymbol = "zzOpenHeaderFunction";
export const openHeaderLine = `inline int ${openHeaderSymbol}() { return 0; }`;
export const diskEditSymbol = "zzDiskEditFunction";
export const diskEditLine = `inline int ${diskEditSymbol}() { return 0; }`;
export const targetHeader = join("base", "Target.h");
export const targetSource = join("base", "Target.cpp");
export const targetWord = "targetValue";
export const targetSignature = `int ${targetWord} (int input);`;
export const targetNewSignature = `int ${targetWord} (int input, int extra = 0);`;
export const callerWord = "caller0";
export const renamedCallerWord = "renamedCaller";
export const callerCount = 20;
export const referenceCount = callerCount + 2;
export const headerReferenceCount = callerCount + 1;
export const targetNameCount = 2;
export const requestLimitMs = 30000;
export const edgeTestTimeoutMs = 120000;
export const systemIncludes: readonly string[] = ["#include <algorithm>", "#include <map>", "#include <string>", "#include <vector>"];
export const coalesceRow = "| coalesce | 100 |";
export const daemonTable = ["", "## daemon", "", "| name | value |", "|---|---|", coalesceRow, ""].join("\n");
export const upperGlobTable = "\n## layout glob\n\n| name | value |\n|---|---|\n| upper | `${PROJECT_ROOT}/*.MD` |\n";
export const singleSource = "Single.cpp";

export interface ArrayAnswer {
    tier: string;
    result: unknown[];
    total: number;
}

export interface LocationEntry {
    uri: string;
    range: LspRange;
}

export interface AffectedEntry {
    name: string;
    depth: number;
}

export interface ImpactAnswer {
    tier: string;
    affected: AffectedEntry[];
    total: number;
}

export interface CompletionItem {
    label: string;
    kind?: number;
}

export interface CompletionAnswer {
    tier: string;
    result: CompletionItem[];
}

export function callerSourceOf(index: number): string {
    return join("callers", `Caller${index}.cpp`);
}

export function callerSourcesOf(count: number): string[] {
    return Array.from({ length: count }, (_, index) => callerSourceOf(index));
}

export function writeBrokenCaller(root: string): void {
    const databasePath = join(root, compileDatabasePath);
    const entries = JSON.parse(readFileSync(databasePath, "utf8")) as Array<{ file: string; command: string }>;
    const broken = entries.map((entry) => (entry.file === join(root, callerSourceOf(0)) ? { ...entry, command: entry.command.replace("-std=c++17", "-std=invalid") } : entry));
    writeFileSync(databasePath, JSON.stringify(broken), "utf8");
}

export function createCallerProject(prefix: string, count: number, includes: readonly string[], owner?: IsolatedEnv): TempDirectory {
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

export function lspTargetParams(root: string, file: string) {
    const found = findSymbolLineColumn1Based(readLines(join(root, file)), targetWord);
    return {
        textDocument: { uri: toFileUri(join(root, file)) },
        position: { line: found.line - 1, character: found.column - 1 },
        context: { includeDeclaration: true },
    };
}

export function mcpTargetArguments(root: string, file: string, word: string = targetWord): Record<string, unknown> {
    const found = findSymbolLineColumn1Based(readLines(join(root, file)), word);
    return { file, line: found.line, column: found.column };
}

export function sortedKeys(result: unknown): string[] {
    return ((result ?? []) as unknown[]).map((entry) => JSON.stringify(entry)).sort();
}

export function isToolError(answer: Record<string, unknown>): boolean {
    return (answer.result as { isError?: boolean } | undefined)?.isError === true;
}

export function toolErrorText(answer: Record<string, unknown>): string {
    const content = (answer.result as { content?: Array<{ text?: string }> } | undefined)?.content;
    return content?.map((entry) => entry.text ?? "").join("\n") ?? "";
}

export async function callTool<Answer>(session: McpSession, name: string, toolArguments: Record<string, unknown>): Promise<Answer> {
    const reply = await session.callTool(name, toolArguments, requestLimitMs);
    expect(reply.error).toBeUndefined();
    const result = reply.result as { isError?: boolean; structuredContent?: Answer };
    expect(result.isError).not.toBe(true);
    return result.structuredContent!;
}

export function createSimpleCppProject(prefix: string, sourceName: string, lines: readonly string[], owner?: IsolatedEnv): TempDirectory {
    const root = createTempDirectory(prefix, owner);
    writeFileSync(join(root.path, manifestFileName), laneManifestText(false), "utf8");
    writeFileSync(join(root.path, sourceName), [...lines, ""].join("\n"), "utf8");
    writeCompileDatabase(root.path, [sourceName]);
    return root;
}

export async function awaitSemanticReady(session: McpSession, rootPath: string, file: string, word: string): Promise<boolean> {
    return waitUntil(async () => {
        const reply = await session.callTool("impact", mcpTargetArguments(rootPath, file, word), requestLimitMs);
        if (reply.error !== undefined || isToolError(reply)) {
            return false;
        }
        const content = (reply.result as { structuredContent?: ImpactAnswer }).structuredContent;
        return content?.tier === semanticTier;
    }, watchTimeoutMs);
}

export async function awaitDiskEdit(manifestPath: string, root: string, env: Record<string, string>, shouldExist: boolean): Promise<boolean> {
    return waitUntil(async () => {
        const answer = toCommandAnswer(await runWorkspaceQuery(manifestPath, root, env, diskEditSymbol));
        return answer.code === 0 && answer.stdout.includes(diskEditSymbol) === shouldExist;
    }, watchTimeoutMs);
}

export async function createSingleSourceContext(prefix: string, lines: readonly string[], word: string, isolated: IsolatedEnv): Promise<TempDirectory> {
    const root = createSimpleCppProject(prefix, singleSource, lines, isolated);
    try {
        await awaitWholeIndex(join(root.path, manifestFileName), root.path, isolated.env, singleSource, word);
        return root;
    } catch (error) {
        await root[Symbol.asyncDispose]();
        throw error;
    }
}

export async function referenceUrisOf(root: string, file: string, word: string, isolated: IsolatedEnv): Promise<string[]> {
    const answer = await operationAnswerOf<LocationEntry[]>("findReferences", root, root, isolated.env, cliPositionArguments(root, file, word));
    expect(answer.error).toBeUndefined();
    return [...new Set(answer.result.map((location) => location.uri))].sort();
}

export async function renameChangesOf(manifestPath: string, root: string, positionArguments: readonly string[], env: Record<string, string>): Promise<Record<string, Array<{ range: LspRange }>>> {
    const answer = await operationAnswerOf<{ changes: Record<string, Array<{ range: LspRange }>> }>("rename", manifestPath, root, env, positionArguments);
    expect(answer.error).toBeUndefined();
    return answer.result.changes;
}

export function createIsolatedLifecycleEnv(prefix: string): Promise<IsolatedEnv> {
    return createIsolatedEnv(prefix);
}
