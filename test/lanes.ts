import { cpSync, existsSync, mkdirSync, mkdtempSync, readdirSync, readFileSync, realpathSync, rmSync, utimesSync, writeFileSync } from "node:fs";
import { homedir, tmpdir } from "node:os";
import { basename, dirname, isAbsolute, join, resolve } from "node:path";

export const projectDir = join(import.meta.dir, "..");
export const testDir = import.meta.dir;
export const builtinFixtureDir = join(testDir, "builtin");
export const cppFixtureDir = join(testDir, "cpp");
export const expectedDir = join(testDir, "expected");
const binaryExtension = process.platform === "win32" ? ".exe" : "";
export const defaultLingBinary = join(projectDir, "Builds", "Release", `ling${binaryExtension}`);
export const cliBackupBinary = join(projectDir, "..", "jam", "cli-backup", `ling${binaryExtension}`);
const installedReferenceBinary = join(homedir(), ".local", "bin", `ling${binaryExtension}`);
export const defaultReferenceBinary = existsSync(cliBackupBinary) ? cliBackupBinary : installedReferenceBinary;

export const candidateBinary = process.env.LING_BINARY ? resolve(process.env.LING_BINARY) : defaultLingBinary;
export const referenceBinary = process.env.LING_REFERENCE_BINARY ? resolve(process.env.LING_REFERENCE_BINARY) : defaultReferenceBinary;
export const recordExpected = process.env.LING_RECORD_EXPECTED === "1";
export const lingBinary = recordExpected ? referenceBinary : candidateBinary;
export const stripDebugBannerEnabled = process.env.LING_STRIP_DEBUG_BANNER === "1";

