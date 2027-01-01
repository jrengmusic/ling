import { afterAll, beforeAll, describe, expect, test } from "bun:test";
import { join } from "node:path";
import { awaitWholeIndex } from "./cases";
import { createIsolatedEnv, singleTestTimeoutMs, type IsolatedEnv } from "./lanes";
import { manifestFileName, withMcpSession } from "./fixtures";
import {
    callTool,
    createSimpleCppProject,
    edgeTestTimeoutMs,
    type CompletionAnswer,
} from "./lifecycle-support";

const diamondSource = [
    "struct Base { int memberBase(); };",
    "struct Left : virtual Base { int memberLeft(); };",
    "struct Right : virtual Base { int memberRight(); };",
    "struct Derived : Left, Right",
    "{",
    "    int memberDerived();",
    "    int callInside() { return this->memberDerived(); }",
    "};",
];

const privateAccessSource = [
    "class Base",
    "{",
    "private:",
    "    int memberSecret();",
    "public:",
    "    int memberOpen();",
    "};",
    "class Derived : public Base",
    "{",
    "private:",
    "    int memberOwnSecret();",
    "public:",
    "    int memberOwnOpen();",
    "    int callInside() { return this->memberOwnOpen(); }",
    "};",
];

function completionLabels(answer: CompletionAnswer): string[] {
    return answer.result.map((item) => item.label);
}

describe("inheritance completion lane", () => {
    let isolated: IsolatedEnv;

    beforeAll(async () => {
        isolated = await createIsolatedEnv("ling-lifecycle-inheritance-");
    });

    afterAll(async () => {
        await isolated[Symbol.asyncDispose]();
    }, singleTestTimeoutMs);

    test("diamond virtual inheritance completions emit each member once", async () => {
        await using root = createSimpleCppProject("ling-diamond-completion-", "Diamond.cpp", diamondSource, isolated);
        await awaitWholeIndex(join(root.path, manifestFileName), root.path, isolated.env, "Diamond.cpp", "memberDerived");

        await withMcpSession(root.path, isolated.env, async (session) => {
            const answer = await callTool<CompletionAnswer>(session, "completion", { file: "Diamond.cpp", line: 7, column: 43 });
            const labels = completionLabels(answer);

            for (const member of ["memberBase", "memberLeft", "memberRight", "memberDerived"]) {
                expect(labels.filter((label) => label === member)).toHaveLength(1);
            }
        });
    }, edgeTestTimeoutMs);

    test("private base members are hidden while public base and own members remain visible", async () => {
        await using root = createSimpleCppProject("ling-private-completion-", "Access.cpp", privateAccessSource, isolated);
        await awaitWholeIndex(join(root.path, manifestFileName), root.path, isolated.env, "Access.cpp", "memberOwnOpen");

        await withMcpSession(root.path, isolated.env, async (session) => {
            const answer = await callTool<CompletionAnswer>(session, "completion", { file: "Access.cpp", line: 14, column: 43 });
            const labels = completionLabels(answer);

            expect(labels).toContain("memberOpen");
            expect(labels).toContain("memberOwnOpen");
            expect(labels).toContain("memberOwnSecret");
            expect(labels).not.toContain("memberSecret");
        });
    }, edgeTestTimeoutMs);
});
