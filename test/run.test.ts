import { afterAll, beforeAll, describe, expect, test } from "bun:test";
import { mkdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import {
    expectAnswer,
    expectNonEmptyAnswer,
    expectedMcpInstructions,
    expectedMcpToolDescriptions,
    expectedMcpToolNames,
    extractCssSelectors,
    extractJsonTopKeys,
    extractMarkdownHeadings,
    extractMarkdownLinks,
    findClassOrStructNamePosition,
    findFirstMermaidEdge,
    findFunctionDefinition,
    findStatementPosition,
    findSymbolLineColumn1Based,
    findTextObjectPosition,
    highlightKeys,
    inlayHintTuples,
    isRangeNested,
    isSelectionChainNested,
    isWholeFileRange,
    locationKeys,
    readLines,
    awaitWholeIndex,
    readMcpBaselineLines,
    referenceKeys,
    slugOfHeading,
    symbolKeys,
    workspaceEditKeys,
} from "./cases";
import {
    builtinFixtureDir,
    coldCppTimeoutMs,
    singleTestTimeoutMs,
    cppFixtureDir,
    recordExpected,
    copyFixture,
    createIsolatedEnv,
    exitTimeoutCode,
    getMcpMeta,
    makeCppFixtureCopy,
    makeTempDirectory,
    McpSession,
    runCli,
    stopDaemonsOf,
    stripDebugBanner,
    writeCompileDatabase,
    type IsolatedEnv,
} from "./lanes";
import {
    cliPositionArguments,
    cppAppFile,
    cppShapeHeader,
    lspSymbolNames,
    shapeWord,
    manifestFileName,
    manifestText,
    projectInfoTable,
    indexTable,
    releaseToolchainRows,
    sourceGlobTable,
    toolchainTable,
    rootIndexTable,
    semanticTier,
    toCommandAnswer,
    type ManifestTable,
    waitUntil,
    withLspClient,
    withMcpSession,
} from "./fixtures";
import {
    byteOffsetToUtf16,
    decodeSemanticTokens,
    flattenSymbols,
    LspClient,
    toFileUri,
    type DecodedSemanticToken,
    type LspDocumentSymbol,
    type LspPosition,
    type LspRange,
} from "./lsp-client";

const symbolPollTimeoutMs = 15000;
const semanticRangeFirstLine = 10;
const semanticRangeEndLine = 40;
const minSelectionChainLength = 3;
const acceptanceSymbolName = "zzAcceptanceFunction";
const acceptanceLine = "int zzAcceptanceFunction() { return 0; }";
const renameNewName = "zzRenamed";
const cancelledRequestCode = -32800;
const notInitializedCode = -32002;
const invalidAfterShutdownCode = -32600;
const textDocumentSyncFull = 1;
const hoverDocumentText = "Area of the shape in square units.";
const parameterHintName = "sideLength";
const helpHeading = "LING: Language Index Navigation Graph";
const versionPattern = /^ling 0\.0\.1 \([0-9a-f]+\)$/;
const unknownFlagArgument = "unknownFlag";
const unknownFlagMessage = "ling: unknownFlag: unknown flag";
const missingManifestArgument = "nonexistent/missing-manifest.md";
const missingManifestMessage = "ling: nonexistent/missing-manifest.md: not found";
const undeclaredToolchainFlag = "--nonexistent";
const undeclaredToolchainMessage = "ling: documentSymbol: nonexistent: toolchain argument not declared";
const rangeStartLine = "1";
const rangeStartColumn = "1";
const rangeEndLine = "10";
const rangeEndColumn = "1";
const fixitRangeEndLine = 5;
const fixitRangeEndColumn = 40;
const cppFixitFile = join("app", "fixit.cpp");
const cppShapeSource = join("base", "Shape.cpp");
const cppSquareHeader = join("derived", "Square.h");
const cppPlatformHeader = join("platform", "Platform.h");
const squareWorkspaceQuery = "Square";
const makeSquareWord = "makeSquare";
const scaleAreaWord = "scaleArea";
const areaWord = "area";
const squareVariableWord = "square";
const mainFunctionWord = "totalArea";
const otherTagLine = "return otherTag();";
const otherTagWord = "otherTag";
const frameworkFunctionWord = "frameworkHelper";
const frameworkHeaderName = "helper.h";
const impactWord = "impact";
const untieredToolWords: readonly string[] = ["hover", "switchSourceHeader"];
const emptyAnswerWords: readonly string[] = ["setBuffer", "removeBuffer", "textObject"];
const textObjectTypes: Array<"function" | "class" | "loop" | "conditional"> = ["function", "class", "loop", "conditional"];
const textObjectScopes: Array<"outer" | "inner"> = ["outer", "inner"];

interface McpToolCall {
    name: string;
    args: Record<string, unknown>;
}

interface CliCall {
    word: string;
    args: string[];
}

interface FixturePosition {
    file: string;
    line: number;
    column: number;
}

function readFixtureLines(root: string, relativePath: string): string[] {
    return readLines(join(root, relativePath));
}

function fixturePosition(root: string, relativePath: string, word: string): FixturePosition {
    return { file: relativePath, ...findSymbolLineColumn1Based(readFixtureLines(root, relativePath), word) };
}

function fixtureLspPosition(root: string, relativePath: string, word: string): LspPosition {
    const found = findSymbolLineColumn1Based(readFixtureLines(root, relativePath), word);
    return { line: found.line - 1, character: found.column - 1 };
}

function findLineIndex(lines: string[], text: string): number {
    const index = lines.findIndex((line) => line.includes(text));
    if (index < 0) throw new Error(`Line not found: ${text}`);
    return index;
}

function findBlankLineIndex(lines: string[]): number {
    for (let index = 0; index < lines.length; index += 1) {
        if (lines[index]!.trim().length === 0) {
            return index;
        }
    }
    throw new Error("No blank line found");
}

function parseJsonRpcCli(stdout: string): Record<string, unknown> {
    const parsed = JSON.parse(stdout.trim()) as Record<string, unknown>;
    expect(parsed.jsonrpc).toBe("2.0");
    expect(parsed.id).toBeNull();
    expect("result" in parsed).toBe(true);
    return parsed;
}

function semanticTokenData(result: unknown): number[] {
    return ((result as { data?: number[] } | null)?.data) ?? [];
}

function semanticTokenTypesOf(client: LspClient): string[] {
    const capabilities = client.getServerCapabilities() as {
        semanticTokensProvider?: { legend?: { tokenTypes?: string[] } };
    } | null;
    return capabilities?.semanticTokensProvider?.legend?.tokenTypes ?? [];
}

function extractSelectionChain(result: unknown): LspRange[] {
    const chain: LspRange[] = [];
    if (!Array.isArray(result) || result.length === 0) {
        return chain;
    }
    let selectionRange = result[0] as { range?: LspRange; parent?: unknown } | undefined;
    while (selectionRange !== undefined && selectionRange !== null && typeof selectionRange === "object" && selectionRange.range !== undefined) {
        chain.push(selectionRange.range);
        selectionRange = selectionRange.parent as { range?: LspRange; parent?: unknown } | undefined;
    }
    return chain;
}

async function waitForSymbolPresence(client: LspClient, filePath: string, name: string, shouldExist: boolean): Promise<boolean> {
    const params = { textDocument: { uri: toFileUri(filePath) } };
    return waitUntil(async () => {
        const names = lspSymbolNames(await client.request("textDocument/documentSymbol", params));
        return names.length > 0 && names.includes(name) === shouldExist;
    }, symbolPollTimeoutMs);
}

function mcpToolCalls(root: string): McpToolCall[] {
    const makeSquareAt = fixturePosition(root, cppAppFile, makeSquareWord);
    const shapeAt = fixturePosition(root, cppShapeHeader, shapeWord);
    const areaDeclarationAt = fixturePosition(root, cppShapeHeader, areaWord);
    const areaUseAt = fixturePosition(root, cppAppFile, areaWord);
    const areaPrefixAt = { ...areaUseAt, column: areaUseAt.column + areaWord.length };
    const mainFunctionAt = fixturePosition(root, cppAppFile, mainFunctionWord);

    return [
        { name: "goToDefinition", args: makeSquareAt },
        { name: "findReferences", args: shapeAt },
        { name: "hover", args: areaDeclarationAt },
        { name: "completion", args: areaPrefixAt },
        { name: "goToImplementation", args: areaDeclarationAt },
        { name: "prepareCallHierarchy", args: mainFunctionAt },
        { name: "incomingCalls", args: mainFunctionAt },
        { name: "outgoingCalls", args: mainFunctionAt },
        { name: "impact", args: makeSquareAt },
        { name: "documentSymbol", args: { file: cppAppFile } },
        { name: "switchSourceHeader", args: { file: cppSquareHeader } },
        { name: "inlayHint", args: { file: cppAppFile } },
        { name: "diagnostics", args: { file: cppFixitFile } },
        { name: "workspaceSymbol", args: { query: squareWorkspaceQuery } },
    ];
}

function cliOperationCalls(root: string): CliCall[] {
    const makeSquareAt = cliPositionArguments(root, cppAppFile, makeSquareWord);
    const shapeAt = cliPositionArguments(root, cppShapeHeader, shapeWord);
    const areaDeclarationAt = cliPositionArguments(root, cppShapeHeader, areaWord);
    const areaUseAt = cliPositionArguments(root, cppAppFile, areaWord);
    const areaPrefixArgs = [cppAppFile, areaUseAt[1]!, String(Number(areaUseAt[2]) + areaWord.length)];
    const mainFunctionAt = cliPositionArguments(root, cppAppFile, mainFunctionWord);
    const squareVariableAt = cliPositionArguments(root, cppAppFile, squareVariableWord);

    return [
        { word: "documentSymbol", args: [cppAppFile] },
        { word: "goToDefinition", args: makeSquareAt },
        { word: "findReferences", args: shapeAt },
        { word: "hover", args: areaDeclarationAt },
        { word: "completion", args: areaPrefixArgs },
        { word: "goToImplementation", args: areaDeclarationAt },
        { word: "prepareCallHierarchy", args: mainFunctionAt },
        { word: "incomingCalls", args: mainFunctionAt },
        { word: "outgoingCalls", args: mainFunctionAt },
        { word: "typeDefinition", args: squareVariableAt },
        { word: "switchSourceHeader", args: [cppSquareHeader] },
        { word: "inlayHint", args: [cppAppFile] },
        { word: "diagnostics", args: [cppFixitFile] },
        { word: "workspaceSymbol", args: [squareWorkspaceQuery] },
        { word: "impact", args: makeSquareAt },
        { word: "semanticTokens", args: [cppAppFile] },
        { word: "semanticTokensRange", args: [cppAppFile, rangeStartLine, rangeStartColumn, rangeEndLine, rangeEndColumn] },
        { word: "selectionRange", args: makeSquareAt },
        { word: "textObject", args: makeSquareAt },
        { word: "documentHighlight", args: makeSquareAt },
        { word: "rename", args: makeSquareAt },
        { word: "codeAction", args: [cppFixitFile, rangeStartLine, rangeStartColumn, String(fixitRangeEndLine), String(fixitRangeEndColumn)] },
        { word: "setBuffer", args: [cppAppFile] },
        { word: "removeBuffer", args: [cppAppFile] },
    ];
}

function buildRootManifest(projectName: string, includesFrameworkRoot: boolean): string {
    const tables: ManifestTable[] = [
        indexTable([
            ["@app", "${CMAKE_CURRENT_SOURCE_DIR}"],
            ["@framework", "${CMAKE_CURRENT_SOURCE_DIR}/../framework"],
        ]),
    ];
    if (includesFrameworkRoot) {
        tables.push({ title: "root", columns: ["name", "value", "description"], rows: [["framework", "@framework", "Custom framework root"]] });
    }
    tables.push(
        projectInfoTable(projectName),
        sourceGlobTable("@app", "cpp", "App source files"),
        toolchainTable(releaseToolchainRows),
    );
    return manifestText(tables);
}

describe("MCP lane", () => {
    let fixtureRoot: string;
    let isolated: IsolatedEnv;
    let manifestPath: string;

    beforeAll(async () => {
        fixtureRoot = makeCppFixtureCopy("ling-mcp-fixture-");
        manifestPath = join(fixtureRoot, manifestFileName);
        isolated = await createIsolatedEnv("ling-mcp-test-");
        await awaitWholeIndex(manifestPath, fixtureRoot, isolated.env, cppShapeHeader, shapeWord);
    }, coldCppTimeoutMs);

    afterAll(async () => {
        await isolated.cleanup();
        rmSync(fixtureRoot, { recursive: true, force: true });
    });

    test("baseline transcript matches test/baseline/mcp.txt", async () => {
        const session = new McpSession(manifestPath, fixtureRoot, isolated.env);
        const transcript: string[] = [];
        let closed: Awaited<ReturnType<McpSession["close"]>>;

        try {
            const discover = await session.discover();
            const discoverResult = discover.result as { supportedVersions: string[]; instructions?: string };
            const instructions = discoverResult.instructions ?? "";
            expect(instructions).toBe(expectedMcpInstructions);
            expect(instructions).not.toContain("saw");
            for (const name of expectedMcpToolNames) {
                expect(instructions).toContain(name);
            }
            transcript.push(`server/discover result supportedVersions=${JSON.stringify(discoverResult.supportedVersions)} instructions=${instructions.length > 0}`);

            const list = await session.listTools();
            const listResult = list.result as { tools: unknown[] };
            transcript.push(`tools/list result count=${listResult.tools.length}`);

            const symbols = await session.callTool("documentSymbol", { file: cppShapeHeader });
            const symbolsResult = symbols.result as { structuredContent?: { tier?: string; result?: unknown[]; total?: number } };
            const content = symbolsResult.structuredContent;
            const contentShape = content?.tier !== undefined && Array.isArray(content.result) && content.result.length > 0 && typeof content.total === "number" ? "{tier, result, total}" : "other";
            transcript.push(`tools/call documentSymbol result structuredContent=${contentShape}`);

            const invalidPosition = await session.callTool("goToDefinition", {
                file: cppShapeHeader,
                line: 0,
                column: 1,
            });
            const invalidResult = invalidPosition.result as { isError?: boolean };
            transcript.push(`tools/call goToDefinition result isError=${String(invalidResult.isError)}`);

            const unknownTool = await session.callTool("nope", {});
            const unknownError = unknownTool.error as { code: number };
            transcript.push(`tools/call nope error ${unknownError.code}`);

            const legacyInitialize = await session.sendRequest("initialize", { _meta: getMcpMeta() });
            const legacyError = legacyInitialize.error as { code: number };
            transcript.push(`initialize error ${legacyError.code}`);

            const missingMeta = await session.sendRequest("tools/list", {});
            const missingMetaError = missingMeta.error as { code: number };
            transcript.push(`tools/list error ${missingMetaError.code}`);
        } finally {
            closed = await session.close();
        }

        transcript.push(`exit ${closed.code}`);
        expect(stripDebugBanner(closed.stderr)).toBe("");
        expect(transcript).toEqual(readMcpBaselineLines());
    }, singleTestTimeoutMs);

    test("tools/list exposes the 14 tools with the suite's own descriptions", async () => {
        expect(await withMcpSession(fixtureRoot, isolated.env, async (session) => {
            const list = await session.listTools();
            const listResult = list.result as {
                tools: Array<{
                    name: string;
                    description?: string;
                    inputSchema?: { properties?: Record<string, { description?: string }> };
                    annotations?: { readOnlyHint?: boolean };
                }>;
            };
            expect(listResult.tools.map((tool) => tool.name)).toEqual([...expectedMcpToolNames]);
            for (const tool of listResult.tools) {
                expect(tool.description).toBe(expectedMcpToolDescriptions[tool.name]);
                expect(tool.annotations?.readOnlyHint).toBe(true);
                for (const property of Object.values(tool.inputSchema?.properties ?? {})) {
                    expect((property.description ?? "").length).toBeGreaterThan(0);
                }
            }
            const bundledToolsPath = join(import.meta.dir, "..", "Source", "tools.json");
            const bundledTools = (JSON.parse(readFileSync(bundledToolsPath, "utf8")) as { tools: unknown[] }).tools;
            expect(listResult.tools).toEqual(bundledTools);
        })).toBe("");
    }, singleTestTimeoutMs);

    test("all 14 MCP tools execute against the C++ fixture and match their recorded answers", async () => {
        expect(await withMcpSession(fixtureRoot, isolated.env, async (session) => {
            for (const call of mcpToolCalls(fixtureRoot)) {
                const reply = await session.callTool(call.name, call.args);
                expect(reply.error).toBeUndefined();
                const result = reply.result as { isError?: boolean; structuredContent?: { tier?: string; affected?: unknown; result?: unknown } };
                expect(result.isError).not.toBe(true);
                expectAnswer(`mcp-${call.name}`, result, fixtureRoot);
                const content = result.structuredContent;
                if (untieredToolWords.includes(call.name)) {
                    expectNonEmptyAnswer(content);
                } else {
                    expect(content?.tier).toBe(semanticTier);
                    expectNonEmptyAnswer(call.name === impactWord ? content?.affected : content?.result);
                }
            }
        })).toBe("");
    }, singleTestTimeoutMs);
});

describe("CLI and daemon lifecycle lane", () => {
    let fixtureRoot: string;
    let isolated: IsolatedEnv;
    let manifestPath: string;

    beforeAll(async () => {
        fixtureRoot = makeCppFixtureCopy("ling-cli-fixture-");
        manifestPath = join(fixtureRoot, manifestFileName);
        isolated = await createIsolatedEnv("ling-cli-test-");
        await awaitWholeIndex(manifestPath, fixtureRoot, isolated.env, cppShapeHeader, shapeWord);
    }, coldCppTimeoutMs);

    afterAll(async () => {
        await isolated.cleanup();
        rmSync(fixtureRoot, { recursive: true, force: true });
    });

    test("help, version, and invalid argument diagnostics", async () => {
        const helpResult = toCommandAnswer(await runCli(["--help"], fixtureRoot, isolated.env));
        expect(helpResult.code).toBe(0);
        expect(helpResult.stdout).toContain(helpHeading);

        const noArgResult = toCommandAnswer(await runCli([], fixtureRoot, isolated.env));
        expect(noArgResult.code).toBe(0);
        expect(noArgResult.stdout).toContain(helpHeading);

        const versionResult = toCommandAnswer(await runCli(["--version"], fixtureRoot, isolated.env));
        expect(versionResult.code).toBe(0);
        expect(versionResult.stdout.trim()).toMatch(versionPattern);

        const missingResult = toCommandAnswer(await runCli([missingManifestArgument], fixtureRoot, isolated.env));
        expect(missingResult.code).toBe(1);
        expect(missingResult.stderr.trim()).toBe(missingManifestMessage);

        const unknownFlagResult = toCommandAnswer(await runCli([manifestPath, unknownFlagArgument], fixtureRoot, isolated.env));
        expect(unknownFlagResult.code).toBe(1);
        expect(unknownFlagResult.stderr.trim()).toBe(unknownFlagMessage);

        const badToolchainResult = toCommandAnswer(
            await runCli(["documentSymbol", manifestPath, undeclaredToolchainFlag, cppAppFile], fixtureRoot, isolated.env),
        );
        expect(badToolchainResult.code).toBe(1);
        expect(badToolchainResult.stderr.trim()).toBe(undeclaredToolchainMessage);
    }, singleTestTimeoutMs);

    test("every CLI operation word answers the C++ fixture as recorded", async () => {
        for (const call of cliOperationCalls(fixtureRoot)) {
            const result = toCommandAnswer(await runCli([call.word, manifestPath, ...call.args], fixtureRoot, isolated.env));
            expect(result.code).toBe(0);
            expect(result.stderr).toBe("");
            const answer = parseJsonRpcCli(result.stdout);
            expectAnswer(`cli-${call.word}`, answer, fixtureRoot);
            if (!emptyAnswerWords.includes(call.word)) {
                expectNonEmptyAnswer(call.word === impactWord ? (answer.result as { affected?: unknown }).affected : answer.result);
            }
        }
    }, singleTestTimeoutMs);

    test("concurrent CLI operations return the same answer", async () => {
        const concurrent = await Promise.all([
            runCli(["documentSymbol", manifestPath, cppShapeHeader], fixtureRoot, isolated.env),
            runCli(["documentSymbol", manifestPath, cppShapeHeader], fixtureRoot, isolated.env),
            runCli(["documentSymbol", manifestPath, cppShapeHeader], fixtureRoot, isolated.env),
        ]);

        const baseline = toCommandAnswer(concurrent[0]!);
        expectNonEmptyAnswer(parseJsonRpcCli(baseline.stdout).result);
        for (const run of concurrent) {
            const answer = toCommandAnswer(run);
            expect(answer.code).toBe(0);
            expect(answer.stderr).toBe("");
            expect(answer.stdout.trim()).toBe(baseline.stdout.trim());
        }
    }, singleTestTimeoutMs);

    test.skipIf(recordExpected)("T-04 recursive child: a CLI operation that starts the daemon, which the test then stops", async () => {
        const autostart = await createIsolatedEnv("ling-cli-autostart-", false);
        try {
            const result = toCommandAnswer(await runCli(["documentSymbol", manifestPath, cppAppFile], fixtureRoot, autostart.env));
            expect(result.code).toBe(0);
            expect(result.stderr).toBe("");
            const stopped = await stopDaemonsOf(autostart.env.HOME!);
            expect(stopped.length).toBeGreaterThan(0);
        } finally {
            await autostart.cleanup();
        }
    }, coldCppTimeoutMs);
});

describe("Built-in grammars lane", () => {
    let fixtureRoot: string;
    let isolated: IsolatedEnv;
    let manifestPath: string;

    beforeAll(async () => {
        fixtureRoot = makeTempDirectory("ling-builtin-fixture-");
        copyFixture(builtinFixtureDir, fixtureRoot);
        manifestPath = join(fixtureRoot, manifestFileName);
        isolated = await createIsolatedEnv("ling-builtin-test-");
        await awaitWholeIndex(manifestPath, fixtureRoot, isolated.env, "sample.md", "Overview");
    }, coldCppTimeoutMs);

    afterAll(async () => {
        await isolated.cleanup();
        rmSync(fixtureRoot, { recursive: true, force: true });
    });

    test("verifies markdown, css, json, xml, html, and mermaid fixtures", async () => {
        expect(await withLspClient(fixtureRoot, isolated.env, async (client) => {
            const tokenTypes = semanticTokenTypesOf(client);

            const mdPath = join(fixtureRoot, "sample.md");
            const mdLines = readLines(mdPath);
            await client.openDocument(mdPath, "markdown");
            const mdSymbols = await client.request("textDocument/documentSymbol", { textDocument: { uri: toFileUri(mdPath) } });
            expectAnswer("builtin-markdown-symbols", mdSymbols.result, fixtureRoot);
            const mdNames = new Set(flattenSymbols((mdSymbols.result as LspDocumentSymbol[]) ?? []).map((symbol) => symbol.name));
            const headings = extractMarkdownHeadings(mdLines);
            for (const heading of headings) {
                expect(mdNames.has(heading.name)).toBe(true);
            }

            const linkAnswers: unknown[] = [];
            for (const link of extractMarkdownLinks(mdLines)) {
                const heading = headings.find((candidate) => slugOfHeading(candidate.name) === link.anchor);
                expect(heading).toBeDefined();
                if (heading !== undefined) {
                    const definition = await client.request("textDocument/definition", {
                        textDocument: { uri: toFileUri(mdPath) },
                        position: { line: link.line - 1, character: link.column - 1 },
                    });
                    expect(locationKeys(definition.result).has(JSON.stringify([mdPath, heading.line]))).toBe(true);
                    const references = await client.request("textDocument/references", {
                        textDocument: { uri: toFileUri(mdPath) },
                        position: { line: heading.line - 1, character: heading.column - 1 },
                        context: { includeDeclaration: false },
                    });
                    linkAnswers.push({ definition: definition.result, references: references.result });
                }
            }
            expectAnswer("builtin-markdown-links", linkAnswers, fixtureRoot);

            const mdTokens = await client.request("textDocument/semanticTokens/full", { textDocument: { uri: toFileUri(mdPath) } });
            expectAnswer("builtin-markdown-tokens", mdTokens.result, fixtureRoot);
            expect(decodeSemanticTokens(semanticTokenData(mdTokens.result), tokenTypes).length).toBeGreaterThan(0);
            await client.closeDocument(mdPath);

            const cssPath = join(fixtureRoot, "sample.css");
            await client.openDocument(cssPath, "css");
            const cssSymbols = await client.request("textDocument/documentSymbol", { textDocument: { uri: toFileUri(cssPath) } });
            expectAnswer("builtin-css-symbols", cssSymbols.result, fixtureRoot);
            const cssNames = new Set(flattenSymbols((cssSymbols.result as LspDocumentSymbol[]) ?? []).map((symbol) => symbol.name));
            for (const selector of extractCssSelectors(readLines(cssPath))) {
                expect(cssNames.has(selector)).toBe(true);
            }
            await client.closeDocument(cssPath);

            const jsonPath = join(fixtureRoot, "sample.json");
            await client.openDocument(jsonPath, "json");
            const jsonSymbols = await client.request("textDocument/documentSymbol", { textDocument: { uri: toFileUri(jsonPath) } });
            expectAnswer("builtin-json-symbols", jsonSymbols.result, fixtureRoot);
            const jsonNames = new Set(flattenSymbols((jsonSymbols.result as LspDocumentSymbol[]) ?? []).map((symbol) => symbol.name));
            for (const key of extractJsonTopKeys(readLines(jsonPath))) {
                expect(jsonNames.has(key)).toBe(true);
            }
            await client.closeDocument(jsonPath);

            const xmlPath = join(fixtureRoot, "sample.xml");
            await client.openDocument(xmlPath, "xml");
            const xmlSymbols = await client.request("textDocument/documentSymbol", { textDocument: { uri: toFileUri(xmlPath) } });
            expectAnswer("builtin-xml-symbols", xmlSymbols.result, fixtureRoot);
            expect(flattenSymbols((xmlSymbols.result as LspDocumentSymbol[]) ?? []).length).toBeGreaterThan(0);
            await client.closeDocument(xmlPath);

            const htmlPath = join(fixtureRoot, "sample.html");
            await client.openDocument(htmlPath, "html");
            const htmlSymbols = await client.request("textDocument/documentSymbol", { textDocument: { uri: toFileUri(htmlPath) } });
            expectAnswer("builtin-html-symbols", htmlSymbols.result, fixtureRoot);
            expect(flattenSymbols((htmlSymbols.result as LspDocumentSymbol[]) ?? []).length).toBeGreaterThan(0);
            await client.closeDocument(htmlPath);

            const mmdPath = join(fixtureRoot, "sample.mmd");
            const mmdLines = readLines(mmdPath);
            await client.openDocument(mmdPath, "mermaid");
            const mmdSymbols = await client.request("textDocument/documentSymbol", { textDocument: { uri: toFileUri(mmdPath) } });
            expectAnswer("builtin-mermaid-symbols", mmdSymbols.result, fixtureRoot);
            expect(flattenSymbols((mmdSymbols.result as LspDocumentSymbol[]) ?? []).length).toBeGreaterThan(0);

            const edge = findFirstMermaidEdge(mmdLines);
            expect(edge).not.toBeNull();
            if (edge !== null) {
                const declaredLine = findSymbolLineColumn1Based(mmdLines, edge.target).line;
                const edgeDefinition = await client.request("textDocument/definition", {
                    textDocument: { uri: toFileUri(mmdPath) },
                    position: { line: edge.line - 1, character: edge.column - 1 },
                });
                expectAnswer("builtin-mermaid-definition", edgeDefinition.result, fixtureRoot);
                expect(locationKeys(edgeDefinition.result).has(JSON.stringify([mmdPath, declaredLine]))).toBe(true);
            }
            await client.closeDocument(mmdPath);
        })).toBe("");
    }, singleTestTimeoutMs);
});

describe("LSP protocol, buffer sync, navigation, and text objects lane", () => {
    let fixtureRoot: string;
    let isolated: IsolatedEnv;
    let manifestPath: string;

    beforeAll(async () => {
        fixtureRoot = makeCppFixtureCopy("ling-lsp-fixture-");
        manifestPath = join(fixtureRoot, manifestFileName);
        isolated = await createIsolatedEnv("ling-lsp-test-");
        await awaitWholeIndex(manifestPath, fixtureRoot, isolated.env, cppShapeHeader, shapeWord);
    }, coldCppTimeoutMs);

    afterAll(async () => {
        await isolated.cleanup();
        rmSync(fixtureRoot, { recursive: true, force: true });
    });

    test("session lifecycle enforces initialize, shutdown, and exit contracts", async () => {
        const client = new LspClient(manifestPath, fixtureRoot, isolated.env);
        let exitCode = exitTimeoutCode;

        try {
            const beforeInit = await client.request("textDocument/documentSymbol", {
                textDocument: { uri: toFileUri(join(fixtureRoot, cppShapeHeader)) },
            });
            expect(beforeInit.error?.code).toBe(notInitializedCode);

            const initResponse = await client.initialize(toFileUri(fixtureRoot));
            expect(initResponse.error).toBeUndefined();
            const capabilities = client.getServerCapabilities() as {
                textDocumentSync?: number;
                semanticTokensProvider?: { legend?: unknown };
            } | null;
            expect(capabilities?.textDocumentSync).toBe(textDocumentSyncFull);
            expect(capabilities?.semanticTokensProvider?.legend).toBeDefined();

            await client.notify("initialized", {});

            const shutdownResponse = await client.request("shutdown", null);
            expect(shutdownResponse.error).toBeUndefined();
            expect(shutdownResponse.result).toBeNull();

            const afterShutdown = await client.request("textDocument/documentSymbol", {
                textDocument: { uri: toFileUri(join(fixtureRoot, cppShapeHeader)) },
            });
            expect(afterShutdown.error?.code).toBe(invalidAfterShutdownCode);

            exitCode = await client.exitWithoutShutdown();
        } finally {
            await client.terminate();
        }

        expect(exitCode).toBe(0);
        expect(stripDebugBanner(client.getStderr())).toBe("");

        const unshutdownClient = new LspClient(manifestPath, fixtureRoot, isolated.env);
        const unshutdownExit = await unshutdownClient.exitWithoutShutdown();
        expect(unshutdownExit).toBe(1);
    }, singleTestTimeoutMs);

    test("$/cancelRequest answers the pending request with -32800", async () => {
        const cancelEnv = await createIsolatedEnv("ling-cancel-test-");
        const client = new LspClient(manifestPath, fixtureRoot, cancelEnv.env);
        let exitCode = exitTimeoutCode;

        try {
            const initResponse = await client.initialize(toFileUri(fixtureRoot));
            expect(initResponse.error).toBeUndefined();
            await client.notify("initialized", {});

            const cancelled = await client.requestThenCancel("textDocument/references", {
                textDocument: { uri: toFileUri(join(fixtureRoot, cppShapeHeader)) },
                position: fixtureLspPosition(fixtureRoot, cppShapeHeader, shapeWord),
                context: { includeDeclaration: true },
            });
            expect(cancelled.error?.code).toBe(cancelledRequestCode);

            exitCode = await client.shutdownAndExit();
        } finally {
            await client.terminate();
            await cancelEnv.cleanup();
        }

        expect(exitCode).toBe(0);
    }, singleTestTimeoutMs);

    test("C++ buffer sync, semantic tokens, selection range, text objects, and LSP methods", async () => {
        expect(await withLspClient(fixtureRoot, isolated.env, async (client) => {
            const tokenTypes = semanticTokenTypesOf(client);

            const mainPath = join(fixtureRoot, cppAppFile);
            const fixitPath = join(fixtureRoot, cppFixitFile);
            const shapeSourcePath = join(fixtureRoot, cppShapeSource);
            const shapeHeaderPath = join(fixtureRoot, cppShapeHeader);
            const squareHeaderPath = join(fixtureRoot, cppSquareHeader);
            const shapeSourceUri = toFileUri(shapeSourcePath);
            const shapeHeaderUri = toFileUri(shapeHeaderPath);
            const squareHeaderUri = toFileUri(squareHeaderPath);
            const mainUri = toFileUri(mainPath);

            const shapeHeaderLines = readLines(shapeHeaderPath);
            const shapeSourceLines = readLines(shapeSourcePath);
            const mainLines = readLines(mainPath);

            await client.openDocument(fixitPath, "cpp");
            const diagnostics = await client.waitForDiagnostics(toFileUri(fixitPath));
            expectAnswer("lsp-publishDiagnostics", diagnostics, fixtureRoot);
            expect(diagnostics.length).toBeGreaterThan(0);

            const sourceSymbolsResponse = await client.request("textDocument/documentSymbol", { textDocument: { uri: shapeSourceUri } });
            expectAnswer("lsp-documentSymbol-source", sourceSymbolsResponse.result, fixtureRoot);
            const sourceSymbols = (sourceSymbolsResponse.result as LspDocumentSymbol[]) ?? [];
            expect(symbolKeys(sourceSymbols).size).toBeGreaterThan(0);

            const headerSymbolsResponse = await client.request("textDocument/documentSymbol", { textDocument: { uri: shapeHeaderUri } });
            expectAnswer("lsp-documentSymbol-header", headerSymbolsResponse.result, fixtureRoot);
            expect(symbolKeys((headerSymbolsResponse.result as LspDocumentSymbol[]) ?? []).size).toBeGreaterThan(0);

            const fullTokensResponse = await client.request("textDocument/semanticTokens/full", { textDocument: { uri: shapeHeaderUri } });
            expectAnswer("lsp-semanticTokens-full", fullTokensResponse.result, fixtureRoot);
            const fullTokens = decodeSemanticTokens(semanticTokenData(fullTokensResponse.result), tokenTypes);
            expect(fullTokens.length).toBeGreaterThan(0);
            for (const token of fullTokens) {
                const lineText = shapeHeaderLines[token.line];
                expect(lineText).toBeDefined();
                expect(token.length).toBeGreaterThan(0);
                expect(token.character + token.length).toBeLessThanOrEqual(lineText!.length);
            }

            const classPos = findClassOrStructNamePosition(shapeHeaderLines);
            expect(classPos).not.toBeNull();
            if (classPos !== null) {
                const classChar = byteOffsetToUtf16(shapeHeaderLines[classPos.line]!, classPos.byteColumn);
                const classToken = fullTokens.find((token) => token.line === classPos.line && token.character === classChar);
                expect(classToken).toBeDefined();
                expect(["class", "struct"]).toContain(classToken!.type);
            }

            const fullSourceTokensResponse = await client.request("textDocument/semanticTokens/full", { textDocument: { uri: shapeSourceUri } });
            const fullSourceTokens = decodeSemanticTokens(semanticTokenData(fullSourceTokensResponse.result), tokenTypes);
            const firstFunction = findFunctionDefinition(sourceSymbols);
            expect(firstFunction).not.toBeNull();
            if (firstFunction !== null && firstFunction.selectionRange !== undefined) {
                const fnStart = firstFunction.selectionRange.start;
                const fnToken = fullSourceTokens.find((token) => token.line === fnStart.line && token.character === fnStart.character);
                expect(fnToken).toBeDefined();
                expect(["function", "method"]).toContain(fnToken!.type);
            }

            const expectedRangeTokens: DecodedSemanticToken[] = fullTokens.filter(
                (token) => token.line >= semanticRangeFirstLine && token.line < semanticRangeEndLine,
            );
            const rangeTokensResponse = await client.request("textDocument/semanticTokens/range", {
                textDocument: { uri: shapeHeaderUri },
                range: {
                    start: { line: semanticRangeFirstLine, character: 0 },
                    end: { line: semanticRangeEndLine, character: 0 },
                },
            });
            expectAnswer("lsp-semanticTokens-range", rangeTokensResponse.result, fixtureRoot);
            expect(decodeSemanticTokens(semanticTokenData(rangeTokensResponse.result), tokenTypes)).toEqual(expectedRangeTokens);

            const statementPos = firstFunction === null ? null : findStatementPosition(shapeSourceLines, firstFunction.range);
            expect(statementPos).not.toBeNull();
            if (statementPos !== null) {
                const statementChar = byteOffsetToUtf16(shapeSourceLines[statementPos.line]!, statementPos.byteColumn);
                const selectionResponse = await client.request("textDocument/selectionRange", {
                    textDocument: { uri: shapeSourceUri },
                    positions: [{ line: statementPos.line, character: statementChar }],
                });
                expectAnswer("lsp-selectionRange", selectionResponse.result, fixtureRoot);
                const chain = extractSelectionChain(selectionResponse.result);
                expect(chain.length).toBeGreaterThanOrEqual(minSelectionChainLength);
                expect(isSelectionChainNested(chain)).toBe(true);
                expect(isWholeFileRange(chain[chain.length - 1]!, shapeSourceLines)).toBe(true);
            }

            for (const objectType of textObjectTypes) {
                const targetLines = objectType === "class" ? shapeHeaderLines : shapeSourceLines;
                const targetUri = objectType === "class" ? shapeHeaderUri : shapeSourceUri;
                const position = findTextObjectPosition(targetLines, objectType, objectType === "function" ? firstFunction : null);
                expect(position).not.toBeNull();
                const character = byteOffsetToUtf16(targetLines[position!.line]!, position!.byteColumn);
                const answers: Record<string, LspRange | null> = {};
                for (const scope of textObjectScopes) {
                    const response = await client.request("ling/textObject", {
                        textDocument: { uri: targetUri },
                        position: { line: position!.line, character },
                        type: objectType,
                        scope,
                    });
                    expect(response.error).toBeUndefined();
                    expectAnswer(`lsp-textObject-${objectType}-${scope}`, response.result, fixtureRoot);
                    answers[scope] = response.result as LspRange | null;
                }
                expect(answers.outer).not.toBeNull();
                expect(answers.inner).not.toBeNull();
                expect(isRangeNested(answers.outer!, answers.inner!)).toBe(true);
            }

            const scaleAreaAt = fixtureLspPosition(fixtureRoot, cppAppFile, scaleAreaWord);

            const defResponse = await client.request("textDocument/definition", { textDocument: { uri: mainUri }, position: scaleAreaAt });
            expectAnswer("lsp-definition", defResponse.result, fixtureRoot);
            expect(locationKeys(defResponse.result).size).toBeGreaterThan(0);

            const declResponse = await client.request("textDocument/declaration", { textDocument: { uri: mainUri }, position: scaleAreaAt });
            expectAnswer("lsp-declaration", declResponse.result, fixtureRoot);
            expect(declResponse.error).toBeUndefined();

            const typeDefResponse = await client.request("textDocument/typeDefinition", {
                textDocument: { uri: mainUri },
                position: fixtureLspPosition(fixtureRoot, cppAppFile, squareVariableWord),
            });
            expectAnswer("lsp-typeDefinition", typeDefResponse.result, fixtureRoot);
            expect(typeDefResponse.error).toBeUndefined();

            const refsResponse = await client.request("textDocument/references", {
                textDocument: { uri: mainUri },
                position: scaleAreaAt,
                context: { includeDeclaration: true },
            });
            expectAnswer("lsp-references", refsResponse.result, fixtureRoot);
            const refSet = referenceKeys(refsResponse.result);
            expect(locationKeys(refsResponse.result).size).toBeGreaterThan(0);

            const highlightResponse = await client.request("textDocument/documentHighlight", { textDocument: { uri: mainUri }, position: scaleAreaAt });
            expectAnswer("lsp-documentHighlight", highlightResponse.result, fixtureRoot);
            expect(highlightKeys(highlightResponse.result).size).toBeGreaterThan(0);

            const renameResponse = await client.request("textDocument/rename", {
                textDocument: { uri: mainUri },
                position: scaleAreaAt,
                newName: renameNewName,
            });
            expectAnswer("lsp-rename", renameResponse.result, fixtureRoot);
            expect(renameResponse.error).toBeUndefined();
            const expectedRenameSet = new Set([...refSet].map((key) => `${key}=${renameNewName}`));
            expect(workspaceEditKeys(renameResponse.result)).toEqual(expectedRenameSet);

            const shapeAreaAt = fixtureLspPosition(fixtureRoot, cppShapeHeader, areaWord);
            const hoverResponse = await client.request("textDocument/hover", { textDocument: { uri: shapeHeaderUri }, position: shapeAreaAt });
            expectAnswer("lsp-hover", hoverResponse.result, fixtureRoot);
            expect((hoverResponse.result as { contents: { value: string } }).contents.value).toContain(hoverDocumentText);

            const blankLine = findBlankLineIndex(shapeSourceLines);
            const blankHoverResponse = await client.request("textDocument/hover", {
                textDocument: { uri: shapeSourceUri },
                position: { line: blankLine, character: 0 },
            });
            expectAnswer("lsp-hover-blank", blankHoverResponse.result, fixtureRoot);
            expect(blankHoverResponse.result).toBeNull();

            const inlayResponse = await client.request("textDocument/inlayHint", {
                textDocument: { uri: mainUri },
                range: {
                    start: { line: 0, character: 0 },
                    end: { line: mainLines.length, character: 0 },
                },
            });
            expectAnswer("lsp-inlayHint", inlayResponse.result, fixtureRoot);
            expect(inlayResponse.error).toBeUndefined();
            expect(inlayHintTuples(inlayResponse.result, mainLines).some((hint) => hint[2].startsWith(parameterHintName))).toBe(true);

            const completionResponse = await client.request("textDocument/completion", {
                textDocument: { uri: mainUri },
                position: fixtureLspPosition(fixtureRoot, cppAppFile, areaWord),
            });
            expectAnswer("lsp-completion", completionResponse.result, fixtureRoot);
            expect(completionResponse.error).toBeUndefined();

            const implResponse = await client.request("textDocument/implementation", {
                textDocument: { uri: shapeHeaderUri },
                position: shapeAreaAt,
            });
            expectAnswer("lsp-implementation", implResponse.result, fixtureRoot);
            expect(implResponse.error).toBeUndefined();

            const mainFunctionAt = fixtureLspPosition(fixtureRoot, cppAppFile, mainFunctionWord);
            const prepareResponse = await client.request("textDocument/prepareCallHierarchy", { textDocument: { uri: mainUri }, position: mainFunctionAt });
            expectAnswer("lsp-prepareCallHierarchy", prepareResponse.result, fixtureRoot);
            expect(prepareResponse.error).toBeUndefined();
            const preparedItems = (prepareResponse.result as Array<Record<string, unknown>>) ?? [];
            expect(preparedItems.length).toBeGreaterThan(0);
            const incomingResponse = await client.request("callHierarchy/incomingCalls", { item: preparedItems[0] });
            expectAnswer("lsp-incomingCalls", incomingResponse.result, fixtureRoot);
            const outgoingResponse = await client.request("callHierarchy/outgoingCalls", { item: preparedItems[0] });
            expectAnswer("lsp-outgoingCalls", outgoingResponse.result, fixtureRoot);
            expect(incomingResponse.error).toBeUndefined();
            expect(outgoingResponse.error).toBeUndefined();

            const switchResponse = await client.request("textDocument/switchSourceHeader", { uri: squareHeaderUri });
            expectAnswer("lsp-switchSourceHeader", switchResponse.result, fixtureRoot);
            expect(switchResponse.error).toBeUndefined();
            expect(typeof switchResponse.result).toBe("string");

            const codeActionResponse = await client.request("textDocument/codeAction", {
                textDocument: { uri: toFileUri(fixitPath) },
                range: {
                    start: { line: 0, character: 0 },
                    end: { line: fixitRangeEndLine - 1, character: fixitRangeEndColumn },
                },
                context: { diagnostics: [] },
            });
            expectAnswer("lsp-codeAction", codeActionResponse.result, fixtureRoot);
            expect(codeActionResponse.error).toBeUndefined();

            const workspaceSymbolResponse = await client.request("workspace/symbol", { query: squareWorkspaceQuery });
            expectAnswer("lsp-workspaceSymbol", workspaceSymbolResponse.result, fixtureRoot);
            expect(workspaceSymbolResponse.error).toBeUndefined();
            expect((workspaceSymbolResponse.result as unknown[]).length).toBeGreaterThan(0);
        })).toBe("");
    }, coldCppTimeoutMs);

    test.skipIf(recordExpected)("C++ source and header buffer sync: open buffers show live symbols, leave the files on disk unchanged, and answer as without a buffer", async () => {
        expect(await withLspClient(fixtureRoot, isolated.env, async (client) => {
            const shapeSourcePath = join(fixtureRoot, cppShapeSource);
            const shapeSourceDisk = readFileSync(shapeSourcePath, "utf8");
            await client.openDocument(shapeSourcePath, "cpp");
            await client.changeDocument(shapeSourcePath, `${shapeSourceDisk}\n${acceptanceLine}\n`);
            expect(await waitForSymbolPresence(client, shapeSourcePath, acceptanceSymbolName, true)).toBe(true);
            await client.closeDocument(shapeSourcePath);
            expect(await waitForSymbolPresence(client, shapeSourcePath, acceptanceSymbolName, false)).toBe(true);
            expect(readFileSync(shapeSourcePath, "utf8")).toBe(shapeSourceDisk);

            const shapeHeaderPath = join(fixtureRoot, cppShapeHeader);
            const shapeHeaderUri = toFileUri(shapeHeaderPath);
            const shapeHeaderDisk = readFileSync(shapeHeaderPath, "utf8");
            const headerBufferSymbolName = "zzHeaderBufferFunction";
            const headerBufferLine = "inline int zzHeaderBufferFunction() { return 0; }";
            const shapeAreaAt = fixtureLspPosition(fixtureRoot, cppShapeHeader, areaWord);
            const headerAnswers = async () => ({
                documentSymbol: (await client.request("textDocument/documentSymbol", { textDocument: { uri: shapeHeaderUri } })).result,
                semanticTokens: (await client.request("textDocument/semanticTokens/full", { textDocument: { uri: shapeHeaderUri } })).result,
                hover: (await client.request("textDocument/hover", { textDocument: { uri: shapeHeaderUri }, position: shapeAreaAt })).result,
            });
            const withoutBuffer = await headerAnswers();

            await client.openDocument(shapeHeaderPath, "cpp");
            expect(await headerAnswers()).toEqual(withoutBuffer);

            await client.changeDocument(shapeHeaderPath, `${shapeHeaderDisk}\n${headerBufferLine}\n`);
            expect(await waitForSymbolPresence(client, shapeHeaderPath, headerBufferSymbolName, true)).toBe(true);

            await client.closeDocument(shapeHeaderPath);
            expect(await waitForSymbolPresence(client, shapeHeaderPath, headerBufferSymbolName, false)).toBe(true);
            expect(readFileSync(shapeHeaderPath, "utf8")).toBe(shapeHeaderDisk);
            await awaitWholeIndex(manifestPath, fixtureRoot, isolated.env, cppShapeHeader, shapeWord);
            expect(await headerAnswers()).toEqual(withoutBuffer);
        })).toBe("");
    }, singleTestTimeoutMs);
});

describe("Skipped platform code lane", () => {
    let fixtureRoot: string;
    let isolated: IsolatedEnv;
    let manifestPath: string;

    beforeAll(async () => {
        fixtureRoot = makeCppFixtureCopy("ling-platform-fixture-");
        manifestPath = join(fixtureRoot, manifestFileName);
        isolated = await createIsolatedEnv("ling-platform-test-");
        await awaitWholeIndex(manifestPath, fixtureRoot, isolated.env, cppShapeHeader, shapeWord);
    }, coldCppTimeoutMs);

    afterAll(async () => {
        await isolated.cleanup();
        rmSync(fixtureRoot, { recursive: true, force: true });
    });

    test("findReferences resolves a call inside a platform branch that the build platform skips", async () => {
        const platformPath = join(fixtureRoot, cppPlatformHeader);
        const platformLines = readLines(platformPath);
        const callLine = findLineIndex(platformLines, otherTagLine);
        const callCharacter = platformLines[callLine]!.indexOf(otherTagWord);
        await withLspClient(fixtureRoot, isolated.env, async (client) => {
            const response = await client.request("textDocument/references", {
                textDocument: { uri: toFileUri(platformPath) },
                position: { line: callLine, character: callCharacter },
                context: { includeDeclaration: true },
            });
            expect(response.error).toBeUndefined();
            expect(locationKeys(response.result).has(JSON.stringify([platformPath, callLine + 1]))).toBe(true);
        });
    }, singleTestTimeoutMs);
});

describe("Manifest root lane", () => {
    let isolated: IsolatedEnv;
    let workspaceDir: string;
    let appDir: string;
    let zeroRootDir: string;
    let twoRootManifestPath: string;
    let zeroRootManifestPath: string;
    let frameworkHeaderPath: string;

    beforeAll(async () => {
        isolated = await createIsolatedEnv("ling-root-test-");
        workspaceDir = makeTempDirectory("ling-manifest-roots-");

        appDir = join(workspaceDir, "app");
        const frameworkDir = join(workspaceDir, "framework");
        zeroRootDir = join(workspaceDir, "zero-root");
        mkdirSync(appDir, { recursive: true });
        mkdirSync(frameworkDir, { recursive: true });
        mkdirSync(zeroRootDir, { recursive: true });

        frameworkHeaderPath = join(frameworkDir, frameworkHeaderName);
        writeFileSync(frameworkHeaderPath, "#pragma once\n\ninline int frameworkHelper()\n{\n    return 1;\n}\n", "utf8");

        const mainSource = '#include "../framework/helper.h"\n\nint main()\n{\n    return frameworkHelper();\n}\n';
        const appMainPath = join(appDir, "main.cpp");
        const zeroRootMainPath = join(zeroRootDir, "main.cpp");
        writeFileSync(appMainPath, mainSource, "utf8");
        writeFileSync(zeroRootMainPath, mainSource, "utf8");
        writeCompileDatabase(appDir, ["main.cpp"]);
        writeCompileDatabase(zeroRootDir, ["main.cpp"]);

        twoRootManifestPath = join(appDir, manifestFileName);
        writeFileSync(twoRootManifestPath, buildRootManifest("two-root", true), "utf8");
        zeroRootManifestPath = join(zeroRootDir, manifestFileName);
        writeFileSync(zeroRootManifestPath, buildRootManifest("zero-root", false), "utf8");
        await awaitWholeIndex(twoRootManifestPath, appDir, isolated.env, "main.cpp", frameworkFunctionWord);
        await awaitWholeIndex(zeroRootManifestPath, zeroRootDir, isolated.env, "main.cpp", frameworkFunctionWord);
    }, coldCppTimeoutMs);

    afterAll(async () => {
        await isolated.cleanup();
        rmSync(workspaceDir, { recursive: true, force: true });
    });

    test.skipIf(recordExpected)("two-root manifest indexes the framework header through the root row", async () => {
        const result = toCommandAnswer(await runCli(["documentSymbol", twoRootManifestPath, frameworkHeaderPath], appDir, isolated.env));
        expect(result.code).toBe(0);
        expect(result.stderr).toBe("");
        const answer = parseJsonRpcCli(result.stdout);
        expect(JSON.stringify(answer.result)).toContain(frameworkFunctionWord);
    }, singleTestTimeoutMs);

    test("manifest without ## root does not index the framework header", async () => {
        const result = toCommandAnswer(await runCli(["documentSymbol", zeroRootManifestPath, frameworkHeaderPath], zeroRootDir, isolated.env));
        expect(result.code).toBe(1);
        expect(result.stderr).toContain("file outside the project");
        const answer = JSON.parse(result.stdout.trim()) as { jsonrpc: string; id: null; error: { code: number; message: string } };
        expect(answer.error.code).toBe(-32803);
        expect(answer.error.message).toBe(`${frameworkHeaderPath}: file outside the project`);
        expectAnswer("roots-zero-root-documentSymbol", answer, workspaceDir);
    }, singleTestTimeoutMs);
});

const emptyProjectReplyLimitMs = 10000;
const emptyProjectNoDaemonText = "no daemon for manifest";
const emptyProjectNoBuildText = "no build found";
const emptyProjectManifestText = manifestText([
    rootIndexTable,
    projectInfoTable("empty"),
    sourceGlobTable("@root", "css", "Style sheet files"),
]);

describe("Empty project lane", () => {
    let isolated: IsolatedEnv;
    let noFilesRoot: string;
    let emptyDatabaseRoot: string;

    beforeAll(async () => {
        noFilesRoot = makeTempDirectory("ling-empty-project-");
        writeFileSync(join(noFilesRoot, manifestFileName), emptyProjectManifestText, "utf8");
        emptyDatabaseRoot = makeTempDirectory("ling-empty-database-");
        writeFileSync(join(emptyDatabaseRoot, manifestFileName), readFileSync(join(cppFixtureDir, manifestFileName), "utf8"), "utf8");
        writeCompileDatabase(emptyDatabaseRoot, []);
        isolated = await createIsolatedEnv("ling-empty-test-");
    }, coldCppTimeoutMs);

    afterAll(async () => {
        await isolated.cleanup();
        rmSync(noFilesRoot, { recursive: true, force: true });
        rmSync(emptyDatabaseRoot, { recursive: true, force: true });
    });

    test.skipIf(recordExpected)("MCP documentSymbol on a project with no source files answers no daemon within the reply limit", async () => {
        await withMcpSession(noFilesRoot, isolated.env, async (session) => {
            const started = Date.now();
            const reply = await session.callTool("documentSymbol", { file: "main.css" });
            expect(Date.now() - started).toBeLessThan(emptyProjectReplyLimitMs);
            const result = reply.result as { isError?: boolean; content?: Array<{ text: string }> };
            expect(result.isError).toBe(true);
            expect(result.content?.map((item) => item.text).join("")).toContain(emptyProjectNoDaemonText);
        });
    }, singleTestTimeoutMs);

    test.skipIf(recordExpected)("CLI documentSymbol on a project with no source files prints one JSON-RPC line with a null id", async () => {
        const result = await runCli(["documentSymbol", join(noFilesRoot, manifestFileName), "main.css"], noFilesRoot, isolated.env);
        const text = toCommandAnswer(result).stdout.trim();
        const lines = text.split("\n");
        expect(lines.length).toBe(1);
        expect(JSON.parse(lines[0]!).id).toBeNull();
        expect(JSON.parse(lines[0]!).result).toBeNull();
    }, singleTestTimeoutMs);

    test("MCP documentSymbol on an empty compile database answers an error with no build found within the reply limit", async () => {
        await withMcpSession(emptyDatabaseRoot, isolated.env, async (session) => {
            const started = Date.now();
            const reply = await session.callTool("documentSymbol", { file: "main.cpp" });
            expect(Date.now() - started).toBeLessThan(emptyProjectReplyLimitMs);
            const result = reply.result as { isError?: boolean; content?: Array<{ text: string }> };
            expect(result.isError).toBe(true);
            expect(result.content?.map((item) => item.text).join("")).toContain(emptyProjectNoBuildText);
            expectAnswer("empty-database-mcp-documentSymbol", { error: reply.error, result: reply.result }, emptyDatabaseRoot);
        });
    }, singleTestTimeoutMs);
});
