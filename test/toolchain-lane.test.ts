import { afterAll, beforeAll, describe, expect, test } from "bun:test";
import { join } from "node:path";
import { awaitWholeIndex, expectAnswer } from "./cases";
import {
    type CommandAnswer,
    createLaneProject,
    laneDebugFolder,
    laneDebugSource,
    laneDebugSymbol,
    laneDebugWord,
    laneQuery,
    laneReleaseFolder,
    laneReleaseSource,
    laneReleaseSymbol,
    manifestFileName,
    newerLogEpochSeconds,
    olderLogEpochSeconds,
    runWorkspaceQuery,
    toCommandAnswer,
} from "./fixtures";
import { createIsolatedEnv, singleTestTimeoutMs, type IsolatedEnv } from "./lanes";

function symbolNamesOf(answer: CommandAnswer): string[] {
    const parsed = JSON.parse(answer.stdout) as { result: Array<{ name: string }> };
    return parsed.result.map((item) => item.name);
}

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
