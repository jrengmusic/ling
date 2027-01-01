# ling

**Identity**

- Name: ling
- Type: language-agnostic LSP server, MCP server, indexer daemon, and CLI tool
- Stack: C++17 / JAM
- Root path: D:/Poems/dev/ling
- Version: 0.0.1

**Current state**

- Last sprint: see `carol/SPRINT-LOG.md`.
- Active debt: none (`DEBT.md` holds no entry).

**Layout**

- `Source/`: daemon (`Server`, `Connection`, `Processor`, `LINGModel`, `Index`, `IndexWorker`, `IndexCoordinator`, `Query`, `SymbolDocument`, `Manifest`, `Validator`, `SwapValidator`), stdio relay (`Relay`, `ToolRelay`, `ToolClient`, `Client`, `Operation`), languages (`Language`, `LibraryLanguage`, `BuiltInLanguage`, `Legend`, `languages/`), schema lane (`SchemaSuite`, `StdioClientProbe`), generated tables (`generated/`), `HELP.md`, and `tools.json`.
- `language/`: carried language extension sources (`cLang/`, `core/`, `page/`, `tokens/`).
- `cast/`: cast codegen tables and `spell.md`.
- `test/`: Bun tests, fixtures, and expected answers.

**Key documents**

| Document | Purpose |
|---|---|
| `README.md` | States what LING is. Records the name, its reason, and the name collision. |
| `SPEC.md` | Product specification and acceptance criteria. |
| `ARCHITECTURE.md` | Architecture map of the codebase. |
| `Source/HELP.md` | Command line, LSP methods, manifest contract, and language library guide. |
| `project-info.md` | Manifest of ling: tables and build lanes. |
| `profile-info.md` | Manifest of the `profile` and `schema` lanes. |
| `RELEASE.md` | Release text: what is new, platforms, and installation. |
| `carol/SPRINT-LOG.md` | Sprint log. |
| `DEBT.md` | Inter-sprint debt ledger. |

**API docs**

- Doxygen XML: `docs/xml/` and `docs/tagfile.xml`.

**Build**

- Built via `cast cast/spell.md`. Lanes and their commands are in the `## toolchain` table of `project-info.md`. The `profile` and `schema` lanes are in the `## toolchain` table of `profile-info.md`.
