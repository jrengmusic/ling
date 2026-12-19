# RFC — MCP usage guidance for ling
Date: 2026-12-18
Status: Ready for CONDUCTOR handoff
Author: MACHINIST
Targets: `Source/tools.json`, `Source/ToolRelay.h`, `Source/HELP.md`. Dependency: `jam::ModelContextServer`.

## Problem Statement

The ling MCP server tells an agent what each tool returns.
It does not tell the agent what ling is, when to use it in place of a text search, or in which order to call the tools.
That guidance is in CAROL hook texts and in a CAROL skill. An agent in another setup has none of it.

ARCHITECT's words that govern this RFC, verbatim:

> "write RFC to each jam project CLI with mcp. all mcp must be lazy loaded, BUT agents must need not read --help just to understand what, how, when to use it"

The requirement has two parts:

1. Each MCP server stays lazy loaded.
2. The agent knows what the server is, when to use it, and how to call it, with no `--help` call.

## Research Summary

### What ling declares today

- `Source/tools.json` (11,308 bytes) declares 14 tools: `goToDefinition`, `findReferences`, `hover`, `completion`, `goToImplementation`, `prepareCallHierarchy`, `incomingCalls`, `outgoingCalls`, `documentSymbol`, `switchSourceHeader`, `inlayHint`, `diagnostics`, `workspaceSymbol`, `impact`.
- Each tool has a `description`. Each description states the return shape. Example, `workspaceSymbol`: "Symbols of the workspace that match the query: an array of {name, kind, location}."
- Each parameter has a `description`. A `saw json` query for parameters with no description returned an empty list for all 14 tools.
- No description states when to use the tool, or which tool comes first.
- 12 of the 14 tools need a position (`file`, `line`, `column`). `workspaceSymbol` takes a `query`. No text states that `workspaceSymbol` is the way from a name to a position.
- `Source/ToolRelay.h:104` builds the server: `jam::ModelContextServer server { BinaryData::getString (files::lingTools), ProjectInfo::projectName, ProjectInfo::versionString };`.

### Where the "when" and the "order" are today

- `~/.carol/claude/hooks/saw-gate.mjs:77` (`LING_SEARCH_GATE`): "workspaceSymbol finds a name, goToDefinition gives its definition, findReferences gives its uses, impact gives the blast radius, and prepareCallHierarchy with incomingCalls or outgoingCalls gives the call paths. Then read the code at the file:line that ling gives, with saw excerpt <path>:<A>-<B>."
- `~/.carol/claude/hooks/saw-gate.mjs:78` (`LING_READ_GATE`): "Ask ling documentSymbol for the symbols and lines, then read only the lines you need".
- `~/.carol/CAROL.md` (Doxygen): "Text search on C++ source never proves absence or gives the blast radius."
- `Source/HELP.md` is 35,905 bytes and 339 lines. `## Methods` starts at `:87`. `## Operation Words` starts at `:130`. The file is over the 16,384-character limit of a description.
- The agent receives the hook texts only after a denied call.

### Observed in a Claude Code session, 2026-12-18

- The deferred tool list gave the 14 `mcp__ling__*` names and no other text.
- The system prompt block "MCP Server Instructions" listed three servers. ling was not one of them.

### MCP specification, revision 2026-07-28

Source: `https://raw.githubusercontent.com/modelcontextprotocol/modelcontextprotocol/main/schema/2026-07-28/schema.ts`, read as a local copy.

- The server-level text is `instructions` on the `server/discover` result. `schema.ts:689-697`: "Natural-language guidance describing the server and its features. This can be used by clients to improve an LLM's understanding of available tools (e.g., by including it in a system prompt). It should focus on information that helps the model use the server effectively and should not duplicate information already in tool descriptions." Declaration: `instructions?: string;`.
- `schema.ts:656-659`: "Servers **MUST** implement `server/discover`."
- The schema has no `initialize` method. A search of the file for `initialize` returned no match.
- The tool-level text is `description`. `schema.ts:1984-1989`: "A human-readable description of the tool. This can be used by clients to improve the LLM's understanding of available tools. It can be thought of like a "hint" to the model."
- The schema states no length limit for `instructions` or `description`.

