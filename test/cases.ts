import { expect } from "bun:test";
import { readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { expectedDir, recordExpected, runCli, testDir } from "./lanes";
import {
    flattenSymbols,
    fromFileUri,
    utf16ToByteOffset,
    type LspDocumentSymbol,
    type LspLocation,
    type LspPosition,
    type LspRange,
} from "./lsp-client";

const symbolKindMethod = 6;
const symbolKindFunction = 12;
const structuralPatterns = [/^\s*$/, /^\s*[{}]+;?\s*$/, /^\s*[A-Za-z]+:\s*$/];
const headerPatterns: Record<"class" | "loop" | "conditional", RegExp[]> = {
    class: [/^class\s+[A-Za-z0-9_]+[^;]*$/, /^struct\s+[A-Za-z0-9_]+[^;]*$/],
    loop: [/^\s*for\s*\(/, /^\s*while\s*\(/],
    conditional: [/^\s*if\s*\(/],
};
const fixturePlaceholder = "<fixture>";
const lineFeed = "\n";
const carriageReturnPattern = /\r$/;
const jsonIndentWidth = 4;

export const expectedMcpToolNames: readonly string[] = [
    "goToDefinition",
    "findReferences",
    "hover",
    "completion",
    "goToImplementation",
    "prepareCallHierarchy",
    "incomingCalls",
    "outgoingCalls",
    "impact",
    "documentSymbol",
    "switchSourceHeader",
    "inlayHint",
    "diagnostics",
    "workspaceSymbol",
];

export const expectedMcpToolDescriptions: Readonly<Record<string, string>> = {
    goToDefinition: "Use after workspaceSymbol or from a known position to locate where a symbol is declared or defined. Definitions of the symbol at the position: {tier, result: [{uri, range}], total}.",
    findReferences: "Use to find every use of a symbol across the workspace. References to the symbol at the position: {tier, result: [{uri, range}], total}.",
    hover: "Use to read the type signature and documentation comment of a symbol without opening its file. Declaration and comment of the symbol at the position: {contents, range}, or null.",
    completion: "Use to list members or identifiers valid before the cursor. Completion items at the position: {tier, result: [{label, kind, insertText, insertTextFormat}], total}.",
    goToImplementation: "Use on a virtual function or base class to locate its overrides and derived classes. Implementations of the virtual function at the position: {tier, result: [{uri, range}], total}.",
    prepareCallHierarchy: "Use before incomingCalls or outgoingCalls to resolve the callable symbol at a position. The call hierarchy item at the position: {tier, result: [{name, kind, uri, range, selectionRange}], total}.",
    incomingCalls: "Use to trace callers of a function. Callers of the function at the position: {tier, result: [{from, fromRanges}], total}.",
    outgoingCalls: "Use to trace functions called from inside a function body. Callees of the function at the position: {tier, result: [{to, fromRanges}], total}.",
    impact: "Use before editing a symbol to measure its blast radius. Transitive 2-hop callers and referencing declarations of the symbol: {tier, affected: [{name, kind, uri, range, selectionRange, depth}], total}. affected holds the first 64.",
    documentSymbol: "Use to list every symbol and line range in one file before reading specific lines. Symbols of the file as a tree: {tier, result: [{name, kind, range, selectionRange, children}], total}. total counts the symbols at each depth, children included.",
    switchSourceHeader: "Use to jump between a C++ header and its counterpart source file. The counterpart header or source file: a uri, or null.",
    inlayHint: "Use to inspect inferred argument parameter names across a file. Parameter-name hints of the file: {tier, result: [{position, label, kind, paddingLeft, paddingRight}], total}.",
    diagnostics: "Use to read compiler errors and warnings for one file. Diagnostics of the file: {tier, result: [{range, severity, message}], total}.",
    workspaceSymbol: "Use first when you have a symbol name and need its file, line, and column. Symbols of the workspace that match the query: {tier, result: [{name, kind, location}], total}.",
};

export const expectedMcpInstructions: string = [
    "ling answers questions about C++ source from the compiler AST: definitions, references, implementations, call paths and blast radius.",
    "Use ling for a name. A text search on C++ source does not prove absence and does not give the blast radius.",
    "Start with workspaceSymbol: it gives the position of a name. All other tools take a position (file, line and column, each from 1) or a file.",
    "goToDefinition gives the definition. findReferences gives the uses. goToImplementation gives the implementations of a virtual function. impact gives the blast radius.",
    "prepareCallHierarchy, then incomingCalls or outgoingCalls, gives the call paths. documentSymbol gives the symbols and lines of one file.",
    "hover gives the declaration and comment. completion gives completions before the cursor. switchSourceHeader gives the counterpart file. inlayHint gives parameter hints. diagnostics gives compiler diagnostics.",
    "tier tells how an answer was made. semantic is final. syntactic matches names only: it can hold false hits, and an empty syntactic answer does not prove absence.",
    "total counts all entries of an answer. When result holds fewer entries than total, the answer is not complete: use a more exact query. For documentSymbol, count the children too.",
    "Then read only the lines that ling gives.",
].join("\n");

export function readLines(filePath: string): string[] {
    return readFileSync(filePath, "utf8").split(lineFeed).map((line) => line.replace(carriageReturnPattern, ""));
}

export function readMcpBaselineLines(): string[] {
    const lines = readLines(join(testDir, "baseline", "mcp.txt"));
    if (lines.length > 0 && lines[lines.length - 1] === "") {
        lines.pop();
    }
    return lines;
}

export function findSymbolLineColumn1Based(lines: string[], word: string): { line: number; column: number } {
    const escaped = escapeRegExp(word);
    const pattern = new RegExp(`(?<![A-Za-z0-9_])${escaped}(?![A-Za-z0-9_])`);
    for (let index = 0; index < lines.length; index += 1) {
        const trimmed = lines[index]!.trimStart();
        if (
            trimmed.startsWith("//") ||
            trimmed.startsWith("/*") ||
            trimmed.startsWith("*") ||
            trimmed.startsWith("#include")
        ) {
            continue;
        }
        const match = pattern.exec(lines[index]!);
        if (match !== null) {
            return { line: index + 1, column: match.index + 1 };
        }
    }
    throw new Error(`Symbol ${word} not found`);
}

export function extractMarkdownHeadings(lines: string[]): Array<{ line: number; column: number; name: string }> {
    const headings: Array<{ line: number; column: number; name: string }> = [];
    let isInFence = false;

    for (let index = 0; index < lines.length; index += 1) {
        const line = lines[index]!;
        if (/^\s*```/.test(line) || /^\s*~~~/.test(line)) {
            isInFence = !isInFence;
        } else if (!isInFence) {
            const match = /^(#+\s+)(\S.*)$/.exec(line);
            if (match !== null) {
                headings.push({
                    line: index + 1,
                    column: match[1]!.length + 1,
                    name: match[2]!.trim(),
                });
            }
        }
    }

    return headings;
}

export function extractMarkdownLinks(lines: string[]): Array<{ line: number; column: number; anchor: string }> {
    const links: Array<{ line: number; column: number; anchor: string }> = [];
    const markdownLinkOpening = "](#";
    const linkPattern = /\]\(#([^)]+)\)/g;

    for (let index = 0; index < lines.length; index += 1) {
        const line = lines[index]!;
        linkPattern.lastIndex = 0;
        let match = linkPattern.exec(line);
        while (match !== null) {
            links.push({
                line: index + 1,
                column: match.index + markdownLinkOpening.length + 1,
                anchor: match[1]!,
            });
            match = linkPattern.exec(line);
        }
    }

    return links;
}

export function slugOfHeading(text: string): string {
    return text.toLowerCase().replace(/\s/g, "-").replace(/[^a-z0-9_-]/g, "");
}

function addCssSelector(selectors: Set<string>, prelude: string): void {
    const selector = prelude.replace(/\s+/g, " ").trim();
    if (selector.length > 0 && !selector.startsWith("@")) {
        selectors.add(selector);
    }
}

export function extractCssSelectors(lines: string[]): Set<string> {
    const source = lines.join("\n").replace(/\/\*[\s\S]*?\*\//g, "");
    const selectors = new Set<string>();
    let depth = 0;
    let prelude = "";

    for (let index = 0; index < source.length; index += 1) {
        const character = source[index]!;
        if (character === "{") {
            if (depth === 0) {
                addCssSelector(selectors, prelude);
            }
            depth += 1;
            prelude = "";
        } else if (character === "}") {
            depth -= 1;
            prelude = "";
        } else if (character === ";" && depth === 0) {
            prelude = "";
        } else if (depth === 0) {
            prelude += character;
        }
    }

    return selectors;
}

function findStringEnd(text: string, openQuote: number): number {
    let index = openQuote + 1;
    while (index < text.length && text[index] !== '"') {
        index = text[index] === "\\" ? index + 2 : index + 1;
    }
    return Math.min(index, text.length - 1);
}

export function extractJsonTopKeys(lines: string[]): Set<string> {
    const text = lines.join("\n");
    const keys = new Set<string>();
    let depth = 0;
    let index = 0;

    while (index < text.length) {
        const character = text[index]!;
        if (character === '"') {
            const closing = findStringEnd(text, index);
            if (depth === 1 && /^\s*:/.test(text.slice(closing + 1))) {
                keys.add(text.slice(index + 1, closing));
            }
            index = closing + 1;
        } else {
            if (character === "{" || character === "[") {
                depth += 1;
            } else if (character === "}" || character === "]") {
                depth -= 1;
            }
            index += 1;
        }
    }

    return keys;
}

export function findFirstMermaidEdge(lines: string[]): { line: number; column: number; target: string } | null {
    const edgePattern = /^\s*[A-Za-z0-9_]+\s*-->\s*([A-Za-z0-9_]+)/;

    for (let index = 0; index < lines.length; index += 1) {
        const match = edgePattern.exec(lines[index]!);
        if (match !== null) {
            const target = match[1]!;
            return {
                line: index + 1,
                column: match[0].length - target.length + 1,
                target,
            };
        }
    }

    return null;
}

function matchesAny(text: string, patterns: RegExp[]): boolean {
    return patterns.some((pattern) => pattern.test(text));
}

export function findClassOrStructNamePosition(lines: string[]): { line: number; byteColumn: number } | null {
    const classPattern = /^(?:class|struct)\s+([A-Za-z0-9_]+)/;

    for (let index = 0; index < lines.length; index += 1) {
        const line = lines[index]!;
        const match = classPattern.exec(line);
        if (match !== null) {
            const nameOffset = match[0].length - match[1]!.length;
            return {
                line: index,
                byteColumn: utf16ToByteOffset(line, nameOffset),
            };
        }
    }

    return null;
}

export function findFunctionDefinition(symbols: LspDocumentSymbol[]): LspDocumentSymbol | null {
    const flat = flattenSymbols(symbols);
    for (const symbol of flat) {
        if (
            (symbol.kind === symbolKindFunction || symbol.kind === symbolKindMethod) &&
            symbol.range.end.line > symbol.range.start.line
        ) {
            return symbol;
        }
    }
    return null;
}

export function findStatementPosition(lines: string[], range: LspRange): { line: number; byteColumn: number } | null {
    for (let line = range.start.line + 1; line < range.end.line; line += 1) {
        const lineText = lines[line];
        if (lineText !== undefined && !matchesAny(lineText, structuralPatterns)) {
            const nonSpaceIndex = lineText.search(/\S/);
            if (nonSpaceIndex >= 0) {
                return {
                    line,
                    byteColumn: utf16ToByteOffset(lineText, nonSpaceIndex),
                };
            }
        }
    }
    return null;
}

function findHeaderIndex(lines: string[], patterns: RegExp[]): number | null {
    for (let index = 0; index < lines.length; index += 1) {
        if (matchesAny(lines[index]!, patterns)) {
            return index;
        }
    }
    return null;
}

function findBodyPosition(lines: string[], headerIndex: number): { line: number; byteColumn: number } | null {
    const headerIndentMatch = /^\s*/.exec(lines[headerIndex]!);
    const headerIndent = headerIndentMatch === null ? 0 : headerIndentMatch[0].length;

    for (let index = headerIndex + 1; index < lines.length; index += 1) {
        const line = lines[index]!;
        if (!matchesAny(line, structuralPatterns)) {
            const indentMatch = /^\s*/.exec(line);
            const indent = indentMatch === null ? 0 : indentMatch[0].length;
            if (indent > headerIndent) {
                const nonSpaceIndex = line.search(/\S/);
                return {
                    line: index,
                    byteColumn: utf16ToByteOffset(line, Math.max(0, nonSpaceIndex)),
                };
            }
            return null;
        }
    }

    return null;
}

export function findTextObjectPosition(
    lines: string[],
    objectType: "function" | "class" | "loop" | "conditional",
    definition: LspDocumentSymbol | null,
): { line: number; byteColumn: number } | null {
    if (objectType === "function") {
        return definition === null ? null : findStatementPosition(lines, definition.range);
    }

    const headerIndex = findHeaderIndex(lines, headerPatterns[objectType]);
    return headerIndex === null ? null : findBodyPosition(lines, headerIndex);
}

function isPositionBefore(first: LspPosition, second: LspPosition): boolean {
    return first.line < second.line || (first.line === second.line && first.character < second.character);
}

export function isRangeNested(outer: LspRange, inner: LspRange): boolean {
    return !isPositionBefore(inner.start, outer.start) && !isPositionBefore(outer.end, inner.end);
}

export function isSelectionChainNested(chain: LspRange[]): boolean {
    for (let index = 1; index < chain.length; index += 1) {
        if (!isRangeNested(chain[index]!, chain[index - 1]!)) {
            return false;
        }
    }
    return true;
}

export function isWholeFileRange(range: LspRange, lines: string[]): boolean {
    if (lines.length === 0) {
        return range.start.line === 0 && range.start.character === 0 && range.end.line === 0 && range.end.character === 0;
    }

    const lastLine = lines.length - 1;
    const lastText = lines[lastLine]!;
    const endsOnLastLine = range.end.line === lastLine && range.end.character === lastText.length;
    const endsAfterNewline = range.end.line === lastLine + 1 && range.end.character === 0;
    return range.start.line === 0 && range.start.character === 0 && (endsOnLastLine || endsAfterNewline);
}

function formatRangeKey(range: LspRange): string {
    return `${range.start.line}:${range.start.character}-${range.end.line}:${range.end.character}`;
}

function formatLocationRangeKey(uri: string, range: LspRange, newText?: string): string {
    const base = `${fromFileUri(uri)}|${formatRangeKey(range)}`;
    return newText === undefined ? base : `${base}=${newText}`;
}

export function locationKeys(result: unknown): Set<string> {
    const keys = new Set<string>();
    if (result === null || result === undefined) {
        return keys;
    }

    const items: LspLocation[] = Array.isArray(result)
        ? (result as LspLocation[])
        : [result as LspLocation];

    for (const location of items) {
        const uri = location.uri ?? location.targetUri;
        const range = location.range ?? location.targetSelectionRange;
        if (uri !== undefined && range !== undefined) {
            keys.add(JSON.stringify([fromFileUri(uri), range.start.line + 1]));
        }
    }

    return keys;
}

export function symbolKeys(result: LspDocumentSymbol[]): Set<string> {
    const keys = new Set<string>();
    for (const symbol of flattenSymbols(result)) {
        const start = symbol.selectionRange?.start ?? symbol.location?.range.start ?? symbol.range.start;
        keys.add(`${symbol.name}|${symbol.kind}|${start.line}:${start.character}`);
    }
    return keys;
}

export function highlightKeys(result: unknown): Set<string> {
    const keys = new Set<string>();
    if (!Array.isArray(result)) {
        return keys;
    }

    for (const highlight of result as Array<{ range?: LspRange }>) {
        if (highlight.range !== undefined) {
            keys.add(formatRangeKey(highlight.range));
        }
    }

    return keys;
}

interface TextEditLike {
    range: LspRange;
    newText: string;
}

interface WorkspaceEditLike {
    changes?: Record<string, TextEditLike[]>;
}

export function workspaceEditKeys(edit: unknown): Set<string> {
    const keys = new Set<string>();
    if (edit === null || edit === undefined || typeof edit !== "object") {
        return keys;
    }

    const typed = edit as WorkspaceEditLike;
    if (typed.changes !== undefined) {
        for (const [uri, edits] of Object.entries(typed.changes)) {
            for (const textEdit of edits) {
                keys.add(formatLocationRangeKey(uri, textEdit.range, textEdit.newText));
            }
        }
    }

    return keys;
}

export function referenceKeys(result: unknown): Set<string> {
    const keys = new Set<string>();
    if (!Array.isArray(result)) {
        return keys;
    }

    for (const location of result as LspLocation[]) {
        if (location.uri !== undefined && location.range !== undefined) {
            keys.add(formatLocationRangeKey(location.uri, location.range));
        }
    }

    return keys;
}

interface InlayHintLike {
    position: LspPosition;
    label: string | Array<{ value: string }>;
    kind?: number;
    paddingLeft?: boolean;
    paddingRight?: boolean;
}

function getInlayLabel(label: InlayHintLike["label"]): string {
    if (Array.isArray(label)) {
        return label.map((part) => part.value).join("");
    }
    return label;
}

export function inlayHintTuples(
    hints: unknown,
    sourceLines: string[],
): Array<[number, number, string, number, boolean, boolean]> {
    if (!Array.isArray(hints)) {
        return [];
    }

    return (hints as InlayHintLike[]).map((hint) => {
        const lineText = hint.position.line < sourceLines.length ? sourceLines[hint.position.line]! : "";
        const byteColumn = utf16ToByteOffset(lineText, hint.position.character) + 1;
        return [
            hint.position.line + 1,
            byteColumn,
            getInlayLabel(hint.label),
            hint.kind ?? 0,
            hint.paddingLeft ?? false,
            hint.paddingRight ?? false,
        ];
    });
}

export async function awaitWholeIndex(manifestPath: string, cwd: string, env: Record<string, string>, file: string, word: string, laneWord?: string): Promise<void> {
    const found = findSymbolLineColumn1Based(readLines(join(cwd, file)), word);
    const laneArguments = laneWord === undefined ? [] : [`--${laneWord}`];
    const result = await runCli(["rename", manifestPath, ...laneArguments, file, String(found.line), String(found.column)], cwd, env);
    expect(result.code).toBe(0);
}

export function expectNonEmptyAnswer(answerBody: unknown): void {
    expect(answerBody).not.toBeNull();
    expect(answerBody).not.toEqual([]);
}

function escapeRegExp(text: string): string {
    return text.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
}

function normalizeAnswer(answer: unknown, fixtureRoot: string): unknown {
    let serialized = JSON.stringify(answer);

    if (process.platform === "win32") {
        const slashPath = fixtureRoot.replaceAll("\\", "/");
        const driveLetter = /^[A-Za-z]:/.test(slashPath) ? slashPath[0]! : "";
        const escapedBackslash = JSON.stringify(fixtureRoot).slice(1, -1);
        const doubleEscapedBackslash = JSON.stringify(escapedBackslash).slice(1, -1);

        if (driveLetter.length > 0) {
            const drivePattern = `[${driveLetter.toUpperCase()}${driveLetter.toLowerCase()}]`;
            const slashRest = escapeRegExp(slashPath.slice(2));
            const backslashRest = escapeRegExp(escapedBackslash.slice(2));
            const doubleBackslashRest = escapeRegExp(doubleEscapedBackslash.slice(2));
            const encodedUriPattern = new RegExp(`/${drivePattern}(?:%3[Aa]|:)${slashRest}`, "g");
            const slashPattern = new RegExp(`${drivePattern}:${slashRest}`, "g");
            const doubleBackslashPattern = new RegExp(`${drivePattern}:${doubleBackslashRest}`, "g");
            const backslashPattern = new RegExp(`${drivePattern}:${backslashRest}`, "g");
            serialized = serialized
                .replace(encodedUriPattern, fixturePlaceholder)
                .replace(slashPattern, fixturePlaceholder)
                .replace(doubleBackslashPattern, fixturePlaceholder)
                .replace(backslashPattern, fixturePlaceholder);
        } else {
            serialized = serialized
                .replaceAll(slashPath, fixturePlaceholder)
                .replaceAll(doubleEscapedBackslash, fixturePlaceholder)
                .replaceAll(escapedBackslash, fixturePlaceholder);
        }

        serialized = serialized.replace(/<fixture>(?:(?:\\\\\\\\|\\\\|\/)[^"\\\s:]+)+/g, (segment) => segment.replace(/\\\\\\\\|\\\\/g, "/"));
    }

    return JSON.parse(serialized.split(fixtureRoot).join(fixturePlaceholder));
}

export function expectAnswer(caseName: string, answer: unknown, fixtureRoot: string): void {
    const normalized = normalizeAnswer(answer, fixtureRoot);
    const expectedPath = join(expectedDir, `${caseName}.json`);

    if (recordExpected) {
        writeFileSync(expectedPath, `${JSON.stringify(normalized, null, jsonIndentWidth)}\n`, "utf8");
        return;
    }

    expect(normalized).toEqual(JSON.parse(readFileSync(expectedPath, "utf8")));
}
