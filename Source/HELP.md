---
show-metadata: false
column-widths:
- Command: 0.4
- Method: 0.27
- Operation: 0.23
- Arguments: 0.16
- Word: 0.24
- File: 0.27
- Entry: 0.26
- Kind: 0.16
- Callback: 0.21
- Called by: 0.13
---

# LING: Language Index Navigation Graph

**Version 0.0.1**

This guide describes ling. ling prints this guide when you run `ling` with no argument, or with
`ling --help`.

## Server

`ling <manifest> [--<word>]` starts the server. The server speaks LSP over stdio.

The server connects to the shared daemon. When no daemon runs, the server starts one.

When the manifest is a bare file name that the working folder does not hold, the server uses the
nearest parent folder that holds it.

When no folder holds it, the server uses the working folder as the project. The daemon asks each
language for the units of that folder, with no toolchain rows.

When a workspace has zero units and no failure text, the daemon sends a `ling/noPort` notification
to its connected clients, and they disconnect. Then the LSP server answers each operation with a
null result, and ling --mcp answers with a tool error (no daemon for manifest: <manifest>). A
command line operation prints a response with `result` null and exits 0.

When the unit list has a failure text, for example `no build found`, `workspaceSymbol` and each
request for a file outside the project get error `-32803` with that text.

A file is outside the project when it is not a unit and no unit depends on it. A request for such a
file waits only for the unit list. The command line and `ling --mcp` get error `-32803` with the
text `<path>: file outside the project`. An editor gets an empty answer, and one
`window/showMessage` with that text when it opens the file.

`ling --mcp` sends each request that names a file to the workspace of the manifest above that file.
That manifest has the file name of the command line manifest. When no folder above the file holds
it, the request goes to the command line manifest. `workspaceSymbol` goes to the command line
manifest. The daemon holds one workspace for each manifest and word. `ling --mcp` does not spawn a
daemon or open a workspace at startup; it connects lazily on the first tool call. The first request
for another manifest opens its workspace.

The daemon reads the manifest. It parses each file of each unit and keeps the index.

The daemon answers the requests of each connected server. Operation Words states which files each
request needs and how long it waits.

A request that needs a failed unit runs the index of that unit again. When the unit fails again, the
request gets error `-32803`. The error message holds one line `<path>: <message>` for each failed
unit. `ling --mcp` answers with a tool error that holds the same text. This error also stops each
word that needs every file, for as long as one unit fails. The words `switchSourceHeader`,
`selectionRange`, `textObject`, `semanticTokens`, and `semanticTokensRange` do not get this error.

When a request arrives, the daemon compares the time of each file in its scope with the time of the
text in the index. It parses each changed file again before it answers, so the answer comes from the
present text on the disk. When build files reported by a language change on disk, the daemon checks
their modification times on the next request and reads the unit list again. No watch runs on build
folders.

A request that needs the syntax tree of a file gets error `-32801` when the file changes after the
request arrives and the daemon does not hold the tree in memory. The error message is
`<path>: no current syntax tree - the file changed`. Send the request again: the daemon parses the
changed file before it answers.

When the swap file of a syntax tree is damaged or missing, the daemon parses the file again, writes
its swap file, and answers the request.

The daemon writes its port file when it starts. The port file holds the local port of the daemon.

The port file path is <cache>/<daemon name>.port. <cache> is ~/.cache/ling. On Windows, it is
%LOCALAPPDATA%\ling.

The project name is a hash of the manifest path and the word. The daemon name is a hash of the ling
build.

The swap file of a syntax tree is `<root>/.cache/ling/<relative path>.swap`. The symbols of a unit
are in `<root>/.cache/ling/<relative path>.<hash>.symbols`. A file outside all roots has its swap
file in `<cache>/<project name>/`.

Each daemon name runs one daemon. A second `ling daemon` with the same name exits at once.

A workspace closes when no client connects to it for its `timeout` (default `0` ms, immediate exit).
The daemon ends when its last workspace closes and no client is connected, when no client opens a
workspace for 5000 ms after startup, when `ling --stop` runs, or when the ling executable changes.
Then it deletes its port file.

A `ling <manifest>` or `ling --mcp` that runs when the executable changes starts the daemon of the
new executable and connects to it.

The server uses UTF-8 positions when the client offers them. Otherwise, it uses UTF-16 positions.

Before `initialize`, each request that has an operation word gets error `-32002`. After `shutdown`,
it gets error `-32600`. A request with an unknown method always gets error `-32601`.

## Command Line

