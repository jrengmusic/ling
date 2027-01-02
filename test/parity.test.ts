import { describe, expect, test } from "bun:test";
import { existsSync, mkdirSync, readdirSync, readFileSync, writeFileSync } from "node:fs";
import { join, resolve } from "node:path";
import { findSymbolLineColumn1Based, locationKeys, readLines, symbolKeys } from "./cases";
import {
    candidateBinary,
    cliBackupBinary,
    coldCppTimeoutMs,
    copyBuiltProject,
    createIsolatedEnv,
    createTempDirectory,
    projectDir,
    referenceBinary,
    runCli,
    stopDaemonsOf,
    stopWorkersOf,
    type IsolatedEnv,
    type TempDirectory,
} from "./lanes";
import { manifestFileName } from "./fixtures";
import { fromFileUri, type LspDocumentSymbol } from "./lsp-client";

const utf8Decoder = new TextDecoder("utf-8");
const rootPlaceholder = "<root>";
const typeNamePattern = /^(?:class|struct)\s+([A-Za-z0-9_]+)/m;
const workspaceSymbolOperation = "workspaceSymbol";
const documentSymbolOperation = "documentSymbol";
const goToDefinitionOperation = "goToDefinition";
const findReferencesOperation = "findReferences";
const hoverOperation = "hover";
const renameOperation = "rename";
const referenceAttempts = 5;
const referenceAttemptTimeoutMs = 120000;
const parityTimeoutMs = coldCppTimeoutMs * 3;

async function warmReferenceBinary(args: string[], cwd: string, env: Record<string, string>): Promise<void> {
    for (let attempt = 0; attempt < referenceAttempts; attempt += 1) {
        try {
            const result = await runCli(args, cwd, env, referenceBinary, referenceAttemptTimeoutMs);
            if (result.code === 0) return;
        } catch {
        }

        await stopDaemonsOf(env.HOME!, referenceBinary);
        if (referenceBinary !== candidateBinary)
            await stopWorkersOf(referenceBinary);
    }
}
const moduleDeclarationPattern = /\b(BEGIN|END)_JAM_MODULE_DECLARATION\b/g;
const referenceModuleDeclaration = "$1_JUCE_MODULE_DECLARATION";
const directivePrefix = "#";
const useSuffixPattern = /^\s*(?:(?!final\b)[A-Za-z_]|\]\s*[\])};])/;

interface ParityProject {
    name: string;
    folder: string;
    headerFile: string;
    workspaceQuery: string;
}

interface QueryPlan {
    workspaceQuery: string;
    headerFile: string;
    line: number;
    column: number;
}

interface ParityAnswers {
    workspace: Set<string>;
    workspaceResult: unknown;
    document: Set<string>;
    definition: Set<string>;
    references: Set<string>;
    hover: unknown;
}

interface WorkspaceSymbolLike {
    name: string;
    location: { uri: string; range: { start: { line: number; character: number } } };
}

const devDir = resolve(projectDir, "..");
const poemsDir = resolve(devDir, "..");
const juceModulesPath = join(poemsDir, "JUCE", "modules").replaceAll("\\", "/");
const kanjutFolder = existsSync(join(poemsDir, "kuassa", "kanjut"))
    ? join(poemsDir, "kuassa", "kanjut")
    : join(poemsDir, "kuassa", "user_modules");
const kanjutHeaderFile = existsSync(join(kanjutFolder, "kuassa_core", "text", "kuassa_Strings.h"))
    ? join("kuassa_core", "text", "kuassa_Strings.h")
    : join("kuassa_core", "text", "kuassa_String.h");
const kanjutWorkspaceQuery = existsSync(join(kanjutFolder, "kuassa_core", "text", "kuassa_Strings.h")) ? "Strings" : "String";

const parityProjects: ParityProject[] = [
    {
        name: "jam",
        folder: join(devDir, "jam"),
        headerFile: join("jam_core", "zip", "jam_CodecDeflate.h"),
        workspaceQuery: "String",
    },
    {
        name: "cast",
        folder: join(devDir, "cast"),
        headerFile: join("Source", "Writer.h"),
        workspaceQuery: "Writer",
    },
    {
        name: "kanjut",
        folder: kanjutFolder,
        headerFile: kanjutHeaderFile,
        workspaceQuery: kanjutWorkspaceQuery,
    },
];

function buildPlan(project: ParityProject, root: string): QueryPlan {
    const headerPath = join(root, project.headerFile);
    const typeName = readFileSync(headerPath, "utf8").match(typeNamePattern)?.[1];
    if (typeName === undefined) throw new Error(`no class or struct at line start in ${project.headerFile}`);
    const found = findSymbolLineColumn1Based(readLines(headerPath), typeName);
    return {
        workspaceQuery: project.workspaceQuery,
        headerFile: project.headerFile,
        line: found.line,
        column: found.column,
    };
}

function manifestPathOf(root: string): string {
    const manifestPath = join(root, manifestFileName);
    return existsSync(manifestPath) ? manifestPath : root;
}

