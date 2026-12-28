import { afterAll, beforeAll, describe, expect, test } from "bun:test";
import { dlopen, FFIType, suffix } from "bun:ffi";
import { existsSync, readdirSync, rmSync } from "node:fs";
import { join } from "node:path";
import { awaitWholeIndex } from "./cases";
import { cacheSubdirectory, coldCppTimeoutMs, createIsolatedEnv, makeCppFixtureCopy, type IsolatedEnv } from "./lanes";
import { cppShapeHeader, manifestFileName, shapeWord } from "./fixtures";

const languageSubdirectory = "language";
const pageLibraryName = "page";
const tokensLibraryName = "tokens";
const pageWriteExport = "ling_write_page";
const pageRunExport = "ling_run_page";
const tokensLanguagesExport = "ling_get_languages";

describe("carried page and tokens libraries", () => {
    let isolated: IsolatedEnv;
    let root: string;
    let libraryCache: string;

    beforeAll(async () => {
        root = makeCppFixtureCopy("ling-carried-fixture-");
        isolated = await createIsolatedEnv("ling-carried-test-");
        libraryCache = join(isolated.env.HOME!, cacheSubdirectory, languageSubdirectory);
        await awaitWholeIndex(join(root, manifestFileName), root, isolated.env, cppShapeHeader, shapeWord);
    }, coldCppTimeoutMs);

    afterAll(async () => {
        await isolated.cleanup();
        rmSync(root, { recursive: true, force: true });
    });

    function findCarriedLibrary(libraryName: string): string {
        if (!existsSync(libraryCache)) throw new Error(`no unpacked language cache: ${libraryCache}`);
        for (const hashName of readdirSync(libraryCache)) {
            const libraryDirectory = join(libraryCache, hashName, libraryName);
            if (existsSync(libraryDirectory)) {
                const fileName = readdirSync(libraryDirectory).find((entry) => entry.endsWith(suffix));
                if (fileName !== undefined) return join(libraryDirectory, fileName);
            }
        }
        throw new Error(`carried library not unpacked: ${libraryName}`);
    }

    test("the page library loads and exports ling_write_page and ling_run_page", () => {
        const handle = dlopen(findCarriedLibrary(pageLibraryName), {
            [pageWriteExport]: { args: [], returns: FFIType.void },
            [pageRunExport]: { args: [], returns: FFIType.void },
        });
        expect(typeof handle.symbols[pageWriteExport]).toBe("function");
        expect(typeof handle.symbols[pageRunExport]).toBe("function");
        handle.close();
    });

    test("the tokens library loads and ling_get_languages returns a non-null pointer", () => {
        const handle = dlopen(findCarriedLibrary(tokensLibraryName), {
            [tokensLanguagesExport]: { args: [], returns: FFIType.ptr },
        });
        expect(handle.symbols[tokensLanguagesExport]()).not.toBeNull();
        handle.close();
    });
});