| Command                                              | Result                                                                                                                                                         | Exit                                                  |
| :--------------------------------------------------- | :------------------------------------------------------------------------------------------------------------------------------------------------------------- | :---------------------------------------------------- |
| `ling`                                               | Prints this guide.                                                                                                                                             | 0                                                     |
| `ling --help`                                        | Prints this guide.                                                                                                                                             | 0                                                     |
| `ling --version`                                     | Prints `ling <version> (<commit>)`.                                                                                                                            | 0                                                     |
| `ling --build <folder>`                              | Builds the language library of the folder. See Build.                                                                                                          | The exit code of `cast`                               |
| `ling --mcp <manifest> [--<word>]`                   | Serves the operations of the daemon as Model Context Protocol tools over stdio (revision 2026-07-28). Connects on the first tool call. Ends when stdin closes. | 0 when stdin closes (does not respawn on daemon kill) |
| `ling --stop`                                        | Sends a stop request to the running daemon and waits for exit, or deletes a stale port file.                                                                   | 0                                                     |
| `ling <manifest> [--<word>]`                         | Starts the server on stdio. See Server.                                                                                                                        | 0 after `shutdown` and `exit`, otherwise 1            |
| `ling <manifest>` with no folder that holds it       | Starts the server on stdio for the working folder. See Server.                                                                                                 | 0 after `shutdown` and `exit`, otherwise 1            |
| `ling daemon`                                        | Starts the shared daemon. Exits at once when a daemon with the same build hash runs.                                                                           | 0                                                     |
| `ling <operation> <manifest> [--<word>] <arguments>` | Sends one request to the daemon, and starts the daemon when none answers. Prints the JSON-RPC response on stdout. See Operation Words.                         | 0, or 1 when the response holds an error              |
| `ling <path>/<missing>`                              | Prints `ling: <path>/<missing>: not found` on stderr.                                                                                                          | 1                                                     |
| `ling <manifest> <other>`                            | Prints `ling: <other>: unknown flag` on stderr.                                                                                                                | 1                                                     |

On a terminal, `ling` clears the screen first.

A wrong argument prints `ling: <that argument>: <message>` on stderr. Each other failure prints
`ling: <first argument>: <message>` on stderr.

| Message                                                | Cause                                                                                                                                                                                                       |
| :----------------------------------------------------- | :---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `daemon did not start`                                 | The server or the operation cannot start the daemon.                                                                                                                                                        |
| `daemon connection lost`                               | The connection to the daemon ends before the answer.                                                                                                                                                        |
| `<word>: toolchain argument not declared`              | No row of the `## toolchain` table holds the word in its `argument` column.                                                                                                                                 |
| `language library did not load`                        | A language library does not open, or has no entry.                                                                                                                                                          |
| `file did not parse`                                   | The language does not parse the file.                                                                                                                                                                       |
| `unit index failed: <cause>`                           | The index pass of a unit returns a nonzero value. The language sends the cause, for example "libclang did not load".                                                                                        |
| `swap file not written: <path>`                        | ling does not write a swap file, or the swap file does not replace its target. The cause can follow the path.                                                                                               |
| `toolchain column not declared`                        | A `## toolchain` table lacks the `command` or the `flag` column.                                                                                                                                            |
| `pattern column not declared`                          | A `## root`, `## source glob`, `## layout glob`, `## binary`, `## module declarations`, `## module paths`, `## platform macros`, `## ignored macros`, or `## ignored units` table lacks a necessary column. |
| `pattern value is empty`                               | A row of one of these tables has an empty necessary cell.                                                                                                                                                   |
| `unknown index alias: <alias>`                         | The `## index` table does not hold the alias of a cell.                                                                                                                                                     |
| `unknown platform: <value>`                            | A `platform macros` table row names a platform other than `mac`, `windows`, or `linux`.                                                                                                                     |
| `daemon timeout must be a non-negative integer`        | The `timeout` value is not a non-negative integer.                                                                                                                                                          |
| `daemon coalesce must be a positive integer`           | The `coalesce` value is not a positive integer.                                                                                                                                                             |
| `<path>: no extensions table in the construction file` | The `construction.md` of a language folder has no `## extensions` table, or the table is empty.                                                                                                             |
| `no daemon for manifest: <manifest>`                   | The workspace of the manifest has zero units.                                                                                                                                                               |
| `no current syntax tree - the file changed`            | The text of the file changed, and the daemon does not hold the syntax tree of that text in memory.                                                                                                          |
| `<path>: file outside the project`                     | The file is not a unit, and no unit depends on it. An editor gets an empty answer and this text one time.                                                                                                   |

## Methods

The server answers these LSP methods. The operation word is the word of the command line that gives
the same answer. See Operation Words.

Arguments named `uri` and `position` come from the LSP request. A position is zero-based. The server
adds one to each line and column before the lookup.

Each answer is a JSON array unless the row says otherwise. Each array is sorted by path, then by
position, unless the row says otherwise.