async function runOperation(
    binary: string,
    root: string,
    env: Record<string, string>,
    operation: string,
    args: string[],
): Promise<unknown> {
    const result = await runCli([operation, manifestPathOf(root), ...args], root, env, binary);
    expect(result.code).toBe(0);
    const response = JSON.parse(utf8Decoder.decode(result.stdout).trim()) as { result: unknown };
    return response.result;
}

function workspaceKeys(result: unknown): Set<string> {
    const items = Array.isArray(result) ? (result as WorkspaceSymbolLike[]) : [];
    return new Set(items.map((item) => `${item.name}|${fromFileUri(item.location.uri)}|${item.location.range.start.line}`));
}

function documentKeys(result: unknown): Set<string> {
    return symbolKeys(Array.isArray(result) ? (result as LspDocumentSymbol[]) : []);
}

function replaceRoot(text: string, root: string): string {
    let normalized = text;
    if (process.platform === "win32") {
        const slashRoot = root.replaceAll("\\", "/");
        const driveLetter = /^[A-Za-z]:/.test(slashRoot) ? slashRoot[0]! : "";
        const escapedBackslash = JSON.stringify(root).slice(1, -1);
        const doubleEscapedBackslash = JSON.stringify(escapedBackslash).slice(1, -1);

        if (driveLetter.length > 0) {
            const drivePattern = `[${driveLetter.toUpperCase()}${driveLetter.toLowerCase()}]`;
            const escapePart = (value: string): string => value.slice(2).replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
            const encodedUriPattern = new RegExp(`/${drivePattern}(?:%3[Aa]|:)${escapePart(slashRoot)}`, "g");
            const slashPattern = new RegExp(`${drivePattern}:${escapePart(slashRoot)}`, "g");
            const doubleBackslashPattern = new RegExp(`${drivePattern}:${escapePart(doubleEscapedBackslash)}`, "g");
            const backslashPattern = new RegExp(`${drivePattern}:${escapePart(escapedBackslash)}`, "g");
            normalized = normalized
                .replace(encodedUriPattern, rootPlaceholder)
                .replace(slashPattern, rootPlaceholder)
                .replace(doubleBackslashPattern, rootPlaceholder)
                .replace(backslashPattern, rootPlaceholder);
        } else {
            normalized = normalized
                .split(slashRoot).join(rootPlaceholder)
                .split(doubleEscapedBackslash).join(rootPlaceholder)
                .split(escapedBackslash).join(rootPlaceholder);
        }

        normalized = normalized.replace(/<root>(?:(?:\\\\\\\\|\\\\|\/)[^"\\\s|:]+)+/g, (segment) => segment.replace(/\\\\\\\\|\\\\/g, "/"));
    }
    return normalized.split(root).join(rootPlaceholder);
}

function withPlaceholder(keys: Set<string>, root: string): Set<string> {
    return new Set([...keys].map((key) => replaceRoot(key, root)));
}

async function queryBinary(
    binary: string,
    root: string,
    env: Record<string, string>,
    plan: QueryPlan,
): Promise<ParityAnswers> {
    const position = [plan.headerFile, String(plan.line), String(plan.column)];
    await runOperation(binary, root, env, renameOperation, position);
    const workspace = await runOperation(binary, root, env, workspaceSymbolOperation, [plan.workspaceQuery]);
    const document = await runOperation(binary, root, env, documentSymbolOperation, [plan.headerFile]);
    const definition = await runOperation(binary, root, env, goToDefinitionOperation, position);
    const references = await runOperation(binary, root, env, findReferencesOperation, position);
    const hover = await runOperation(binary, root, env, hoverOperation, position);

    return {
        workspace: withPlaceholder(workspaceKeys(workspace), root),
        workspaceResult: workspace,
        document: withPlaceholder(documentKeys(document), root),
        definition: withPlaceholder(locationKeys(definition), root),
        references: withPlaceholder(locationKeys(references), root),
        hover: JSON.parse(replaceRoot(JSON.stringify(hover), root)),
    };
}

function missingEntries(reference: Set<string>, candidate: Set<string>): string[] {
    return [...reference].filter((key) => !candidate.has(key));
}

function isUseInText(lines: string[], item: WorkspaceSymbolLike): boolean {
    const { line, character } = item.location.range.start;
    const text = lines[line]!;
    return !text.trimStart().startsWith(directivePrefix) && useSuffixPattern.test(text.slice(character + item.name.length));
}

async function unprovenEntries(missing: string[], reference: unknown, root: string, env: Record<string, string>): Promise<string[]> {
    const items = Array.isArray(reference) ? (reference as WorkspaceSymbolLike[]) : [];
    const unproven: string[] = [];

    for (const key of missing) {
        const [name, placeholderFile, line] = key.split("|");
        const relativePath = placeholderFile.slice(rootPlaceholder.length);
        const item = items.find(
            (candidate) =>
                candidate.name === name &&
                String(candidate.location.range.start.line) === line &&
                fromFileUri(candidate.location.uri).endsWith(relativePath),
        );

        if (item === undefined) {
            unproven.push(key);
            continue;
        }

        if (isUseInText(readLines(join(root, relativePath)), item)) continue;

        const definition = await runOperation(candidateBinary, root, env, goToDefinitionOperation, [
            relativePath.slice(1),
            String(item.location.range.start.line + 1),
            String(item.location.range.start.character + 1),
        ]);
        const definitionKeys = withPlaceholder(locationKeys(definition), root);
        const declarationKey = JSON.stringify([`${rootPlaceholder}${relativePath}`, item.location.range.start.line + 1]);
        const isProvenUse = definitionKeys.size > 0 && !definitionKeys.has(declarationKey);

        if (!isProvenUse) unproven.push(key);
    }

    return unproven;
}

function copyProjectTo(project: ParityProject, prefix: string, owner?: IsolatedEnv): TempDirectory {
    const root = createTempDirectory(prefix, owner);
    copyBuiltProject(project.folder, root.path);
    return root;
}

function setReferenceModuleDeclarations(root: string): void {
    for (const entry of readdirSync(root, { withFileTypes: true })) {
        const headerPath = join(root, entry.name, `${entry.name}.h`);
        if (entry.isDirectory() && existsSync(headerPath))
            writeFileSync(headerPath, readFileSync(headerPath, "utf8").replace(moduleDeclarationPattern, referenceModuleDeclaration));
    }
}

function writeClangConfig(homeDir: string): void {
    mkdirSync(join(homeDir, ".config", "ling"), { recursive: true });
    writeFileSync(join(homeDir, ".config", "ling", "cLang.md"), [
        "## module declarations", "", "| begin | end | available | define |", "| --- | --- | --- | --- |",
        "| BEGIN_JUCE_MODULE_DECLARATION | END_JUCE_MODULE_DECLARATION | JUCE_MODULE_AVAILABLE_ | JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 |", "",
        "## module paths", "", "| prefix | path |", "| --- | --- |", `| juce_ | ${juceModulesPath} |`, "",
        "## platform macros", "", "| name | platform |", "| --- | --- |", "| JUCE_MAC | mac |", "| JUCE_WINDOWS | windows |", "| JUCE_LINUX | linux |", "",
        "## ignored macros", "", "| value |", "| --- |", "| JUCE_IOS |", "| JUCE_ANDROID |", "| JUCE_BSD |", "| JUCE_MSVC |", "| JUCE_GCC |", "| JUCE_INTEL |", "| JUCE_BIG_ENDIAN |", "| JUCE_GUI_BASICS_H_INCLUDED |", "| JUCE_APP_CONFIG_HEADER |", "",
        "## ignored units", "", "| value |", "| --- |", "| juce_binarydata_ |", "| juce_graphics_Harfbuzz.cpp |", "| juce_graphics_Sheenbidi.c |", "| juce_audio_processors_headless_ara.cpp |", "| juce_audio_processors_headless_lv2_libs.cpp |", "| juce_core_CompilationTime.cpp |", "",
    ].join("\n"), "utf8");
}

for (const project of parityProjects) {
    describe(`parity on ${project.name}`, () => {
        test("candidate holds every reference answer for the fixed queries", async () => {
            await using candidateEnv = await createIsolatedEnv(`ling-parity-candidate-home-${project.name}-`, false, candidateBinary);
            await using referenceEnv = await createIsolatedEnv(`ling-parity-reference-home-${project.name}-`, false, referenceBinary);
            await using candidateRoot = copyProjectTo(project, `ling-parity-candidate-${project.name}-`, candidateEnv);
            await using referenceRoot = copyProjectTo(project, `ling-parity-reference-${project.name}-`, referenceEnv);
            if (referenceBinary === resolve(cliBackupBinary))
                setReferenceModuleDeclarations(referenceRoot.path);

            const plan = buildPlan(project, candidateRoot.path);
            writeClangConfig(candidateEnv.env.HOME!);
            writeClangConfig(referenceEnv.env.HOME!);
            const candidate = await queryBinary(candidateBinary, candidateRoot.path, candidateEnv.env, plan);
            const referenceWarmup = [renameOperation, manifestPathOf(referenceRoot.path), plan.headerFile, String(plan.line), String(plan.column)];
            await warmReferenceBinary(referenceWarmup, referenceRoot.path, referenceEnv.env);
            const reference = await queryBinary(referenceBinary, referenceRoot.path, referenceEnv.env, plan);
            expect(reference.workspace.size).toBeGreaterThan(0);
            expect(reference.document.size).toBeGreaterThan(0);
            expect(reference.definition.size).toBeGreaterThan(0);
            expect(reference.references.size).toBeGreaterThan(0);
            expect(reference.hover).not.toBeNull();

            expect(await unprovenEntries(missingEntries(reference.workspace, candidate.workspace), reference.workspaceResult, candidateRoot.path, candidateEnv.env)).toEqual([]);
            expect(missingEntries(reference.document, candidate.document)).toEqual([]);
            expect(missingEntries(reference.definition, candidate.definition)).toEqual([]);
            expect(missingEntries(reference.references, candidate.references)).toEqual([]);
            expect(candidate.hover).toEqual(reference.hover);
        }, parityTimeoutMs);
    });
}
