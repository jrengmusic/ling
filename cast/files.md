## files

```
@brief File, folder, and variable names that ling reads or writes, such as the help and the language files.
```

+------------------------------+-------------------------------+-------------------------------------------------------------------------------------+
| name                         | value                         | description                                                                         |
+==============================+===============================+=====================================================================================+
| archiveExtension             | `zip`                         | Extension of the language archives in the binary data.                              |
| buildLog                     | `.ninja_log`                  | Build log written by Ninja inside a lane build folder.                              |
| compilerManifest             | `compile_commands.json`       | Compilation database written by CMake inside a lane build folder.                   |
| core                         | `core.md`                     | Character and token table file of a language build.                                 |
| debugLane                    | `debug`                       | Fallback toolchain lane when no lane has a build.                                   |
| defaultLanguage              | `cLang`                       | Name of the language whose files LING embeds.                                       |
| dependencyRecord             | `.ninja_deps`                 | Dependency log written by Ninja inside a lane build folder.                         |
| flagBuildDirectory           | `-B`                          | CMake flag naming the build folder of a toolchain lane.                             |
| flagDependencyDirectory      | `-C`                          | Ninja flag naming the build folder of a toolchain lane.                             |
| ninjaCommand                 | `ninja`                       | Build tool command in ## toolchain rows.                                            |
| language                     | `language`                    | Folder of the language folders, below the config folder and below the cache folder. |
| languageConstruction         | `construction.md`             | Construction table file of a language.                                              |
| languageCore                 | `core`                        | Folder of the carried library in the language archives.                             |
| languageEntry                | `ling_get_language`           | Entry point exported by a language library.                                         |
| languageInterface            | `jam_LanguageInterface.h`     | Boundary header of a language library.                                              |
| languageLibrary              | `build/liblanguage.dylib`     | Library that a language build writes, below its cache folder.                       |
| languageLibraryWindows       | `build/language.dll`          | Library that a language build writes on Windows, below its cache folder.            |
| languageSpell                | `spell.md`                    | Spell file of a language.                                                           |
| lingCache                    | `.cache/ling`                 | Cache folder of LING below the home folder or a repository root.                    |
| lingConfig                   | `.config/ling`                | Config folder of LING below the home folder.                                        |
| lingHelp                     | `HELP.frame`                  | Rendered help text.                                                                 |
| lingLocalCache               | `ling`                        | Cache folder of LING in %LOCALAPPDATA%.                                             |
| lingPort                     | `port`                        | Extension of the port file of a daemon.                                             |
| lingSwap                     | `swap`                        | Extension of the swap file of a source file.                                        |
| lingSymbols                  | `symbols`                     | Extension of the symbol swap file of a unit.                                        |
| lingTools                    | `tools.json`                  | MCP tool list.                                                                      |
| lsp                          | `lsp.md`                      | LSP value table file of a language build.                                           |
| screenErase                  | `erase.frame`                 | Screen erase sequence.                                                              |
| sourceDirectoryVariable      | `${CMAKE_CURRENT_SOURCE_DIR}` | The CMake variable that a manifest cell uses for the project folder.                |
| syntaxTree                   | `syntax_tree.md`              | Syntax table file of a language build.                                              |
| cLangConfig                  | `cLang.md`                    | Config file of cLang below the repository config folder.                            |
| moduleAvailableSuffix        | `MODULE_AVAILABLE_`           | Suffix of a module availability macro define.                                       |
| moduleDeclarationBeginPrefix | `BEGIN_`                      | Prefix of a module declaration opening marker.                                      |
| moduleDeclarationEndPrefix   | `END_`                        | Prefix of a module declaration closing marker.                                      |
| moduleDeclarationSuffix      | `MODULE_DECLARATION`          | Suffix of a module declaration marker.                                              |
| modulesManifest              | `modules.md`                  | Module manifest file of a repository.                                               |
+------------------------------+-------------------------------+-------------------------------------------------------------------------------------+