| Method                              | Operation            | Arguments                                 | Answer                                                                                                                                                                                                                |
| :---------------------------------- | :------------------- | :---------------------------------------- | :-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `initialize`                        | none                 | `capabilities.general.positionEncodings`  | `result` with `capabilities` and `serverInfo`. Sets the position encoding of the session.                                                                                                                             |
| `initialized`                       | none                 | none                                      | None. Adds the connection to the daemon.                                                                                                                                                                              |
| `shutdown`                          | none                 | none                                      | `result` is `null`. Later requests get error `-32600`.                                                                                                                                                                |
| `exit`                              | none                 | none                                      | None. Ends the server. The exit code is 0 after `shutdown`, otherwise 1.                                                                                                                                              |
| `$/cancelRequest`                   | none                 | `id`                                      | None. The pending request with that `id` answers with error `-32800`.                                                                                                                                                 |
| `textDocument/didOpen`              | setBuffer            | `textDocument.uri`, `textDocument.text`   | None. Sets the buffer text of the file. The file parses from the buffer text.                                                                                                                                         |
| `textDocument/didChange`            | setBuffer            | `uri`, `contentChanges`                   | None. Sync is Full. The last change holds the whole text, and it replaces the buffer text.                                                                                                                            |
| `textDocument/didClose`             | removeBuffer         | `uri`                                     | None. Removes the buffer text. The file parses from disk again.                                                                                                                                                       |
| `textDocument/definition`           | goToDefinition       | `uri`, `position`                         | Array of `Location`: the declarations of the element. When the index holds none, the definition location of its hover text.                                                                                           |
| `textDocument/declaration`          | goToDefinition       | `uri`, `position`                         | The same answer as `textDocument/definition`.                                                                                                                                                                         |
| `textDocument/typeDefinition`       | typeDefinition       | `uri`, `position`                         | Array of `Location`: one for each type of the element. It is the definition of the type, or its first declaration when the index holds no definition. Not sorted by path. The order follows the types of the element. |
| `textDocument/references`           | findReferences       | `uri`, `position`                         | Array of `Location`: each declaration of the symbol, then each reference to it.                                                                                                                                       |
| `textDocument/documentHighlight`    | documentHighlight    | `uri`, `position`                         | Array of `{range, kind}`: each declaration of the symbol in the same file, then each reference in it. `kind` is always 1 (Text).                                                                                      |
| `textDocument/rename`               | rename               | `uri`, `position`, `newName`              | `WorkspaceEdit`: `changes` maps the URI of each file to its `TextEdit` array. `null` when the position names no symbol.                                                                                               |
| `textDocument/codeAction`           | codeAction           | `uri`, `range`                            | Array of `CodeAction`: one for each fix-it that overlaps the range. Each has the title `apply fix-it`, the kind `quickfix`, and `edit.changes`.                                                                       |
| `textDocument/hover`                | hover                | `uri`, `position`                         | `Hover`: `contents` with `kind` `plaintext` and `value`, and `range`. `null` when the element has no hover text. The definition text is read from the source of its declaration.                                      |
| `textDocument/documentSymbol`       | documentSymbol       | `uri`                                     | Nested array of `DocumentSymbol`: `name`, `kind`, `range`, `selectionRange`, and `children`. Not sorted by path. The order follows the tree.                                                                          |
| `workspace/symbol`                  | workspaceSymbol      | `query`                                   | Array of `SymbolInformation`: `name`, `kind`, and `location`. The best fuzzy score comes first.                                                                                                                       |
| `textDocument/completion`           | completion           | `uri`, `position`                         | Array of `CompletionItem`: `label`, `kind`, `insertText`, and `insertTextFormat`. The position is the cursor in or after the typed name. Empty when no name of the scope starts with the typed text.                  |
| `textDocument/implementation`       | goToImplementation   | `uri`, `position`                         | Array of `Location`. For a class, each derived class. For a member, the members with the same name in the derived classes. Not sorted by path. Each derived class comes before the classes that derive from it.       |
| `textDocument/prepareCallHierarchy` | prepareCallHierarchy | `uri`, `position`                         | Array of `CallHierarchyItem`: the function declarations at the position.                                                                                                                                              |
| `callHierarchy/incomingCalls`       | incomingCalls        | `item.uri`, `item.selectionRange.start`   | Array of `{from, fromRanges}`: each declaration that calls the item, and the call ranges.                                                                                                                             |
| `callHierarchy/outgoingCalls`       | outgoingCalls        | `item.uri`, `item.selectionRange.start`   | Array of `{to, fromRanges}`: for each call in the item, in document order, one entry for each declaration of the called function. `fromRanges` holds the range of that call.                                          |
| `textDocument/inlayHint`            | inlayHint            | `uri`                                     | Array of `{position, label, kind, paddingLeft, paddingRight}`. The labels come from the language library.                                                                                                             |
| `textDocument/semanticTokens/full`  | semanticTokens       | `uri`                                     | `{data}`: five integers for each token of the file. The integers are the line delta, the start delta, the length, the type index, and the modifier bits.                                                              |
| `textDocument/semanticTokens/range` | semanticTokensRange  | `uri`, `range`                            | The same shape as `textDocument/semanticTokens/full`, for the tokens in the range.                                                                                                                                    |
| `textDocument/selectionRange`       | selectionRange       | `uri`, the first entry of `positions`     | Array with one `SelectionRange`. The innermost range comes first, then each enclosing range up to the file. The file range is always present.                                                                         |
| `ling/textObject`                   | textObject           | `uri`, `position`, params `type`, `scope` | `Range` with `start` and `end`, or `null`. `type` is `function`, `class`, `loop`, or `conditional`. `scope` is `outer` for the whole element or `inner` for the body.                                                 |
| `textDocument/switchSourceHeader`   | switchSourceHeader   | `uri`                                     | The URI of the first counterpart file, or `null`. A counterpart has the same name and an extension that the language pairs with it.                                                                                   |
| `textDocument/publishDiagnostics`   | publishDiagnostics   | none (sent by the daemon)                 | A notification after each indexed file whose unit has no failure: `uri`, and `diagnostics` of `{range, severity, message}`. The daemon sends it to each initialized server.                                           |
| `$/progress`                        | none                 | none (sent by the daemon)                 | A notification with the token `ling/index`: the progress of the parse and index jobs.                                                                                                                                 |
| `window/showMessage`                | none                 | none (sent by the daemon)                 | A notification with the text of a failure.                                                                                                                                                                            |