### JAM owns the server, and it cannot send instructions

- `jam_model_context_protocol/server/jam_ModelContextServer.h:20`: `ModelContextServer (String&& newTools, std::string_view newName, std::string_view newVersion);`. No parameter carries instructions.
- `jam_ModelContextServer.cpp:441-479`: `discover` writes `supportedVersions`, `capabilities`, `ttlMs` and `cacheScope`. It writes no `instructions`.
- `jam/cast/model_context_protocol.md:174` declares the member `description`. A search of that file for `instructions` returned no match.

### How each harness loads an MCP server

| Harness | Lazy loading | Text in context before a tool loads | Server instructions | Length limit |
|---|---|---|---|---|
| Claude Code | On. `~/.claude/settings.json:8` sets `ENABLE_TOOL_SEARCH` to `true`. | "Only tool names and server instructions load at session start" | Reach the model (same quote). | "Server instructions, and the description of a tool that loads upfront: 4,096 characters". "The description of a tool that Claude loads through tool search: 16,384 characters". |
| Antigravity | "By default, all enabled MCP tools are lazy-loaded" | The system prompt "lists each server's tool names, grouped under `Eager` and `Lazy`, instead of full declarations." The agent reads `<app-data-dir>/mcp/<serverName>/<toolName>.json` for the parameters. | The docs do not say. They name a cache file `instructions.md`. | None stated. |
| OpenCode | Code Mode is the default (`codemode`). The docs do not define what it hides. | "OpenCode adds a line that says where the agent can find the server's tools." | "When a server returns instructions during initialization, OpenCode adds them to the system prompt" | None found. |
| Amp | `tool_search` and `code_exec` are stated for saved remote MCP tools. A server in a skill stays hidden until the skill loads. | Not stated. | Not stated. | None stated. |

Sources: `https://code.claude.com/docs/en/mcp` (section "Scale with MCP tool search"), `https://www.antigravity.google/docs/mcp`, `https://opencode.ai/docs/mcp-servers/`, `https://ampcode.com/docs/customize/mcp`.

- The Claude Code page also says: "When tool search matches Claude's query against a tool's description, it reads only the part within the shorter limit, so put the words Claude would search for near the start too."
- The Claude Code quotes come from a saved copy of the page. The quotes of the other three harnesses come through a summarising fetch.
- CAROL registers ling with a manifest argument: `~/.carol/amp/mcp.json:3` (`"args": ["--mcp", "project-info.md"]`) and `~/.carol/opencode/opencode.jsonc:18`.

## Principles and Rationale

- **SSOT.** ling owns the rule "which tool answers which question". Today CAROL hook texts and a CAROL skill hold it. The server declares it once. The hooks keep the denial and cite the server.
- **Explicit.** The call order (name to position, then position to answer) is a contract of the tool set. No declared text states it.
- **Encapsulation.** MANIFESTO: "Tell, don't ask". The agent must not ask `--help` to learn the order.
- **Lean.** With 14 tools, the shared rule goes in `instructions` one time. The spec says that instructions "should not duplicate information already in tool descriptions".

The content contract follows from the loading facts:

| Question | Field | Reason |
|---|---|---|
| What is this server? | `instructions` | It stays in context while the tools are deferred. |
| When does the agent use it, and in place of what? | `instructions`, and the start of each tool `description` | Tool search reads only the first 4,096 characters of a description. |
| How does the agent call it, and in which order? | `instructions` for the order; tool and parameter `description` for each call | The order is common to all 14 tools. |

Considered and rejected:

