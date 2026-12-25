## diagnostics

```
@brief ling message texts, emitted verbatim when a run fails.
```

+--------------------------+-------------------------------------------------------------------+-----------------------------------------------------------------------+
| name                     | value                                                             | description                                                           |
+==========================+===================================================================+=======================================================================+
| failNotFound             | `not found`                                                       | A file argument that does not exist.                                  |
| failFileOutside          | `file outside the project`                                        | A request for a file that is not a unit and that no unit depends on.  |
| failFlagUnknown          | `unknown flag`                                                    | Not --help or --version, or a rejected argument after the manifest.   |
| failIndexAlias           | `unknown index alias`                                             | A manifest table cell whose alias ## index does not declare.          |
| failPatternColumn        | `pattern column not declared`                                     | A root, glob, or binary table lacks a required header column.         |
| failPatternEmpty         | `pattern value is empty`                                          | A root, glob, or binary table row has an empty required cell.         |
| failToolchainArgument    | `toolchain argument not declared`                                 | A --\<word\> CLI argument matched no toolchain row's argument column. |
| failToolchainColumn      | `toolchain column not declared`                                   | A ## toolchain table's header row declares no command or flag column. |
| failToolchainFlag        | `toolchain build directory flag missing`                          | A ninja toolchain row lacks its -C directory flag.                    |
| failNoBuild              | `no build found - build the project so ling can index it`         | Selected toolchain lane lacks compile_commands.json or .ninja_deps.   |
| failBuildManifestInvalid | `compile_commands.json is not valid - rebuild the project`        | Selected toolchain lane compile_commands.json failed JSON parsing.    |
| failDaemonStart          | `daemon did not start`                                            | A daemon that did not start.                                          |
| failDaemonLost           | `daemon connection lost`                                          | A connection to the daemon that ended before the result.              |
| failDaemonTimeout        | `daemon timeout must be a positive integer`                       | A ## daemon timeout cell is not a positive integer.                   |
| failDaemonCoalesce       | `daemon coalesce must be a positive integer`                      | A ## daemon coalesce cell is not a positive integer.                  |
| failSwapVersion          | `swap of another version: remove the swap folder and build again` | A swap file that another version of LING wrote.                       |
| failSwapRecord           | `swap record incomplete`                                          | A swap file whose root or record misses a field.                      |
| failSwapWrite            | `swap file not written`                                           | A swap file that was not written or did not replace its target.       |
| failLanguageLoad         | `language library did not load`                                   | A language library that does not open or has no entry.                |
| failLanguageParse        | `file did not parse`                                              | A file that its language did not parse.                               |
| failDocumentLoad         | `no current syntax tree - the file changed`                       | A file whose stored syntax tree does not match its text.              |
| failUnitIndex            | `unit index failed`                                               | A unit whose index call returned nonzero.                             |
| failConstructionNotFound | `no language folder holds a construction file`                    | No folder of the language folder holds construction.md.               |
| failExtensionsNotFound   | `no extensions table in the construction file`                    | A construction.md with no ## extensions table or with an empty one.   |
| failNoDaemon             | `no daemon for manifest`                                          | A manifest whose daemon exited with no indexable files.               |
+--------------------------+-------------------------------------------------------------------+-----------------------------------------------------------------------+

## codeAction

```
@brief ling code action titles.
```

+------------+----------------+-------------+
| name       | value          | description |
+============+================+=============+
| fixItTitle | `apply fix-it` |             |
+------------+----------------+-------------+

## progress

```
@brief ling work done progress texts of the index.
```

+-------------------+--------------+-------------+
| name              | value        | description |
+===================+==============+=============+
| progressToken     | `ling/index` |             |
| progressTitle     | `Indexing`   |             |
| progressSeparator | `/`          |             |
+-------------------+--------------+-------------+