The capabilities of `initialize` hold `textDocumentSync` 1 (Full). They hold each provider of the
methods above, except `switchSourceHeader` and `ling/textObject`. The server answers
`switchSourceHeader` and `ling/textObject` without a capability.

## Operation Words

Each operation word is a command of the command line. Its answer is the result of its method in the
Methods table. The `diagnostics` and `impact` words have no method. The `diagnostics` answer is the
diagnostics of the file, in the order of the compiler. The `impact` answer is
`{tier, affected, total}`. `affected` is an array of
`{name, kind, uri, range, selectionRange, depth}` and holds the first 64 declarations. `total` is
the count of all declarations in two hops. A declaration that ling cannot find in the current text
of its file is in `total` but not in `affected`.

`ling --mcp` gives each array answer as `{tier, result, total}`. `result` holds the first entries,
up to 1 MiB of text. `total` is the count of all entries. For `documentSymbol` it is the count of
the symbols at each depth. A result that is too large for one MCP message gives a tool error. The
command line and the LSP server give the array alone. The `## instructions` table states the meaning
of `tier`.

The argument shapes are:

- `file`: `<file>`.
- `position`: `<file> <line> <column>`. Line and column are 1-based. The column counts UTF-16 code
  units.
- `range`: `<file> <line> <column> <end line> <end column>`. Line and column are 1-based.
- `query`: `<query>`.

A relative file resolves against the working folder of the command.

The stdout of an operation is one JSON-RPC response: `jsonrpc` is `2.0`, `id` is `null`, and
`result` holds the answer. Positions in the answer are zero-based.

| Word                   | Method                                           | Arguments | Note                                                                           |
| :--------------------- | :----------------------------------------------- | :-------- | :----------------------------------------------------------------------------- |
| `goToDefinition`       | `textDocument/definition`                        | position  |                                                                                |
| `findReferences`       | `textDocument/references`                        | position  |                                                                                |
| `hover`                | `textDocument/hover`                             | position  |                                                                                |
| `documentSymbol`       | `textDocument/documentSymbol`                    | file      |                                                                                |
| `workspaceSymbol`      | `workspace/symbol`                               | query     |                                                                                |
| `completion`           | `textDocument/completion`                        | position  |                                                                                |
| `goToImplementation`   | `textDocument/implementation`                    | position  |                                                                                |
| `prepareCallHierarchy` | `textDocument/prepareCallHierarchy`              | position  |                                                                                |
| `incomingCalls`        | `callHierarchy/incomingCalls`                    | position  |                                                                                |
| `outgoingCalls`        | `callHierarchy/outgoingCalls`                    | position  |                                                                                |
| `switchSourceHeader`   | `textDocument/switchSourceHeader`                | file      |                                                                                |
| `inlayHint`            | `textDocument/inlayHint`                         | file      |                                                                                |
| `diagnostics`          | none                                             | file      | The answer is an array of `{range, severity, message}`.                        |
| `publishDiagnostics`   | `textDocument/publishDiagnostics`                | file      | The answer is a notification. The command does not end.                        |
| `setBuffer`            | `textDocument/didOpen`, `textDocument/didChange` | file      | The command sends no text. The buffer text is empty. Answers with result null. |
| `removeBuffer`         | `textDocument/didClose`                          | file      | Removes the buffer text. Answers with result null.                             |
| `semanticTokens`       | `textDocument/semanticTokens/full`               | file      |                                                                                |
| `semanticTokensRange`  | `textDocument/semanticTokens/range`              | range     |                                                                                |
| `selectionRange`       | `textDocument/selectionRange`                    | position  |                                                                                |
| `textObject`           | `ling/textObject`                                | position  | The command sends no `type` and no `scope`.                                    |
| `documentHighlight`    | `textDocument/documentHighlight`                 | position  |                                                                                |
| `rename`               | `textDocument/rename`                            | position  | The command sends no `newName`.                                                |
| `codeAction`           | `textDocument/codeAction`                        | range     |                                                                                |
| `typeDefinition`       | `textDocument/typeDefinition`                    | position  |                                                                                |
| `impact`               | none                                             | position  | 2-hop callers and referencing declarations. `affected` holds the first 64.     |