1. **The order stays only in the CAROL hook texts.** The agent receives it only after a denial, and only in a CAROL setup (SSOT, Explicit).
2. **`Source/HELP.md` as the description.** It is 35,905 bytes. The limit is 16,384 characters. It also describes the manifest and the build, which a caller of a tool does not need.
3. **Eager load of the 14 tools.** ARCHITECT's words reject it: "all mcp must be lazy loaded".

## Scaffold

Current entry (`Source/tools.json`, tool `workspaceSymbol`):

```json
"name": "workspaceSymbol",
"description": "Symbols of the workspace that match the query: an array of {name, kind, location}."
```

Target structure. The keys are fixed by the MCP schema. The text values are drafts (Open Question 3).

```json
"name": "workspaceSymbol",
"description": "<when: the first call, from a name to a position>. Symbols of the workspace that match the query: an array of {name, kind, location}."
```

Draft `instructions` text. The tool-to-question map comes from `~/.carol/claude/hooks/saw-gate.mjs:77-78`. The first sentence comes from CAROL.md (Doxygen):

```text
ling answers questions about C++ source from the compiler AST: definitions, references, implementations, call paths and blast radius.
Use ling for a name. A text search on C++ source does not prove absence and does not give the blast radius.
Start with workspaceSymbol: it gives the position of a name. All other tools take a position: file, line and column, each from 1.
goToDefinition gives the definition. findReferences gives the uses. goToImplementation gives the implementations of a virtual function. impact gives the blast radius.
prepareCallHierarchy, then incomingCalls or outgoingCalls, gives the call paths. documentSymbol gives the symbols and lines of one file.
Then read only the lines that ling gives.
```

The `instructions` text reaches the client only after the JAM change of Open Question 1.

## BLESSED Compliance Checklist
- [x] Bounds — the server owns its guidance text; the text ships in the binary.
- [x] Lean — the shared rule is in `instructions` one time, not in 14 descriptions.
- [x] Explicit — the call order is declared.
- [ ] SSOT — open until Open Question 2 names the one source of the text.
- [x] Stateless — the text is constant data.
- [x] Encapsulation — the agent reads the declared contract; it does not ask `--help`.
- [x] Deterministic — the same binary sends the same text.

## Open Questions

1. **Closed (ruling 27 of `jam/PLAN-jam-clean-room-juce.md`).** The server instructions are the member `instructions` of the tools document, beside `tools`. `instructions` joins the family of `description`, so it lives in the document. The constructor of `jam::ModelContextServer` keeps its three arguments. JAM Step 13.1 makes the server send the member.
2. **Which file is the one source of the tool guidance?** `Source/HELP.md:87` (`## Methods`) and `Source/tools.json` both describe the tools. Options: (a) `Source/tools.json` holds it, and `HELP.md` keeps the command line, the manifest and the build; (b) `HELP.md` holds it, and the build takes the MCP text from it. ARCHITECT settles it.
3. **The final wording of `instructions` and of the "when" part of each description.** The drafts above are a start. ARCHITECT settles the text.
4. **Does `instructions` name saw?** The draft ends with "read only the lines that ling gives" and names no other tool. The CAROL hook text names `saw excerpt`. Options: (a) ling names no other tool; (b) ling names saw as the reader. ARCHITECT settles it.
5. **Do Antigravity and Amp give server instructions to the model?** Their docs do not say. A run after the JAM change shows it. MACHINIST runs it.

## Handoff Notes

- The same RFC, with the same file name, is at the root of saw, whatdbg, scout and caroline. The JAM dependency of Open Question 1 is common to all five.
- JAM has no RFC for the `instructions` change. ARCHITECT decides whether it gets one.
- Put the words that an agent searches for at the start of each description. Tool search reads only the first 4,096 characters.
- After ling sends its own guidance, MACHINIST shortens `LING_SEARCH_GATE` and `LING_READ_GATE` (`~/.carol/claude/hooks/saw-gate.mjs:77-78`) to the denial and a citation.
- The quotes of Antigravity, OpenCode and Amp came through a summarising fetch. Read the raw pages again before a decision that rests on their exact words.
