# ling

**Identity**

- Name: ling
- Type: language-agnostic LSP server, indexer daemon, and CLI tool
- Stack: C++17 / JAM
- Root path: /Users/jreng/Documents/Poems/dev/ling
- Version: 0.0.1

**Current state**

- Last sprint: see `carol/SPRINT-LOG.md`.
- Active debt: none (`DEBT.md` is empty).

**Layout**

- `Source/`: daemon (`Server`, `Processor`, `Index`, `Query`, `SymbolDocument`, `Manifest`), stdio relay (`Relay`, `ToolRelay`, `ToolClient`, `Client`, `Operation`), built-in languages (`BuiltInLanguage`, `languages/`), generated tables (`generated/`), `HELP.md`, and `tools.json`.
- `language/`: carried language extension sources (`cLang/`, `core/`, `page/`, `tokens/`).
- `cast/`: cast codegen tables and `spell.md`.

**Key documents**

| Document | Purpose |
|---|---|
| `README.md` | States what LING is. Records the name, its reason, and the name collision. |
| `Source/HELP.md` | Command line, LSP methods, manifest contract, and language library guide. |
| `carol/SPRINT-LOG.md` | Sprint log. |
| `DEBT.md` | Inter-sprint debt ledger. |

**API docs**

- Doxygen XML: `docs/xml/` and `docs/tagfile.xml`.

**Build**

- Built via `cast cast/spell.md`. Lanes and their commands are in the `## toolchain` table of `project-info.md`. The `profile` and `schema` lanes are in the `## toolchain` table of `profile-info.md`.