The buffer text of a file belongs to its connection. When the connection ends, the daemon removes
the buffer text, and the file parses from disk again.

The words `rename`, `codeAction`, `diagnostics`, `publishDiagnostics`, `inlayHint`, `completion`,
`typeDefinition`, and `hover` wait until the files that they need are indexed. The words
`switchSourceHeader`, `selectionRange`, `textObject`, `semanticTokens`, `semanticTokensRange`,
`setBuffer`, and `removeBuffer` wait only for the parse. The types of the semantic tokens can come
from the grammar until the index is complete. Each other word waits only for the parse while no
compiler unit in its scope is indexed. After that, it also waits for the index.

- `goToDefinition`, `typeDefinition`, `prepareCallHierarchy`, `outgoingCalls`, `findReferences`,
  `goToImplementation`, `impact`, `incomingCalls`, `rename`, and `workspaceSymbol` need every file.
- `completion`, `semanticTokens`, and `semanticTokensRange` need the file, the unit that indexes it,
  and the units that index the files that this unit includes.
- Each other operation needs the file and the unit that indexes it.
- A file outside the project needs no other file. See Server.

The command of a unit does not select each `#if` region. The C and C++ library then runs extra
passes: one for each other platform that the condition names, and up to two that set or clear the
macros of the condition. A region that one of these passes reads gives compiler symbols. The
declarations of each other region come from the parse. `workspaceSymbol` and `documentSymbol` show
them together with the symbols of the compiler.

## Manifest

ling reads these tables of the manifest. Across all manifest tables, a cell that starts with `@`
resolves against the `## index` table, and any leading `${...}` prefix expands to the folder of the
manifest.

### index

The `## index` table maps each alias in the `alias` column to a value in the `symbol` column.

### root

The `## root` table has the columns `name`, `value`, and `description`. Each row names a folder
whose files ling keeps when a unit depends on them. Without the `## root` table, ling keeps only the
dependencies below the project folder. The units that the languages list are always indexed.

### toolchain

The `## toolchain` table has the columns `argument`, `command`, and `flag`. Core validation fails
only when the table lacks the `command` or the `flag` column.

A row with an empty `argument` belongs to the default flow. `--<word>` passes `<word>` to each
language plugin. Core passes every row as `[argument, command, ...flags]` to each language plugin;
each plugin owns lane selection, toolchain-specific flag validation, and build-artifact validation.

### daemon

The `## daemon` table holds the rows `timeout` and `coalesce` in its `value` column. `timeout` is a
non-negative integer (`0` exits immediately when zero clients remain). `coalesce` is a positive
integer. The first `## daemon` table that holds the row sets the value.

| Row        | Meaning                                                                             | Default |
| :--------- | :---------------------------------------------------------------------------------- | :------ |
| `timeout`  | The time in milliseconds that a workspace waits for a client before it closes.      | 0       |
| `coalesce` | The time in milliseconds that the file watcher merges repeated changes to one file. | 1000    |

The parse and index threads run at normal priority.

### source glob

The `## source glob` table has the columns `path` and `extension`. Each row adds the files of the
folder `path` that have the extension.

### layout glob

The `## layout glob` table has the column `value`. Each value is a path whose last part is a
wildcard file name. Each row adds the files that the wildcard matches.

### binary

The `## binary` table has the column `value`. Each value is a path whose last part is a wildcard
file name. Each row adds the files that the wildcard matches.

The rows of `source glob`, `layout glob`, and `binary` apply to every `--<word>`. Each file whose
extension a built-in language handles is one unit. A row with another extension adds no unit. Write
the extension in lower case.

### Built-in languages

The built-in languages read the rows of the three glob tables whose wildcard extension they handle.
The built-in languages parse each file. They do not run the index pass.

