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

#include <jam.h>
#include "Generated.h"

namespace Id
{
/*_____________________________________________________________________________*/

/** @brief LING vocabulary — the words of the ling command line and of the state tree. */

    const jam::Identifier addSymbols           { "addSymbols" };
    const jam::Identifier affected             { "affected" };
    const jam::Identifier argument             { "argument" };
    const jam::Identifier arguments            { "arguments" };
    const jam::Identifier available            { "available" };
    const jam::Identifier begin                { "begin" };
    const jam::Identifier binary               { "binary" };
    const jam::Identifier buffer               { "buffer" };
    const jam::Identifier buffers              { "buffers" };
    const jam::Identifier build                { "build" };
    const jam::Identifier buildFiles           { "buildFiles" };
    const jam::Identifier cancel               { "cancel" };
    const jam::Identifier cast                 { "cast" };
    const jam::Identifier cmake                { "cmake" };
    const jam::Identifier coalesce             { "coalesce" };
    const jam::Identifier codeAction           { "codeAction" };
    const jam::Identifier column               { "column" };
    const jam::Identifier completion           { "completion" };
    const jam::Identifier conditional          { "conditional" };
    const jam::Identifier define               { "define" };
    const jam::Identifier connection           { "connection" };
    const jam::Identifier connections          { "connections" };
    const jam::Identifier daemon               { "daemon" };
    const jam::Identifier declarations         { "declarations" };
    const jam::Identifier dependencies         { "dependencies" };
    const jam::Identifier diagnostics          { "diagnostics" };
    const jam::Identifier documentHighlight    { "documentHighlight" };
    const jam::Identifier documentSymbol       { "documentSymbol" };
    const jam::Identifier documents            { "documents" };
    const jam::Identifier extension            { "extension" };
    const jam::Identifier extensions           { "extensions" };
    const jam::Identifier family               { "family" };
    const jam::Identifier files                { "files" };
    const jam::Identifier findReferences       { "findReferences" };
    const jam::Identifier flag                 { "flag" };
    const jam::Identifier function             { "function" };
    const jam::Identifier getFiles             { "getFiles" };
    const jam::Identifier goToDefinition       { "goToDefinition" };
    const jam::Identifier goToImplementation   { "goToImplementation" };
    const jam::Identifier help                 { "help" };
    const jam::Identifier identity             { "identity" };
    const jam::Identifier ignoredMacros        { "ignored_macros" };
    const jam::Identifier ignoredUnits         { "ignored_units" };
    const jam::Identifier hover                { "hover" };
    const jam::Identifier impact               { "impact" };
    const jam::Identifier incomingCalls        { "incomingCalls" };
    const jam::Identifier inlayHint            { "inlayHint" };
    const jam::Identifier inner                { "inner" };
    const jam::Identifier isIndexed            { "isIndexed" };
    const jam::Identifier isInitialized        { "isInitialized" };
    const jam::Identifier isParsed             { "isParsed" };
    const jam::Identifier isRequested          { "isRequested" };
    const jam::Identifier isShutDown           { "isShutDown" };
    const jam::Identifier jobCount             { "jobCount" };
    const jam::Identifier language             { "language" };
    const jam::Identifier layoutGlob           { "layout_glob" };
    const jam::Identifier ling                 { "ling" };
    const jam::Identifier macroPrefix          { "macroPrefix" };
    const jam::Identifier loop                 { "loop" };
    const jam::Identifier mcp                  { "mcp" };
    const jam::Identifier moduleDeclarations   { "module_declarations" };
    const jam::Identifier modulePaths          { "module_paths" };
    const jam::Identifier modificationTime     { "modificationTime" };
    const jam::Identifier newName              { "newName" };
    const jam::Identifier outgoingCalls        { "outgoingCalls" };
    const jam::Identifier output               { "output" };
    const jam::Identifier parsedSize           { "parsedSize" };
    const jam::Identifier platform             { "platform" };
    const jam::Identifier platformLinux        { "linux" };
    const jam::Identifier platformMac          { "mac" };
    const jam::Identifier platformMacros       { "platform_macros" };
    const jam::Identifier platformWindows      { "windows" };
    const jam::Identifier pendingJobCount      { "pendingJobCount" };
    const jam::Identifier port                 { "port" };
    const jam::Identifier positionEncoding     { "positionEncoding" };
    const jam::Identifier prepareCallHierarchy { "prepareCallHierarchy" };
    const jam::Identifier prerequisites        { "prerequisites" };
    const jam::Identifier profiler             { "profiler" };
    const jam::Identifier publishDiagnostics   { "publishDiagnostics" };
    const jam::Identifier query                { "query" };
    const jam::Identifier references           { "references" };
    const jam::Identifier removeBuffer         { "removeBuffer" };
    const jam::Identifier rename               { "rename" };
    const jam::Identifier request              { "request" };
    const jam::Identifier result               { "result" };
    const jam::Identifier roots                { "roots" };
    const jam::Identifier runIndexJob          { "runIndexJob" };
    const jam::Identifier runParseJob          { "runParseJob" };
    const jam::Identifier schema               { "schema" };
    const jam::Identifier scope                { "scope" };
    const jam::Identifier selectionRange       { "selectionRange" };
    const jam::Identifier semantic             { "semantic" };
    const jam::Identifier semanticTokens       { "semanticTokens" };
    const jam::Identifier semanticTokensRange  { "semanticTokensRange" };
    const jam::Identifier setBuffer            { "setBuffer" };
    const jam::Identifier setDocuments         { "setDocuments" };
    const jam::Identifier sourceGlob           { "source_glob" };
    const jam::Identifier stdioClient          { "stdio_client" };
    const jam::Identifier streams              { "streams" };
    const jam::Identifier suite                { "suite" };
    const jam::Identifier swap                 { "swap" };
    const jam::Identifier switchSourceHeader   { "switchSourceHeader" };
    const jam::Identifier symbol               { "symbol" };
    const jam::Identifier syntactic            { "syntactic" };
    const jam::Identifier textObject           { "textObject" };
    const jam::Identifier tier                 { "tier" };
    const jam::Identifier timeout              { "timeout" };
    const jam::Identifier toolchain            { "toolchain" };
    const jam::Identifier toolchainArgument    { "toolchainArgument" };
    const jam::Identifier total                { "total" };
    const jam::Identifier typeDefinition       { "typeDefinition" };
    const jam::Identifier workspaceSymbol      { "workspaceSymbol" };

/**______________________________END OF NAMESPACE______________________________*/
}// namespace Id
namespace files
{
/*_____________________________________________________________________________*/

/** @brief File, folder, and variable names that ling reads or writes, such as the help and the language files. */

const jam::Identifier archiveExtension             { "zip" };
const jam::Identifier buildLog                     { ".ninja_log" };
const jam::Identifier compilerManifest             { "compile_commands.json" };
const jam::Identifier core                         { "core.md" };
const jam::Identifier debugLane                    { "debug" };
const jam::Identifier defaultLanguage              { "cLang" };
const jam::Identifier dependencyRecord             { ".ninja_deps" };
const jam::Identifier flagBuildDirectory           { "-B" };
const jam::Identifier flagDependencyDirectory      { "-C" };
const jam::Identifier ninjaCommand                 { "ninja" };
const jam::Identifier language                     { "language" };
const jam::Identifier languageConstruction         { "construction.md" };
const jam::Identifier languageCore                 { "core" };
const jam::Identifier languageEntry                { "ling_get_language" };
const jam::Identifier languageInterface            { "jam_LanguageInterface.h" };
const jam::Identifier languageLibrary              { "build/liblanguage.dylib" };
const jam::Identifier languageLibraryWindows       { "build/language.dll" };
const jam::Identifier languageSpell                { "spell.md" };
const jam::Identifier lingCache                    { ".cache/ling" };
const jam::Identifier lingConfig                   { ".config/ling" };
const jam::Identifier lingHelp                     { "HELP.frame" };
const jam::Identifier lingLocalCache               { "ling" };
const jam::Identifier lingPort                     { "port" };
const jam::Identifier lingSwap                     { "swap" };
const jam::Identifier lingSymbols                  { "symbols" };
const jam::Identifier lingTools                    { "tools.json" };
const jam::Identifier lsp                          { "lsp.md" };
const jam::Identifier screenErase                  { "erase.frame" };
const jam::Identifier sourceDirectoryVariable      { "${CMAKE_CURRENT_SOURCE_DIR}" };
const jam::Identifier syntaxTree                   { "syntax_tree.md" };
const jam::Identifier cLangConfig                  { "cLang.md" };
const jam::Identifier moduleAvailableSuffix        { "MODULE_AVAILABLE_" };
const jam::Identifier moduleDeclarationBeginPrefix { "BEGIN_" };
const jam::Identifier moduleDeclarationEndPrefix   { "END_" };
const jam::Identifier moduleDeclarationSuffix      { "MODULE_DECLARATION" };
const jam::Identifier modulesManifest              { "modules.md" };

/**______________________________END OF NAMESPACE______________________________*/
}// namespace files
namespace map
{
/*_____________________________________________________________________________*/

const jam::HashMap<jam::String, jam::String> banner
{
    { jam::String { "creamyMint"     }, jam::String { "\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88                            " } },
    { jam::String { "grapeGreen"     }, jam::String { "\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91                            " } },
    { jam::String { "sweetMintPesto" }, jam::String { "\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88      \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88" } },
    { jam::String { "leek"           }, jam::String { "\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88" } },
    { jam::String { "snarkyMint"     }, jam::String { "\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88    \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88    \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88" } },
    { jam::String { "herbivore"      }, jam::String { "\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88    \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88    \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88" } },
    { jam::String { "jovialJade"     }, jam::String { "\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88    \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88    \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88" } },
    { jam::String { "basilSmash"     }, jam::String { "\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88    \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88    \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88" } },
    { jam::String { "lima"           }, jam::String { "\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88    \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88  \xe2\x96\x91\xe2\x96\x91\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88" } },
    { jam::String { "lightMint"      }, jam::String { "\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91  \xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91  \xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91    \xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91    \xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88" } },
    { jam::String { "bigSpender"     }, jam::String { "                                  \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88" } },
    { jam::String { "pastelPea"      }, jam::String { "                            \xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x88\xe2\x96\x91\xe2\x96\x91" } },
    { jam::String { "feijoa"         }, jam::String { "                            \xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91\xe2\x96\x91" } },
};

/**______________________________END OF NAMESPACE______________________________*/
}// namespace map