export const mcpProtocolVersion = "2026-07-28";
const mcpProtocolVersionMember = "io.modelcontextprotocol/protocolVersion";
const mcpClientCapabilitiesMember = "io.modelcontextprotocol/clientCapabilities";
export const coldCppTimeoutMs = 360000;
export const singleTestTimeoutMs = 60000;
export const defaultCloseTimeoutMs = 10000;
const removeDirectoryMaxAttempts = 20;
const removeDirectoryRetryDelayMs = 150;
const retryableRemoveErrorCodes = new Set(["EACCES", "EBUSY", "EPERM"]);
export const exitTimeoutCode = -1;
const daemonReadyTimeoutMs = 15000;
const daemonPollIntervalMs = 10;
const processProbeSignal = 0;
const daemonOperation = "daemon";
const daemonStopSignal = "SIGTERM";
const noSuchProcessErrorCode = "ESRCH";
export const cacheSubdirectory = join(".cache", "ling");
const configSubdirectory = join(".config", "ling");
export const portFileExtension = ".port";
export const manifestOwnerFileName = ".manifest";
export const projectHashPattern = /^[0-9a-f]{8,16}$/;
const homeEnvName = "HOME";
const localAppDataEnvName = "LOCALAPPDATA";
const cfFixedUserHomeEnvName = "CFFIXED_USER_HOME";
const psArguments = ["ps", "-axwwE", "-o", "pid=,command="];
const netstatArguments = ["netstat", "-ano", "-p", "tcp"];
const netstatMinColumns = 5;
const netstatLocalAddressColumn = 1;
const netstatForeignAddressColumn = 2;
const netstatPidColumn = 4;
const netstatAnyIpv4Address = "0.0.0.0:0";
const netstatAnyIpv6Address = "[::]:0";
const processLinePattern = /^\s*(\d+)\s+(.*)$/;
const compileDatabaseFolder = join("Builds", "Release");
const compileDatabaseName = "compile_commands.json";
export const compileDatabasePath = join(compileDatabaseFolder, compileDatabaseName);
const compilerCommand = "clang++";
const compilerStandardFlag = "-std=c++17";
const plainBannerPattern = /^JAM v0\.0\.1\r?\n/gm;
const ansiBannerPattern = /(?:^\x1b\[[0-9;]*m|^[ \u2591\u2588]*\u2591\u2588)[\s\S]*? v0\.0\.1\r?\n/gm;
const objectExtension = ".o";
const ninjaFileName = "build.ninja";
const ninjaCommand = "ninja";
const ninjaTargetDirectoryFlag = "-C";
const ninjaRuleName = "cxx";
const ninjaDepsMode = "gcc";
const ninjaSuccessExitCode = 0;
const touchRuleName = "touch";
const touchCommand = process.platform === "win32" ? "cmd /c type nul > $out" : "touch $out";
const ninjaToolFlag = "-t";
const ninjaDepsTool = "deps";
const dependencyHeadPattern = /^(.+): #deps \d+/;
const dependencyLinePrefix = "    ";
const depfileExtension = ".d";
const sourceFolderName = "Source";
const builtProjectExcludedNames: readonly string[] = [".git", ".cache", "Builds", "docs"];
const projectManifestName = "project-info.md";
const manifestParentToken = "${CMAKE_CURRENT_SOURCE_DIR}/..";

export const cppFixtureSources: readonly string[] = [
    join("app", "main.cpp"),
    join("app", "fixit.cpp"),
    join("base", "Shape.cpp"),
    join("derived", "Square.cpp"),
    join("platform", "Platform.cpp"),
];

export type PipedProcess = ReturnType<typeof Bun.spawn<"pipe", "pipe", "pipe">>;

interface DaemonHandle {
    readonly exitCode: number | null;
    readonly exited: Promise<number>;
    kill(signal: string): void;
    resourceUsage(): { readonly maxRSS: number } | undefined;
}

export interface ProcessResult {
    code: number;
    stdout: Uint8Array;
    stderr: Uint8Array;
}

const liveTempDirectories = new Set<string>();
let isExitSweepRegistered = false;

function registerExitSweep(): void {
    if (isExitSweepRegistered) return;
    isExitSweepRegistered = true;
    process.once("exit", () => {
        for (const directory of liveTempDirectories) {
            try {
                rmSync(directory, { recursive: true, force: true });
            } catch (error) {
                if ((error as NodeJS.ErrnoException).code !== "ENOENT")
                    console.error(`failed to remove temp directory ${directory}:`, error);
            }
        }
        liveTempDirectories.clear();
    });
}

export interface IsolatedEnv extends AsyncDisposable {
    env: Record<string, string>;
    adoptDeferredDirectory: (directory: string) => boolean;
    cleanup: () => Promise<void>;
    getPeakMemoryBytes: () => number;
}

export class TempDirectory implements AsyncDisposable {
    readonly path: string;
    private readonly owner?: IsolatedEnv;
    private disposed = false;

    constructor(prefix: string, owner?: IsolatedEnv) {
        registerExitSweep();
        this.path = realpathSync(mkdtempSync(join(tmpdir(), prefix)));
        this.owner = owner;
        liveTempDirectories.add(this.path);
    }

    toString(): string {
        return this.path;
    }

    async [Symbol.asyncDispose](): Promise<void> {
        if (this.disposed) return;
        this.disposed = true;

        const cachePath = join(this.path, cacheSubdirectory);
        if (this.owner !== undefined) {
            if (existsSync(cachePath)) {
                try {
                    await removeDirectory(cachePath);
                } catch (error) {
                    const code = (error as NodeJS.ErrnoException).code;
                    if (code === undefined || !retryableRemoveErrorCodes.has(code)) {
                        throw error;
                    }
                }
            }
            if (this.owner.adoptDeferredDirectory(this.path)) {
                return;
            }
        }

        if (existsSync(cachePath)) {
            await removeDirectory(cachePath);
        }
        await removeDirectory(this.path);
        liveTempDirectories.delete(this.path);
    }
}

export function createTempDirectory(prefix: string, owner?: IsolatedEnv): TempDirectory {
    return new TempDirectory(prefix, owner);
}

export function copyFixture(sourceDir: string, targetDir: string, excludedNames: readonly string[] = []): void {
    cpSync(sourceDir, targetDir, {
        recursive: true,
        filter: (source) => !excludedNames.includes(basename(source)),
    });
}

interface NinjaRule
{
    name: string;
    command: string;
}

interface NinjaEdge
{
    rule: string;
    output: string;
    inputs: readonly string[];
}

interface DependencyRecord
{
    output: string;
    deps: string[];
}

function escapeNinjaPath (path: string): string
{
    return path.replaceAll("$", "$$").replaceAll(":", "$:").replaceAll(" ", "$ ");
}

function ninjaFileText (rules: readonly NinjaRule[], edges: readonly NinjaEdge[]): string
{
    const lines: string[] = [];
    for (const rule of rules)
        lines.push(`rule ${rule.name}`, `  command = ${rule.command}`, `  deps = ${ninjaDepsMode}`, `  depfile = $out${depfileExtension}`, "");
    for (const edge of edges)
        lines.push(`build ${escapeNinjaPath(edge.output)}: ${edge.rule} ${edge.inputs.map(escapeNinjaPath).join(" ")}`);
    return `${lines.join("\n")}\n`;
}

function replacePathForms (text: string, fromPath: string, toPath: string): string
{
    const fromSlash = fromPath.replaceAll("\\", "/");
    const toSlash = toPath.replaceAll("\\", "/");
    const fromNative = fromPath.replaceAll("/", "\\");
    const toNative = toPath.replaceAll("/", "\\");
    return text.split(fromSlash).join(toSlash).split(fromNative).join(toNative);
}

function rebaseSourcePath (path: string, sourceDir: string, targetRoot: string): string
{
    return replacePathForms(path, join(sourceDir, sourceFolderName), join(targetRoot, sourceFolderName));
}

function escapeMakePath (path: string): string
{
    return path.split(" ").join("\\ ");
}

function dependencyFileText (record: DependencyRecord, sourceDir: string, sourceBuildFolder: string, targetRoot: string): string
{
    const deps = record.deps.map((dependency) => {
        const resolvedDependency = isAbsolute(dependency) ? dependency : resolve(sourceBuildFolder, dependency);
        return escapeMakePath(rebaseSourcePath(resolvedDependency, sourceDir, targetRoot).replaceAll("\\", "/"));
    });
    return `${escapeMakePath(record.output)}: ${deps.join(" \\\n  ")}\n`;
}

function parseDependencyRecords (listing: string): DependencyRecord[]
{
    const records: DependencyRecord[] = [];
    for (const line of listing.split(/\r?\n/))
    {
        const head = dependencyHeadPattern.exec(line);
        if (head) records.push({ output: head[1]!.replaceAll("\\", "/"), deps: [] });
        if (line.startsWith(dependencyLinePrefix)) records[records.length - 1]!.deps.push(line.trim());
    }
    return records;
}

function runNinja (outputDir: string): void
{
    const result = Bun.spawnSync ([ninjaCommand, ninjaTargetDirectoryFlag, outputDir], { stdout: "pipe", stderr: "pipe" });
    if (result.exitCode !== ninjaSuccessExitCode) throw new Error (`ninja failed in ${outputDir}:\n${result.stdout.toString()}${result.stderr.toString()}`);
}

export function writeCompileDatabase(
    projectRoot: string,
    sources: readonly string[],
    buildFolder: string = compileDatabaseFolder,
    extraFlags: readonly string[] = [],
): void {
    const flags = extraFlags.map((flag) => ` ${flag}`).join("");
    const outputDir = join(projectRoot, buildFolder);
    const compiles = sources.map((source) => {
        const object = join(outputDir, `${source}${objectExtension}`);
        mkdirSync(dirname(object), { recursive: true });
        return { file: join(projectRoot, source), object };
    });
    const entries = compiles.map((compile) => ({
        directory: projectRoot,
        command: `${compilerCommand} ${compilerStandardFlag}${flags} -c "${compile.file}" -o "${compile.object}"`,
        file: compile.file,
        output: compile.object,
    }));
    const rules: NinjaRule[] = [{ name: ninjaRuleName, command: `${compilerCommand} ${compilerStandardFlag}${flags} -MD -MF $out${depfileExtension} -c $in -o $out` }];
    const edges: NinjaEdge[] = compiles.map((compile) => ({ rule: ninjaRuleName, output: compile.object, inputs: [compile.file] }));
    mkdirSync(outputDir, { recursive: true });
    writeFileSync(join(outputDir, compileDatabaseName), JSON.stringify(entries, null, 4), "utf8");
    writeFileSync(join(outputDir, ninjaFileName), ninjaFileText(rules, edges), "utf8");
    runNinja(outputDir);
}

interface CompileEntry
{
    directory: string;
    command: string;
    file: string;
    output?: string;
}

export function copyBuiltProject (sourceDir: string, targetDir: string): void
{
    copyFixture(sourceDir, targetDir, builtProjectExcludedNames);
    const copiedManifest = join(targetDir, projectManifestName);
    if (existsSync(copiedManifest))
        writeFileSync(copiedManifest, readFileSync(copiedManifest, "utf8").replaceAll(manifestParentToken, dirname(sourceDir).replaceAll("\\", "/")), "utf8");
    const sourceBuildFolder = join(sourceDir, compileDatabaseFolder);
    if (existsSync(join(sourceBuildFolder, compileDatabaseName)))
    {
        const targetRoot = realpathSync(targetDir);
        const targetBuildFolder = join(targetRoot, compileDatabaseFolder);
        mkdirSync(targetBuildFolder, { recursive: true });
        const builtOutputs = writeDependencyRecord(sourceDir, sourceBuildFolder, targetRoot, targetBuildFolder);
        writeRebasedCompileDatabase(sourceDir, sourceBuildFolder, targetRoot, targetBuildFolder, builtOutputs);
    }
}

function rebaseOutputPath (path: string, sourceBuildFolder: string, targetBuildFolder: string): string
{
    return replacePathForms(path, sourceBuildFolder, targetBuildFolder).replaceAll("\\", "/");
}

function writeRebasedCompileDatabase (sourceDir: string, sourceBuildFolder: string, targetRoot: string, targetBuildFolder: string, builtOutputs: Set<string>): void
{
    const entries = (JSON.parse(readFileSync(join(sourceBuildFolder, compileDatabaseName), "utf8")) as CompileEntry[])
        .filter((entry) => entry.output === undefined || builtOutputs.has(replacePathForms(entry.output, sourceBuildFolder, "").replace(/^[/\\]+/, "").replaceAll("\\", "/")));
    const outputs = entries.flatMap((entry) => (entry.output === undefined ? [] : [entry.output]));
    const slashSourceBuild = sourceBuildFolder.replaceAll("\\", "/");
    const slashTargetBuild = targetBuildFolder.replaceAll("\\", "/");
    const rebased = entries.map((entry) => ({
        ...entry,
        directory: entry.directory.replaceAll("\\", "/") === slashSourceBuild ? slashTargetBuild : entry.directory,
        command: outputs.reduce((command, output) => replacePathForms(command, output, rebaseOutputPath(output, sourceBuildFolder, targetBuildFolder)), rebaseSourcePath(entry.command, sourceDir, targetRoot)),
        file: rebaseSourcePath(entry.file, sourceDir, targetRoot),
        output: entry.output === undefined ? undefined : rebaseOutputPath(entry.output, sourceBuildFolder, targetBuildFolder),
    }));
    writeFileSync(join(targetBuildFolder, compileDatabaseName), JSON.stringify(rebased, null, 4), "utf8");
}

function writeDependencyRecord (sourceDir: string, sourceBuildFolder: string, targetRoot: string, targetBuildFolder: string): Set<string>
{
    const listing = Bun.spawnSync([ninjaCommand, ninjaTargetDirectoryFlag, sourceBuildFolder, ninjaToolFlag, ninjaDepsTool], { stdout: "pipe", stderr: "pipe" });
    if (listing.exitCode !== ninjaSuccessExitCode) throw new Error(`ninja -t deps failed in ${sourceBuildFolder}:\n${listing.stderr.toString()}`);
    const records = parseDependencyRecords(listing.stdout.toString()).filter((record) => !isAbsolute(record.output) && record.deps.length > 0);
    for (const record of records) {
        const outputPath = join(targetBuildFolder, record.output);
        mkdirSync(dirname(outputPath), { recursive: true });
        writeFileSync(`${outputPath}${depfileExtension}`, dependencyFileText(record, sourceDir, sourceBuildFolder, targetRoot), "utf8");
    }
    const rules: NinjaRule[] = [{ name: touchRuleName, command: touchCommand }];
    const edges: NinjaEdge[] = records.map((record) => ({ rule: touchRuleName, output: record.output, inputs: [] }));
    writeFileSync(join(targetBuildFolder, ninjaFileName), ninjaFileText(rules, edges), "utf8");
    runNinja(targetBuildFolder);
    return new Set(records.map((record) => record.output));
}

export function setFileTime(filePath: string, epochSeconds: number): void {
    utimesSync(filePath, epochSeconds, epochSeconds);
}

export function createCppFixtureCopy(prefix: string, owner?: IsolatedEnv): TempDirectory {
    const root = createTempDirectory(prefix, owner);
    copyFixture(cppFixtureDir, root.path);
    writeCompileDatabase(root.path, cppFixtureSources);
    return root;
}

function buildEnv(homeDir: string): Record<string, string> {
    const env: Record<string, string> = {};
    for (const [key, value] of Object.entries(process.env)) {
        if (value !== undefined) {
            env[key] = value;
        }
    }
    env[homeEnvName] = homeDir;
    env[localAppDataEnvName] = join(homeDir, ".cache");
    env[cfFixedUserHomeEnvName] = homeDir;
    return env;
}

function hasPortFile(cacheDir: string): boolean {
    return existsSync(cacheDir) && readdirSync(cacheDir).some((entryName) => entryName.endsWith(portFileExtension));
}

async function awaitDaemonPort(cacheDir: string, daemon: DaemonHandle): Promise<void> {
    const deadline = Date.now() + daemonReadyTimeoutMs;
    while (!hasPortFile(cacheDir)) {
        if (daemon.exitCode !== null) throw new Error("daemon exited before port file");
        if (Date.now() >= deadline) throw new Error(`daemon port file not written after ${daemonReadyTimeoutMs}ms`);
        await Bun.sleep(daemonPollIntervalMs);
    }
}

export async function removeDirectory(path: string, maxAttempts = removeDirectoryMaxAttempts): Promise<void> {
    for (let attempt = 1; attempt <= maxAttempts; ++attempt) {
        try {
            rmSync(path, { recursive: true, force: true });
            return;
        } catch (error) {
            const code = (error as NodeJS.ErrnoException).code;
            if (attempt === maxAttempts || code === undefined || !retryableRemoveErrorCodes.has(code)) {
                throw error;
            }
            await Bun.sleep(removeDirectoryRetryDelayMs);
        }
    }
}

export async function createIsolatedEnv(prefix: string, startsDaemon = true, binary = lingBinary): Promise<IsolatedEnv> {
    const home = new TempDirectory(prefix);
    const homeDir = home.path;
    const cacheDir = join(homeDir, cacheSubdirectory);
    mkdirSync(cacheDir, { recursive: true });
    mkdirSync(join(homeDir, configSubdirectory), { recursive: true });
    const env = buildEnv(homeDir);
    const deferredDirectories = new Set<string>();
    let disposed = false;

    let daemon: DaemonHandle | null = null;
    if (startsDaemon) {
        daemon = Bun.spawn([binary, daemonOperation], {
            cwd: homeDir,
            env,
            stdin: "ignore",
            stdout: "ignore",
            stderr: "ignore",
        });
        try {
            await awaitDaemonPort(cacheDir, daemon);
        } catch (error) {
            daemon.kill(daemonStopSignal);
            await daemon.exited;
            await home[Symbol.asyncDispose]();
            throw error;
        }
    }

    const dispose = async (): Promise<void> => {
        if (disposed) return;
        disposed = true;

        if (daemon !== null) {
            daemon.kill(daemonStopSignal);
            await daemon.exited;
        }

        await stopDaemonsOf(homeDir, binary);

        let firstError: unknown;
        const results = await Promise.allSettled(
            [...deferredDirectories].map(async (directory) => {
                if (existsSync(directory)) {
                    await removeDirectory(directory);
                }
                liveTempDirectories.delete(directory);
            }),
        );
        for (const result of results) {
            if (result.status === "rejected" && firstError === undefined) {
                firstError = result.reason;
            }
        }
        deferredDirectories.clear();

        try {
            await home[Symbol.asyncDispose]();
        } catch (error) {
            if (firstError === undefined) firstError = error;
        }

        if (firstError !== undefined) throw firstError;
    };

    return {
        env,
        adoptDeferredDirectory: (directory: string) => {
            if (disposed) return false;
            deferredDirectories.add(directory);
            return true;
        },
        getPeakMemoryBytes: () => {
            const usage = daemon?.resourceUsage();
            if (usage === undefined) throw new Error("daemon has no resource usage before its exit");
            const bytesPerKib = 1024;
            return process.platform === "darwin" ? usage.maxRSS : usage.maxRSS * bytesPerKib;
        },
        cleanup: dispose,
        [Symbol.asyncDispose]: dispose,
    };
}

function isPidAlive(pid: number): boolean {
    try {
        process.kill(pid, processProbeSignal);
        return true;
    } catch {
        return false;
    }
}

async function waitForPidExit(pid: number, timeoutMs: number): Promise<void> {
    const deadline = Date.now() + timeoutMs;
    while (isPidAlive(pid)) {
        if (Date.now() >= deadline) throw new Error(`daemon ${pid} did not exit after ${timeoutMs}ms`);
        await Bun.sleep(daemonPollIntervalMs);
    }
}

function readPortFileIfPresent(portFilePath: string): string {
    try {
        return readFileSync(portFilePath, "utf8").trim();
    } catch (error) {
        if ((error as NodeJS.ErrnoException).code === "ENOENT") return "";
        throw error;
    }
}

export async function stopWorkersOf(binary = lingBinary): Promise<void> {
    const pids = await listWorkerPids(binary);
    for (const pid of pids) {
        stopProcess(pid);
        await waitForPidExit(pid, defaultCloseTimeoutMs);
    }
}

export async function listDaemonPids(homeDir: string, binary = lingBinary): Promise<number[]> {
    if (process.platform === "win32") {
        const cacheDir = join(homeDir, cacheSubdirectory);
        if (!existsSync(cacheDir)) return [];

        const ports = new Set(
            readdirSync(cacheDir)
                .filter((entryName) => entryName.endsWith(portFileExtension))
                .map((entryName) => readPortFileIfPresent(join(cacheDir, entryName)))
                .filter((text) => text.length > 0),
        );
        if (ports.size === 0) return [];

        const listing = Bun.spawn(netstatArguments, { stdout: "pipe", stderr: "pipe" });
        const [listingText, errorText, exitCode] = await Promise.all([
            new Response(listing.stdout).text(),
            new Response(listing.stderr).text(),
            listing.exited,
        ]);
        if (exitCode !== 0)
            throw new Error(`netstat failed with code ${exitCode}: ${errorText.trim()}`);

        const pids = new Set<number>();
        for (const line of listingText.split(/\r?\n/)) {
            const parts = line.trim().split(/\s+/);
            if (parts.length >= netstatMinColumns && (parts[netstatForeignAddressColumn] === netstatAnyIpv4Address || parts[netstatForeignAddressColumn] === netstatAnyIpv6Address)) {
                const localAddress = parts[netstatLocalAddressColumn]!;
                const colonIndex = localAddress.lastIndexOf(":");
                const port = colonIndex >= 0 ? localAddress.slice(colonIndex + 1) : "";
                if (ports.has(port)) {
                    const pid = Number(parts[netstatPidColumn]);
                    if (Number.isInteger(pid) && pid > 0) pids.add(pid);
                }
            }
        }
        return Array.from(pids);
    }

    const listing = Bun.spawn(psArguments, { stdout: "pipe", stderr: "ignore" });
    const listingText = await new Response(listing.stdout).text();
    await listing.exited;

    return listingText.split("\n").flatMap((line) => {
        const match = processLinePattern.exec(line);
        if (match === null) return [];
        const tokens = match[2]!.split(" ");
        const isOwnDaemon = tokens[0] === binary && tokens[1] === daemonOperation && tokens.includes(`${homeEnvName}=${homeDir}`);
        return isOwnDaemon ? [Number(match[1])] : [];
    });
}

function stopProcess(pid: number): void {
    try {
        process.kill(pid, daemonStopSignal);
    } catch (error) {
        if ((error as NodeJS.ErrnoException).code !== noSuchProcessErrorCode) {
            throw error;
        }
    }
}

export async function listWorkerPids(binary = lingBinary): Promise<number[]> {
    const workerFlag = "--indexWorker:";

    if (process.platform === "win32") {
        const script = "Get-CimInstance Win32_Process -Filter \"Name='ling.exe'\" | ForEach-Object { \"$($_.ProcessId)|$($_.ExecutablePath)|$($_.CommandLine)\" }";
        const listing = Bun.spawn(["powershell", "-NoProfile", "-Command", script], { stdout: "pipe", stderr: "ignore" });
        const listingText = await new Response(listing.stdout).text();
        await listing.exited;
        const normalizedBinary = binary.replaceAll("\\", "/").toLowerCase();

        return listingText.split(/\r?\n/).flatMap((line) => {
            const parts = line.split("|");
            if (parts.length < 3) return [];
            const pid = Number(parts[0]);
            const executablePath = parts[1]!.replaceAll("\\", "/").toLowerCase();
            const commandLine = parts.slice(2).join("|");
            return Number.isInteger(pid) && pid > 0 && executablePath === normalizedBinary && commandLine.includes(workerFlag) ? [pid] : [];
        });
    }

    const listing = Bun.spawn(psArguments, { stdout: "pipe", stderr: "ignore" });
    const listingText = await new Response(listing.stdout).text();
    await listing.exited;

    return listingText.split("\n").flatMap((line) => {
        const match = processLinePattern.exec(line);
        if (match === null) return [];
        const tokens = match[2]!.split(" ");
        const isOwnWorker = tokens[0] === binary && tokens.some((token) => token.startsWith(workerFlag));
        return isOwnWorker ? [Number(match[1])] : [];
    });
}

export async function stopDaemonsOf(homeDir: string, binary = lingBinary): Promise<number[]> {
    const pids = await listDaemonPids(homeDir, binary);
    for (const pid of pids) stopProcess(pid);
    for (const pid of pids) await waitForPidExit(pid, defaultCloseTimeoutMs);
    return pids;
}

export function stripDebugBanner(text: string): string {
    if (!stripDebugBannerEnabled) {
        return text;
    }

    return text.replace(ansiBannerPattern, "").replace(plainBannerPattern, "");
}

export function getMcpMeta(): Record<string, unknown> {
    return {
        [mcpProtocolVersionMember]: mcpProtocolVersion,
        [mcpClientCapabilitiesMember]: {},
    };
}

export async function waitForExit(proc: PipedProcess, timeoutMs: number): Promise<number> {
    let timer: ReturnType<typeof setTimeout> | undefined;
    let timedOut = false;
    const timeoutPromise = new Promise<number>((resolvePromise) => {
        timer = setTimeout(() => {
            timedOut = true;
            proc.kill();
            resolvePromise(exitTimeoutCode);
        }, timeoutMs);
    });

    let code: number;
    try {
        code = await Promise.race([proc.exited, timeoutPromise]);
    } finally {
        if (timer !== undefined) {
            clearTimeout(timer);
        }
    }

    if (timedOut) {
        await proc.exited;
    }

    return code;
}

export async function runCli(
    args: string[],
    cwd: string,
    env: Record<string, string>,
    binary = lingBinary,
    timeoutMs = coldCppTimeoutMs,
): Promise<ProcessResult> {
    const proc = Bun.spawn([binary, ...args], {
        cwd,
        env,
        stdin: "ignore",
        stdout: "pipe",
        stderr: "pipe",
    });

    let timedOut = false;
    const timer = setTimeout(() => {
        timedOut = true;
        proc.kill();
    }, timeoutMs);

    try {
        const [stdoutBuf, stderrBuf, exitCode] = await Promise.all([
            new Response(proc.stdout).arrayBuffer(),
            new Response(proc.stderr).arrayBuffer(),
            proc.exited,
        ]);

        if (timedOut) {
            throw new Error(`CLI timeout after ${timeoutMs}ms: ${binary} ${args.join(" ")}`);
        }

        return {
            code: exitCode,
            stdout: new Uint8Array(stdoutBuf),
            stderr: new Uint8Array(stderrBuf),
        };
    } finally {
        clearTimeout(timer);
    }
}

export class McpSession {
    private readonly proc: PipedProcess;
    private readonly stdoutReader: ReadableStreamDefaultReader<Uint8Array>;
    private readonly stderrPromise: Promise<string>;
    private readonly decoder = new TextDecoder("utf-8");
    private buffer = "";
    private nextId = 1;
    private closed = false;

    constructor(manifestPath: string, cwd: string, env: Record<string, string>, binary = lingBinary) {
        this.proc = Bun.spawn([binary, "--mcp", manifestPath], {
            cwd,
            env,
            stdin: "pipe",
            stdout: "pipe",
            stderr: "pipe",
        });

        this.stdoutReader = this.proc.stdout.getReader();
        this.stderrPromise = new Response(this.proc.stderr).text();
    }

    private async readNextLine(timeoutMs: number): Promise<string> {
        const deadline = Date.now() + timeoutMs;

        while (true) {
            const newlineIndex = this.buffer.indexOf("\n");
            if (newlineIndex >= 0) {
                const rawLine = this.buffer.slice(0, newlineIndex).replace(/\r$/, "");
                this.buffer = this.buffer.slice(newlineIndex + 1);
                if (rawLine.length > 0) {
                    return rawLine;
                }
                continue;
            }

            const remainingMs = deadline - Date.now();
            if (remainingMs <= 0) {
                this.proc.kill();
                throw new Error(`MCP response timeout after ${timeoutMs}ms`);
            }

            let timer: ReturnType<typeof setTimeout> | undefined;
            const timeoutPromise = new Promise<never>((_, reject) => {
                timer = setTimeout(() => {
                    this.proc.kill();
                    reject(new Error(`MCP response timeout after ${timeoutMs}ms`));
                }, remainingMs);
            });

            let chunk: ReadableStreamReadResult<Uint8Array>;
            try {
                chunk = await Promise.race([this.stdoutReader.read(), timeoutPromise]);
            } finally {
                if (timer !== undefined) {
                    clearTimeout(timer);
                }
            }

            if (chunk.done) {
                throw new Error("MCP stdout closed before response");
            }

            this.buffer += this.decoder.decode(chunk.value, { stream: true });
        }
    }

    async sendRequest(
        method: string,
        params: Record<string, unknown>,
        timeoutMs = coldCppTimeoutMs,
    ): Promise<Record<string, unknown>> {
        const id = this.nextId;
        this.nextId += 1;

        const payload = JSON.stringify({
            jsonrpc: "2.0",
            id,
            method,
            params,
        });

        this.proc.stdin.write(`${payload}\n`);
        await this.proc.stdin.flush();

        const line = await this.readNextLine(timeoutMs);
        return JSON.parse(line) as Record<string, unknown>;
    }

    async discover(): Promise<Record<string, unknown>> {
        return this.sendRequest("server/discover", { _meta: getMcpMeta() });
    }

    async listTools(): Promise<Record<string, unknown>> {
        return this.sendRequest("tools/list", { _meta: getMcpMeta() });
    }

    async callTool(name: string, toolArgs: Record<string, unknown>, timeoutMs = coldCppTimeoutMs): Promise<Record<string, unknown>> {
        return this.sendRequest("tools/call", {
            _meta: getMcpMeta(),
            name,
            arguments: toolArgs,
        }, timeoutMs);
    }

    async close(timeoutMs = defaultCloseTimeoutMs): Promise<{ code: number; stderr: string }> {
        if (!this.closed) {
            this.closed = true;
            this.proc.stdin.end();
        }

        const code = await waitForExit(this.proc, timeoutMs);
        const stderr = await this.stderrPromise;
        return { code, stderr };
    }
}