| Extension | Language | Declares                 | Refers to |
| :-------- | :------- | :----------------------- | :-------- |
| `md`      | markdown | a heading                | a link    |
| `mmd`     | mermaid  | a node                   | an edge   |
| `json`    | json     | a key                    |           |
| `css`     | css      | a selector               |           |
| `xml`     | xml      | a tag and the `id` value |           |
| `html`    | html     | a tag and the `id` value | a link    |

## Language Folder

A language folder holds the files of one language. ling finds each folder in
`~/.config/ling/language/` that holds `construction.md`. The example language folder of this project
is `language/cLang/cast/`.

| File                      | Role                                                                                               |
| :------------------------ | :------------------------------------------------------------------------------------------------- |
| `construction.md`         | The construction tables of the language. Required.                                                 |
| `spell.md`                | The cast spell that builds the language library.                                                   |
| `language.cast`           | The source that the spell reads.                                                                   |
| `build/liblanguage.dylib` | The language library on macOS. On Linux, `build/liblanguage.so`. On Windows, `build/language.dll`. |

When no built language library exists for `cLang`, ling loads the carried language library and reads
the embedded `construction.md`. The `cLang` plugin reads `~/.config/ling/cLang.md` when present,
each root folder's `modules.md` when present (unvalidated, composing default declaration markers
from `macroPrefix` and optional `region` row), and the same five optional config tables from the
project manifest:

| Table                 | Columns                               | Purpose                                                                    |
| :-------------------- | :------------------------------------ | :------------------------------------------------------------------------- |
| `module declarations` | `begin`, `end`, `available`, `define` | Module header declaration markers and optional define (`define` optional). |
| `module paths`        | `prefix`, `path`                      | Maps dependency name prefixes to external module folders.                  |
| `platform macros`     | `name`, `platform`                    | Maps macros to `mac`, `windows`, or `linux`.                               |
| `ignored macros`      | `value`                               | Macros ignored by preprocessor condition passes.                           |
| `ignored units`       | `value`                               | Substrings that exclude matching translation units.                        |

### extensions

The `## extensions` table has one row for each file extension. The key column holds each extension
without its dot. ling sends each file with one of these extensions to the language.

### Library entries

A language library answers these entries. The library exports one function, `ling_get_language`. It
takes the name of an entry and returns that entry.

| Entry                    | Kind                | Meaning                                                                                                                                        |
| :----------------------- | :------------------ | :--------------------------------------------------------------------------------------------------------------------------------------------- |
| `build`                  | function            | Builds the element tree of one source from its token records.                                                                                  |
| `index`                  | function            | Indexes one unit and reports its symbols through the callbacks. Returns zero on success. On a failure it sends the cause through `addMessage`. |
| `addUnits`               | function            | Lists the units of each row through the callbacks.                                                                                             |
| `code`                   | int table, 256 rows | The byte class of each byte value.                                                                                                             |
| `commentOpen`            | string              | The opening text of a block comment.                                                                                                           |
| `commentClose`           | string              | The closing text of a block comment.                                                                                                           |
| `lineCommentOpen`        | string              | The opening text of a line comment.                                                                                                            |
| `escape`                 | int                 | The escape byte.                                                                                                                               |
| `rawStringOpen`          | string              | The opening text of a raw string.                                                                                                              |
| `keywords`               | string array        | The keyword texts. The index of a keyword is its key. The array ends with a null entry.                                                        |
| `roles`                  | int table           | The role set of each token type.                                                                                                               |
| `symbolTypes`            | int table           | The symbol kind of each token type.                                                                                                            |
| `completionTypes`        | int table           | The completion kind of each token type.                                                                                                        |
| `semanticTokenTypes`     | string array        | The legend token types. The array ends with a null entry.                                                                                      |
| `semanticTokenModifiers` | string array        | The legend modifiers. Bit `n` is entry `n`. The array ends with a null entry.                                                                  |
| `semanticTypes`          | int table           | The index of the legend type of each token type.                                                                                               |
| `semanticModifiers`      | int table           | The modifier bits of each token type.                                                                                                          |
| `extensionPairs`         | string array        | Pairs of extensions, two entries for each pair. `switchSourceHeader` reads them. The array ends with a null entry.                             |

### Roles

A role set is a bit set. Each token type holds one role set in the `roles` entry.

| Role          | Value | Meaning                                                      |
| :------------ | :---- | :----------------------------------------------------------- |
| `declaration` | 1     | The token type declares a name.                              |
| `member`      | 2     | The token type is a member.                                  |
| `function`    | 4     | The token type is a function.                                |
| `classToken`  | 8     | The token type is a class.                                   |
| `constructor` | 16    | The token type is a constructor.                             |
| `reference`   | 32    | The token type refers to a name.                             |
| `call`        | 64    | The token type calls a name.                                 |
| `base`        | 128   | The token type names a base class.                           |
| `loop`        | 256   | The token type is a loop. `ling/textObject` reads it.        |
| `conditional` | 512   | The token type is a conditional. `ling/textObject` reads it. |
| `definition`  | 1024  | The token type defines an entity body.                       |

