/*******************************************************************************
                        Codegen Annotated Source of Truth
————————————————————————————————————————————————————————————————————————————————

            ░░████████████░░████████████░░████████████░░████████████
            ░░████  ░░████░░████  ░░████░░████  ░░████    ░░████
            ░░████        ░░████  ░░████░░████            ░░████
            ░░████        ░░████████████░░████████████    ░░████
            ░░████        ░░████  ░░████        ░░████    ░░████
            ░░████  ░░████░░████  ░░████░░████  ░░████    ░░████
            ░░████████████░░████  ░░████░░████████████    ░░████

————————————————————————————————————————————————————————————————————————————————
                         FOR YOUR EYES ONLY, DO NOT EDIT
********************************************************************************/

/**
 * @file Files.h
 * @brief ling's own file names, referenced by the program.
 */

#pragma once

namespace files
{
/*_____________________________________________________________________________*/

/** @brief File, folder, and variable names that ling reads or writes, such as the help and the language files. */

extern const jam::Identifier archiveExtension;            ///< Extension of the language archives in the binary data.
extern const jam::Identifier buildLog;                    ///< Build log written by Ninja inside a lane build folder.
extern const jam::Identifier compilerManifest;            ///< Compilation database written by CMake inside a lane build folder.
extern const jam::Identifier core;                        ///< Character and token table file of a language build.
extern const jam::Identifier debugLane;                   ///< Fallback toolchain lane when no lane has a build.
extern const jam::Identifier defaultLanguage;             ///< Name of the language whose files LING embeds.
extern const jam::Identifier dependencyRecord;            ///< Dependency log written by Ninja inside a lane build folder.
extern const jam::Identifier flagBuildDirectory;          ///< CMake flag naming the build folder of a toolchain lane.
extern const jam::Identifier flagDependencyDirectory;     ///< Ninja flag naming the build folder of a toolchain lane.
extern const jam::Identifier ninjaCommand;                ///< Build tool command in ## toolchain rows.
extern const jam::Identifier language;                    ///< Folder of the language folders, below the config folder and below the cache folder.
extern const jam::Identifier languageConstruction;        ///< Construction table file of a language.
extern const jam::Identifier languageCore;                ///< Folder of the carried library in the language archives.
extern const jam::Identifier languageEntry;               ///< Entry point exported by a language library.
extern const jam::Identifier languageInterface;           ///< Boundary header of a language library.
extern const jam::Identifier languageLibrary;             ///< Library that a language build writes, below its cache folder.
extern const jam::Identifier languageLibraryWindows;      ///< Library that a language build writes on Windows, below its cache folder.
extern const jam::Identifier languageSpell;               ///< Spell file of a language.
extern const jam::Identifier lingCache;                   ///< Cache folder of LING below the home folder or a repository root.
extern const jam::Identifier lingConfig;                  ///< Config folder of LING below the home folder.
extern const jam::Identifier lingHelp;                    ///< Rendered help text.
extern const jam::Identifier lingLocalCache;              ///< Cache folder of LING in %LOCALAPPDATA%.
extern const jam::Identifier lingPort;                    ///< Extension of the port file of a daemon.
extern const jam::Identifier lingSwap;                    ///< Extension of the swap file of a source file.
extern const jam::Identifier lingSymbols;                 ///< Extension of the symbol swap file of a unit.
extern const jam::Identifier lingTools;                   ///< MCP tool list.
extern const jam::Identifier lsp;                         ///< LSP value table file of a language build.
extern const jam::Identifier screenErase;                 ///< Screen erase sequence.
extern const jam::Identifier sourceDirectoryVariable;     ///< The CMake variable that a manifest cell uses for the project folder.
extern const jam::Identifier syntaxTree;                  ///< Syntax table file of a language build.
extern const jam::Identifier cLangConfig;                 ///< Config file of cLang below the repository config folder.
extern const jam::Identifier moduleAvailableSuffix;       ///< Suffix of a module availability macro define.
extern const jam::Identifier moduleDeclarationBeginPrefix;///< Prefix of a module declaration opening marker.
extern const jam::Identifier moduleDeclarationEndPrefix;  ///< Prefix of a module declaration closing marker.
extern const jam::Identifier moduleDeclarationSuffix;     ///< Suffix of a module declaration marker.
extern const jam::Identifier modulesManifest;             ///< Module manifest file of a repository.

/**______________________________END OF NAMESPACE______________________________*/
}// namespace files