### Callbacks

A library calls these callbacks. ling gives each callback a context and a function. The callbacks of
the build entry fill the element tree. The callbacks of the other entries report results to ling.

| Callback           | Called by       | Meaning                                                                                                                                                     |
| :----------------- | :-------------- | :---------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `addElement`       | build           | Adds a child element under `parent`. Returns the index of the element.                                                                                      |
| `addComment`       | build           | Stores the comment tokens on an element.                                                                                                                    |
| `addParameters`    | build           | Stores the parameter tokens on an element.                                                                                                                  |
| `addMember`        | build           | Marks an element as a member.                                                                                                                               |
| `addLinkEndpoints` | build           | Links a reference element and a target element in both directions.                                                                                          |
| `addSymbol`        | index           | Adds one symbol record: the path, the line, the column, the 64-bit symbol hash, the name length, the role, the type, the hover index, and the type symbols. |
| `addInlayHint`     | index           | Adds one inlay hint: the position, the label, the type, and the padding.                                                                                    |
| `addDiagnostic`    | index           | Adds one diagnostic: the range, the severity, and the message.                                                                                              |
| `addOutline`       | index           | Adds one outline entry. Returns its index. A parent that the callback returned earlier gives the nesting. A negative parent gives no parent.                |
| `addCompletion`    | index           | Adds one completion item to a scope symbol: the label, the insert text, the token type, and completion flags.                                               |
| `addFixIt`         | index           | Adds one replacement text for a range.                                                                                                                      |
| `shouldExit`       | index           | Returns a nonzero value to stop the index pass.                                                                                                             |
| `addUnit`          | addUnits        | Adds one unit: the path, the directory, the output, the arguments, the dependencies, and the prerequisites.                                                 |
| `addBuildFile`     | addUnits        | Adds a build file. A change of that file runs the manifest again.                                                                                           |
| `addMessage`       | index, addUnits | Sets a failure text for the unit, or for the unit list.                                                                                                     |
| `addHover`         | index           | Adds one hover text of a unit, with the line and column span of its definition in the source. Returns a unit-wide hover index.                              |
| `isForeign`        | index           | Returns a nonzero value when the path is owned by another translation unit.                                                                                 |
| `addBase`          | index           | Adds one direct inheritance edge between a derived symbol and a base symbol for the given file path.                                                        |
| `addConfigRow`     | addUnits        | Appends one normalized language configuration row discovered during unit discovery.                                                                         |

## Carried Libraries

The release carries the language libraries as archives. The release also carries the page library
(`page`: `libpage.dylib`, `libpage.so`, or `page.dll`, with theme style sheets) and the token
library (`tokens`: `libtokens.dylib`, `libtokens.so`, or `tokens.dll`). The daemon unpacks the
archives once into `<cache>/language/<hash>`. The cache is `~/.cache/ling`
(`<userHomeDirectory>/.cache/ling` on all platforms).

A language folder that holds a library in `build/` overrides the carried language library of that
name. The page library and the token library have no override.

The daemon opens a copy of a library that you built in the config folder. The copy is
`<cache>/language/<name>/<hash>.<extension>`. A carried library opens from its unpacked folder.

Other programs may open these files. The exports of the page library are `ling_write_page` and
`ling_run_page`. The exports of the token library are `ling_get_languages` and `ling_get_<name>`.

## Build

`ling --build <folder>` builds one language folder. It does these steps in order:

1. Writes `core.md`, `syntax_tree.md`, `lsp.md`, and `jam_LanguageInterface.h` into the folder.
2. Copies the files of the carried `core` folder into the folder.
3. Runs `cast spell.md` in the folder, and prints the output of cast.
4. Exits with the exit code of cast.

The command needs `cast` on the search path. The spell names the other tools that it needs.

When the build writes the library into `build/`, the daemon loads the new library. No restart is
needed.

## instructions

+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| text                                                                                                                                                                                                             |
+==================================================================================================================================================================================================================+
| ling answers questions about source code from the compiler AST: definitions, references, implementations, call paths and blast radius.                                                                           |
+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| Use ling for a name. A text search on source code does not prove absence and does not give the blast radius.                                                                                                     |
+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| Start with workspaceSymbol: it gives the position of a name. All other tools take a position (file, line and column, each from 1) or a file.                                                                     |
+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| goToDefinition gives the definition. findReferences gives the uses. goToImplementation gives the implementations of a virtual function. impact gives the blast radius.                                           |
+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| prepareCallHierarchy, then incomingCalls or outgoingCalls, gives the call paths. documentSymbol gives the symbols and lines of one file.                                                                         |
+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| hover gives the declaration and comment. completion gives completions before the cursor. switchSourceHeader gives the counterpart file. inlayHint gives parameter hints. diagnostics gives compiler diagnostics. |
+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| tier tells how an answer was made. semantic is final. syntactic matches names only: it can hold false hits, and an empty syntactic answer does not prove absence.                                                |
+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| total counts all entries of an answer. When result holds fewer entries than total, the answer is not complete: use a more exact query. For documentSymbol, count the children too.                               |
+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| Then read only the lines that ling gives.                                                                                                                                                                        |
+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+

## tools

+----------------------+------------------------+----------+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| name                 | title                  | shape    | description                                                                                                                                                                                                                                          |
+======================+========================+==========+======================================================================================================================================================================================================================================================+
| goToDefinition       | Go to definition       | position | Use after workspaceSymbol or from a known position to locate where a symbol is declared or defined. Definitions of the symbol at the position: {tier, result: [{uri, range}], total}.                                                                |
+----------------------+------------------------+----------+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| findReferences       | Find references        | position | Use to find every use of a symbol across the workspace. References to the symbol at the position: {tier, result: [{uri, range}], total}.                                                                                                             |
+----------------------+------------------------+----------+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| hover                | Hover                  | position | Use to read the type signature and documentation comment of a symbol without opening its file. Declaration and comment of the symbol at the position: {contents, range}, or null.                                                                    |
+----------------------+------------------------+----------+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| completion           | Completion             | position | Use to list members or identifiers valid before the cursor. Completion items at the position: {tier, result: [{label, kind, insertText, insertTextFormat}], total}.                                                                                  |
+----------------------+------------------------+----------+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| goToImplementation   | Go to implementation   | position | Use on a virtual function or base class to locate its overrides and derived classes. Implementations of the virtual function at the position: {tier, result: [{uri, range}], total}.                                                                 |
+----------------------+------------------------+----------+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| prepareCallHierarchy | Prepare call hierarchy | position | Use before incomingCalls or outgoingCalls to resolve the callable symbol at a position. The call hierarchy item at the position: {tier, result: [{name, kind, uri, range, selectionRange}], total}.                                                  |
+----------------------+------------------------+----------+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| incomingCalls        | Incoming calls         | position | Use to trace callers of a function. Callers of the function at the position: {tier, result: [{from, fromRanges}], total}.                                                                                                                            |
+----------------------+------------------------+----------+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| outgoingCalls        | Outgoing calls         | position | Use to trace functions called from inside a function body. Callees of the function at the position: {tier, result: [{to, fromRanges}], total}.                                                                                                       |
+----------------------+------------------------+----------+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| impact               | Impact analysis        | position | Use before editing a symbol to measure its blast radius. Transitive 2-hop callers and referencing declarations of the symbol: {tier, affected: [{name, kind, uri, range, selectionRange, depth}], total}. affected holds the first 64.               |
+----------------------+------------------------+----------+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| documentSymbol       | Document symbol        | file     | Use to list every symbol and line range in one file before reading specific lines. Symbols of the file as a tree: {tier, result: [{name, kind, range, selectionRange, children}], total}. total counts the symbols at each depth, children included. |
+----------------------+------------------------+----------+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| switchSourceHeader   | Switch source header   | file     | Use to jump between a header and its counterpart source file. The counterpart header or source file: a uri, or null.                                                                                                                                 |
+----------------------+------------------------+----------+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| inlayHint            | Inlay hint             | file     | Use to inspect inferred argument parameter names across a file. Parameter-name hints of the file: {tier, result: [{position, label, kind, paddingLeft, paddingRight}], total}.                                                                       |
+----------------------+------------------------+----------+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| diagnostics          | Diagnostics            | file     | Use to read compiler errors and warnings for one file. Diagnostics of the file: {tier, result: [{range, severity, message}], total}.                                                                                                                 |
+----------------------+------------------------+----------+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+
| workspaceSymbol      | Workspace symbol       | query    | Use first when you have a symbol name and need its file, line, and column. Symbols of the workspace that match the query: {tier, result: [{name, kind, location}], total}.                                                                           |
+----------------------+------------------------+----------+------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------+

## arguments

+--------+-------------------------------------------------------------------------------------+
| name   | value                                                                               |
+========+=====================================================================================+
| file   | Source file path, absolute or relative to the working folder of the server.         |
+--------+-------------------------------------------------------------------------------------+
| line   | Line number, from 1.                                                                |
+--------+-------------------------------------------------------------------------------------+
| column | Column, from 1, in UTF-16 code units.                                               |
+--------+-------------------------------------------------------------------------------------+
| query  | Fuzzy symbol query. ^name$ finds the exact name, ^name a prefix and name$ a suffix. |
+--------+-------------------------------------------------------------------------------------+
